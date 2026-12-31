"""Ponyta's gallop.  python3 -m unittest test_run"""
import unittest
import numpy as np
import convert as C
import krabby_walk as W
import ponyta_run as R


class Gallop(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = C.convert(C.stadium_model.load(77))
        cls.rows = R.run(cls.m)
        cls.feet = {leg: np.array([W.foot(cls.m, cls.rows, f, leg) for f in range(R.FRAMES + 1)]) for leg in R.LEGS}

    def test_it_loops(self):
        for r in self.rows:
            if r is not None:
                self.assertEqual(len(r), R.FRAMES + 1)
                self.assertTrue(np.allclose((r[0] - r[-1] + 1) % (2 * np.pi), 1))

    def test_a_planted_hoof_stands_still_on_the_ground(self):
        for leg, p in self.feet.items():
            down = [f for f in range(R.FRAMES) if R.planted(leg, f) and R.planted(leg, f + 1)]
            self.assertGreaterEqual(len(down), 2)
            for f in down:
                step = p[f + 1] - p[f] + [0, 0, R.STRIDE / R.FRAMES]     # the body moves on by that much
                self.assertLess(np.abs(step).max(), 14.0, (leg, f))

    def test_no_hoof_goes_under_the_ground(self):
        for leg, p in self.feet.items():
            self.assertGreater(p[:, 1].min(), -12.0, leg)

    def test_there_is_a_moment_with_all_four_in_the_air(self):
        self.assertTrue(any(not any(R.planted(leg, f) for leg in R.LEGS) for f in range(R.FRAMES)))

    def test_no_joint_jumps(self):
        for k, r in enumerate(self.rows):
            if r is not None:
                self.assertLess(np.abs(np.diff(r[:, :3], axis=0)).max(), 0.9, self.m.nodes[k].bone)


if __name__ == '__main__':
    unittest.main()
