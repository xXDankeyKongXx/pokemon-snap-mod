"""abra_files.py <out folder>: Abra's model and clips: Pokemon Stadium's idle (seated, as it hovers), knocked about and faint;
its look at something, from every side with its head on one side, made here from the idle."""
import math
import os
import sys
import numpy as np
import convert as C
import krabby_walk as W
from convert import smooth_angles
import emit

BODY, CHEST, SKULL, TAIL = 3, 24, 42, (19, 20, 21)   # joints (Stadium bones)
LEAN, TILT, DIP = 0.30, 0.42, 0.18              # radians: the whole of it forward, its head to a side and down


def turned(row, x, z):
    """A joint's row turned by x forward and then z to its right, about its parent's axes."""
    (cx, sx), (cz, sz) = ((math.cos(a), math.sin(a)) for a in (x, z))
    about = np.array([[1, 0, 0], [0, cx, sx], [0, -sx, cx]]) @ np.array([[cz, sz, 0], [-sz, cz, 0], [0, 0, 1]])
    m = W.matrix(row)[:3, :3] @ about
    out = row.copy()
    out[:3] = [math.atan2(m[1, 2], m[2, 2]), math.asin(max(-1.0, min(1.0, -m[0, 2]))), math.atan2(m[0, 1], m[0, 0])]
    return out


def look(m):
    """The idle leaning forward and back again, its head tilting to one side and to the other meanwhile. Starts and ends as it."""
    rows = [None if r is None else r.copy() for r in m.series[0]]
    n = len(next(r for r in rows if r is not None))
    for f in range(n):
        t = f / (n - 1)
        lean = math.sin(math.pi * t) ** 0.7 if 0 < t < 1 else 0.0
        tilt = math.sin(2 * math.pi * t)
        for b, x, z in ((BODY, LEAN * lean, 0.0), (SKULL, DIP * lean, TILT * tilt)):
            rows[m.node_of[b]][f] = turned(rows[m.node_of[b]][f], x, z)
    for b in (BODY, SKULL):
        r = rows[m.node_of[b]]
        r[:, :3] = smooth_angles(r[:, :3].tolist())
    return rows


def calm(rows, k):
    """Not thrown as far as on Stadium's wide floor."""
    for r in rows:
        if r is not None and np.ptp(r[:, 3:6], 0).max() > 100:
            r[:, 3:6] = r[0, 3:6] + (r[:, 3:6] - r[0, 3:6]) * np.array(k)
    return rows


def make():
    m = C.convert(C.stadium_model.load(63))
    calm(m.series[5], (0.3, 0.3, 0.2))
    calm(m.series[4], (0.3, 1.0, 0.2))
    return m, [(0, 'idle'), (m.add(look(m)), 'look'), (5, 'hurt'), (4, 'faint')]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m, clips = make()
    write('model.inc.c', emit.model_c(m, 'abra'))
    write('clips.inc.c', ''.join(emit.clip_c('abra', name, m.clip(a), name == 'idle') for a, name in clips))
    write('frames.h', ''.join('#define ABRA_FRAMES_%s %d.0f\n' % (n.upper(), len(next(r for r in m.series[a] if r is not None)) - 1)
                              for a, n in clips))
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
