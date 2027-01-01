// Raichu in photos: how it is drawn again, and what each pose is worth (added/photos.h)
#include "raichu/raichu.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 raichu_model[];
extern AnimCmd* raichu_idle[];
extern AnimCmd* raichu_walk[];
extern AnimCmd* raichu_hurt[];
extern AnimCmd* raichu_faint[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 0.0f, raichu_idle, NULL },
    { 0.0f, raichu_walk, NULL },
    { 65.0f, raichu_hurt, NULL },  // "It stumbled."
    { 30.0f, raichu_faint, NULL }, // "Oh dear, it fainted."
};

PhotoClips raichuPhotoRows[] = { { PokemonID_RAICHU, sClips, COUNT(sClips) } };
PhotoModel raichuModelRows[] = { { PokemonID_RAICHU, RAICHU_SCALE, raichu_model, NULL, renderModelTypeIFogged } };
