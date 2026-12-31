"""pokemon_state.py <state> <rom> <map>: every Pokemon in the level: id, place, state fields, functions by name."""
import bisect
import re
import struct
import sys
from ram import Ram

m = Ram(sys.argv[1], sys.argv[2])
f = lambda v: round(struct.unpack('>f', struct.pack('>I', v))[0], 2)
syms = sorted((int(x[1], 16), x[2]) for x in re.finditer(r'0x0*(8[0-9a-f]{7})\s+([A-Za-z_]\w*)\n', open(sys.argv[3]).read()))
where = {n: a for a, n in syms}


def name(a):
    i = bisect.bisect(syms, (a, '~')) - 1
    return '%s+%X' % (syms[i][1], a - syms[i][0]) if a else '0'


head = where['D_803B0A28_550E38']
for k in range(40):                                         # the list's entries: three words, one the object
    for obj in (m.w(head + 12 * k + 4 * i) for i in range(3)):
        if not 0x80100000 < obj < 0x80400000 or m.w(obj + 0xC) >> 24 != 3 or m.w(obj + 0x58) >> 24 != 0x80:
            continue
        p, d = m.w(obj + 0x58), m.w(obj + 0x48)
        t = m.w(d + 0x4C)
        print(m.w(p), 'obj %X' % obj, 'at', [f(m.w(t + 8 + 4 * i)) for i in range(3)], 'yaw', f(m.w(t + 0x1C)), 'tangible',
              m.w(p + 0x10), 'graph', name(m.w(p + 0xAC)), 'r', f(m.w(p + 0x58)), 'player', f(m.w(p + 0x6C)), 'process %X' % m.w(p + 0x8C),
              'coll', [f(m.w(p + 0x100 + 4 * i)) for i in range(3)], 'anim', name(m.w(p + 0xF4)), 'time', f(m.w(obj + 0x4C)), 'link', m.w(obj + 12) >> 24)
