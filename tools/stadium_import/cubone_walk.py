"""Cubone's walk and run. Pokemon Stadium has neither, so they are made here, along its own +z: short legs, so it waddles,
its big skull nodding against the steps, the bone held in its hand. A foot on the ground stands still under the moving body."""
import math
import numpy as np
import krabby_walk as W
from convert import smooth_angles
from ponyta_run import about_x, euler, hinge, nod

FRAMES = 16
LEGS = [(4, 5, 6), (9, 10, 11)]             # joints (Stadium bones), hip to foot
BODY, CHEST, SKULL, TAIL, ARMS = 3, 19, 40, (14, 15, 16), (24, 31)
FIRST = {4: 0.0, 9: 0.5}                    # when each foot comes down


class Gait:
    """advance: units the body goes in a cycle; down: the part of it a foot is on the ground; crouch: its legs are
    almost straight at rest, too short to stride without it"""
    def __init__(self, advance, down, lift, crouch, bob, roll, lean, swing):
        self.advance, self.down, self.lift, self.crouch = advance, down, lift, crouch
        self.bob, self.roll, self.lean, self.swing = bob, roll, lean, swing

    def phase(self, leg, f):
        return (f / FRAMES - FIRST[leg[0]]) % 1.0

    def planted(self, leg, f):
        return self.phase(leg, f) <= self.down + 1e-9

    def foot(self, leg, f):
        """Where the foot is, from where it stands at rest."""
        p, reach = self.phase(leg, f), self.advance * self.down / 2
        if p <= self.down:
            return np.array([0.0, 0.0, reach * (1 - 2 * p / self.down)])
        u = (p - self.down) / (1 - self.down)
        return np.array([0.0, self.lift * math.sin(math.pi * u), reach * (2 * u * u * (3 - 2 * u) - 1)])


WALK = Gait(90.0, 0.55, 14.0, 8.0, 2.5, 0.07, 0.03, 0.30)
RUN = Gait(190.0, 0.30, 15.0, 9.0, 5.0, 0.05, 0.15, 0.60)


def solve(m, rows, base, leg, target):
    """Turns hip, knee and ankle about the axis across the body until the foot is at target."""
    nodes, end = [m.node_of[b] for b in leg], W.tip(m, leg)
    hinges = [hinge(m, base, b) for b in leg]
    x = np.array([-0.35, 0.7, 0.0])

    def at(x):
        for k, (r, q), a in zip(nodes, hinges, x):
            rows[k][:3] = euler(r @ q @ about_x(a) @ q.T)
        return (end @ W.place(m, rows, leg[-1]))[1:3]
    for _ in range(80):
        p = at(x)
        J = np.array([(at(x + d) - p) / 1e-4 for d in np.eye(3) * 1e-4]).T
        pull = 0.05 * (np.array([-0.35, 0.7, 0.0]) - x)     # the knee always folds the same way
        x = x + np.clip(J.T @ np.linalg.solve(J @ J.T + 4.0 * np.eye(2), target[1:3] - p - J @ pull) + pull, -0.3, 0.3)
    at(x)


def make(m, g):
    """[(FRAMES + 1) x 9 rows or None] a node, as Model.series."""
    m.idle = 0
    feet, frames = {leg: W.rest_foot(m, leg) for leg in LEGS}, []
    for f in range(FRAMES):
        rows, base = W.base_rows(m), W.base_rows(m)
        t = 2 * math.pi * f / FRAMES
        body = rows[m.node_of[BODY]]
        body[4] += g.bob * math.cos(2 * t - 2 * math.pi * (2 * g.down + 1) / 2) - g.crouch     # highest between the steps
        nod(m, rows, base, BODY, g.lean)
        body[2] += g.roll * math.sin(t)
        nod(m, rows, base, SKULL, -0.7 * g.lean + 0.05 * math.cos(2 * t))
        rows[m.node_of[CHEST]][1] += 0.5 * g.roll * math.cos(t)
        for i, b in enumerate(TAIL):
            rows[m.node_of[b]][1] += 1.5 * g.roll * math.sin(t - 0.8 * i)
        for b, side in zip(ARMS, (1, -1)):
            nod(m, rows, base, b, side * g.swing * 0.5 * math.cos(t))
        for leg in LEGS:
            solve(m, rows, base, leg, feet[leg] + g.foot(leg, f))
        frames.append(rows)
    frames.append(frames[0])
    out = [None if frames[0][k] is None else np.array([r[k] for r in frames]) for k in range(len(m.nodes))]
    for r in out:
        if r is not None:
            r[:, :3] = smooth_angles(r[:, :3].tolist())
    return out
