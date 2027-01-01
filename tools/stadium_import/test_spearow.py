"""Spearow's clips.  python3 -m unittest test_spearow"""
import unittest
import numpy as np
import krabby_walk as W
import spearow_files as T


class Clips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m, clips = T.make()
        cls.rows = {name: cls.m.series[a] for a, name in clips}

    def test_flying_loops(self):
        for name in ('fly', 'off'):
            for r in self.rows[name]:
                if r is not None:
                    self.assertLess(np.abs(W.matrix(r[0])[:3, :3] - W.matrix(r[-1])[:3, :3]).max(), 0.1)
                    self.assertLess(np.abs(r[0, 3:6] - r[-1, 3:6]).max(), 10.0)

    def test_off_is_the_same_leaning_forward(self):
        k = self.m.node_of[T.BODY]
        a, b = (W.matrix(self.rows[n][k][0])[:3, :3] for n in ('fly', 'off'))
        self.assertAlmostEqual(np.arccos((np.trace(a.T @ b) - 1) / 2), T.LEAN, places=3)

    def test_the_falling_is_left_to_the_game(self):
        for r in self.rows['faint']:
            if r is not None:
                self.assertLess(np.ptp(r[:, 4]), 100.0)

    def test_every_picture_has_sides_of_a_power_of_two(self):
        for t in self.m.textures:
            for n in t.image.shape[:2]:
                self.assertEqual(n & (n - 1), 0)


if __name__ == '__main__':
    unittest.main()
