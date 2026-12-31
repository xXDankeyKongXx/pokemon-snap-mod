// Venonat in photos: how it is drawn again, and what each pose is worth (added/photos.h)
#include "venonat/venonat.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 venonat_model[];
extern AnimCmd* venonat_idle[];
extern AnimCmd* venonat_hop[];
extern AnimCmd* venonat_flip[];
extern AnimCmd* venonat_hurt[];
extern AnimCmd* venonat_faint[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 0.0f, venonat_idle, NULL },
    { 0.0f, venonat_hop, NULL },
    { 34.0f, venonat_flip, NULL }, // "It sure is happy!"
    { 65.0f, venonat_hurt, NULL }, // "It stumbled."
    { 30.0f, venonat_faint, NULL }, // "Oh dear, it fainted."
};

PhotoClips venonatPhotoRows[] = { { PokemonID_VENONAT, sClips, COUNT(sClips) } };
PhotoModel venonatModelRows[] = { { PokemonID_VENONAT, VENONAT_SCALE, venonat_model, NULL, renderModelTypeIFogged } };
