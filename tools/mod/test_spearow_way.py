"""test_spearow_way.py [elf]: where the Spearow fly (src/spearow/spearow.c) against the Cave's own ground and roof and the car."""
import math
import re
import unittest
import ground
import test_ponyta_path as P
from test_beedrill_way import flown

SRC = open(P.ROOT + '/pokemonsnap/src/spearow/spearow.c').read()
FLOOR, ROOF = 'D_80317610_699AC0', 'D_80317618_699AC8'
number = lambda name: float(re.search(r'#define %s (-?[\d.]+)' % name, SRC)[1])
rows = lambda name: [tuple(map(float, re.findall(r'-?[\d.]+(?=f)', r)))
                     for r in re.findall(r'\{ [^{}]+ \}', re.search(name + r'\[\w*\] = \{(.*?)\};', SRC, re.S)[1] + ';')]
WING = 0.45             # metres to each side; its feet and crest are nearer
# the car's way down, metres: its height, and how far in (the same in every ride)
CAR = [(57.6, -7.7), (50.3, -8.0), (42.7, -8.2), (36.7, -8.3), (28.9, -8.2), (23.9, -7.8), (20.8, -7.3), (17.9, -6.5), (15.7, -5.0), (15.0, -3.4)]  # the last one is off by then


class Way(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        m = P.Built(P.ELF, [FLOOR, ROOF, 'grimer_materials'])  # the last is in the same section, and not only an address
        cls.maps = {}
        for name in (FLOOR, ROOF):
            ground.MAP = m.at[name]
            cls.maps[name] = m.at[name], P.Loaded(m)
        cls.way, cls.places = rows('spearowWay'), rows('sPlaces')

    def height(self, name, x, z):
        ground.MAP, g = self.maps[name]
        return g.at(x, z)[0]

    def free(self, x, y, z):
        self.assertGreater(y - self.height(FLOOR, x, z), 0.3, (round(x, 1), round(y, 1), round(z, 1)))
        self.assertGreater(self.height(ROOF, x, z) - y, 0.6, (round(x, 1), round(y, 1), round(z, 1)))

    def test_everything_read(self):
        self.assertEqual((len(self.way), len(self.places)), (11, 3))

    def test_the_way_off_is_clear(self):
        way = list(flown(self.way))
        for a, b in zip(way, way[1:]):
            dx, dz = b[0] - a[0], b[2] - a[2]
            h = math.hypot(dx, dz)
            for side, up, _ in self.places:
                for wing in (-WING, WING):
                    self.free(a[0] - (side + wing) * dz / h, a[1] + up, a[2] + (side + wing) * dx / h)

    def circle(self):
        high, low = number('HIGH'), number('LOW')
        for (y0, z0), (y1, z1) in zip(CAR, CAR[1:]):
            for s in range(10):
                car, z = y0 + (y1 - y0) * s / 10, z0 + (z1 - z0) * s / 10
                k = max(0.0, min((high - car) / (high - low), 1.0))
                at = lambda n: number('HIGH_' + n) + (number('LOW_' + n) - number('HIGH_' + n)) * k
                yield car, z, z + at('AHEAD'), at('RADIUS')

    def test_the_circle_is_clear_of_the_rock_and_the_player(self):
        for car, z, centre, radius in self.circle():
            self.assertGreater(centre - radius - z, 1.5, car)
            self.assertLess(math.atan2(radius, centre - z), math.radians(32), car)  # never far out of the view
            for turn in range(0, 360, 20):
                a = math.radians(turn)
                for _, up, _ in self.places:
                    self.free(number('CENTRE_X') - (radius + 0.2) * math.sin(a), car - number('BELOW_EYES') + up, centre + (radius + 0.2) * math.cos(a))


if __name__ == '__main__':
    unittest.main()
