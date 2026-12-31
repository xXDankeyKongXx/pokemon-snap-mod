"""save.py <in.fla> <out.fla> [original ROM]: a fuller save for tests: the report also has Pidgey, Pikachu, Doduo and Butterfree, and the
album and the four gallery pictures are Krabby's report photo; the gallery is open. Reads and writes mupen64plus's flash files."""
import struct
import sys

END, KEEP = 0x1F2A4, 0x1F2A4


def swap(d):
    return b''.join(d[i:i + 4][::-1] for i in range(0, len(d), 4))


def md4(data, big=True):
    M = 0xFFFFFFFF
    rol = lambda x, n: ((x << n) | (x >> (32 - n))) & M
    n = len(data)
    data += b'\x80' + bytes((55 - n) % 64) + struct.pack('<Q', n * 8)
    s = [0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476]
    for at in range(0, len(data), 64):
        x = struct.unpack(('>' if big else '<') + '16I', data[at:at + 64])
        a, b, c, d = s
        for f, k, order, r in (
                (lambda x, y, z: (x & y) | (~x & z), 0, range(16), (3, 7, 11, 19)),
                (lambda x, y, z: (x & y) | (x & z) | (y & z), 0x5A827999, [i * 4 % 16 + i // 4 for i in range(16)], (3, 5, 9, 13)),
                (lambda x, y, z: x ^ y ^ z, 0x6ED9EBA1, [0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15], (3, 9, 11, 15))):
            for i, o in enumerate(order):
                a, b, c, d = d, rol((a + f(b, c, d) + x[o] + k) & M, r[i % 4]), b, c
        s = [(p + q) & M for p, q in zip(s, (a, b, c, d))]
    return s


if __name__ == '__main__':
    raw = open(sys.argv[1], 'rb').read()
    swapped = raw[0x10:0x18] != b'HAL_SNAP'
    d = bytearray(swap(raw) if swapped else raw)
    assert list(struct.unpack('>4I', d[:16])) == md4(bytes(d[0x10:END])), 'the hash is not the game\'s'
    photo = bytes(d[KEEP + 8:KEEP + 0x58]) + b'\xff' * (0x3A0 - 0x50)
    if sys.argv[3:]:  # a third argument, the original ROM: all 63 slots, with pictures of the four species that draw from a made-up record
        rom, at = open(sys.argv[3], 'rb').read(), 0x46270 + 0x800AE4E4 - 0x8009A8C0
        slots = [(s, (16, 25, 84, 12)[s % 4], 2000 + dex) for dex, s in enumerate(struct.unpack_from('>151b', rom, at), 1) if 0 <= s < 63]
        assert sorted(s for s, _, _ in slots) == list(range(63)), slots
    else:
        slots = [(8, 16, 1500), (9, 25, 3000), (33, 84, 900), (6, 12, 2100)]
    for slot, dex, score in slots:
        p = bytearray(photo)
        p[0x20:0x28] = struct.pack('>If', dex << 19, 0)  # its first pose: Krabby's may be one it hasn't got
        d[0x180 + 0x3A0 * slot:0x180 + 0x3A0 * (slot + 1)] = p
        d[0x6C + 4 * slot:0x70 + 4 * slot] = struct.pack('>I', score)
    for i in range(4):
        d[0xFBA0 + 0x3A0 * i:0xFBA0 + 0x3A0 * (i + 1)] = photo
    for i in range(3):
        at = 0x10A20 + (END - 4 - 0x10A20) // 60 * i
        d[at:at + 0x3A0] = photo
    d[0x68] |= 0xF8  # every one of the last flags, the gallery flag (PFID_16) too
    d[0x67] |= 0x80
    d[:16] = struct.pack('>4I', *md4(bytes(d[0x10:END])))
    open(sys.argv[2], 'wb').write(swap(bytes(d)) if swapped else d)
