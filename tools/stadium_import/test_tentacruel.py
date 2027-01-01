"""Tentacruel's clips and its whirlpool.  python3 -m unittest test_tentacruel"""
import unittest
import numpy as np
import krabby_walk as W
import tentacruel_files as T


class Clips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m, clips = T.make()
        cls.rows = {name: cls.m.series[a] for a, name in clips}

    def test_idle_loops(self):
        for r in self.rows['idle']:
            if r is not None:
                self.assertLess(np.abs(W.matrix(r[0])[:3, :3] - W.matrix(r[-1])[:3, :3]).max(), 0.05)
                self.assertLess(np.abs(r[0, 3:6] - r[-1, 3:6]).max(), 5.0)

    def test_it_stays_in_its_whirlpool(self):
        """Half a unit of the level each: no joint carries it more than 1.5 m aside."""
        for name, rows in self.rows.items():
            for r in rows:
                if r is not None:
                    self.assertLess(np.ptp(r[:, [3, 5]], 0).max(), 300.0, name)

    def test_every_picture_has_sides_of_a_power_of_two(self):
        for t in self.m.textures:
            for n in t.image.shape[:2]:
                self.assertEqual(n & (n - 1), 0)


class Whirlpool(unittest.TestCase):
    def setUp(self):
        self.m = T.whirlpool()

    def test_faces_point_up(self):
        cache, seen = [None] * 32, 0
        for op in self.m.nodes[1].draw:
            if op[0] == 'vtx':
                self.assertLessEqual(op[2] + op[3], 32)
                for i in range(op[2]):
                    cache[op[3] + i] = self.m.vtx[op[1] + i]
            elif op[0] == 'tri':
                p = [np.array(cache[i][0], float) for i in op[1]]
                up = np.cross(p[1] - p[0], p[2] - p[0])[1]
                self.assertGreaterEqual(up, 0)
                seen += up > 0
        self.assertEqual(seen, 2 * T.SIDES * 5 - T.SIDES)   # the five rings; at the middle half of them have no size

    def test_it_lies_over_the_water(self):
        """The pool is drawn solid: what is under it can't be seen, and flickers if near."""
        self.assertGreater(min(v[0][1] for v in self.m.vtx), 0.12 * T.M)

    def test_the_picture_meets_itself_round_the_whirlpool(self):
        img = self.m.textures[0].image.astype(int)
        self.assertLess(np.abs(img[:, 0] - img[:, -1]).max(), 90)
        self.assertEqual(self.m.vtx[T.SIDES][1][0] - self.m.vtx[0][1][0], 32 * 32 * T.ARMS)

    def test_it_turns_once_and_evenly(self):
        y = T.spin(self.m)[1][:, 1]
        self.assertAlmostEqual(y[-1] - y[0], 2 * np.pi)
        self.assertLess(np.ptp(np.diff(y)), 1e-9)


if __name__ == '__main__':
    unittest.main()
