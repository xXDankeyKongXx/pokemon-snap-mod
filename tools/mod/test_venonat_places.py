"""test_venonat_places.py [elf]: where Venonat comes out and hops about (src/venonat/venonat.c) against the River's own ground:
through the log and out of its mouth, then on the grass, never into the log or the water."""
import re
import unittest
import ground
import test_ponyta_path as P

SRC = open(P.ROOT + '/pokemonsnap/src/venonat/venonat.c').read()
N = r'(-?[\d.]+)f'
WATER = 0x337FB2
HALF = 0.45             # its own half width, metres


def rows(name):
    body = re.search(r'%s\[.*?\] = \{(.*?)\};' % name, SRC, re.S)[1]
    return [tuple(map(float, r)) for r in re.findall(r'\{ %s, %s \}' % (N, N), body)]


def number(name):
    return float(re.search(r'#define %s %s' % (name, N), SRC)[1])


def line(a, b, n=40):
    return [tuple(p + (q - p) * i / n for p, q in zip(a, b)) for i in range(n + 1)]


class Places(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        m = P.Built(P.ELF, ['D_80321560_709340', 'vileplume_model'])
        ground.MAP = m.at['D_80321560_709340']
        cls.g = P.Loaded(m)
        cls.out, cls.places = rows('sOut'), rows('sPlaces')

    def under(self, p):
        """The ground's heights and kinds under it, all its width."""
        return [self.g.at(p[0] + x, p[1] + z) for x in (-HALF, 0, HALF) for z in (-HALF, 0, HALF)]

    def test_it_starts_out_of_sight_in_the_log(self):
        self.assertEqual((len(self.out), len(self.places)), (3, 4))
        self.assertGreater(self.g.at(*self.out[0])[0], 1.2)

    def test_the_grass_lies_as_the_code_has_it(self):
        for p in line(self.out[1], self.out[2]):
            self.assertAlmostEqual(self.g.at(*p)[0], number('GRASS'), delta=0.12, msg=p)

    def test_every_hop_is_on_the_grass(self):
        stops = self.places + [self.out[2]]
        for a in stops:
            for b in self.places:
                for p in line(a, b):
                    for h, kind in self.under(p):
                        self.assertNotEqual(kind >> 8, WATER, (a, b, p))
                        self.assertTrue(0.2 < h < 0.8, (a, b, p, h))


if __name__ == '__main__':
    unittest.main()
