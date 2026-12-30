import unittest
import numpy as np
import convert as C
import krabby_walk as W


class Walk(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m = C.convert(C.stadium_model.load(98))
        cls.rows = W.walk(cls.m)
        cls.feet = np.array([[W.foot(cls.m, cls.rows, f, leg) for leg in W.LEGS] for f in range(W.FRAMES + 1)])
        cls.ground = [W.rest_foot(cls.m, leg)[1] for leg in W.LEGS]

    def test_loops(self):
        for r in self.rows:
            if r is not None:
                self.assertLess(np.abs(r[0] - r[-1]).max(), 1e-6)

    def test_planted_feet_stay_down_and_slide_back_at_the_body_speed(self):
        for i, leg in enumerate(W.LEGS):
            for f in range(W.FRAMES):
                if W.planted(leg, f) and W.planted(leg, f + 1):
                    step = self.feet[f + 1, i] - self.feet[f, i]
                    self.assertAlmostEqual(step[0], -W.STRIDE / (W.FRAMES / 2), delta=0.12 * W.STRIDE)
                    self.assertAlmostEqual(self.feet[f, i, 1], self.ground[i], delta=4)
                    self.assertLess(abs(step[2]), 4)

    def test_swinging_feet_lift(self):
        for i, leg in enumerate(W.LEGS):
            self.assertGreater(self.feet[:, i, 1].max() - self.ground[i], 0.6 * W.LIFT)

    def test_two_feet_are_always_down(self):
        for f in range(W.FRAMES):
            self.assertGreaterEqual(sum(W.planted(leg, f) for leg in W.LEGS), 2)

    def test_joints_never_jump(self):
        for r in self.rows:
            if r is not None:
                self.assertLess(np.abs(np.diff(r[:, :3], axis=0)).max(), 0.6)


class Dig(unittest.TestCase):
    def test_starts_wholly_buried_and_ends_standing(self):
        m = C.convert(C.stadium_model.load(98))
        rows, top = W.dig(m), 0
        M = [None] * len(m.s.bones)
        for b in m.node_of:
            M[b] = W.place(m, [None if r is None else r[0] for r in rows], b)
        self.assertLess(m.s.positions(M)[..., 1].max(), 0)
        for r, base in zip(rows, W.base_rows(m)):
            if r is not None:
                self.assertLess(np.abs(r[-1] - base).max(), 1e-6)


if __name__ == '__main__':
    unittest.main()
