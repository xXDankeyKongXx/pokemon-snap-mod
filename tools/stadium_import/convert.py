"""Turns a Pokemon Stadium Pokemon into Pokemon Snap's own model and animation data.

A model becomes a list of nodes in depth-first order (src/sys/anim.h UnkEC64Arg3). Each has two display lists: `pre`,
run under the parent's matrix, and `draw`, under its own (DObjPayloadTypeI); a triangle joining a joint to its parent
takes the parent's corners from `pre`. Both games build a joint's matrix the same way, so clips carry over as they are,
as straight-line keys instead of a value a frame. Units are Stadium's joint units (its outer 0.1 scale is left out: it belongs in
PokemonInitData.scale)."""
import math
import os
import sys
import numpy as np

sys.path.insert(0, os.environ.get('STADIUM_TOOLS', 'tools_pkm'))
import stadium_model  # noqa: E402

CACHE = 32                                  # F3DEX2 vertex slots
ROT, POS, SCALE = range(0, 3), range(3, 6), range(6, 9)
ERROR = 1.4                                 # units a joint's own parameters may move anything hanging from it
TURN = 2 * math.pi


class Texture:
    """An image and how it is drawn. fire: cut out by its own alpha, both sides, unshaded, and moving (emit.py leaves its
    pictures to the Pokemon's code); everything else is lit. clear: seen through by its alpha, both sides. cut (set by
    a Pokemon's script in place of fire): cut out by its alpha, both sides, but lit and still. wrap: repeats along s, t."""
    def __init__(self, image, fire=False, wrap=(False, False), clear=False):
        self.image, self.fire, self.wrap, self.clear = image, fire, wrap, clear
        self.cut = False


class Node:
    def __init__(self, depth, bone, t, r, s, chan):
        self.depth, self.bone, self.chan = depth, bone, chan
        self.t, self.r, self.s = t, r, s
        self.pre, self.draw = [], []


def radians(r):
    return [((a + 0x8000) % 0x10000 - 0x8000) / 65536.0 * TURN for a in r]


def nearest_turn(a, near):
    return a + TURN * round((near - a) / TURN)


def smooth_angles(rows):
    """The same orientations written so that no angle jumps: whole turns, and the other Euler triple."""
    out = [list(rows[0])]
    for r in rows[1:]:
        last = out[-1]
        options = []
        for c in (r, [r[0] + math.pi, math.pi - r[1], r[2] + math.pi]):
            c = [nearest_turn(a, b) for a, b in zip(c, last)]
            options.append((sum(abs(a - b) for a, b in zip(c, last)), c))
        out.append(min(options)[1])
    return out


def fit(v, tol):
    """[(frame, value)]: straight lines within tol of every value of v, each as long as that allows."""
    n = len(v) - 1
    keys = [(0, v[0])]
    while keys[-1][0] < n:
        i, a = keys[-1]
        good = i + 1
        for j in range(i + 1, n + 1):
            if np.abs(np.linspace(a, v[j], j - i + 1) - v[i:j + 1]).max() <= tol:
                good = j
            elif j > good + 8:
                break
        keys.append((good, v[good]))
    return keys


def tolerances(reach):
    return [ERROR / reach] * 3 + [ERROR] * 3 + [ERROR / reach] * 3


def commands(series, params, tol):
    """One joint's script. series: a row of 9 values a frame. ('set', [(param, value)]) and ('linear', frames, [...])
    take no time; ('wait', frames) and ('linear_wait', frames, [...]) do."""
    n = len(series) - 1
    first, events = [], {}
    for p in params:
        v = series[:, p]
        if np.ptp(v) <= tol[p]:
            first.append((p, float(v.mean())))
            continue
        keys = fit(v, tol[p])
        first.append((p, float(v[0])))
        for a, b in zip(keys, keys[1:]):
            events.setdefault(a[0], {}).setdefault(b[0] - a[0], []).append((p, float(b[1])))
    cmds = [('set', first)]
    if not events:
        return cmds + [('wait', n)]
    times = sorted(events) + [n]
    for t, after in zip(times, times[1:]):
        gap = after - t
        cmds += [('linear', d, sorted(ps)) for d, ps in sorted(events[t].items()) if d != gap]
        cmds.append(('linear_wait', gap, sorted(events[t][gap])) if gap in events[t] else ('wait', gap))
    return cmds


