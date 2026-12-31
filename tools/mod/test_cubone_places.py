"""test_cubone_places.py [elf]: every place Cubone goes (src/cubone/cubone.c, sWays) against the River's own ground: hidden
behind the hill, over its top, down to the grass, clear of Vileplume, and nothing it can't walk on where it walks about."""
import math
import re
import sys
import unittest
import ground
import test_ponyta_path as P

ELF = P.ELF
SRC = open(P.ROOT + '/pokemonsnap/src/cubone/cubone.c').read()
VILEPLUME, CLEAR = (31.29, -19.15), 1.1
SLOPE = 0x7F6633
N = r'(-?[\d.]+)f'


def ways():
    body = re.search(r'sWays\[NUM_CUBONES\] = \{\n(.*?)\n\};', SRC, re.S)[1].splitlines()
    out = []
    for line in body:
        v = [float(x) for x in re.findall(N, line)]
        assert len(v) == 14
        out.append(([(v[i], v[i + 1]) for i in range(0, 12, 2)], v[12], v[13]))
    return out


def number(name):
    return float(re.search(r'#define %s %s' % (name, N), SRC)[1])


def line(a, b, n=40):
    return [(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n) for i in range(n + 1)]


class Places(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        m = P.Built(ELF, ['D_80321560_709340', 'vileplume_model'])
        ground.MAP = m.at['D_80321560_709340']
        cls.g = P.Loaded(m)
        cls.ways = ways()

    def high(self, p):
        return self.g.at(*p)[0]

    def test_they_start_out_of_the_cars_sight(self):
        head = 0.9                                      # a Cubone's height, metres
        for x, z in line((28.6, -36.9), (45.0, -21.0)) + line((36.0, -28.0), (48.5, -21.0)):    # its rail, and as near as it drifts
            for (start, *_), _w, _e in self.ways:
                eye, top = 1.4, self.high(start) + head
                self.assertTrue(any(self.high(p) > eye + (top - eye) * i / 200 for i, p in enumerate(line((x, z), start, 200))), (x, z, start))

    def test_over_the_top_and_down_to_the_grass(self):
        for (start, top, grass, *_), _w, _e in self.ways:
            self.assertGreater(self.high(top) - self.high(start), 0.8)
            self.assertGreater(self.high(top) - self.high(grass), 1.5)
            rise = [self.high(p) - (self.high(top) + (self.high(grass) - self.high(top)) * i / 40 + 4 * 0.6 * i / 40 * (1 - i / 40))
                    for i, p in enumerate(line(top, grass))]
            self.assertLess(max(rise), 0.35, 'the leap goes through the hill')

    def test_the_grass_is_level_and_clear_of_vileplume(self):
        west, east = min(w for _p, w, _e in self.ways), max(e for _p, _w, e in self.ways)
        s, n = number('GRASS_SOUTH'), number('GRASS_NORTH')
        spots = [p for q, w, e in self.ways for a, b in zip(q[2:], q[3:]) for p in line(a, b)]
        spots += [(west + (east - west) * i / 20, s + (n - s) * j / 10) for i in range(21) for j in range(11)]
        for q, w, e in self.ways:                       # from where it watches to anywhere in its part
            spots += [p for c in ((w, s), (w, n), (e, s), (e, n)) for p in line(q[-1], c)]
        for p in spots:
            h, kind = self.g.at(*p)
            self.assertNotEqual(kind >> 8, SLOPE, p)
            self.assertLess(abs(h - 0.74), 0.2, p)
            self.assertGreater(math.dist(p, VILEPLUME), CLEAR, p)

    def test_the_two_keep_apart(self):
        a, b = self.ways
        self.assertTrue(a[2] < b[1] or b[2] < a[1])
        self.assertGreater(math.dist(a[0][-1], b[0][-1]), 1.5)


if __name__ == '__main__':
    unittest.main()
