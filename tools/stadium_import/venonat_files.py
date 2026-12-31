"""venonat_files.py <out folder>: Venonat's model and clips: Pokemon Stadium's idle, somersault, dodge and faint; its hop is one
of those it comes back with in the dodge, made to go round. Where it travels to is left to the game's code."""
import os
import sys
import numpy as np
import convert as C
from abra_files import calm
from convert import smooth_angles
import emit

BODY = 3                    # joint (Stadium bone)
HOP = (60, 76)              # frames of the dodge: from the ground to the ground
CLOSE = 5                   # the last frames lead back to the first


def hop(m):
    a, b = HOP
    rows = [None if r is None else r[a:b + 1].copy() for r in m.series[5]]
    for k, r in enumerate(rows):
        if r is None:
            continue
        if k == m.node_of[BODY]:
            r[:, [3, 5]] = m.series[0][k][0, [3, 5]]
        r[:, :3] = smooth_angles(r[:, :3].tolist())
        gap = r[0] - r[-1]
        gap[:3] = (gap[:3] + np.pi) % (2 * np.pi) - np.pi
        for i in range(CLOSE):
            r[-1 - i] += gap * (1 - i / CLOSE)
    return rows


def make():
    m = C.convert(C.stadium_model.load(48))
    hopping = m.add(hop(m))
    calm(m.series[2], (1.0, 1.0, 0.5))
    calm(m.series[5], (0.3, 0.6, 0.2))
    return m, [(0, 'idle'), (hopping, 'hop'), (2, 'flip'), (5, 'hurt'), (4, 'faint')]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m, clips = make()
    write('model.inc.c', emit.model_c(m, 'venonat'))
    write('clips.inc.c', ''.join(emit.clip_c('venonat', name, m.clip(a), name in ('idle', 'hop')) for a, name in clips))
    write('frames.h', ''.join('#define VENONAT_FRAMES_%s %d.0f\n' % (n.upper(), len(next(r for r in m.series[a] if r is not None)) - 1)
                              for a, n in clips))
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
