// Abra in photos: how it is drawn again, and what each pose is worth (added/photos.h)
#include "abra/abra.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 abra_model[];
extern AnimCmd* abra_idle[];
extern AnimCmd* abra_look[];
extern AnimCmd* abra_hurt[];
extern AnimCmd* abra_faint[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 4.0f, abra_idle, NULL }, // "This is a relaxed pose."
    { 0.0f, abra_look, NULL },
    { 65.0f, abra_hurt, NULL },  // "It stumbled."
    { 30.0f, abra_faint, NULL }, // "Oh dear, it fainted."
};

PhotoClips abraPhotoRows[] = { { PokemonID_ABRA, sClips, COUNT(sClips) } };
PhotoModel abraModelRows[] = { { PokemonID_ABRA, ABRA_SCALE, abra_model, NULL, renderModelTypeIFogged } };
