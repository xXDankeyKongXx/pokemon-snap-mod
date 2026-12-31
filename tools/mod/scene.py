"""scene.py <in> <map> <scene> <out>: a copy of a test-build ROM that starts straight in that scene (then finish_rom.py)"""
import re, struct, sys
r = bytearray(open(sys.argv[1], 'rb').read())
at = 0x46270 + int(re.search(r'0x0*([0-9a-f]+)\s+start_scene_manager', open(sys.argv[2]).read())[1], 16) - 0x8009A8C0
for old, new in ((0x00008025, 0x24100000), (0x00001825, 0x24030000)):   # the number is kept in s0 and in v1
    i = r.index(struct.pack('>I', old), at)
    assert i < at + 0x100
    struct.pack_into('>I', r, i, new | int(sys.argv[3]))
open(sys.argv[4], 'wb').write(r)
