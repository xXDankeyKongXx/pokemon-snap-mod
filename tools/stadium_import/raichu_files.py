"""raichu_files.py <out folder>: Raichu's model and clips: Pokemon Stadium's idle, knocked about and faint; and its walk, which is
in the clip where it's knocked about: thrown back, it gets up and walks to its place again."""
import os
import sys
import numpy as np
import convert as C
from convert import smooth_angles
import krabby_walk as W
from abra_files import calm
from ponyta_run import euler
import emit

HURT, FAINT = 8, 7
FROM, TO = 103, 121     # frames of HURT: a step with the left foot, one with the right


def part(R, t):
    """The turn R (3x3), t of the way."""
    a = np.arccos(np.clip((np.trace(R) - 1) / 2, -1, 1))
    if a < 1e-6:
        return np.eye(3)
    K = (R - R.T) / (2 * np.sin(a))
    return np.eye(3) + np.sin(a * t) * K + (1 - np.cos(a * t)) * K @ K


def walk(m):
    """-> rows, joint units it goes in a cycle. What the last frame lacks to be the first is made up bit by bit."""
    n, out, advance = TO - FROM, [], 0.0
    for r in m.series[HURT]:
        if r is None:
            out.append(None)
            continue
        r = r[FROM:TO + 1].copy()
        if np.ptp(r[:, 5]) > 300:   # the joint that carries all of it
            advance = r[-1, 5] - r[0, 5]
            r[:, 5] -= advance * np.arange(n + 1) / n
            r[:, 3] -= r[0, 3]      # and it walks a little beside its place
            r[:, 5] -= r[:, 5].mean()
        Rs = [W.matrix(x)[:3, :3] / np.linalg.norm(W.matrix(x)[:3, :3], axis=1)[:, None] for x in r]
        D = Rs[-1].T @ Rs[0]
        for f in range(n + 1):
            r[f, :3] = euler(Rs[f] @ part(D, f / n))
        r[:, 3:] += (r[0, 3:] - r[-1, 3:]) * (np.arange(n + 1) / n)[:, None]
        r[:, :3] = smooth_angles(r[:, :3].tolist())
        out.append(r)
    return out, advance


def make():
    m = C.convert(C.stadium_model.load(26))
    for t in m.textures:    # the bolt at the end of its tail
        if t.fire:
            t.fire, t.cut = False, True
    rows, advance = walk(m)
    w = m.add(rows)
    calm(m.series[HURT], (1.0, 1.0, 0.4))
    calm(m.series[FAINT], (1.0, 1.0, 0.5))
    return m, [(0, 'idle'), (w, 'walk'), (HURT, 'hurt'), (FAINT, 'faint')], advance


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    write = lambda name, text: open(os.path.join(out, name), 'w').write(text)
    m, clips, advance = make()
    write('model.inc.c', emit.model_c(m, 'raichu'))
    write('clips.inc.c', ''.join(emit.clip_c('raichu', name, m.clip(a), name in ('idle', 'walk')) for a, name in clips))
    write('frames.h', ''.join('#define RAICHU_FRAMES_%s %d.0f\n' % (n.upper(), len(next(r for r in m.series[a] if r is not None)) - 1)
                              for a, n in clips) + '#define RAICHU_WALK_ADVANCE %.1ff\n' % advance)
    print('model %d bytes; clips %s' % (m.model_bytes(), {n: m.clip_bytes(a) for a, n in clips}))


if __name__ == '__main__':
    main()
