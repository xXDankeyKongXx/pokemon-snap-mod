"""check_moves.py <map> [segment...]: fails if anything of the original game changed address. The game's raw data holds
absolute addresses of its code and data, so code that moves breaks it. Segments named on the command line may move."""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def symbols(path):
    """{(output section, symbol): address}"""
    out, section = {}, None
    for line in open(path).read().split('\n'):
        m = re.match(r'\.(\w+)\s', line) or re.match(r'\.(\w+)$', line)
        if m:
            section = re.sub(r'_bss$', '', m[1])
            continue
        m = re.match(r'\s+0x0*(8[0-9a-f]{7})\s+([A-Za-z_]\w*)$', line)
        if m and section:
            out[section, m[2]] = int(m[1], 16)
    return out


GONE = {'func_80003530'}       # never called: addedLoad has its room (src/sys/dma.c)


def moved(original, new, may_move):
    a, b = symbols(original), symbols(new)
    return [(k, v, b.get(k)) for k, v in a.items() if b.get(k) != v and k[0] not in may_move and k[0] != 'padding'
            and k[1] not in GONE]


if __name__ == '__main__':
    bad = moved(os.path.join(HERE, '../baseline/original.map'), sys.argv[1], sys.argv[2:])
    for (section, name), was, now in bad[:12]:
        print('MOVED %s in %s: %X -> %s' % (name, section, was, 'gone' if now is None else '%X' % now))
    print('%d of the original game\'s symbols moved' % len(bad))
    sys.exit(bool(bad))
