"""emit.py <dex> <name> <out folder> <clip=name>...: writes a converted Pokemon as C for the game (see convert.py).
Nothing it writes belongs in git: it is made from the player's own Stadium ROM."""
import os
import struct
import sys
import convert as C

PARAM_BIT = [0, 1, 2, 4, 5, 6, 7, 8, 9]      # rotation, translation, scale: include/sys/om.h ANIM_PARAM_*
END, WAIT, LINEAR_WAIT, LINEAR, STEP, RESTART = 0, 2, 3, 4, 11, 14


def f32(v):
    return struct.unpack('>I', struct.pack('>f', v))[0]


def script_words(cmds):
    out = []
    for c in cmds:
        if c[0] == 'wait':
            out.append(WAIT << 25 | c[1])
            continue
        op = {'set': STEP, 'linear': LINEAR, 'linear_wait': LINEAR_WAIT}[c[0]]
        values = sorted(c[-1])
        out.append(op << 25 | sum(1 << PARAM_BIT[p] for p, _ in values) << 15 | (0 if c[0] == 'set' else c[1]))
        out += [f32(v) for _, v in values]
    return out


def rows(items, per):
    return ''.join('    %s,\n' % ', '.join(items[i:i + per]) for i in range(0, len(items), per))


def rgba16(img):
    px = [(int(r) >> 3) << 11 | (int(g) >> 3) << 6 | (int(b) >> 3) << 1 | (a > 127) for r, g, b, a in img.reshape(-1, 4)]
    return ['0x%04X%04X%04X%04X' % tuple(px[i:i + 4]) for i in range(0, len(px), 4)]


def ia16(img):
    px = [int(r) << 8 | int(a) for r, _g, _b, a in img.reshape(-1, 4)]
    return ['0x%04X%04X%04X%04X' % tuple(px[i:i + 4]) for i in range(0, len(px), 4)]


def log2(n):
    assert n & (n - 1) == 0
    return n.bit_length() - 1


def gfx(name, ops):
    out, tris = [], []

    def flush():
        while len(tris) > 1:
            a, b = tris.pop(0), tris.pop(0)
            out.append('gsSP2Triangles(%d, %d, %d, 0, %d, %d, %d, 0)' % (*a, *b))
        if tris:
            out.append('gsSP1Triangle(%d, %d, %d, 0)' % tris.pop(0))
    for op in ops:
        if op[0] == 'tri':
            tris.append(op[1])
            continue
        flush()
        if op[0] == 'vtx':
            out.append('gsSPVertex(&%s_vtx[%d], %d, %d)' % (name, *op[1:]))
        elif op[0] == 'tex':
            out.append('%s_USE_TEX_%d' % (name.upper(), op[1]))
        else:
            out.append(op[1])
    flush()
    return out + ['gsSPEndDisplayList()']


def begin(colour=(255, 255, 255)):
    return [('raw', x) for x in (
        'gsDPPipeSync()', 'gsDPSetTextureLUT(G_TT_NONE)',
        'gsDPSetPrimColor(0, 0, %d, %d, %d, 255)' % colour, 'gsDPSetBlendColor(0, 0, 0, 0)',
        'gsDPSetCombineMode(G_CC_MODULATEIDECALA, G_CC_PASS2)',
        'gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON)')]


def load(sym, t):
    h, w = t.image.shape[:2]
    s, u = ['G_TX_WRAP' if x else 'G_TX_CLAMP' for x in t.wrap]
    return 'gsDPLoadTextureBlock(%s, G_IM_FMT_%s, G_IM_SIZ_16b, %d, %d, 0, %s, %s, %d, %d, G_TX_NOLOD, G_TX_NOLOD)' % (
        sym, 'IA' if t.clear else 'RGBA', w, h, s, u, log2(w), log2(h))


def state(t):
    """What a surface needs that another may have changed. The model is drawn by renderModelTypeIFogged, two cycles."""
    if t.fire:  # the lights stay on: they don't show on it, and vertices loaded meanwhile may be the body's
        return ['gsDPPipeSync()', 'gsSPClearGeometryMode(G_CULL_BACK)',
                'gsDPSetCombineMode(G_CC_DECALRGBA, G_CC_PASS2)', 'gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_TEX_EDGE2)']
    if t.cut:
        return ['gsDPPipeSync()', 'gsSPClearGeometryMode(G_CULL_BACK)', 'gsSPSetGeometryMode(G_LIGHTING)',
                'gsDPSetCombineMode(G_CC_MODULATEIDECALA, G_CC_PASS2)', 'gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_TEX_EDGE2)']
    if t.clear:
        return ['gsDPPipeSync()', 'gsSPClearGeometryMode(G_CULL_BACK)',
                'gsDPSetCombineMode(G_CC_MODULATEIDECALA, G_CC_PASS2)', 'gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2)']
    return ['gsDPPipeSync()', 'gsSPSetGeometryMode(G_LIGHTING | G_CULL_BACK)',
            'gsDPSetCombineMode(G_CC_MODULATEIDECALA, G_CC_PASS2)', 'gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2)']


