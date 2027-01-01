"""test_tentacruel_place.py [elf]: the whirlpool (src/tentacruel/tentacruel.c) against the Beach's own ground: all of it, and every
place a ball counts as in it, is the pool's water, at one height."""
import math
import re
import unittest
import ground
import test_ponyta_path as P

SRC = open(P.ROOT + '/pokemonsnap/src/tentacruel/tentacruel.c').read()
number = lambda name: float(re.search(r'#define %s (-?[\d.]+)' % name, SRC)[1])
WATER = 0x337FB2
MAP = 'D_beach_80318F00'


class Place(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        m = P.Built(P.ELF, [MAP, 'beachPokemonData'])
        ground.MAP = m.at[MAP]
        cls.g = P.Loaded(m)

    def test_it_is_all_water(self):
        x, z, reach = number('POOL_X'), number('POOL_Z'), number('REACH') / 100
        for i in range(48):
            for r in (0, reach / 3, reach * 2 / 3, reach):
                a = 2 * math.pi * i / 48
                h, kind = self.g.at(x + r * math.cos(a), z + r * math.sin(a))
                self.assertEqual(kind >> 8, WATER, (i, r))
                self.assertAlmostEqual(h, 1.69, delta=0.02)


if __name__ == '__main__':
    unittest.main()
