import unittest
import numpy as np
import krabby_files as K


class Mound(unittest.TestCase):
    def test_faces_point_out_and_up(self):
        m, cache, seen = K.mound(), [None] * 32, 0
        for op in m.nodes[1].draw:
            if op[0] == 'vtx':
                for i in range(op[2]):
                    cache[op[3] + i] = m.vtx[op[1] + i]
            elif op[0] == 'tri':
                p, n = [np.array(cache[i][0], float) for i in op[1]], [np.array(cache[i][2][:3]) for i in op[1]]
                face = np.cross(p[1] - p[0], p[2] - p[0])
                self.assertGreater(face @ sum(n), 0)
                self.assertGreater(face[1], 0)
                seen += 1
        self.assertEqual(seen, 70)

    def test_burst_ends_low_with_no_clods_left(self):
        rows = K.burst(K.mound())
        self.assertLess(rows[1][-1, 7], 0.35)
        for r in rows[2:]:
            self.assertGreater(r[:, 4].max(), 500)
            self.assertLess(r[-1, 4], -100)


if __name__ == '__main__':
    unittest.main()
