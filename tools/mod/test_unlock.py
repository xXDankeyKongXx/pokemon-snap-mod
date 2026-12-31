import os
import unittest
import unlock

HERE = os.path.dirname(os.path.abspath(__file__))
ROM = open(os.path.join(HERE, '../pokemonsnap/pokemonsnap.z64'), 'rb').read()
MAP = os.path.join(HERE, '../baseline/original.map')


class Unlock(unittest.TestCase):
    def test_every_course_and_item(self):
        self.assertEqual([unlock.call(ROM, MAP, 'checkPlayerFlag', f)[0] for f in unlock.FLAGS], [None] * len(unlock.FLAGS))
        rom = unlock.unlock(ROM, MAP)
        for f in unlock.FLAGS:
            self.assertEqual(unlock.call(rom, MAP, 'checkPlayerFlag', f)[0], 1)
        self.assertEqual(unlock.call(rom, MAP, 'func_800BFC5C_5CAFC', 0)[0], 6)

    def test_other_flags_are_left_to_the_save(self):
        rom = unlock.unlock(ROM, MAP)
        for f in set(range(21)) - set(unlock.FLAGS):
            self.assertEqual(unlock.call(rom, MAP, 'checkPlayerFlag', f), unlock.call(ROM, MAP, 'checkPlayerFlag', f))
        self.assertLessEqual(sum(a != b for a, b in zip(ROM, rom)), 8 * (len(unlock.FLAGS) + 1))


if __name__ == '__main__':
    unittest.main()
