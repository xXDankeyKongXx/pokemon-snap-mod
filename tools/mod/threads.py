"""threads.py <state> <rom> <map>: every thread of the game in a mupen64plus save state: id, state, priority, where it is, any crash"""
import re, sys, bisect
from ram import Ram
m = Ram(sys.argv[1], sys.argv[2]); t = open(sys.argv[3]).read()
syms = sorted((int(a, 16), n) for a, n in re.findall(r'^ +0x(?:0{8})?(8[0-9a-f]{7}) +([A-Za-z_]\w*)$', t, re.M))
def near(a):
    i = bisect.bisect(syms, (a, '~')) - 1
    return '%08X %s+%X' % (a, syms[i][1], a - syms[i][0])
get = lambda n: next(a for a, s in syms if s == n)
p = m.w(get('__osActiveQueue') if any(s == '__osActiveQueue' for _, s in syms) else int(sys.argv[4], 16))
seen = set()
while p & 0x80000000 and p not in seen and m.w(p + 4) != 0xFFFFFFFF:
    seen.add(p)
    print('id %3d pri %3d state/flags %08X pc %s | ra %s | cause %08X badvaddr %08X' % (
        m.w(p + 0x14), m.w(p + 4), m.w(p + 0x10), near(m.w(p + 0x11C)), near(m.w(p + 0x104)), m.w(p + 0x120), m.w(p + 0x124)))
    p = m.w(p + 0xC)
