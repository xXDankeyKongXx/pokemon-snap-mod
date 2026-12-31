"""shifts.py <map>: where the original game's addresses begin to be off, and by how much: the pads to change."""
import os, sys
import check_moves as M
a = M.symbols(os.path.join(M.HERE, '..', 'baseline', 'original.map')); b = M.symbols(sys.argv[1])
last = {}
for (sec, name), at in sorted(a.items(), key=lambda kv: (kv[0][0], kv[1])):
    if (sec, name) in b:
        d = b[sec, name] - at
        if d != last.get(sec, 0):
            print('%-28s from %-40s %08x: %+d (was %+d)' % (sec, name, at, d, last.get(sec, 0)))
        last[sec] = d
