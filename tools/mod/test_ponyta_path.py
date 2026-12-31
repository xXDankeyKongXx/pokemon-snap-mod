"""test_ponyta_path.py [elf]: along both of its routes, the ground under Ponyta is not much higher than its Rapidash's, and
never lava. Reads the level's own height map and paths out of the build."""
import math
import re
import struct
import subprocess
import sys
import unittest
import ground
from ground import Ground, f

ROOT = __file__.rsplit('/', 2)[0]
ELF = sys.argv.pop(1) if len(sys.argv) > 1 else ROOT + '/pokemonsnap/build/pokemonsnap.elf'
LAVA = 0xFF4C19
PATCH = 0x14                         # bytes of a HeightMapPatch


class Built:
    """The sections that hold the given symbols, read as the game's memory. (A symbol that is only an address has none: name one beside it.)"""

    def __init__(self, elf, names):
        run = lambda *a: subprocess.run(['mips-linux-gnu-readelf', '-W', *a, elf], capture_output=True, text=True).stdout
        data, self.at, self.parts = open(elf, 'rb').read(), {}, []
        secs = {int(m[1]): [int(m[k], 16) for k in (2, 3, 4)] for m in
                re.finditer(r'\[ *(\d+)\] \S+ +\S+ +(\w{8}) (\w+) (\w+)', run('-S'))}
        for line in run('-s').splitlines():
            w = line.split()
            if len(w) == 8 and w[7] in names:
                self.at[w[7]] = int(w[1], 16)
                if w[6] == 'ABS':
                    continue
                va, off, size = secs[int(w[6])]
                self.parts.append((va, data[off:off + size]))

    def w(self, a):
        for va, d in self.parts:
            if va <= a < va + len(d):
                return struct.unpack_from('>I', d, a - va)[0]
        raise KeyError(hex(a))


class Loaded(Ground):
    """As createHeightMapTree leaves it: the build has indices (-1 for none) where the game then has addresses."""

    def at(self, x, z):
        patches, i = self.r.w(ground.MAP), 0
        while True:
            node = [self.r.w(self.tree + 0x1C * i + 4 * k) for k in range(7)]
            a, b, c = map(f, node[:3])
            right = a * x + b * z + c <= 0
            patch, i = (node[6], node[4]) if right else (node[5], node[3])
            if patch != 0xFFFFFFFF:
                w = [self.r.w(patches + PATCH * patch + 4 * k) for k in range(5)]
                A, B, C, D = map(f, w[:4])
                return (-(A * x + B * z + D) / C if C else 0.0), w[4]


def beside(ground_at, m, a, side):
    """The heights, in the level's units, under the path at `a` and `side` units beside it, and the ground's kind there."""
    n, pts = m.w(a) & 0xFFFF, m.w(a + 8)
    assert m.w(a) >> 24 == 2, 'not a B-spline'
    p = [[f(m.w(pts + 12 * i + 4 * k)) for k in range(3)] for i in range(n + 2)]
    for q in range(401):
        u = min(q / 400 * (n - 1), n - 1 - 1e-6)
        k, t = int(u), u - int(u)
        b = ((1 - t)**3 / 6, (3 * t**3 - 6 * t * t + 4) / 6, (-3 * t**3 + 3 * t * t + 3 * t + 1) / 6, t**3 / 6)
        d = (-(1 - t)**2 / 2, (3 * t * t - 4 * t) / 2, (-3 * t * t + 2 * t + 1) / 2, t * t / 2)
        x, z = (sum(b[j] * p[k + j][c] for j in range(4)) for c in (0, 2))
        dx, dz = (sum(d[j] * p[k + j][c] for j in range(4)) for c in (0, 2))
        h = math.hypot(dx, dz) * 100 / side
        y, kind = ground_at(x + dz / h, z - dx / h)
        yield q / 400, ground_at(x, z)[0] * 100, y * 100, kind >> 8


PATHS = ['volcano_rapidash_path1', 'volcano_rapidash_path2']


def level():
    m = Built(ELF, ['volcano_heightMap', *PATHS])
    ground.MAP = m.at['volcano_heightMap']
    return m, Loaded(m)


class Route(unittest.TestCase):
    def test_it_climbs_no_rock_its_rapidash_does_not(self):
        sides = [float(x) for x in re.search(r'sBeside\[NUM_PONYTAS\] = \{ (.*?) \}', open(
            ROOT + '/pokemonsnap/src/ponyta/ponyta.c').read())[1].replace('f', '').split(',')]
        m, g = level()
        for name, side in zip(PATHS, sides):
            for q, own, y, kind in beside(g.at, m, m.at[name], side):
                self.assertNotEqual(kind, LAVA, (name, q))
                self.assertLess(y - own, 80, (name, q, own, y))


if __name__ == '__main__':
    unittest.main()
