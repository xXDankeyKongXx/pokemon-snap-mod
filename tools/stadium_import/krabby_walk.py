"""Krabby's sideways walk. Pokemon Stadium has no walk for it, so this one is made here: it scuttles along its own +x
while facing +z, two diagonal legs down at a time, and holds its claws out for balance (the Pokedex: "Its pincers ...
keep its balance when walking sideways"). Each leg is solved so its foot stands still on the ground under the moving body."""
import math
import numpy as np

FRAMES = 16                 # a cycle, at Stadium's 30 frames a second
STRIDE = 90.0               # units the body moves while a foot is down
LIFT = 45.0
LEGS = [(9, 10, 11), (14, 15, 16), (24, 25, 26), (29, 30, 31)]          # joints (Stadium bones), hip to foot
CLAWS = [(4, 1), (19, -1)]
BODY = 3
FIRST = {9: 0.0, 29: 0.0, 14: 0.5, 24: 0.5}


def matrix(row):
    (rx, ry, rz), t, s = row[:3], row[3:6], row[6:9]
    a, b, c, d, e, f = math.sin(rx), math.cos(rx), math.sin(ry), math.cos(ry), math.sin(rz), math.cos(rz)
    m = np.eye(4)
    m[:3, :3] = np.diag(s) @ np.array([[d * f, d * e, -c], [a * c * f - b * e, a * c * e + b * f, a * d],
                                       [b * c * f + a * e, b * c * e - a * f, b * d]])
    m[3, :3] = t
    return m


def chain(m, bone):
    out = []
    while bone in m.node_of:
        out.append(m.node_of[bone])
        bone = m.s.bones[bone].parent
    return out                                      # the joint first, the root last


def base_rows(m):
    """The standing pose, a row a node: the first frame of the idle (Krabby's is clip 1)."""
    return [None if s is None else s[0].copy() for s in m.series[getattr(m, 'idle', 1)]]


def tip(m, leg):
    """The foot: the lowest corner of the leg's last joint in the standing pose, in that joint's own space."""
    M = place(m, base_rows(m), leg[-1])
    pts = {c[1] for t in m.s.tris for c in t[0] if c[0] == leg[-1]}
    return np.array(min(pts, key=lambda p: (np.array([*p, 1.0]) @ M)[1]) + (1.0,))


def place(m, rows, bone):
    M = np.eye(4)
    for k in chain(m, bone):
        M = M @ matrix(rows[k])
    return M


def rest_foot(m, leg):
    return (tip(m, leg) @ place(m, base_rows(m), leg[-1]))[:3]


def foot(m, rows, f, leg):
    return (tip(m, leg) @ place(m, [None if r is None else r[f] for r in rows], leg[-1]))[:3]


def phase(leg, f):
    return (f / FRAMES + FIRST[leg[0]]) % 1.0


def planted(leg, f):
    return phase(leg, f) <= 0.5 + 1e-9


def foot_offset(leg, f):
    p = phase(leg, f)
    if p <= 0.5:
        return np.array([STRIDE * (0.5 - 2 * p), 0.0, 0.0])
    u = (p - 0.5) * 2
    return np.array([STRIDE * (u * u * (3 - 2 * u) - 0.5), LIFT * math.sin(math.pi * u), 0.0])


def solve(m, rows, leg, target):
    """Turns the leg's three joints as little as possible so that its foot is at target."""
    nodes = [m.node_of[b] for b in leg]
    end = tip(m, leg)
    start = np.concatenate([rows[k][:3] for k in nodes])
    x = start.copy()

    def at(x):
        for i, k in enumerate(nodes):
            rows[k][:3] = x[3 * i:3 * i + 3]
        return (end @ place(m, rows, leg[2]))[:3]
    for _ in range(40):
        p = at(x)
        J = np.array([(at(x + d) - p) / 1e-4 for d in np.eye(9) * 1e-4]).T
        pull = 0.02 * (start - x)                   # stay near the standing pose
        lam = J @ J.T + 25.0 * np.eye(3)
        x = x + J.T @ np.linalg.solve(lam, target - p - J @ pull) + pull
    at(x)


def walk(m, backwards=False):
    """[(FRAMES + 1) x 9 rows or None] a node, as Model.series; backwards: along -x."""
    frames = []
    for f in range(FRAMES):
        rows = base_rows(m)
        turn = 2 * math.pi * f / FRAMES
        body = rows[m.node_of[BODY]]
        body[4] += 5.0 * math.cos(2 * turn)         # two bobs a cycle, one for each pair of legs
        body[2] += 0.05 * math.sin(turn)
        for bone, side in CLAWS:
            rows[m.node_of[bone]][0] += 0.10 * math.sin(2 * turn + side)
            rows[m.node_of[bone]][2] += 0.16 * side * math.sin(turn)
        for leg in LEGS:
            solve(m, rows, leg, rest_foot(m, leg) + foot_offset(leg, f))
        frames.append(rows)
    frames.append(frames[0])
    out = [None if frames[0][k] is None else np.array([r[k] for r in frames]) for k in range(len(m.nodes))]
    if backwards:
        out = [None if r is None else r[::-1].copy() for r in out]
    return out


DIG = 48


def dig(m):
    """Out of the sand: claws first, in three heaves, rocking from side to side; then it shakes itself and stands."""
    root = m.node_of[2]
    rest = base_rows(m)
    M = [None] * len(m.s.bones)
    for b in m.node_of:
        M[b] = place(m, rest, b)
    deep = m.s.positions(M)[..., 1].max() + 90.0            # the raised claws reach higher than the standing pose
    heave = [(0, 0.0), (8, 0.30), (13, 0.27), (21, 0.62), (26, 0.59), (35, 1.0), (DIG, 1.0)]
    frames = []
    for f in range(DIG + 1):
        rows = base_rows(m)
        for (a, u), (b, v) in zip(heave, heave[1:]):
            if a <= f <= b:
                k = (f - a) / (b - a)
                up = u + (v - u) * k * k * (3 - 2 * k)
        left = min(1.0, (DIG - f) / 10.0)                   # everything has died away by the last frame
        rows[root][4] += -deep * (1 - up)
        rows[root][5] += 0.0
        rows[root][2] += 0.20 * math.sin(2 * math.pi * f / 13.0) * left
        rows[root][1] += 0.10 * math.sin(2 * math.pi * f / 9.0) * left
        for bone, side in CLAWS:
            rows[m.node_of[bone]][2] += -0.5 * side * (1 - up) + 0.25 * math.sin(2 * math.pi * f / 8.0 + side) * left
        frames.append(rows)
    return [None if rest[k] is None else np.array([r[k] for r in frames]) for k in range(len(m.nodes))]
