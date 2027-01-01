"""pidgeotto_files.py <out folder>: Pidgeotto's model and clips: Pokemon Stadium's beating of its wings in the air, its wing
attack (the gust; kept in the air here, where Stadium's lands for it), knocked about and faint."""
import os
import sys
import convert as C
from abra_files import calm
import emit


def make():
    m = C.convert(C.stadium_model.load(17))
    calm(m.series[2], (0.4, 0.3, 0.4))
    calm(m.series[6], (0.3, 0.5, 0.2))
    calm(m.series[5], (0.3, 1.0, 0.2))
    return m, [(0, 'fly'), (2, 'gust'), (6, 'hurt'), (5, 'faint')]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m, clips = make()
    write('model.inc.c', emit.model_c(m, 'pidgeotto'))
    write('clips.inc.c', ''.join(emit.clip_c('pidgeotto', name, m.clip(a), name == 'fly') for a, name in clips))
    write('frames.h', ''.join('#define PIDGEOTTO_FRAMES_%s %d.0f\n' % (n.upper(), len(next(r for r in m.series[a] if r is not None)) - 1)
                              for a, n in clips))
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
