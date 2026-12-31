"""Cubone's walk and run.  python3 -m unittest test_cubone"""
import unittest
import numpy as np
import convert as C
import cubone_walk as Q
import krabby_walk as W


class Gaits(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = C.convert(C.stadium_model.load(104))
        cls.made = [(g, Q.make(cls.m, g)) for g in (Q.WALK, Q.RUN)]

    def feet(self, rows):
        return {leg: np.array([W.foot(self.m, rows, f, leg) for f in range(Q.FRAMES + 1)]) for leg in Q.LEGS}

    def test_they_loop_without_a_jump(self):
        for _g, rows in self.made:
            for k, r in enumerate(rows):
                if r is not None:
                    self.assertEqual(len(r), Q.FRAMES + 1)
                    self.assertTrue(np.allclose((r[0] - r[-1] + 1) % (2 * np.pi), 1))
                    self.assertLess(np.abs(np.diff(r[:, :3], axis=0)).max(), 1.1, self.m.nodes[k].bone)

    def test_a_planted_foot_stands_still_on_the_ground(self):
        for g, rows in self.made:
            for leg, p in self.feet(rows).items():
                down = [f for f in range(Q.FRAMES) if g.planted(leg, f) and g.planted(leg, f + 1)]
                self.assertGreaterEqual(len(down), 3)
                for f in down:
                    step = p[f + 1] - p[f] + [0, 0, g.advance / Q.FRAMES]
                    self.assertLess(np.abs(step).max(), 9.0, (leg, f))

    def test_no_foot_goes_under_the_ground(self):
        for _g, rows in self.made:
            for leg, p in self.feet(rows).items():
                self.assertGreater(p[:, 1].min(), W.rest_foot(self.m, leg)[1] - 7.0, leg)

    def test_only_the_run_leaves_the_ground(self):
        air = [any(not any(g.planted(leg, f) for leg in Q.LEGS) for f in range(Q.FRAMES)) for g, _r in self.made]
        self.assertEqual(air, [False, True])

    def test_plain_surfaces_get_a_small_picture(self):
        self.assertIn((4, 4, 4), [t.image.shape for t in self.m.textures])


if __name__ == '__main__':
    unittest.main()
