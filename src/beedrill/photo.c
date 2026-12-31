// Beedrill in photos: how it is drawn again, and what each pose is worth (added/photos.h)
#include "beedrill/beedrill.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 beedrill_model[];
extern AnimCmd* beedrill_fly[];
extern AnimCmd* beedrill_hurt[];
extern AnimCmd* beedrill_faint[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 0.0f, beedrill_fly, NULL },
    { 55.0f, beedrill_hurt, NULL },  // "It's dizzy."
    { 30.0f, beedrill_faint, NULL }, // "Oh dear, it fainted."
};

PhotoClips beedrillPhotoRows[] = { { PokemonID_BEEDRILL, sClips, COUNT(sClips) } };
PhotoModel beedrillModelRows[] = { { PokemonID_BEEDRILL, BEEDRILL_SCALE, beedrill_model, NULL, renderModelTypeIFogged } };
