// Ponyta in photos: how it is drawn again, and what each pose is worth (added/photos.h)
#include "ponyta/ponyta.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 ponyta_model[];
extern AnimCmd* ponyta_idle[];
extern AnimCmd* ponyta_buck[];
extern AnimCmd* ponyta_hurt[];
extern AnimCmd* ponyta_rear[];
extern AnimCmd* ponyta_run[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way it faces
static PhotoClip sClips[] = {
    { 0.0f, ponyta_idle, NULL },
    { 2.0f, ponyta_buck, NULL },  // "Oh! This is a fighting pose."
    { 65.0f, ponyta_hurt, NULL }, // "It stumbled."
    { 5.0f, ponyta_rear, NULL },  // as Rapidash's own
    { 0.0f, ponyta_run, NULL },
};

PhotoClips ponytaPhotoRows[] = { { PokemonID_PONYTA, sClips, COUNT(sClips) } };
PhotoModel ponytaModelRows[] = { { PokemonID_PONYTA, PONYTA_SCALE, ponyta_model, NULL, renderModelTypeIFogged } };
