"""Abra's clips.  python3 -m unittest test_abra"""
import unittest
import numpy as np
import abra_files as A
import krabby_walk as W


class Clips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m, clips = A.make()
        cls.rows = {name: cls.m.series[a] for a, name in clips}

    def apart(self, a, fa, b, fb):
        """The furthest any joint is turned between two frames of two clips."""
        return max(np.abs(W.matrix(p[fa])[:3, :3] - W.matrix(q[fb])[:3, :3]).max()
                   for p, q in zip(self.rows[a], self.rows[b]) if p is not None and q is not None)

    def test_the_idle_loops(self):
        self.assertLess(self.apart('idle', 0, 'idle', -1), 0.05)

    def test_the_look_starts_and_ends_as_the_idle(self):
        self.assertLess(self.apart('look', 0, 'idle', 0), 0.01)
        self.assertLess(self.apart('look', -1, 'idle', -1), 0.01)

    def test_the_look_leans_and_never_jumps(self):
        n = len(next(r for r in self.rows['look'] if r is not None))
        self.assertGreater(max(self.apart('look', f, 'idle', f) for f in range(n)), 0.2)
        for r in self.rows['look']:
            if r is not None:
                self.assertLess(np.abs(np.diff(r[:, :3], axis=0)).max(), 0.5)

    def test_hurt_and_faint_stay_near(self):
        for name in ('hurt', 'faint'):
            for r in self.rows[name]:
                if r is not None:
                    self.assertLess(np.ptp(r[:, [3, 5]], 0).max(), 160.0, name)


if __name__ == '__main__':
    unittest.main()
