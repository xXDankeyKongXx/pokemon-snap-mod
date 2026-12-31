"""Checks a converted Stadium Pokemon against Stadium's own decoder, by running the converted data the way Snap does.
STADIUM_TOOLS=<folder>/tools_pkm  python3 -m unittest -v test_convert"""
import math, unittest
import numpy as np
import convert as C
from convert import stadium_model as S

DEX = 98


def snap_matrix(t, r, s):
    """hal_rotate_rpy_translate_scale (src/sys/matrix.c), row vectors."""
    sr, cr, sp, cp, sy, cy = [f(a) for a in r for f in (math.sin, math.cos)]
    m = np.eye(4)
    m[:3, :3] = [[cp * cy * s[0], cp * sy * s[0], -sp * s[0]],
                 [(sr * sp * cy - cr * sy) * s[1], (sr * sp * sy + cr * cy) * s[1], sr * cp * s[1]],
                 [(cr * sp * cy + sr * sy) * s[2], (cr * sp * sy - sr * cy) * s[2], cr * cp * s[2]]]
    m[3, :3] = t
    return m


def draw(model, xform):
    """renRenderModelNodeTypeI: a node's pre list under its parent's matrix, then its draw list under its own."""
    cache, tris, stack = {}, [], []
    tex = None
    for k, n in enumerate(model.nodes):
        stack = stack[:n.depth]
        parent = stack[-1] if stack else np.eye(4)
        own = snap_matrix(*xform(k)) @ parent
        stack.append(own)
        for ops, M in ((n.pre, parent), (n.draw, own)):
            for op in ops:
                if op[0] == 'tex':
                    tex = op[1]
                elif op[0] == 'vtx':
                    _, first, count, at = op
                    assert at + count <= 32
                    for i in range(count):
                        v = model.vtx[first + i]
                        cache[at + i] = ((np.array([*v[0], 1.0]) @ M)[:3], v[1])
                elif op[0] == 'tri':
                    tris.append((np.array([cache[i][0] for i in op[1]]), [cache[i][1] for i in op[1]], tex))
    return tris


def play(cmds, frame):
    """animProcessModelAnimation at whole frames: {param: value} after `frame` ticks (ANIM_TYPE_STEP, _LINEAR)."""
    state, now = {}, 0
    for c in cmds:
        if now > frame:
            break
        if c[0] == 'wait':
            now += c[1]
        elif c[0] == 'set':
            for p, v in c[1]:
                state[p] = (now, 0, v, v)
        else:
            assert c[0] in ('linear', 'linear_wait')
            for p, v in c[2]:
                old = state[p]
                assert now >= old[0] + old[1], 'a key starts before the last one ends'
                state[p] = (now, c[1], old[3], v)
            if c[0] == 'linear_wait':
                now += c[1]
    return {p: b if frame >= t0 + d else a + (b - a) * (frame - t0) / d for p, (t0, d, a, b) in state.items()}


class Converted(unittest.TestCase):
    DEX, CLIPS, MODEL_KB, CLIPS_KB, OFF = DEX, (1, 2, 4, 5), 44, 60, 6.0    # OFF: units, 2 % of its size
    @classmethod
    def setUpClass(cls):
        cls.s = S.load(cls.DEX)
        cls.m = C.convert(cls.s)

    def stadium(self, anim, frame):
        return self.s.positions(self.s.pose(anim, frame)) / self.s.bones[1].s[0]

    def compare(self, tris, want, tol):
        self.assertEqual(len(tris), len(want))
        key = lambda t: tuple(np.round(t, 3).ravel())
        got = np.array([tris[k][0] for k in self.m.order])
        self.assertLess(np.abs(got - want).max(), tol)

    def test_rest_pose_matches_stadium(self):
        n = self.m.nodes
        self.compare(draw(self.m, lambda k: (n[k].t, n[k].r, n[k].s)), self.stadium(None, 0), 0.5)

    def test_every_clip_matches_stadium(self):
        for a, anim in enumerate(self.s.anims):
            clip = self.m.clip(a)
            for f in range(0, anim.frames, 3):
                def x(k):
                    n = self.m.nodes[k]
                    v = play(clip[k], f) if clip[k] else {}
                    base = list(n.r) + list(n.t) + list(n.s)
                    v = [v.get(i, base[i]) for i in range(9)]
                    return v[3:6], v[:3], v[6:9]
                with self.subTest(clip=a, frame=f):
                    self.compare(draw(self.m, x), self.stadium(a, f), self.OFF)

    def test_corners_show_the_same_texel(self):
        n = self.m.nodes
        tris = draw(self.m, lambda k: (n[k].t, n[k].r, n[k].s))
        for k, (corners, look, _g) in zip(self.m.order, self.s.tris):
            _p, st, tex = tris[k]
            lk = self.s.looks[look]
            self.assertTrue((self.m.textures[tex].image == S.mirror_bake(self.s.look_image(look), lk['tile'])).all())
            self.assertEqual(self.m.textures[tex].fire, lk['layer'] == 4)
            if lk['layer'] != 4:                            # lit: its corners have normals
                for c in corners:
                    self.assertAlmostEqual(np.linalg.norm([(x + 128) % 256 - 128 for x in c[3][:3]]), 122, delta=8)
            for c, uv in zip(corners, st):
                want = self.s.texel_uv(look, c[2])
                self.assertAlmostEqual(uv[0] / 32, want[0], delta=0.04)
                self.assertAlmostEqual(uv[1] / 32, want[1], delta=0.04)

    def test_textures_fit_texture_memory(self):
        for t in self.m.textures:
            self.assertLessEqual(t.image.shape[0] * t.image.shape[1] * 2, 4096)
            self.assertEqual(t.image.shape[1] % 4, 0)

    def test_clips_last_as_long_as_stadiums(self):
        for a, anim in enumerate(self.s.anims):
            want = anim.frames if anim.loops() else anim.frames - 1
            for cmds in self.m.clip(a):
                if cmds:
                    self.assertEqual(sum(c[1] for c in cmds if c[0] in ('wait', 'linear_wait')), want)

    def test_size(self):
        self.assertLess(self.m.model_bytes(), self.MODEL_KB * 1024)
        self.assertLess(sum(self.m.clip_bytes(a) for a in self.CLIPS), self.CLIPS_KB * 1024)


