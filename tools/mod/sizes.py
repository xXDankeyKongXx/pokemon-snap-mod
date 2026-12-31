"""sizes.py <old.o> <new.o>: how much each function (and each data section) of a file grew; all must be 0 or padded"""
import subprocess, sys, re
def syms(o):
    t = subprocess.run(['mips-linux-gnu-objdump', '-t', '-h', o], capture_output=True, text=True).stdout
    f = {m[2]: (int(m[0], 16), int(m[1], 16)) for m in re.findall(r'^([0-9a-f]{8}) g +F \.text\s+([0-9a-f]{8}) (?:0x\w+ )?(\S+)$', t, re.M)}
    s = {m[0]: int(m[1], 16) for m in re.findall(r'^ +\d+ (\.text|\.rodata|\.data|\.bss) +([0-9a-f]{8})', t, re.M)}
    return f, s
a, b = syms(sys.argv[1]), syms(sys.argv[2])
for n, (at, size) in a[0].items():
    if n not in b[0]: print('  GONE', n, hex(size))
    elif b[0][n][1] != size: print('  %-34s 0x%X -> 0x%X (%+d instructions)' % (n, size, b[0][n][1], (b[0][n][1] - size) // 4))
for n in b[0]:
    if n not in a[0]: print('  new', n, hex(b[0][n][1]))
for n in a[1]:
    if a[1][n] != b[1].get(n): print('  section', n, hex(a[1][n]), '->', hex(b[1].get(n, 0)))
