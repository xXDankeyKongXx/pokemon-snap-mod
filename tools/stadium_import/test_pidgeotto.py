"""Pidgeotto's clips.  python3 -m unittest test_pidgeotto"""
import unittest
import numpy as np
import krabby_walk as W
import pidgeotto_files as T


class Clips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m, clips = T.make()
        cls.rows = {name: cls.m.series[a] for a, name in clips}

    def test_flying_loops(self):
        for r in self.rows['fly']:
            if r is not None:
                self.assertLess(np.abs(W.matrix(r[0])[:3, :3] - W.matrix(r[-1])[:3, :3]).max(), 0.1)
                self.assertLess(np.abs(r[0, 3:6] - r[-1, 3:6]).max(), 10.0)

    def test_the_gust_is_made_in_the_air(self):
        """Joint units, a fifth of a centimetre at its size: Stadium's own comes down to the ground for it."""
        for r in self.rows['gust']:
            if r is not None:
                self.assertLess(np.ptp(r[:, 4]), 200.0)

    def test_every_picture_has_sides_of_a_power_of_two(self):
        for t in self.m.textures:
            for n in t.image.shape[:2]:
                self.assertEqual(n & (n - 1), 0)


if __name__ == '__main__':
    unittest.main()
