"""ground.py <state> <rom> <png> <x0> <x1> <z0> <z1>: the level's ground from above, in metres, seen with the first
block's origin in the middle of things: each surface type a colour, darker where lower; rails and rows printed."""
import struct
import sys
import numpy as np
from PIL import Image
from ram import Ram

MAP = 0x80318F00
f = lambda v: struct.unpack('>f', struct.pack('>I', v))[0]


class Ground:
    def __init__(self, ram):
        self.r, self.tree, self.n = ram, ram.w(MAP + 4), {}

    def at(self, x, z):
        p = self.tree
        while p:
            if p not in self.n:
                w = [self.r.w(p + 4 * i) for i in range(7)]
                self.n[p] = [f(v) for v in w[:3]] + w[3:]
            a, b, c, lc, rc, lp, rp = self.n[p]
            right = a * x + b * z + c <= 0
            patch, p = (rp, rc) if right else (lp, lc)
            if patch:
                A, B, C, D = (f(self.r.w(patch + 4 * i)) for i in range(4))
                return (-(A * x + B * z + D) / C if C else 0.0), self.r.w(patch + 16)
        return None, None


if __name__ == '__main__':
    g = Ground(Ram(sys.argv[1], sys.argv[2]))
    x0, x1, z0, z1 = map(float, sys.argv[4:8])
    k = 12
    im = np.zeros((int((z1 - z0) * k), int((x1 - x0) * k), 3), np.uint8)
    seen = {}
    for j in range(im.shape[0]):
        for i in range(im.shape[1]):
            h, t = g.at(x0 + i / k, z1 - j / k)
            if t is not None:
                s = seen.setdefault(t, [0, 9e9, -9e9])
                s[0] += 1; s[1] = min(s[1], h); s[2] = max(s[2], h)
                im[j, i] = np.array([(t >> 16) & 255, (t >> 8) & 255, t & 255]) * min(1, max(0.35, 0.75 + h * 0.12))
            if abs((x0 + i / k) % 10) < 0.08 or abs((z1 - j / k) % 10) < 0.08:
                im[j, i] = 255
    Image.fromarray(im).save(sys.argv[3])
    for t, s in seen.items():
        print('%06X' % t, s)
