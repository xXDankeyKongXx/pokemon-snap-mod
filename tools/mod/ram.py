"""RDRAM of a mupen64plus save state: python3 ram.py <state> -> the running scene's heap use."""
import gzip, struct, sys
class Ram:
    def __init__(self, path, rom):
        self.d = gzip.open(path).read(); r = open(rom, 'rb').read()
        for at in range(0x2000, 0x20000, 0x400):        # main code: ROM 0x1000 is at 0x80000400
            key = b''.join(r[at+4*k:at+4*k+4][::-1] for k in range(8))
            if len(set(key)) > 8 and self.d.count(key) == 1:
                self.base = self.d.find(key) - (at - 0xC00)
                break
        else:
            raise SystemExit('no game code in this state')
    def w(self, a):
        return struct.unpack_from('<I', self.d, self.base + (a & 0xFFFFFF))[0]
if __name__ == '__main__':
    m = Ram(sys.argv[1], sys.argv[2])
    i, start, end, ptr = (m.w(0x8004a8c8 + 4*k) for k in range(4))
    print('heap %X: %08X..%08X, used to %08X: %d used, %d free' % (i, start, end, ptr, ptr-start, end-ptr))
    lo = end
    while lo > start and m.w(lo-4) == 0: lo -= 4
    print('last nonzero word %08X' % lo)
