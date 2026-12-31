"""beedrill_files.py <out folder>: Beedrill's model and clips: Pokemon Stadium's hover leaning forward for flight, its dodge and
its faint, which only turns over: the falling is left to the game's code."""
import os
import sys
import numpy as np
import convert as C
from abra_files import turned
from convert import smooth_angles
import emit

BODY = 3                # joint (Stadium bone)
LEAN = 0.75             # radians forward: its abdomen trails behind it


def fly(m):
    rows = [None if r is None else r.copy() for r in m.series[0]]
    k = m.node_of[BODY]
    for f in range(len(rows[k])):
        rows[k][f] = turned(rows[k][f], LEAN, 0.0)
    rows[k][:, :3] = smooth_angles(rows[k][:, :3].tolist())
    return rows


def in_place(rows, k):
    """Its travel times k; it ends where it started."""
    for r in rows:
        if r is not None and np.ptp(r[:, 3:6], 0).max() > 100:
            r[:, 3:6] = r[0, 3:6] + (r[:, 3:6] - r[0, 3:6]) * np.array(k)
    return rows


def make():
    m = C.convert(C.stadium_model.load(15))
    in_place(m.series[7], (1.0, 0.0, 0.3))
    return m, [(m.add(fly(m)), 'fly'), (8, 'hurt'), (7, 'faint')]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m, clips = make()
    write('model.inc.c', emit.model_c(m, 'beedrill'))
    write('clips.inc.c', ''.join(emit.clip_c('beedrill', name, m.clip(a), name == 'fly') for a, name in clips))
    write('frames.h', ''.join('#define BEEDRILL_FRAMES_%s %d.0f\n' % (n.upper(), len(next(r for r in m.series[a] if r is not None)) - 1)
                              for a, n in clips))
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
