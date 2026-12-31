"""finish_rom.py <in.z64> <out.z64>: makes it the smallest cartridge that holds the game (16, 32 or 64 MB) and writes the header checksum the console checks at boot
(CIC-6103, the chip in Pokemon Snap's cartridge)."""
import struct
import sys

SIZES = [0x1000000, 0x2000000, 0x4000000]
M = 0xFFFFFFFF
SEED_6103 = 0xA3886759


def checksum(rom):
    t1 = t2 = t3 = t4 = t5 = t6 = SEED_6103
    for (d,) in struct.iter_unpack('>I', rom[0x1000:0x101000]):
        s = (t6 + d) & M
        if s < t6:
            t4 = (t4 + 1) & M
        t6 = s
        t3 ^= d
        k = d & 31
        r = ((d << k) | (d >> (32 - k))) & M
        t5 = (t5 + r) & M
        t2 ^= r if t2 > d else t6 ^ d
        t1 = (t1 + (t5 ^ d)) & M
    return ((t6 ^ t4) + t3) & M, ((t5 ^ t2) + t1) & M


def finish(rom):
    used = len(rom.rstrip(b'\xff'))
    if used > SIZES[-1]:
        raise ValueError('the game is %d bytes over 64 MB' % (used - SIZES[-1]))
    size = min(s for s in SIZES if s >= used)
    rom = bytearray(rom[:size].ljust(size, b'\xff'))
    rom[0x10:0x18] = struct.pack('>II', *checksum(bytes(rom)))
    return bytes(rom)


if __name__ == '__main__':
    data = finish(open(sys.argv[1], 'rb').read())
    open(sys.argv[2], 'wb').write(data)
    print('%s: checksum %s' % (sys.argv[2], data[0x10:0x18].hex()))
