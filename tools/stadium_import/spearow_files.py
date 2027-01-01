"""spearow_files.py <out folder>: Spearow's model and clips: Pokemon Stadium's beating of its wings in the air, the same leaning
forward for flying off, knocked about and faint (which only turns over: the falling is left to the game's code)."""
import os
import sys
import convert as C
from abra_files import calm, turned
from convert import smooth_angles
import emit

BODY = 3                # joint (Stadium bone)
LEAN = 0.45             # radians forward


def off(m):
    rows = [None if r is None else r.copy() for r in m.series[0]]
    k = m.node_of[BODY]
    for f in range(len(rows[k])):
        rows[k][f] = turned(rows[k][f], LEAN, 0.0)
    rows[k][:, :3] = smooth_angles(rows[k][:, :3].tolist())
    return rows


def make():
    m = C.convert(C.stadium_model.load(21))
    calm(m.series[8], (0.3, 0.3, 0.1))
    calm(m.series[7], (0.3, 0.0, 0.1))
    return m, [(0, 'fly'), (m.add(off(m)), 'off'), (8, 'hurt'), (7, 'faint')]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m, clips = make()
    write('model.inc.c', emit.model_c(m, 'spearow'))
    write('clips.inc.c', ''.join(emit.clip_c('spearow', name, m.clip(a), name in ('fly', 'off')) for a, name in clips))
    write('frames.h', ''.join('#define SPEAROW_FRAMES_%s %d.0f\n' % (n.upper(), len(next(r for r in m.series[a] if r is not None)) - 1)
                              for a, n in clips))
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
