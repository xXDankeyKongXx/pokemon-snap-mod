"""preview.py <png>: Krabby's walk, eight frames seen from the front and from above."""
import sys
import numpy as np
from PIL import Image
import convert as C
import krabby_walk as W

m = C.convert(C.stadium_model.load(98))
rows = W.walk(m)
strips = []
for yaw, pitch in ((0.0, 0.2), (0.5, 0.35)):
    ims = []
    for f in range(0, W.FRAMES, 2):
        M = [None] * len(m.s.bones)
        for b in m.node_of:
            M[b] = W.place(m, [None if r is None else r[f] for r in rows], b)
        P = m.s.positions(M)
        P[..., 0] += (f / W.FRAMES) * 2 * W.STRIDE - W.STRIDE          # moving along, so planted feet stay put
        ims.append(np.asarray(C.stadium_model.render(m.s, P, size=190, yaw=yaw, pitch=pitch,
                   bounds=(np.array([-420, -40, -300]), np.array([420, 420, 300]))))[..., :3])
    strips.append(np.concatenate(ims, 1))
Image.fromarray(np.concatenate(strips).astype(np.uint8)).save(sys.argv[1])
