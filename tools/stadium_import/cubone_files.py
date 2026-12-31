"""cubone_files.py <out folder>: Cubone's model and clips: Pokemon Stadium's idle, bone juggling, knocked over and faint; the
walk and the run made here (cubone_walk.py)."""
import os
import sys
import convert as C
import cubone_walk as Q
import emit


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m = C.convert(C.stadium_model.load(104))
    for r in m.series[6]:                           # knocked over, but not as far back as on Stadium's wide floor
        if r is not None and abs(r[:, 5]).max() > 200:
            r[:, 5] *= 0.35
    clips = [(0, 'idle'), (2, 'juggle'), (6, 'hurt'), (5, 'faint'), (m.add(Q.make(m, Q.WALK)), 'walk'), (m.add(Q.make(m, Q.RUN)), 'run')]
    write('model.inc.c', emit.model_c(m, 'cubone'))
    write('clips.inc.c', ''.join(emit.clip_c('cubone', name, m.clip(a), name in ('idle', 'walk', 'run')) for a, name in clips))
    frames = {n: len(next(r for r in m.series[a] if r is not None)) - 1 for a, n in clips}
    write('frames.h', ''.join('#define CUBONE_FRAMES_%s %d.0f\n' % (n.upper(), f) for n, f in frames.items())
          + '#define CUBONE_WALK_ADVANCE %.1ff\n#define CUBONE_RUN_ADVANCE %.1ff\n' % (Q.WALK.advance, Q.RUN.advance))
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
