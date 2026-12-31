"""test_beedrill_way.py [elf]: the way the Beedrill fly (src/beedrill/beedrill.c) against the River's own ground, the Metapod
and the car."""
import re
import unittest
import ground
import test_ponyta_path as P

SRC = open(P.ROOT + '/pokemonsnap/src/beedrill/beedrill.c').read()
N = r'(-?[\d.]+)f'
METAPODS = [(25.1, 4.45, -0.8), (28.9, 4.45, -4.4), (26.9, 4.45, 3.1), (27.5, 4.37, 5.2)]
LOWEST = 1.0            # its feet under its middle, and the sway, metres
CAR = 1.2               # the player's eyes


def rows(name):
    body = re.search(r'%s\[.*?\] = \{(.*?)\};' % name, SRC, re.S)[1]
    return [tuple(map(float, r)) for r in re.findall(r'\{ %s, %s, %s \}' % (N, N, N), body)]


def flown(way, steps=40):
    for i in range(len(way) - 3):
        for k in range(steps):
            t = k / steps
            yield tuple(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t**2 + (3 * b - a - 3 * c + d) * t**3)
                        for a, b, c, d in zip(*way[i:i + 4]))


class Way(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        m = P.Built(P.ELF, ['D_80321560_709340', 'vileplume_model'])
        ground.MAP = m.at['D_80321560_709340']
        cls.g = P.Loaded(m)
        cls.way = list(flown(rows('beedrillWay')))
        cls.places = rows('sPlaces')

    def test_everything_read(self):
        self.assertEqual(len(rows('beedrillWay')), 19)
        self.assertEqual(len(self.places), 3)

    def test_clear_of_the_ground_and_the_water(self):
        low = min(p[1] for p in self.places)
        for n, (x, y, z) in enumerate(self.way):
            a = self.way[max(n - 1, 0)]
            b = self.way[min(n + 1, len(self.way) - 1)]
            dx, dz = b[0] - a[0], b[2] - a[2]
            h = (dx * dx + dz * dz)**.5
            for side in [p[0] for p in self.places]:
                g = self.g.at(x - side * dz / h, z + side * dx / h)[0]
                self.assertGreater(y + low - max(g, 0), LOWEST, (round(x, 1), round(y, 1), round(z, 1), side))

    def test_not_through_a_metapod_nor_the_player(self):
        for x, y, z in self.way:
            for p in METAPODS:
                self.assertGreater(((x - p[0])**2 + (y - p[1])**2 + (z - p[2])**2)**.5, 1.2, (x, y, z))
            self.assertGreater(y, CAR + 1.2)

    def test_no_sharp_turns(self):
        for a, b, c in zip(self.way, self.way[1:], self.way[2:]):
            u, v = (b[0] - a[0], b[2] - a[2]), (c[0] - b[0], c[2] - b[2])
            turn = (u[0] * v[0] + u[1] * v[1]) / ((u[0]**2 + u[1]**2) * (v[0]**2 + v[1]**2))**.5
            self.assertGreater(turn, 0.94, b)


if __name__ == '__main__':
    unittest.main()
