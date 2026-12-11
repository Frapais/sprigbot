"""SprigBot mass model -> centre of mass and inertia for the URDF (base_link frame, SI units).

Measured: total 134 g, symmetric left/right. Part masses are typical values for these parts;
the remainder (wires, solder, screws) is spread over the board. Positions come from the CAD
export (docs/export_report.json bounds) and the measurements. Run from the package root.
"""
import json
import numpy as np

TOTAL = 0.134
rep = json.load(open('docs/export_report.json'))['groups']
B = {k: np.array(v['bounds_mm']) / 1000 for k, v in rep.items()}


def box(m, lo, hi):
    lo, hi = np.array(lo), np.array(hi)
    s = hi - lo
    I = m / 12 * np.diag([s[1]**2 + s[2]**2, s[0]**2 + s[2]**2, s[0]**2 + s[1]**2])
    return m, (lo + hi) / 2, I


def cyl_y(m, c, r, L):          # solid cylinder, axis along y
    I = np.diag([m * (3 * r**2 + L**2) / 12, m * r**2 / 2, m * (3 * r**2 + L**2) / 12])
    return m, np.array(c), I


def sphere(m, c, r):
    return m, np.array(c), np.eye(3) * 2 / 5 * m * r**2


wheel_r, wheel_w, sep = 0.01664, 0.007, 0.080
caster_x, ball_r = 0.046, 0.0075
caster_c = [caster_x, 0, ball_r - wheel_r]

body = {
    "18650 cell (typ. 46 g)": cyl_y(0.046, [0.03294, 0, 0.0171], 0.009, 0.065),
    "battery holder (6 g)": box(0.006, *B['battery_holder']),
    "PCB 1.6 mm FR-4 (17 g)": box(0.017, *B['board']),
    "left gearmotor + bracket (10.5 g)": box(0.0105, [-0.006, 0.0096, -0.005], [0.006, 0.0408, 0.005]),
    "right gearmotor + bracket (10.5 g)": box(0.0105, [-0.006, -0.0408, -0.005], [0.006, -0.0096, 0.005]),
    "Sprig-C3 (5 g)": box(0.005, *B['sprig_board']),
    "headers + connectors (3 g)": box(0.003, *B['connectors']),
    "sensors, LEDs, SMD parts (4 g)": box(0.004, *B['smd']),
}
caster = {"15 mm steel ball (13.9 g)": sphere(0.0139, caster_c, ball_r),
          "caster housing (3 g)": box(0.003, [caster_x - 0.008, -0.008, caster_c[2]], [caster_x + 0.008, 0.008, 0.005])}
wheel_m = 0.0035
known = sum(v[0] for v in body.values()) + sum(v[0] for v in caster.values()) + 2 * wheel_m
rest = TOTAL - known
body["remainder: wires, solder, screws"] = box(rest, B['board'][0] + [0, 0, 0.0016], B['board'][1] + [0, 0, 0.004])


def combine(parts):
    m = sum(p[0] for p in parts.values())
    c = sum(p[0] * p[1] for p in parts.values()) / m
    I = np.zeros((3, 3))
    for pm, pc, pI in parts.values():
        d = pc - c
        I += pI + pm * (np.dot(d, d) * np.eye(3) - np.outer(d, d))
    return m, c, I


bm, bc, bI = combine(body)
cm, cc, cI = combine(caster)
wm, wc, wI = cyl_y(wheel_m, [0, 0, 0], wheel_r, wheel_w)
allm, allc, _ = combine({**body, **caster, "lw": cyl_y(wheel_m, [0, sep / 2, 0], wheel_r, wheel_w),
                         "rw": cyl_y(wheel_m, [0, -sep / 2, 0], wheel_r, wheel_w)})
caster_share = allc[0] / caster_x

out = {
    "body": {"mass": bm, "com": bc.tolist(), "I": bI.tolist()},
    "caster": {"mass": cm, "com": (cc - np.array(caster_c)).tolist(), "I": cI.tolist()},
    "wheel": {"mass": wm, "I": wI.tolist()},
    "total_mass": allm, "robot_com_base_link": allc.tolist(), "caster_load_share": caster_share,
    "remainder_mass": rest,
}
json.dump(out, open('mass_model.json', 'w'), indent=1)
for k, v in {**body, **caster}.items():
    print(f"  {k:40s} {v[0]*1000:6.1f} g at {np.round(v[1]*1000, 1)} mm")
print(f"wheels 2 x {wheel_m*1000:.1f} g")
print(f"body: {bm*1000:.1f} g, CoM {np.round(bc*1000, 2)} mm")
print(f"whole robot: {allm*1000:.1f} g, CoM {np.round(allc*1000, 2)} mm from the axle midpoint")
print(f"share of weight on the caster: {caster_share*100:.0f} %  (each drive wheel {(1-caster_share)/2*100:.0f} %)")
print("body inertia (kg m^2):"); print(np.array2string(bI, precision=3))
