"""ponyta_files.py <out folder>: Ponyta's model, clips (Pokemon Stadium's idle, buck, hurt and rear; the gallop made here,
ponyta_run.py) and the eight pictures of its fire."""
import os
import sys
import numpy as np
import convert as C
import emit
import ponyta_run as R

FIRE_AT, FIRE_BYTES, FIRE_FRAMES = 0x208, 0x1000, 8      # in Stadium's file: 64x32, 16 bits


def fire(d):
    """The pictures, as (h, w, 4) images."""
    out = []
    for n in range(FIRE_FRAMES):
        p = np.frombuffer(bytes(d[FIRE_AT + FIRE_BYTES * n:][:FIRE_BYTES]), '>u2').reshape(32, 64).astype(int)
        five = [(p >> s & 31) * 255 // 31 for s in (11, 6, 1)]
        out.append(np.stack(five + [(p & 1) * 255], -1).astype(np.uint8))
    return out


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m = C.convert(C.stadium_model.load(77))
    clips = [(0, 'idle'), (3, 'buck'), (5, 'hurt'), (7, 'rear'), (m.add(R.run(m)), 'run')]
    write('model.inc.c', emit.model_c(m, 'ponyta'))
    write('clips.inc.c', ''.join(emit.clip_c('ponyta', name, m.clip(a), name in ('idle', 'run')) for a, name in clips))
    pictures = fire(m.s.d)
    burning = next(t for t in m.textures if t.fire)
    assert emit.rgba16(burning.image) == emit.rgba16(pictures[0]), 'not where the fire is'
    text = ''.join('static u64 sFire%d[] = {\n%s};\n' % (i, emit.rows(emit.rgba16(p), 4)) for i, p in enumerate(pictures))
    text += '#define PONYTA_FIRE_FRAMES %d\n#define PONYTA_LOAD_FIRE(picture) %s\n' % (len(pictures), emit.load('picture', burning))
    write('fire.inc.c', text)
    frames = {n: len(next(r for r in m.series[a] if r is not None)) - 1 for a, n in clips}
    write('frames.h', ''.join('#define PONYTA_FRAMES_%s %d.0f\n' % (n.upper(), f) for n, f in frames.items()))
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
