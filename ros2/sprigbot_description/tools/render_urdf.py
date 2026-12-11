"""Render the SprigBot URDF (meshes + primitives placed by the URDF joints) with matplotlib.

Usage: python3 render_urdf.py <expanded.urdf> <path to sprigbot_description> <out.png>
(expand the xacro first: xacro urdf/sprigbot.urdf.xacro > /tmp/sprigbot.urdf)
"""
import math, sys
import numpy as np
import trimesh
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
from urdf_parser_py.urdf import URDF, Mesh, Cylinder, Sphere, Box

URDF_PATH, PKG, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
r = URDF.from_xml_file(URDF_PATH)
colors = {m.name: m.color.rgba for m in r.materials if m.color}

def T(o):
    xyz = o.xyz if o is not None and o.xyz is not None else [0, 0, 0]
    rpy = o.rpy if o is not None and o.rpy is not None else [0, 0, 0]
    M = trimesh.transformations.euler_matrix(*rpy, axes='sxyz'); M[:3, 3] = xyz; return M

world = {r.get_root(): np.eye(4)}
for _ in range(6):
    for j in r.joints:
        if j.parent in world and j.child not in world:
            world[j.child] = world[j.parent] @ T(j.origin)

parts = []
for link in r.links:
    for v in (link.visuals or []):
        g = v.geometry
        if isinstance(g, Mesh):
            m = trimesh.load(g.filename.replace('package://sprigbot_description', PKG), force='mesh')
        elif isinstance(g, Cylinder):
            m = trimesh.creation.cylinder(radius=g.radius, height=g.length, sections=32)
        elif isinstance(g, Sphere):
            m = trimesh.creation.icosphere(subdivisions=3, radius=g.radius)
        elif isinstance(g, Box):
            m = trimesh.creation.box(extents=g.size)
        else:
            continue
        if len(m.faces) > 4000:
            m = m.simplify_quadric_decimation(face_count=4000)
        m.apply_transform(world[link.name] @ T(v.origin))
        rgba = colors.get(v.material.name if v.material else None, [0.6, 0.6, 0.6, 1])
        parts.append((m, rgba))

light = np.array([0.4, -0.3, 0.85]); light /= np.linalg.norm(light)
tris, cols = [], []
for m, rgba in parts:                      # one collection, so faces are depth-sorted together
    shade = 0.45 + 0.55 * np.clip(np.abs(m.face_normals @ light), 0, 1)
    tris.append(m.vertices[m.faces] * 1000)
    cols.append(np.clip(np.array(rgba[:3])[None, :] * shade[:, None], 0, 1))
tris = np.concatenate(tris); cols = np.concatenate(cols)
views = [("iso, front-left", 22, 35), ("side (left)", 0, 90), ("top", 89.9, 0), ("front", 0, 0)]
fig = plt.figure(figsize=(16, 12))
for k, (title, elev, azim) in enumerate(views):
    ax = fig.add_subplot(2, 2, k + 1, projection='3d')
    ax.add_collection3d(Poly3DCollection(tris, facecolors=cols, edgecolors='none', linewidths=0))
    # floor outline and frames of interest
    ax.plot([-25, 75, 75, -25, -25], [-50, -50, 50, 50, -50], [0, 0, 0, 0, 0], color='0.6', lw=0.8)
    for name, col in (("base_link", "k"), ("tof_link", "orange"), ("caster_link", "m")):
        p = world[name][:3, 3] * 1000; ax.scatter(*p, color=col, s=18, depthshade=False)
    ax.set_xlim(-25, 75); ax.set_ylim(-50, 50); ax.set_zlim(-10, 60)
    ax.set_box_aspect((100, 100, 70)); ax.view_init(elev=elev, azim=azim)
    ax.set_title(title); ax.set_xlabel('x mm (forward)'); ax.set_ylabel('y mm (left)'); ax.set_zlabel('z mm')
plt.tight_layout(); plt.savefig(OUT, dpi=85)
print("saved", OUT, "parts", len(parts))
