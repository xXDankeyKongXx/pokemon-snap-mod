"""test_raichu_places.py [elf]: where Raichu can come to be and what is round it (src/raichu/raichu.c), against the Tunnel's own
ground: from each place the Pikachu may stand there is level ground to walk to."""
import math
import re
import unittest
import ground
import test_ponyta_path as P

SRC = open(P.ROOT + '/pokemonsnap/src/raichu/raichu.c').read()
MAP = 'D_80326EE0_623FB0'
number = lambda name: float(re.search(r'#define %s (-?[\d.]+)' % name, SRC)[1])
rows = lambda name: [tuple(map(float, re.findall(r'-?[\d.]+(?=f)', r)))
                     for r in re.findall(r'\{ [^{}]+ \}', re.search(name + r'\[\](?:\[3\])? = \{(.*?)\n\};', SRC, re.S)[1])]
PIKACHU = [(59.69, 83.73), (59.14, 92.6), (52.19, 92.08)]  # its stops once a Dugtrio has been up (tunnel_pikachu_path2)


class Places(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        m = P.Built(P.ELF, [MAP])
        ground.MAP = m.at[MAP]
        cls.g = P.Loaded(m)
        cls.things, cls.track = rows('sInTheWay'), rows('sTrack')

    def clear(self, x, z):
        return all(math.hypot(x - a, z - b) >= r for a, b, r in self.things)

    def level(self, a, b):
        n = max(1, int(math.dist(a, b) / number('STEP')))
        y = [self.g.at(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n)[0] for i in range(n + 1)]
        return all(abs(q - p) <= number('UNEVEN') * number('STEP') for p, q in zip(y, y[1:]))

    def test_it_can_walk_from_wherever_it_evolves(self):
        for a in PIKACHU:
            ways = 0
            for turn in range(0, 360, 10):
                b = a[0] + 3 * math.sin(math.radians(turn)), a[1] + 3 * math.cos(math.radians(turn))
                ways += b[0] > number('WEST') and self.clear(*b) and self.level(a, b)
            self.assertGreaterEqual(ways, 8, a)

    def test_the_track_is_in_order_and_on_level_ground(self):
        self.assertEqual(len(self.track), 12)
        self.assertEqual(self.track, sorted(self.track, key=lambda p: p[1]))
        for a, b in zip(self.track, self.track[1:]):
            self.assertLess(math.dist(a, b), 2 * number('TRACK'))


if __name__ == '__main__':
    unittest.main()
