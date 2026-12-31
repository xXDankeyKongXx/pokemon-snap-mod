"""dead.py <build dir> <map>: functions of the always-loaded segments that nothing refers to, largest first."""
import collections, glob, re, subprocess, sys
refs = collections.Counter(); size = {}; where = {}
objs = [o for o in glob.glob(sys.argv[1] + '/**/*.o', recursive=True)]
for i in range(0, len(objs), 200):
    out = subprocess.run(['mips-linux-gnu-objdump', '-r', '-t', '-w'] + objs[i:i+200], capture_output=True, text=True).stdout
    f = None
    for l in out.split('\n'):
        if 'file format' in l: f = l.split(':')[0]
        m = re.match(r'[0-9a-f]{8} R_MIPS_\S+\s+([A-Za-z_]\w*)', l)
        if m: refs[m[1]] += 1
        m = re.match(r'[0-9a-f]{8} .{7} \.text\s+([0-9a-f]{8}) (?:\.hidden )?([A-Za-z_]\w*)$', l)
        if m and int(m[1], 16): size[m[2]] = int(m[1], 16); where[m[2]] = f
addr = {n: int(a, 16) for a, n in re.findall(r'0x0*(8[0-9a-f]{7})\s+([A-Za-z_]\w*)\n', open(sys.argv[2]).read())}
for n in sorted(size, key=lambda n: -size[n]):
    if not refs[n] and 0x80000400 <= addr.get(n, 0) < 0x800E18A0:
        print('%X %4X %s %s' % (addr[n], size[n], n, where[n][len(sys.argv[1]):]))
