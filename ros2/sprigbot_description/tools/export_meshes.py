"""Export SprigBot meshes for ROS from the two STEP files.

ROS frame (REP 103/105): base_link at the midpoint of the wheel axle, x forward, y left, z up, metres.

Assembly STEP (mm): front = -X, up = +Y, left = +Z.
    Axle X = 125.1189, corrected axle Y = 26.9453, board centre Z = -34.0920.
    CAD error fixed here: the left motor group (Z > board centre) sits 4.000 mm too low (its motor
    mount floats below the PCB) - it is raised by +4.000 mm in Y.
PCB STEP (mm): front = -X, up = +Z (board underside Z = 0), left = -Y.
    PCB X = assembly X - 101.9272.

Output: one STL per colour group for the body, one wheel STL (centred on its axle, axle along y,
scaled to the measured 33.28 x 7 mm tyre), plus a JSON report.
Usage: export_meshes.py <assembly.step> <pcb.step> <out_dir>
"""
import json
import re
import sys
from collections import defaultdict

import numpy as np
import trimesh
from OCP.BRep import BRep_Tool
from OCP.BRepMesh import BRepMesh_IncrementalMesh
from OCP.IFSelect import IFSelect_RetDone
from OCP.Quantity import Quantity_Color, Quantity_TOC_RGB
from OCP.STEPCAFControl import STEPCAFControl_Reader
from OCP.TCollection import TCollection_ExtendedString
from OCP.TDataStd import TDataStd_Name
from OCP.TDF import TDF_Label, TDF_LabelSequence
from OCP.TDocStd import TDocStd_Document
from OCP.TopAbs import TopAbs_FACE, TopAbs_REVERSED
from OCP.TopExp import TopExp_Explorer
from OCP.TopLoc import TopLoc_Location
from OCP.TopoDS import TopoDS
from OCP.XCAFDoc import XCAFDoc_ColorGen, XCAFDoc_ColorSurf, XCAFDoc_ColorTool, XCAFDoc_DocumentTool

ASM, PCB, OUT = sys.argv[1], sys.argv[2], sys.argv[3]

AX_X, AX_Y, ZC = 125.1189, 26.9453, -34.0920
PCB_DX = 101.9272
WHEEL_D_CAD, WHEEL_W_CAD = 30.9564, 8.6000
WHEEL_D, WHEEL_W = 33.28, 7.00
SKIP = re.compile(r"Silk|Copper|Track|Stiffener|Text_")


def asm_to_ros(p):          # p: (N,3) mm in assembly frame -> metres in base_link
    return np.column_stack([AX_X - p[:, 0], p[:, 2] - ZC, p[:, 1] - AX_Y]) / 1000.0


def pcb_to_ros(p):
    return np.column_stack([(AX_X - PCB_DX) - p[:, 0], -p[:, 1], p[:, 2] + 31.9453 - AX_Y]) / 1000.0


def load(path):
    doc = TDocStd_Document(TCollection_ExtendedString("doc"))
    r = STEPCAFControl_Reader()
    r.SetNameMode(True)
    r.SetColorMode(True)
    assert r.ReadFile(path) == IFSelect_RetDone, path
    r.Transfer(doc)
    return XCAFDoc_DocumentTool.ShapeTool_s(doc.Main()), XCAFDoc_DocumentTool.ColorTool_s(doc.Main()), doc


def label_name(lab):
    n = TDataStd_Name()
    return n.Get().ToExtString() if lab.FindAttribute(TDataStd_Name.GetID_s(), n) else "?"


def label_color(ct, labs):
    c = Quantity_Color()
    for lab in labs:
        for kind in (XCAFDoc_ColorSurf, XCAFDoc_ColorGen):
            if XCAFDoc_ColorTool.GetColor_s(lab, kind, c):
                return (c.Red(), c.Green(), c.Blue())
    return None


