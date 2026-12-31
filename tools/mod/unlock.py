"""unlock.py <in.z64> <map> <out.z64>: a test ROM with every course and item (apple, Pester Ball, Poke Flute, dash
engine) open whatever the save says. Not for the real release. Only the answers of two functions change."""
import functools
import struct
import sys
from check_moves import symbols

FLAGS = [0, 1, 2, 5, 8]             # include/enums.h PFID_HAS_APPLE, PESTER_BALL, FLUTE, DASH_ENGINE, FINISHED_TUTORIAL
JR_RA = 0x03E00008


@functools.lru_cache(None)
def names(path):
    return {n: v for (_s, n), v in symbols(path).items()}


def address(path, name):
    return names(path)[name]


def where(path, a):
    base = address(path, 'func_800BF3D4_5C274')             # these names carry their place in the ROM
    return a - base + 0x5C274


def call(rom, path, name, arg):
    """Follows a leaf function from its first instruction: (value or None when it reads the save, address it ends at)."""
    at, regs = address(path, name), {0: 0, 4: arg}
    word = lambda a: struct.unpack_from('>I', rom, where(path, a))[0]
    pending = None
    for _ in range(40):
        w = word(at)
        here, at = at, pending if pending is not None else at + 4
        done, pending = pending == 0, None
        op, rs, rt, rd, imm = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w & 0xFFFF
        simm = imm - 0x10000 if imm & 0x8000 else imm
        if op == 9:
            regs[rt] = None if regs.get(rs) is None else (regs[rs] + simm) & 0xFFFFFFFF
        elif op == 11:
            regs[rt] = int(regs[rs] < (simm & 0xFFFFFFFF))
        elif op == 15:
            regs[rt] = imm << 16
        elif op == 35:
            a = regs.get(rs)
            known = a is not None and regs.get('table') == rs
            regs[rt] = word((a + simm) & 0xFFFFFFFF) if known else None
        elif w == JR_RA:
            pending = 0
        elif op == 0 and w & 63 == 8:
            pending = regs[rs]
        elif op == 0 and w & 63 == 0:
            regs[rd] = None if regs.get(rt) is None else regs[rt] << (w >> 6 & 31) & 0xFFFFFFFF
        elif op == 0 and w & 63 == 33:
            regs[rd] = None if None in (regs.get(rs), regs.get(rt)) else (regs[rs] + regs[rt]) & 0xFFFFFFFF
            regs['table'] = rd
        elif op == 0 and w & 63 == 2:
            regs[rd] = None
        elif op in (4, 20) and (regs[rs] == regs[rt]):
            pending = here + 4 + simm * 4
        elif op in (4, 5, 20, 21):
            if op in (5, 21) and regs[rs] != regs[rt]:
                pending = here + 4 + simm * 4
        else:
            regs[rt if op else rd] = None
        if done:
            return regs.get(2), here
    raise ValueError('did not return')


def case(rom, path, flag):
    """Where checkPlayerFlag's jump table sends a flag."""
    f = address(path, 'checkPlayerFlag')
    words = struct.unpack_from('>12I', rom, where(path, f))
    hi = next(w & 0xFFFF for w in words if w >> 26 == 15)
    lo = next(w & 0xFFFF for w in words if w >> 26 == 35 and w >> 21 & 31 != 29)
    table = (hi << 16) + (lo - 0x10000 if lo & 0x8000 else lo)
    target = struct.unpack_from('>I', rom, where(path, table) + 4 * flag)[0]
    assert f < target < f + 0x400
    return target


def unlock(rom, path):
    out = bytearray(rom)
    answers = [(case(rom, path, flag), 1) for flag in FLAGS] + [(address(path, 'func_800BFC5C_5CAFC'), 6)]
    for a, value in answers:
        struct.pack_into('>II', out, where(path, a), JR_RA, 0x24020000 | value)     # jr ra; li v0, value
    return bytes(out)


if __name__ == '__main__':
    open(sys.argv[3], 'wb').write(unlock(open(sys.argv[1], 'rb').read(), sys.argv[2]))
    print('unlocked', sys.argv[3])
