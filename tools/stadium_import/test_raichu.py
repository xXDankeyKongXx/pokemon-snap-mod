"""Raichu's clips and its tail.  python3 -m unittest test_raichu"""
import unittest
import numpy as np
import emit
import krabby_walk as W
import raichu_files as T


class Clips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m, clips, cls.advance = T.make()
        cls.rows = {name: cls.m.series[a] for a, name in clips}

    def test_standing_and_walking_loop(self):
        for name in ('idle', 'walk'):
            for r in self.rows[name]:
                if r is not None:
                    self.assertLess(np.abs(W.matrix(r[0])[:3, :3] - W.matrix(r[-1])[:3, :3]).max(), 0.1, name)
                    self.assertLess(np.abs(r[0, 3:6] - r[-1, 3:6]).max(), 10.0, name)

    def test_it_walks_in_place(self):
        """The way is the game's to go: what Stadium's goes is taken out, and is what it tells the game."""
        self.assertTrue(300 < self.advance < 500, self.advance)
        for r in self.rows['walk']:
            if r is not None:
                self.assertLess(np.ptp(r[:, 5]), 120.0)

    def test_no_joint_jumps_in_the_walk(self):
        for r in self.rows['walk']:
            if r is not None:
                self.assertLess(np.abs(np.diff(r[:, :3], axis=0)).max(), 1.2)

    def test_the_bolt_of_its_tail_is_cut_out_and_still(self):
        self.assertEqual([t.fire for t in self.m.textures if t.fire or t.cut], [False])
        self.assertNotIn('raichu_fire', emit.model_c(self.m, 'raichu'))

    def test_every_picture_has_sides_of_a_power_of_two(self):
        for t in self.m.textures:
            for n in t.image.shape[:2]:
                self.assertEqual(n & (n - 1), 0)


if __name__ == '__main__':
    unittest.main()