def leaves(st, ct):
    """Yield (path names, shape in world placement, colour) for every leaf solid."""
    out = []

    def walk(lab, loc, names, colors):
        if st.IsReference_s(lab):
            ref = TDF_Label()
            st.GetReferredShape_s(lab, ref)
            walk(ref, loc.Multiplied(st.GetLocation_s(lab)), names + [label_name(lab)], [lab] + colors)
            return
        if st.IsAssembly_s(lab):
            comps = TDF_LabelSequence()
            st.GetComponents_s(lab, comps)
            for i in range(1, comps.Length() + 1):
                walk(comps.Value(i), loc, names, colors)
            return
        out.append((names + [label_name(lab)], st.GetShape_s(lab).Moved(loc), label_color(ct, [lab] + colors)))

    free = TDF_LabelSequence()
    st.GetFreeShapes(free)
    for i in range(1, free.Length() + 1):
        walk(free.Value(i), TopLoc_Location(), [], [])
    return out


def triangulate(shape, lin=0.08, ang=0.5):
    BRepMesh_IncrementalMesh(shape, lin, False, ang, True)
    verts, faces, off = [], [], 0
    exp = TopExp_Explorer(shape, TopAbs_FACE)
    while exp.More():
        face = TopoDS.Face_s(exp.Current())
        loc = TopLoc_Location()
        tri = BRep_Tool.Triangulation_s(face, loc)
        if tri is not None:
            trsf = loc.Transformation()
            n = tri.NbNodes()
            pts = np.empty((n, 3))
            for i in range(1, n + 1):
                p = tri.Node(i).Transformed(trsf)
                pts[i - 1] = (p.X(), p.Y(), p.Z())
            fl = np.empty((tri.NbTriangles(), 3), dtype=np.int64)
            rev = face.Orientation() == TopAbs_REVERSED
            for i in range(1, tri.NbTriangles() + 1):
                a, b, c = tri.Triangle(i).Get()
                fl[i - 1] = (a, c, b) if rev else (a, b, c)
            verts.append(pts)
            faces.append(fl - 1 + off)
            off += n
        exp.Next()
    if not verts:
        return None, None
    return np.vstack(verts), np.vstack(faces)


def pcb_group(path):
    if "Board~" in path: return "board"
    if "BAT-TH" in path: return "battery_holder"
    if "OPTO-SMD_ITR8307" in path: return "line_sensors"
    if "LED-TH" in path: return "headlights"
    if path.startswith("U8 /"):
        if "PCB_pink" in path: return "tof_board"
        if "/ VL53L0X /" in path: return "tof_sensor"
        if "/ Default" in path: return "connectors"
        return "smd"
    if "HDR" in path or "CONN" in path: return "connectors"
    return "smd"


def asm_group(top, path):
    if top in ("Motor", "Shaft"): return "motors"
    if top == "Gear Box": return "gearboxes"
    if top == "Motor mount": return "motor_mounts"
    if top == "d9gc-Board": return "sprig_board"
    if top.startswith("d9gc-U1"): return "sprig_module"
    if "HDR" in top: return "connectors"
    return "smd"


def color_key(c):
    if c is None:
        return "grey"
    r, g, b = c
    if max(c) - min(c) < 0.08:                         # neutral
        v = (r + g + b) / 3
        return "black" if v < 0.18 else "darkgrey" if v < 0.45 else "lightgrey" if v < 0.8 else "white"
    if r > 0.6 and g < 0.45 and b < 0.45: return "red"
    if r > 0.6 and g > 0.5 and b < 0.35: return "gold"
    if r > 0.55 and b > 0.45 and g < 0.5: return "pink"
    if g > r and g > b: return "green"
    if b > r and b > g: return "blue"
    return "brown" if r > b else "grey"


groups = defaultdict(lambda: {"v": [], "f": [], "rgb": [], "n": 0})
report = {"parts": [], "skipped": 0}


def add(group, v, f, rgb):
    g = groups[group]
    off = sum(len(x) for x in g["v"])
    g["v"].append(v)
    g["f"].append(f + off)
    if rgb:
        g["rgb"].append(rgb)
    g["n"] += 1


