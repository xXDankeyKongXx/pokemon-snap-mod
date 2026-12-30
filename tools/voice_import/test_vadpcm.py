import math
import random
import unittest

import vadpcm


def snr(a, b):
    noise = sum((x - y) ** 2 for x, y in zip(a, b)) or 1
    return 10 * math.log10(sum(x * x for x in a) / noise)


class VadpcmTest(unittest.TestCase):
    def test_decodes_a_frame_by_the_n64s_rule(self):
        # one predictor: each sample is the last one plus its own step (prev1 * 1.0); scale 4: steps of 16
        book = [[[0] * 8, [2048] * 8]]
        frame = bytes([0x40, 0x12, 0xF0]) + bytes(6)
        self.assertEqual(vadpcm.decode(frame, book)[:5], [16, 48, 32, 32, 32])

    def test_a_voice_like_sound_survives(self):
        rnd = random.Random(1)
        x = [int(9000 * math.sin(i * .05) * math.sin(i * .003) + 3000 * math.sin(i * .31) + rnd.gauss(0, 60)) for i in range(4000)]
        book = vadpcm.design(x)
        data = vadpcm.encode(x, book)
        self.assertEqual(len(data), 250 * 9)
        self.assertGreater(snr(x, vadpcm.decode(data, book)), 25)

    def test_the_book_fits_the_games_shape(self):
        book = vadpcm.design([int(8000 * math.sin(i * .1)) for i in range(800)])
        self.assertEqual((len(book), len(book[0]), len(book[0][0])), (4, 2, 8))
        self.assertTrue(all(-32768 <= c <= 32767 for p in book for row in p for c in row))

    def test_loud_sound_is_clipped_not_wrapped(self):
        x = [32767 if i // 40 % 2 else -32768 for i in range(1600)]
        book = vadpcm.design(x)
        y = vadpcm.decode(vadpcm.encode(x, book), book)
        self.assertTrue(all((a > 0) == (b > 0) for i, (a, b) in enumerate(zip(x, y)) if 8 < i % 40 < 36))


if __name__ == '__main__':
    unittest.main()