class Ponyta(Converted):
    DEX, CLIPS, MODEL_KB, CLIPS_KB, OFF = 77, (0, 3, 5, 7), 40, 100, 10.0

    def test_only_the_fire_repeats(self):
        self.assertEqual({(t.fire, t.wrap) for t in self.m.textures}, {(True, (True, False)), (False, (False, False))})


class HandMade(unittest.TestCase):
    def test_every_clip_puts_back_what_a_hand_made_one_moves(self):
        import krabby_walk
        m = C.convert(S.load(DEX))
        n = m.add(krabby_walk.dig(m))
        ty = lambda a: [v for c in m.clip(a)[0] if c[0] != 'wait' for p, v in c[-1] if p == 4]
        self.assertLess(min(ty(n)), -250)
        self.assertEqual([round(v) for v in ty(1)], [0])


class Written(unittest.TestCase):
    """What emit.py writes, read back as the words the game will see."""

    def test_script_words_say_the_same_as_the_commands(self):
        import struct, emit
        m = C.convert(S.load(DEX))
        mask_of = lambda ps: sum(1 << [0, 1, 2, 4, 5, 6, 7, 8, 9][p] for p, _ in ps)
        for cmds in m.clip(2):
            if not cmds:
                continue
            words = emit.script_words(cmds)
            at = 0
            for c in cmds:
                op, mask, n = words[at] >> 25, (words[at] >> 15) & 0x3FF, words[at] & 0x7FFF
                at += 1
                if c[0] == 'wait':
                    self.assertEqual((op, mask, n), (2, 0, c[1]))
                    continue
                self.assertEqual(op, {'set': 11, 'linear': 4, 'linear_wait': 3}[c[0]])
                self.assertEqual(n, 0 if c[0] == 'set' else c[1])
                self.assertEqual(mask, mask_of(c[-1]))
                for _p, v in sorted(c[-1]):
                    self.assertAlmostEqual(struct.unpack('>f', struct.pack('>I', words[at]))[0], v, places=4)
                    at += 1
            self.assertEqual(at, len(words))

    def test_every_vertex_of_a_lit_face_was_loaded_with_the_lights_on(self):
        import re, emit
        text = emit.model_c(C.convert(S.load(77)), 'ponyta')
        lights = {i: 'gsSPClearGeometryMode(G_LIGHTING' not in line for i, line in
                  re.findall(r'#define PONYTA_USE_TEX_(\d+) (.*)', text)}
        self.assertIn('PONYTA_USE_TEX_1,', text)
        on, lit, cache, faces = True, True, {}, 0           # its normals would be taken for its colour: green patches
        for op in re.findall(r'(?:PONYTA_USE_TEX_\d+,|gsSPVertex\(.*\)|gsSP[12]Triangles?\(.*\)),?', text):
            if op.startswith('PONYTA'):
                tex = re.search(r'\d+', op)[0]
                on, lit = lights[tex], tex != '1'
            elif op.startswith('gsSPVertex'):
                n, at = map(int, re.search(r', (\d+), (\d+)\)', op).groups())
                cache.update({at + i: on for i in range(n)})
            elif lit:
                v = list(map(int, re.findall(r'\d+', op.split('(')[1])))
                for i in v[:3] + v[4:7]:
                    self.assertTrue(cache[i], op)
                faces += 1
        self.assertGreater(faces, 50)


if __name__ == '__main__':
    unittest.main()
