#include "common.h"

Lights1 D_800AEBD0 = gdSPDefLights1(100, 100, 100, 180, 180, 180, 30, 30, 30);
Lights1 D_800AEBE8_5A598 = gdSPDefLights1(0, 0, 0, 0, 0, 0, 30, 30, 30);
s32 D_800AEC00_5A5B0[] = { 1500, 2000 };
s32 D_800AEC08 = 200;
s32 D_800AEC0C = 200;
s32 D_800AEC10 = 200;
s32 D_800AEC14_5A5C4 = 0;

Gfx D_800AEC18[] = {
    gsDPPipeSync(),
    gsSPSetGeometryMode(G_LIGHTING),
    gsSPSetLights1(D_800AEBD0),
    gsDPSetColorDither(G_CD_MAGICSQ),
    gsDPSetAlphaDither(G_AD_PATTERN),
    gsSPEndDisplayList(),
    gsDPNoOp(),
};

void func_800A1A50(Gfx** gfx) {
    gSPDisplayList((*gfx)++, D_800AEC18);
}

#include "krabby/resident.inc.c"

const u32 krabbyUnused[8] = { 0 }; // the replaced function's constants were here

GLOBAL_ASM(
glabel krabbyPad_func_800A1E44
    .space 28
)

void func_800A1E44(s32* arg0, s32* arg1, s32* arg2) {
    *arg0 = D_800AEC08;
    *arg1 = D_800AEC0C;
    *arg2 = D_800AEC10;
}

void func_800A1E6C(Vec3f* arg0) {
    D_800AEBD0.l[0].l.dir[0] = arg0->x * 127.0f;
    D_800AEBD0.l[0].l.dir[1] = arg0->y * 127.0f;
    D_800AEBD0.l[0].l.dir[2] = arg0->z * 127.0f;
}
