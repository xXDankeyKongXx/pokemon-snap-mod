// Spearow in photos: how it is drawn again, and what each pose is worth (added/photos.h)
#include "spearow/spearow.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 spearow_model[];
extern AnimCmd* spearow_fly[];
extern AnimCmd* spearow_off[];
extern AnimCmd* spearow_hurt[];
extern AnimCmd* spearow_faint[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 0.0f, spearow_fly, NULL },
    { 0.0f, spearow_off, NULL },
    { 65.0f, spearow_hurt, NULL },  // "It stumbled."
    { 30.0f, spearow_faint, NULL }, // "Oh dear, it fainted."
};

PhotoClips spearowPhotoRows[] = { { PokemonID_SPEAROW, sClips, COUNT(sClips) } };
PhotoModel spearowModelRows[] = { { PokemonID_SPEAROW, SPEAROW_SCALE, spearow_model, NULL, renderModelTypeIFogged } };
