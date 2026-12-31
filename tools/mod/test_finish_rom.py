import struct, unittest
import finish_rom as F
ROM = open('../pokemonsnap/pokemonsnap.z64', 'rb').read()
class T(unittest.TestCase):
    def test_original_checksum_is_reproduced(self):
        self.assertEqual(struct.pack('>II', *F.checksum(ROM)), ROM[0x10:0x18])
    def test_a_change_gives_another_checksum(self):
        b = bytearray(ROM); b[0x2000] ^= 1
        self.assertNotEqual(F.checksum(bytes(b)), F.checksum(ROM))
    def test_padding_over_16_mb_is_cut(self):
        out = F.finish(ROM + b'\xff' * 32)
        self.assertEqual(out, ROM)
    def test_a_game_past_16_mb_gets_a_32_mb_cartridge(self):
        out = F.finish(ROM + b'\x01' * 32)
        self.assertEqual(len(out), 0x2000000)
        self.assertEqual(out[:0x1000020], ROM + b'\x01' * 32)
        self.assertFalse(out[0x1000020:].strip(b'\xff'))
    def test_real_data_is_never_cut(self):
        with self.assertRaises(ValueError):
            F.finish(ROM * 4 + b'\x01' * 32)
unittest.main()
