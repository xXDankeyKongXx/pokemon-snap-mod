"""tentacruel_files.py <out folder>: Tentacruel's model and clips (Pokemon Stadium's idle, tentacles spread, knocked about and
faint) and the whirlpool it is in, made here."""
import math
import os
import sys
from types import SimpleNamespace as NS
import numpy as np
import convert as C
from abra_files import calm
from krabby_files import normal, rest_rows, scripts
import emit

SIDES = 16
# metres from the middle, metres over the water, how far round the arms have come (turns). It can't go under, nor come
# within a hand's breadth of the pool: that hides it, or flickers through
RINGS = [(2.6, 0.40, 0.0), (1.9, 0.37, 0.10), (1.2, 0.28, 0.27), (0.55, 0.19, 0.55), (0.0, 0.16, 0.55)]
SKIRT = (3.3, 0.14)         # the foam about it, thinning out
ARMS = 2                    # times the picture goes round
TURN_TICKS = 75
M = 1000.0                  # vertex units a metre: the model is drawn at 0.1


def noise(rng, h, w):
    """Lumpy, and the same at both ends across."""
    out = np.zeros((h, w))
    for k, a in ((1, 0.25), (2, 0.35), (4, 0.4)):
        out += a * np.kron(rng.rand(h // k, w // k), np.ones((k, k)))
    return (out + np.roll(out, 1, 1) + np.roll(out, -1, 1)) / 3


def water():
    """Across: round the whirlpool; down: from its rim to the middle. Two arms of foam on water that darkens inwards."""
    h, w = 32, 32
    n = noise(np.random.RandomState(73), h, w)
    t = np.linspace(0, 1, h)[:, None]
    x = np.arange(w)[None] / w
    arm = np.maximum(0, np.cos(2 * math.pi * x)) ** 3 * (0.55 + 0.9 * n)
    thin = np.maximum(0, np.cos(2 * math.pi * (2 * x + 0.3))) ** 6 * 0.35 * n
    foam = np.clip((arm + thin) * (1.15 - 0.35 * t) + np.maximum(0, 0.5 - 6 * t), 0, 1)[..., None]
    rim, deep = np.array([52, 138, 172.0]), np.array([8, 34, 74.0])
    base = rim + (deep - rim) * (t ** 1.1)[..., None]
    img = np.zeros((h, w, 4), np.uint8)
    img[..., :3] = np.clip(base + (np.array([232, 246, 250.0]) - base) * foam, 0, 255)
    img[..., 3] = 255
    return C.Texture(img, wrap=(True, False))


def foam():
    """White, thinning out from the rim (top) outwards (bottom)."""
    h, w = 32, 32
    n = noise(np.random.RandomState(7), h, w)
    t = np.linspace(0, 1, h)[:, None]
    img = np.full((h, w, 4), 235, np.uint8)
    img[..., 3] = np.clip(255 * (1 - t) ** 1.3 * (0.35 + 1.0 * n) * (t < 0.97), 0, 255)
    return C.Texture(img, wrap=(True, False), clear=True)


def whirlpool():
    def point(r, h, a):
        return tuple(int(round(M * c)) for c in (r * math.cos(a), h, r * math.sin(a)))
    vtx, draw = [], []
    step = 32 * 32 * ARMS / SIDES

    def ring(r, h, turn, t, sides, slope):
        """One more corner than sides: the picture's ends meet there."""
        first = len(vtx)
        for s in range(sides + 1):
            a = 2 * math.pi * s / sides
            vtx.append((point(r, h, a), (int(round(step * SIDES / sides * s + 32 * 32 * turn * ARMS)), int(round(31 * 32 * t))),
                        (*normal((slope * math.cos(a), 1.0, slope * math.sin(a))), 255)))
        return first

    def band(half, outer, inner):
        """The ring between two, half of it at a time: the corners loaded are 18."""
        n = SIDES // 2
        for side in (0, n):
            draw.extend([('vtx', outer + side, n + 1, 0), ('vtx', inner + side, n + 1, n + 1)])
            for s in range(n):
                a, b = s, n + 1 + s
                draw.extend([('tri', (a, b, a + 1)), ('tri', (a + 1, b, b + 1))])
    rows = [ring(r, h, turn, t, SIDES, slope) for (r, h, turn), t, slope in
            zip(RINGS, (0.0, 0.27, 0.54, 0.8, 1.0), (0.2, -0.15, -0.25, -0.2, 0.0))]
    edge, out = ring(RINGS[0][0], RINGS[0][1], 0.0, 0.0, SIDES, 0.2), ring(*SKIRT, 0.0, 1.0, SIDES, 0.3)
    draw.append(('tex', 0))
    for a, b in zip(rows, rows[1:]):
        band(None, a, b)
    draw.append(('tex', 1))
    band(None, out, edge)
    one, zero = [1.0] * 3, [0.0] * 3
    # the last triangle of each pair at the middle has no size
    nodes = [NS(depth=0, t=zero, r=zero, s=one, pre=[], draw=[]), NS(depth=1, t=zero, r=zero, s=one, pre=[], draw=draw)]
    return NS(nodes=nodes, vtx=vtx, textures=[water(), foam()])


def spin(m):
    rows = rest_rows(m, TURN_TICKS)
    rows[1][:, 1] = np.linspace(0, 2 * math.pi, TURN_TICKS + 1)
    return rows


def make():
    m = C.convert(C.stadium_model.load(73))
    calm(m.series[2], (1.0, 1.0, 0.3))
    calm(m.series[6], (0.3, 1.0, 0.15))
    calm(m.series[4], (0.3, 1.0, 0.1))
    return m, [(0, 'idle'), (2, 'spread'), (6, 'hurt'), (4, 'faint')]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m, clips = make()
    write('model.inc.c', emit.model_c(m, 'tentacruel'))
    write('clips.inc.c', ''.join(emit.clip_c('tentacruel', name, m.clip(a), name == 'idle') for a, name in clips))
    w = whirlpool()
    write('whirlpool.inc.c', emit.model_c(w, 'whirlpool') + emit.clip_c('whirlpool', 'spin', scripts(spin(w)), True))
    write('frames.h', ''.join('#define TENTACRUEL_FRAMES_%s %d.0f\n' % (n.upper(), len(next(r for r in m.series[a] if r is not None)) - 1)
                              for a, n in clips) + '#define WHIRLPOOL_FRAMES_SPIN %d.0f\n' % TURN_TICKS)
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