def model_c(m, name):
    o = ['#include "common.h"\n#include "sys/om.h"\n#include "sys/anim.h"\n\n']
    states = any(t.fire or t.clear or t.cut for t in m.textures)
    if any(t.fire for t in m.textures):
        o.append('extern Gfx %s_fire[];\n' % name)
    for i, t in enumerate(m.textures):
        if not t.fire:
            o.append('static u64 %s_tex_%d[] = {\n%s};\n' % (name, i, rows(ia16(t.image) if t.clear else rgba16(t.image), 4)))
    for i, t in enumerate(m.textures):
        o.append('#define %s_USE_TEX_%d %s%s\n' % (name.upper(), i, ', '.join(state(t)) + ', ' if states else '',
                 'gsSPDisplayList(%s_fire)' % name if t.fire else load('%s_tex_%d' % (name, i), t)))
    o.append('\nstatic Vtx %s_vtx[] = {\n%s};\n' % (name, ''.join(
        '    {{{ %d, %d, %d }, 0, { %d, %d }, { %d, %d, %d, 255 }}},\n' % (*p, *st, *(c & 255 for c in n[:3]))
        for p, st, n in m.vtx)))
    lists, drawing = [], [k for k, n in enumerate(m.nodes) if n.draw]
    for k, n in enumerate(m.nodes):
        pair = []
        for what, ops in (('pre', n.pre), ('draw', n.draw)):
            if what == 'draw' and k == drawing[0]:
                ops = begin() + ops
            if what == 'draw' and k == drawing[-1] and states:
                ops = ops + [('raw', x) for x in state(C.Texture(None))]
            if not ops:
                pair.append('NULL')
                continue
            sym = '%s_%d_%s' % (name, k, what)
            o.append('static Gfx %s[] = {\n%s};\n' % (sym, rows(gfx(name, ops), 1)))
            pair.append(sym)
        lists.append('    { %s, %s },\n' % tuple(pair))
    assert not any(n.pre for n in m.nodes[:drawing[0] + 1])
    o.append('static DObjPayloadTypeI %s_lists[] = {\n%s};\n' % (name, ''.join(lists)))
    vec = lambda v: '{ %s }' % ', '.join('%.6ff' % x for x in v)
    o.append('UnkEC64Arg3 %s_model[] = {\n%s    { 18, NULL, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },\n};\n' % (
        name, ''.join('    { %d, &%s_lists[%d], %s, %s, %s },\n' % (n.depth, name, k, vec(n.t), vec(n.r), vec(n.s))
                      for k, n in enumerate(m.nodes))))
    return ''.join(o)


def clip_c(name, clip, scripts, loop):
    """scripts: a list of commands (or None) a node."""
    o, ptrs = [], []
    for k, cmds in enumerate(scripts):
        if not cmds:
            ptrs.append('NULL')
            continue
        sym = '%s_%s_%d' % (name, clip, k)
        words = script_words(cmds)
        tail = ('u32 restart; void* script;', '0x%08X, &%s' % (RESTART << 25, sym)) if loop else ('u32 end;', '0x00000000')
        o.append('static struct { u32 w[%d]; %s } %s = { {\n%s}, %s };\n' % (
            len(words), tail[0], sym, rows(['0x%08X' % w for w in words], 10), tail[1]))
        ptrs.append('(AnimCmd*) &' + sym)
    o.append('AnimCmd* %s_%s[] = {\n%s};\n\n' % (name, clip, rows(ptrs, 3)))
    return ''.join(o)


def main():
    dex, name, out = int(sys.argv[1]), sys.argv[2], sys.argv[3]
    m = C.convert(C.stadium_model.load(dex))
    os.makedirs(out, exist_ok=True)
    open(os.path.join(out, 'model.inc.c'), 'w').write(model_c(m, name))
    text = ''
    for arg in sys.argv[4:]:
        a, clip = arg.split('=')
        text += clip_c(name, clip, m.clip(int(a)), m.s.anims[int(a)].loops())
    open(os.path.join(out, 'clips.inc.c'), 'w').write(text)


if __name__ == '__main__':
    main()