class Model:
    def __init__(self, s):
        self.s = s
        self.nodes, self.vtx, self.textures, self.order = [], [], [], [None] * len(s.tris)
        self._joints()
        self._textures()
        self._lists()
        self._params()

    def _joints(self):
        s = self.s
        used = {c[0] for t in s.tris for c in t[0]}
        for b in sorted(used):
            while s.bones[b].kind == 'joint' and b not in used:
                used.add(b)
                b = s.bones[b].parent
        for b in list(used):
            while s.bones[b].kind == 'joint':
                used.add(b)
                b = s.bones[b].parent
        self.node_of = {}
        # a joint of flag 1 keeps its scale to itself: the same as a plain one without any (_series)
        clear = {c[0] for t in s.tris for c in t[0] if s.looks[t[1]]['layer'] == 5}
        for i in self._drawn_order(used, clear):
            b = s.bones[i]
            assert b.kind == 'joint', 'only joints are handled'
            depth = self.nodes[self.node_of[b.parent]].depth + 1 if b.parent in self.node_of else 0
            self.node_of[i] = len(self.nodes)
            self.nodes.append(Node(depth, i, list(map(float, b.t)), radians(b.r), list(map(float, b.s)), b.chan))

    def _drawn_order(self, used, last):
        """Parents before children, as they are; but whatever carries one of the see-through joints (last) after the rest."""
        kids = {}
        for i in sorted(used):
            kids.setdefault(self.s.bones[i].parent, []).append(i)
        carries = lambda i: i in last or any(map(carries, kids.get(i, ())))
        walk = lambda i: [i] + [x for k in sorted(kids.get(i, ()), key=lambda k: (carries(k), k)) for x in walk(k)]
        tops = [i for i in sorted(used) if self.s.bones[i].parent not in used]
        return [x for t in tops for x in walk(t)]

    def _textures(self):
        s, self.tex_of = self.s, {}
        for k in dict.fromkeys(look for _c, look, _g in s.tris):
            img, tile = s.look_image(k), s.looks[k]['tile']
            if img is not None and not (tile['cms'] | tile['cmt']) & 1:    # a picture of 10 by 10: on to the next power of two
                full = [(0, (1 << (n - 1).bit_length()) - n if tile[c] & 2 else 0) for n, c in zip(img.shape, ('cmt', 'cms'))]
                img = np.pad(img, full + [(0, 0)], 'edge')
            if img is None:                         # one colour: a small picture of it
                img, tile = np.full((4, 4, 4), (*s.look_colour(k), 255), np.uint8), dict(cms=0, cmt=0)
            new = Texture(stadium_model.mirror_bake(img, tile), s.looks[k]['layer'] == 4,
                          tuple(not tile[c] & 2 for c in ('cms', 'cmt')), s.looks[k]['layer'] == 5)
            key = lambda t: (t.fire, t.clear, t.wrap, t.image.shape, t.image.tobytes())
            for i, t in enumerate(self.textures):
                if key(t) == key(new):
                    self.tex_of[k] = i
                    break
            else:
                self.tex_of[k] = len(self.textures)
                self.textures.append(new)

    def _vertex(self, look, c):
        uv = [int(round(a * 32)) for a in self.s.texel_uv(look, c[2])]
        assert all(-32768 <= a <= 32767 for a in uv)
        return (tuple(c[1]), tuple(uv), tuple(c[3]))

    def _load(self, ops, verts, at):
        if verts:
            ops.append(('vtx', len(self.vtx), len(verts), at))
            self.vtx += verts

    def _lists(self):
        by_node = {}
        for k, (corners, look, _g) in enumerate(self.s.tris):
            nodes = [self.node_of[c[0]] for c in corners]
            own = max(nodes, key=lambda n: self.nodes[n].depth)
            for n, c in zip(nodes, corners):
                assert n == own or self.s.bones[self.nodes[own].bone].parent == c[0], 'a corner two joints away'
            by_node.setdefault(own, []).append((self.tex_of[look], k, [(n == own, self._vertex(look, c))
                                                                       for n, c in zip(nodes, corners)]))
        drawn = 0
        for n, node in enumerate(self.nodes):
            tris = sorted(by_node.get(n, []), key=lambda t: (t[0], all(o for o, _ in t[2])))
            shared = list(dict.fromkeys(v for _t, _k, cs in tris for o, v in cs if not o))
            assert len(shared) <= CACHE - 3
            self._load(node.pre, shared, 0)
            base = len(shared)
            tex, batch, faces = None, {}, []

            def flush():
                self._load(node.draw, list(batch), base)
                node.draw.extend(faces)
                batch.clear()
                faces.clear()
            for t, k, cs in tris:
                new = {v for o, v in cs if o and v not in batch}
                if t != tex or base + len(batch) + len(new) > CACHE:
                    flush()
                    if t != tex:
                        node.draw.append(('tex', t))
                        tex = t
                idx = []
                for o, v in cs:
                    idx.append(base + batch.setdefault(v, len(batch)) if o else shared.index(v))
                faces.append(('tri', tuple(idx)))
                self.order[k] = drawn
                drawn += 1
            flush()

    def _series(self, a, node):
        an = self.s.anims[a]
        ch = [an.channel(node.chan, f) for f in range(an.frames)]
        if node.chan < 0 or ch[0] is None:
            return None
        if an.loops():
            ch.append(ch[0])
        rot = smooth_angles([node.r] + [radians(c[1]) for c in ch])[1:]
        alone = self.s.bones[node.bone].flags & 1
        return np.array([r + list(c[0]) + ([1.0] * 3 if alone else list(c[2])) for r, c in zip(rot, ch)], float)

    def _reach(self):
        """How far from each joint anything it carries gets, in the rest pose."""
        M = self.s.pose(None, 0)
        P = self.s.positions(M) / self.s.bones[1].s[0]
        reach = [1.0] * len(self.nodes)
        for (corners, _l, _g), pts in zip(self.s.tris, P):
            for c, pt in zip(corners, pts):
                b = c[0]
                while b in self.node_of:
                    k = self.node_of[b]
                    reach[k] = max(reach[k], float(np.linalg.norm(pt - M[b][3, :3] / self.s.bones[1].s[0])))
                    b = self.s.bones[b].parent
        return reach

    def _params(self):
        """The parameters any clip moves away from the rest pose, for each node: every clip sets all of them."""
        self.series = [[self._series(a, n) for n in self.nodes] for a in range(len(self.s.anims))]
        self._choose()

    def add(self, rows):
        """A clip made by hand ([rows or None] a node, as series); returns its number for clip()."""
        self.series.append(rows)
        self._choose()
        return len(self.series) - 1

    def _choose(self):
        self.params, self.tol = [], [tolerances(r) for r in self._reach()]
        for k, n in enumerate(self.nodes):
            rest = np.array(n.r + n.t + n.s)
            off = [np.abs(c[k] - rest).max(0) for c in self.series if c[k] is not None]
            self.params.append([p for p in range(9) if p in ROT or any(o[p] > self.tol[k][p] for o in off)] if off else [])

    def clip(self, a):
        return [commands(v, p, tol) if v is not None else None
                for v, p, tol in zip(self.series[a], self.params, self.tol)]

    def clip_bytes(self, a):
        words = len(self.nodes)
        for cmds in self.clip(a):
            for c in cmds or ():
                words += 1 if c[0] == 'wait' else 1 + len(c[-1])
            words += 2
        return words * 4

    def model_bytes(self):
        gfx = sum(8 * (9 if o[0] == 'tex' else 1) for n in self.nodes for o in n.pre + n.draw)
        return len(self.vtx) * 16 + gfx + sum(t.image.shape[0] * t.image.shape[1] * 2 for t in self.textures)


def convert(s):
    return Model(s)
