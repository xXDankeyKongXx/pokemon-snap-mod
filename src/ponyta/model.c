// Ponyta's model, from Pokemon Stadium (tools/stadium_import/ponyta_files.py), and its fire
#include "assets/ponyta/model.inc.c"
#include "assets/ponyta/fire.inc.c"

extern s32 gtlDrawnFrameCounter;

static Gfx sLoadFire[PONYTA_FIRE_FRAMES][8] = {
    { PONYTA_LOAD_FIRE(sFire0), gsSPEndDisplayList() }, { PONYTA_LOAD_FIRE(sFire1), gsSPEndDisplayList() },
    { PONYTA_LOAD_FIRE(sFire2), gsSPEndDisplayList() }, { PONYTA_LOAD_FIRE(sFire3), gsSPEndDisplayList() },
    { PONYTA_LOAD_FIRE(sFire4), gsSPEndDisplayList() }, { PONYTA_LOAD_FIRE(sFire5), gsSPEndDisplayList() },
    { PONYTA_LOAD_FIRE(sFire6), gsSPEndDisplayList() }, { PONYTA_LOAD_FIRE(sFire7), gsSPEndDisplayList() },
};

// Every flame draws this; it is the only part that changes. A photo shows it as it was left.
Gfx ponyta_fire[] = {
    gsSPDisplayList(sLoadFire[0]),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, 63 << 2, 31 << 2),
    gsSPEndDisplayList(),
};

// As Stadium's (its func_81002830): another picture each frame, and the fire streams from root to tip, 1.25 texels a frame
void ponytaFlames(GObj* obj) {
    s32 t = gtlDrawnFrameCounter;
    s32 along = (-5 * t) & 0xFF; // quarter texels; the picture repeats every 64 texels

    ponyta_fire[0].words.w1 = (u32) sLoadFire[t & (PONYTA_FIRE_FRAMES - 1)];
    ponyta_fire[1].words.w0 = _SHIFTL(G_SETTILESIZE, 24, 8) | _SHIFTL(along, 12, 12);
    ponyta_fire[1].words.w1 = _SHIFTL(G_TX_RENDERTILE, 24, 3) | _SHIFTL(along + (63 << 2), 12, 12) | (31 << 2);
    osWritebackDCache(ponyta_fire, sizeof(ponyta_fire));
}
