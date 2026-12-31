"""krabby_files.py <out folder>: everything Krabby's segment is made from: his model, his clips (Pokemon Stadium's idle,
claw attack, hurt and faint; the walk and the dig-out made here) and the sand mound he hides in."""
import math
import os
import sys
from types import SimpleNamespace as NS
import numpy as np
import convert as C
import emit
import krabby_walk as W

RADIUS, HEIGHT = 1150.0, 560.0          # ten units to one of the level's
SIDES = 10
RINGS = [(1.0, -0.14), (0.86, 0.10), (0.62, 0.52), (0.33, 0.88)]
CLODS = 8
QUAKE, BURST = 100, 40


def sand():
    rng = np.random.RandomState(98)
    n = sum(np.kron(rng.rand(32 // k, 32 // k), np.ones((k, k))) * w for k, w in ((1, 0.35), (2, 0.4), (4, 0.25)))
    n = (n + np.roll(n, 1, 0) + np.roll(n, 1, 1)) / 3
    shade = 0.80 + 0.34 * n
    img = np.zeros((32, 32, 4), np.uint8)
    img[..., :3] = np.clip(shade[..., None] * np.array([190, 180, 172]), 0, 255)
    img[..., 3] = 255
    return C.Texture(img)


def normal(v):
    v = np.array(v, float)
    v *= 126 / np.linalg.norm(v)
    return tuple(int(round(c)) for c in v)


def mound():
    rng = np.random.RandomState(7)
    lump = 1 + 0.10 * (rng.rand(len(RINGS), SIDES) - 0.5)
    points = [[(RADIUS * r * lump[i][s] * math.cos(2 * math.pi * (s + i / 2) / SIDES), HEIGHT * h * lump[i][-s],
                RADIUS * r * lump[i][s] * math.sin(2 * math.pi * (s + i / 2) / SIDES)) for s in range(SIDES)]
              for i, (r, h) in enumerate(RINGS)]
    top = (40.0, HEIGHT, -30.0)
    st = lambda p: tuple(int(round((c / (2.4 * RADIUS) + 0.5) * 32 * 32)) for c in (p[0], p[2]))

    def vert(p, up):
        return tuple(int(round(c)) for c in p), st(p), (*normal((p[0] / RADIUS, up, p[2] / RADIUS)), 255)
    ups = [0.5, 0.75, 1.1, 2.2]
    ring = [[vert(p, u) for p in ps] for ps, u in zip(points, ups)]
    vtx = ring[0] + ring[1] + ring[2] + ring[2] + ring[3] + [vert(top, 6.0)]

    def band(a, b):
        out = []
        for s in range(SIDES):
            n = (s + 1) % SIDES
            out += [('tri', (a + s, b + s, a + n)), ('tri', (a + n, b + s, b + n))]
        return out
    draw = [('tex', 0), ('vtx', 0, 30, 0)] + band(0, 10) + band(10, 20) + [('vtx', 30, 21, 0)] + band(0, 10)
    draw += [('tri', (10 + s, 20, 10 + (s + 1) % SIDES)) for s in range(SIDES)]
    one, zero = [1.0] * 3, [0.0] * 3
    nodes = [NS(depth=0, t=zero, r=zero, s=one, pre=[], draw=[]), NS(depth=1, t=zero, r=zero, s=one, pre=[], draw=draw)]
    corners = [(1, 0, 0), (0, 0, 1), (-1, 0, 0), (0, 0, -1), (0, 1, 0), (0, -1, 0)]
    first = len(vtx)
    vtx += [(tuple(150 * c for c in p), (300 + 90 * p[0], 300 + 90 * p[2]), (*normal((p[0], p[1] + 1.2, p[2])), 255)) for p in corners]
    faces = [('tri', (s, 4, (s + 1) % 4)) for s in range(4)] + [('tri', (s, (s + 3) % 4, 5)) for s in range(4)]
    for _ in range(CLODS):
        nodes.append(NS(depth=1, t=[0.0, -400.0, 0.0], r=zero, s=[0.05] * 3, pre=[], draw=[('vtx', first, 6, 0)] + faces))
    return NS(nodes=nodes, vtx=vtx, textures=[sand()])


def rest_rows(m, frames):
    return [np.tile(np.array(n.r + n.t + n.s, float), (frames + 1, 1)) for n in m.nodes]


def quake(m):
    """Still for a while, then a tremble: something is under there."""
    rows = rest_rows(m, QUAKE)
    for f in range(QUAKE - 24, QUAKE + 1):
        k = math.sin(math.pi * (f - QUAKE + 24) / 24)
        rows[1][f, 2] = 0.05 * k * math.sin(f * 1.7)
        rows[1][f, 7] = 1 + 0.10 * k * abs(math.sin(f * 1.1))
    rows[1][-1] = rows[1][0]
    return rows


def burst(m):
    """It swells and shakes, then falls in on itself, throwing clods; it stays a low patch of dug sand."""
    rows = rest_rows(m, BURST)
    for f in range(BURST + 1):
        a, b = min(1.0, f / 10), min(1.0, max(0.0, (f - 10) / 14))
        b = b * b * (3 - 2 * b)
        rows[1][f, 2] = 0.09 * a * (1 - b) * math.sin(f * 1.9)
        rows[1][f, 6] = rows[1][f, 8] = 1 + 0.10 * b
        rows[1][f, 7] = (1 + 0.28 * a) * (1 - b) + 0.30 * b
    for c in range(CLODS):
        way, out, up = 2 * math.pi * (c + 0.3 * (c % 3)) / CLODS, 60 + 14 * (c % 3), 95 + 16 * (c % 4)
        for f in range(BURST + 1):
            t = f - 8 - c % 4
            if t < 0:
                continue
            y = 250 + up * t - 6.4 * t * t
            row = rows[2 + c][f]
            row[3:6] = (300 + out * t) * math.cos(way), max(y, -400), (300 + out * t) * math.sin(way)
            row[0:2] = 0.02 * t, 0.13 * t
            row[6:9] = 1.0 if y > -100 else 0.05
    return rows


def scripts(rows):
    """Every channel of every joint is set by both clips, so neither leaves anything of the other behind."""
    return [C.commands(r, range(9), [0.01] * 3 + [6.0] * 3 + [0.012] * 3) for r in rows]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m = C.convert(C.stadium_model.load(98))
    clips = [(1, 'idle'), (2, 'claws'), (4, 'faint'), (5, 'hurt'), (m.add(W.walk(m)), 'walk_left'),
             (m.add(W.walk(m, True)), 'walk_right'), (m.add(W.dig(m)), 'dig')]
    write('model.inc.c', emit.model_c(m, 'krabby'))
    loops = lambda a, name: name.startswith('walk') or a < len(m.s.anims) and m.s.anims[a].loops()
    write('clips.inc.c', ''.join(emit.clip_c('krabby', name, m.clip(a), loops(a, name)) for a, name in clips))
    s = mound()
    write('mound.inc.c', emit.model_c(s, 'mound') + emit.clip_c('mound', 'quake', scripts(quake(s)), True)
          + emit.clip_c('mound', 'burst', scripts(burst(s)), False))
    frames = {n: len(next(r for r in m.series[a] if r is not None)) - 1 for a, n in clips}
    write('frames.h', ''.join('#define KRABBY_FRAMES_%s %d.0f\n' % (n.upper(), f) for n, f in frames.items())
          + '#define MOUND_FRAMES_QUAKE %d.0f\n#define MOUND_FRAMES_BURST %d.0f\n' % (QUAKE, BURST))


if __name__ == '__main__':
    main()
