// Krabby and his heap in photos: how they are drawn again, and what each pose is worth (added/photos.h)
#include "krabby/krabby.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))

void renderModelTypeIFogged(GObj* obj);

extern UnkEC64Arg3 krabby_model[];
extern AnimCmd* krabby_idle[];
extern AnimCmd* krabby_claws[];
extern AnimCmd* krabby_faint[];
extern AnimCmd* krabby_hurt[];
extern AnimCmd* krabby_walk_left[];
extern AnimCmd* krabby_walk_right[];
extern AnimCmd* krabby_dig[];
extern UnkEC64Arg3 mound_model[];
extern AnimCmd* mound_quake[];
extern AnimCmd* mound_burst[];

// The numbers are Oak's own poses (score_PoseBonuses, PhotoComments); 0: scored by which way he faces
static PhotoClip sKrabbyClips[] = {
    { 0.0f, krabby_idle, NULL },
    { 2.0f, krabby_claws, NULL },   // 1300, "Oh! This is a fighting pose."
    { 30.0f, krabby_faint, NULL },  // 800, "Oh dear, it fainted."
    { 65.0f, krabby_hurt, NULL },   // 800, "It stumbled."
    { 0.0f, krabby_walk_left, NULL },
    { 0.0f, krabby_walk_right, NULL },
    { 158.0f, krabby_dig, NULL },   // 1000, "It's about to pop up."
};
static PhotoClip sMoundClips[] = {
    { 0.0f, mound_quake, NULL },
    { 0.0f, mound_burst, NULL },
};

PhotoClips krabbyPhotoRows[] = {
    { PokemonID_KRABBY, sKrabbyClips, COUNT(sKrabbyClips) },
    { MOUND_ID, sMoundClips, COUNT(sMoundClips) },
};
PhotoModel krabbyModelRows[] = {
    { PokemonID_KRABBY, 3.2f, krabby_model, NULL, renderModelTypeIFogged },
    { MOUND_ID, 1.0f, mound_model, NULL, renderModelTypeIFogged },
};
