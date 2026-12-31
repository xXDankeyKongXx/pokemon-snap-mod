"""Beedrill's clips and its see-through wings.  python3 -m unittest test_beedrill"""
import unittest
import numpy as np
import beedrill_files as B
import emit
import krabby_walk as W


class Files(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m, clips = B.make()
        cls.rows = {name: cls.m.series[a] for a, name in clips}

    def test_the_flight_loops_and_never_jumps(self):
        for r in self.rows['fly']:
            if r is not None:
                self.assertLess(np.abs(W.matrix(r[0])[:3, :3] - W.matrix(r[-1])[:3, :3]).max(), 0.05)
        body = self.rows['fly'][self.m.node_of[B.BODY]]
        self.assertLess(np.abs(np.diff(body[:, :3], axis=0)).max(), 0.5)

    def test_the_faint_leaves_the_falling_to_the_game(self):
        for r in self.rows['faint']:
            if r is not None and np.ptp(r[:, 3:6], 0).max() > 100:
                self.assertEqual(np.ptp(r[:, 4]), 0.0)

    def test_the_wings_are_drawn_last(self):
        clear = {i for i, t in enumerate(self.m.textures) if t.clear}
        self.assertTrue(clear)
        used, now = [], None
        for n in self.m.nodes:
            for op in [*n.pre, *n.draw]:
                if op[0] == 'tex':
                    now = op[1]
                elif op[0] == 'tri':
                    used.append(now in clear)
        self.assertEqual(used, sorted(used))

    def test_the_wings_are_see_through(self):
        t = next(t for t in self.m.textures if t.clear)
        self.assertIn('G_IM_FMT_IA', emit.load('x', t))
        self.assertTrue(any('XLU' in s for s in emit.state(t)))


if __name__ == '__main__':
    unittest.main()
