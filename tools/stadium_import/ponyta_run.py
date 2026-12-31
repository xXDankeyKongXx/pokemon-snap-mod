"""Ponyta's gallop. Pokemon Stadium has none (its Pokemon stay where they stand), so this one is made here, along its own +z:
the hind hooves push off one after the other, the front ones take the weight, and then all four are in the air. Each leg is
solved so that a hoof on the ground stands still under the moving body."""
import math
import numpy as np
import krabby_walk as W
from convert import smooth_angles

FRAMES = 16
STRIDE = 1100.0             # units the body goes in a cycle
DOWN = 0.21                 # the part of the cycle a hoof is on the ground
HIND, FORE = [(17, 21, 22, 23), (25, 29, 30, 31)], [(34, 37, 38), (39, 42, 43)]
LEGS = HIND + FORE          # joints (Stadium bones), hip or shoulder to hoof
FIRST = dict(zip(LEGS, (0.0, 0.12, 0.44, 0.56)))        # when each comes down
LIFT = {4: 95.0, 3: 110.0}
BACK = {4: 0.0, 3: -15.0}  # the middle of its reach from where it stands at rest
ROOT, CHEST, NECK, TAIL, MANE = 3, 33, (44, 45), (11, 12, 13), (48, 49, 50)


def phase(leg, f):
    return (f / FRAMES - FIRST[leg]) % 1.0


def planted(leg, f):
    return phase(leg, f) <= DOWN + 1e-9


def hoof(leg, f):
    """Where the hoof is, from where it stands at rest."""
    p, reach, mid = phase(leg, f), STRIDE * DOWN / 2, BACK[len(leg)]
    if p <= DOWN:
        return np.array([0.0, 0.0, mid + reach * (1 - 2 * p / DOWN)])
    u = (p - DOWN) / (1 - DOWN)
    # leaves and lands at the ground's own pace, so nothing jerks
    v = -STRIDE * (1 - DOWN)
    h = [(1 + 2 * u) * (1 - u) ** 2, u * (1 - u) ** 2, u * u * (3 - 2 * u), u * u * (u - 1)]
    z = -reach * h[0] + v * 0.5 * h[1] + reach * h[2] + v * 0.5 * h[3]
    return np.array([0.0, LIFT[len(leg)] * math.sin(math.pi * u) ** 1.3 * (1.15 - 0.3 * u), mid + z])


# How far each joint of a leg folds in the middle of its swing, about the axis across the body (+: what hangs from it goes back)
FOLD = {4: (-0.3, 0.6, -0.5, 0.4), 3: (-0.45, 1.25, 0.8)}


def about_x(a):
    m = np.eye(3)
    m[1, 1:], m[2, 1:] = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
    return m


def euler(m):
    return [math.atan2(m[1, 2], m[2, 2]), math.asin(max(-1.0, min(1.0, -m[0, 2]))), math.atan2(m[0, 1], m[0, 0])]


def hinge(m, base, bone):
    """How the joint stands, and its parent's turn: r @ q @ about_x(a) @ q.T is it nodding by a, forehead down."""
    q = W.place(m, base, m.s.bones[bone].parent)[:3, :3]
    return W.matrix(base[m.node_of[bone]])[:3, :3], q / np.linalg.norm(q, axis=1)[:, None]


def nod(m, rows, base, bone, a):
    r, q = hinge(m, base, bone)
    rows[m.node_of[bone]][:3] = euler(r @ q @ about_x(a) @ q.T)


def solve(m, frames, leg, targets):
    """Turns the leg's joints about the axis across the body, and no other, all round the cycle at once: a hoof on the ground is
    exactly at its target, one in the air near it; the leg folds much as FOLD says, and never snaps from one way to another."""
    nodes, end, base = [m.node_of[b] for b in leg], W.tip(m, leg), W.base_rows(m)
    hinges = [hinge(m, base, b) for b in leg]
    n, j = len(frames), len(leg)
    air = [max(0.0, (phase(leg, f) - DOWN) / (1 - DOWN)) for f in range(n)]
    like = np.array([np.array(FOLD[j]) * math.sin(math.pi * u) for u in air])
    firm = [1.0 if planted(leg, f) else 0.02 for f in range(n)]

    def at(f, x):
        for k, (r, q), a in zip(nodes, hinges, x):
            frames[f][k][:3] = euler(r @ q @ about_x(a) @ q.T)
        return (end @ W.place(m, frames[f], leg[-1]))[1:3]
    x = like.copy()
    for _ in range(25):
        A, B = [], []
        for f in range(n):
            p = at(f, x[f])
            J = np.array([(at(f, x[f] + d) - p) / 1e-4 for d in np.eye(j) * 1e-4]).T
            row = np.zeros((2, n * j))
            row[:, f * j:f * j + j] = J * firm[f]
            A.append(row)
            B.append((targets[f][1:3] - p) * firm[f])
        one = np.eye(n * j)
        A += [2.0 * one, 5.0 * (one - np.roll(one, j, axis=1))]
        B += [2.0 * (like - x).ravel(), -5.0 * (x - np.roll(x, -1, axis=0)).ravel()]
        x = x + np.clip(np.linalg.lstsq(np.concatenate(A), np.concatenate(B), rcond=None)[0], -0.3, 0.3).reshape(n, j)
    for f in range(n):
        at(f, x[f])


def run(m):
    """[(FRAMES + 1) x 9 rows or None] a node, as Model.series."""
    m.idle = 0
    feet = {leg: W.rest_foot(m, leg) for leg in LEGS}
    frames = []
    for f in range(FRAMES):
        rows, base = W.base_rows(m), W.base_rows(m)
        t = 2 * math.pi * f / FRAMES
        body = rows[m.node_of[ROOT]]
        body[4] += -38.0 + 22.0 * math.cos(t - 2 * math.pi * 0.90)    # highest while no hoof is down
        nod(m, rows, base, ROOT, 0.13 * math.sin(t - 2 * math.pi * 0.42))            # the croup dips, then the forehand
        for i, b in enumerate(NECK):
            nod(m, rows, base, b, 0.10 * math.sin(t - 2 * math.pi * (0.35 + 0.05 * i)))
        for i, b in enumerate(TAIL):
            nod(m, rows, base, b, 0.16 * math.sin(t - 2 * math.pi * (0.2 + 0.12 * i)))
        for i, b in enumerate(MANE):
            nod(m, rows, base, b, 0.13 * math.sin(t - 2 * math.pi * (0.1 + 0.12 * i)))
        frames.append(rows)
    for leg in LEGS:
        solve(m, frames, leg, [feet[leg] + hoof(leg, f) for f in range(FRAMES)])
    frames.append(frames[0])
    out = [None if frames[0][k] is None else np.array([r[k] for r in frames]) for k in range(len(m.nodes))]
    for r in out:
        if r is not None:                            # the same turns, without a jump from one way of writing them to another
            r[:, :3] = smooth_angles(r[:, :3].tolist())
    return out