# ---------------- PCB STEP: board and everything mounted on it ----------------
st, ct, _d1 = load(PCB)
for names, shape, rgb in leaves(st, ct):
    path = " / ".join(names)
    if SKIP.search(path):
        report["skipped"] += 1
        continue
    v, f = triangulate(shape)
    if v is None:
        continue
    add(pcb_group(path), pcb_to_ros(v), f, rgb)
    report["parts"].append({"src": "pcb", "path": path[:120], "rgb": rgb})

# ---------------- Assembly STEP: Sprig-C3, motors, mounts, shafts, wheel ----------------
st, ct, _d2 = load(ASM)
wheel_done = False
for names, shape, rgb in leaves(st, ct):
    path = " / ".join(names)
    top = names[0] if names else ""
    if SKIP.search(path):
        continue
    is_sprig = top.startswith("d9gc-")
    v, f = triangulate(shape)
    if v is None:
        continue
    zc = 0.5 * (v[:, 2].min() + v[:, 2].max())
    if top == "COMPOUND":
        is_sprig = v[:, 1].min() > 40.0                 # parts sitting on the Sprig-C3
    if top in ("Motor", "Gear Box", "Motor mount", "Shaft") or is_sprig:
        if top in ("Motor", "Gear Box", "Motor mount", "Shaft") and zc > ZC:
            v = v + np.array([0.0, 4.0, 0.0])           # fix the floating left motor group
        add(asm_group(top, path), asm_to_ros(v), f, rgb)
        report["parts"].append({"src": "asm", "path": path[:120], "rgb": rgb})
    elif top == "Wheel" and zc < ZC and not wheel_done:   # the correctly placed (right) wheel
        w = asm_to_ros(v)
        c = np.array([0.0, 0.5 * (w[:, 1].min() + w[:, 1].max()), 0.0])
        w = w - c                                        # centre on its axle (x = z = 0 already)
        d_cad = 2 * np.max(np.hypot(w[:, 0], w[:, 2]))
        w_cad = w[:, 1].max() - w[:, 1].min()
        w = w * np.array([WHEEL_D / 1000 / d_cad, WHEEL_W / 1000 / w_cad, WHEEL_D / 1000 / d_cad])
        report["wheel_cad_mm"] = [round(d_cad * 1000, 3), round(w_cad * 1000, 3)]
        r_face = np.hypot(w[f][:, :, 0], w[f][:, :, 2]).min(axis=1)
        tyre = r_face > 0.80 * (WHEEL_D / 2000)          # faces in the outer ring = rubber tyre
        add("wheel_tyre", w, f[tyre], rgb)
        add("wheel_hub", w, f[~tyre], rgb)
        report["wheel_source_centre_y_mm"] = float(c[1] * 1000)
        report["parts"].append({"src": "asm", "path": path[:120], "rgb": rgb, "wheel": True})
        wheel_done = True
    else:
        report["skipped"] += 1

# ---------------- write ----------------
import os
os.makedirs(OUT, exist_ok=True)
summary = {}
for name, g in groups.items():
    m = trimesh.Trimesh(np.vstack(g["v"]), np.vstack(g["f"]), process=True)
    m.merge_vertices()
    m.remove_unreferenced_vertices()
    if len(m.faces) > 12000:                            # keep the package light for RViz/Gazebo
        m = m.simplify_quadric_decimation(face_count=12000)
    rgb = np.mean(np.array(g["rgb"]), axis=0).tolist() if g["rgb"] else [0.5, 0.5, 0.5]
    fn = f"{name}.stl"
    m.export(os.path.join(OUT, fn))
    b = m.bounds * 1000
    summary[name] = {"file": fn, "parts": g["n"], "faces": int(len(m.faces)), "rgb": [round(x, 3) for x in rgb],
                     "bounds_mm": [[round(x, 2) for x in b[0]], [round(x, 2) for x in b[1]]]}
report["groups"] = summary
json.dump(report, open(os.path.join(OUT, "export_report.json"), "w"), indent=1)
for k, s in sorted(summary.items()):
    print(f"{k:22s} parts={s['parts']:4d} faces={s['faces']:7d} rgb={s['rgb']} bounds={s['bounds_mm']}")
print("skipped", report["skipped"])
