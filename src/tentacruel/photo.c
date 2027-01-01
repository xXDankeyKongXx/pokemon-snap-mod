// Tentacruel and its whirlpool in photos: how they are drawn again, and what each pose is worth (added/photos.h)
#include "tentacruel/tentacruel.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 tentacruel_model[];
extern AnimCmd* tentacruel_idle[];
extern AnimCmd* tentacruel_spread[];
extern AnimCmd* tentacruel_hurt[];
extern AnimCmd* tentacruel_faint[];
extern UnkEC64Arg3 whirlpool_model[];
extern AnimCmd* whirlpool_spin[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 0.0f, tentacruel_idle, NULL },
    { 2.0f, tentacruel_spread, NULL }, // "Oh! This is a fighting pose."
    { 65.0f, tentacruel_hurt, NULL },  // "It stumbled."
    { 30.0f, tentacruel_faint, NULL }, // "Oh dear, it fainted."
};
static PhotoClip sWhirlpoolClips[] = { { 0.0f, whirlpool_spin, NULL } };

PhotoClips tentacruelPhotoRows[] = {
    { PokemonID_TENTACRUEL, sClips, COUNT(sClips) },
    { WHIRLPOOL_ID, sWhirlpoolClips, COUNT(sWhirlpoolClips) },
};
PhotoModel tentacruelModelRows[] = {
    { PokemonID_TENTACRUEL, TENTACRUEL_SCALE, tentacruel_model, NULL, renderModelTypeIFogged },
    { WHIRLPOOL_ID, 1.0f, whirlpool_model, NULL, renderModelTypeIFogged },
};
