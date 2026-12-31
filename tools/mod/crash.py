"""crash.py <state> <rom> <map>: is the game thread stopped by a fault, and where."""
import bisect, re, sys
from ram import Ram
m = Ram(sys.argv[1], sys.argv[2])
syms, sec = [], ''
for l in open(sys.argv[3]):
    s = re.match(r'\.(\w+)(\s|$)', l)
    if s: sec = s[1]
    x = re.match(r'\s+0x0*(8[0-9a-f]{7})\s+([A-Za-z_]\w*)$', l)
    if x: syms.append((int(x[1], 16), x[2], sec))
syms.sort(); addrs = [s[0] for s in syms]
def near(v):
    i = bisect.bisect(addrs, v) - 1; at = addrs[i]
    return ' | '.join(sorted({'%s:%s+%X' % (s[2], s[1], v - at) for s in syms[bisect.bisect_left(addrs, at):i + 1]}))
q = next(a for a, n, _ in syms if n == '__osActiveQueue'); t = m.w(q)
while m.w(t + 4) != 0xFFFFFFFF:
    if m.w(t + 0x14) == 5: break
    t = m.w(t + 0xC)
cause = m.w(t + 0x120); code = (cause >> 2) & 31
pc, ra, sp = m.w(t + 0x11C), m.w(t + 0x104), m.w(t + 0xF4)
print('FAULT' if code else 'no fault', 'code', code, 'badvaddr %08X' % m.w(t + 0x124))
print('pc %08X %s\nra %08X %s' % (pc, near(pc), ra, near(ra)))
print('regs', ' '.join('%s=%08X' % (n, m.w(t + 0x24 + 8 * i)) for i, n in enumerate(
    'at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9'.split())))
print('code at pc', ' '.join('%08X' % m.w(pc + 4 * k) for k in range(-4, 2)))
sys.exit(bool(code))
