"""test_pidgeotto_place.py [elf]: Pidgeotto's way down and where it hovers (src/pidgeotto/pidgeotto.c) against the Beach's own
ground: clear of it all along, and over the Meowth's hollow."""
import math
import re
import unittest
import ground
import test_ponyta_path as P

SRC = open(P.ROOT + '/pokemonsnap/src/pidgeotto/pidgeotto.c').read()
number = lambda name: float(re.search(r'#define %s (-?[\d.]+)' % name, SRC)[1])
MAP = 'D_beach_80318F00'
FEET = 1.0  # metres: its feet are that far above its place
SIDE = 0.8  # half its width, wings spread


class Place(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        m = P.Built(P.ELF, [MAP, 'beachPokemonData'])
        ground.MAP = m.at[MAP]
        cls.g = P.Loaded(m)

    def test_it_comes_down_through_the_air(self):
        a, b = ([number(n + c) for c in 'XYZ'] for n in ('FROM_', 'HOVER_'))
        for i in range(101):
            t = i / 100
            x, z = a[0] + (b[0] - a[0]) * t, a[2] + (b[2] - a[2]) * t
            y = a[1] + (b[1] - a[1]) * math.sin(t * math.pi / 2) + FEET
            for dx, dz in ((0, 0), (SIDE, 0), (-SIDE, 0), (0, SIDE), (0, -SIDE)):
                self.assertGreater(y, self.g.at(x + dx, z + dz)[0], (i, dx, dz))

    def test_it_hovers_beside_the_meowth(self):
        d = math.hypot(number('HOVER_X') - number('MEOWTH_X'), number('HOVER_Z') - number('MEOWTH_Z'))
        self.assertTrue(1.5 < d < 3.0, d)


if __name__ == '__main__':
    unittest.main()
