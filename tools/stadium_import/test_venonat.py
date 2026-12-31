"""Venonat's clips.  python3 -m unittest test_venonat"""
import unittest
import numpy as np
import convert as C
import venonat_files as V
import krabby_walk as W


class Clips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.m, clips = V.make()
        cls.rows = {name: cls.m.series[a] for a, name in clips}

    def test_idle_and_hop_loop(self):
        for name in ('idle', 'hop'):
            for r in self.rows[name]:
                if r is not None:
                    self.assertLess(np.abs(W.matrix(r[0])[:3, :3] - W.matrix(r[-1])[:3, :3]).max(), 0.05, name)
                    self.assertLess(np.abs(r[0, 3:6] - r[-1, 3:6]).max(), 25.0, name)

    def test_the_hop_leaves_the_ground_and_the_travelling_to_the_game(self):
        r = self.rows['hop'][self.m.node_of[V.BODY]]
        self.assertGreater(r[:, 4].max() - r[0, 4], 150.0)
        self.assertLess(np.ptp(r[:, [3, 5]], 0).max(), 1.0)
        self.assertEqual(len(r), 17)            # HOP_TICKS in venonat.c, and the first again

    def test_the_hop_jumps_no_more_than_stadiums_own(self):
        """Its feet kick, up to 74 degrees in a frame; leading back to the start must add nothing to that."""
        own = C.convert(C.stadium_model.load(48)).series[5]
        turn = lambda r, f: np.degrees(np.arccos(np.clip((np.trace(W.matrix(r[f])[:3, :3].T @ W.matrix(r[f + 1])[:3, :3]) - 1) / 2, -1, 1)))
        for r, s in zip(self.rows['hop'], own):
            if r is not None:
                for f in range(len(r) - 1):
                    self.assertLess(turn(r, f), max(turn(s, V.HOP[0] + f), 5.0) + 25.0)


if __name__ == '__main__':
    unittest.main()
