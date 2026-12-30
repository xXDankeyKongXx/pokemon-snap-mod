// Krabby and his heap in photos: how they are drawn again, and what each pose is worth (photos.h)
#include "common.h"
#include "krabby/krabby.h"
#include "krabby/photos.h"

#define COUNT(clips) (sizeof(clips) / sizeof((clips)[0]))
#define MODEL_ROWS 83 // D_800ADBEC's, without the 0 that ends it
#define SPECIES 63    // D_800AE744's, one for each species' slot

extern PhotoClips D_800AD4B8[PHOTO_CLIP_ROWS];
extern PhotoModel D_800ADBEC[];
extern s16 D_800AE744[];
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

PhotoClips krabbyOwnClips[2] = {
    { PokemonID_KRABBY, sKrabbyClips, COUNT(sKrabbyClips) },
    { MOUND_ID, sMoundClips, COUNT(sMoundClips) },
};
static PhotoModel sOwnModels[] = {
    { PokemonID_KRABBY, 3.2f, krabby_model, NULL, renderModelTypeIFogged },
    { MOUND_ID, 1.0f, mound_model, NULL, renderModelTypeIFogged },
    { 0, 0.0f, NULL, NULL, NULL },
};

PhotoClips krabbyPhotoClips[PHOTO_CLIP_ROWS + 2] = { { 0, NULL, 0 } };
PhotoModel krabbyPhotoModels[MODEL_ROWS + COUNT(sOwnModels)] = { { 0, 0.0f, NULL, NULL, NULL } };
s16 krabbyPoseTypes[KRABBY_SLOT + 1] = { 0 };
s32 krabbyReportList[POKEDEX_MAX + 1] = { 0 };
PhotoData* krabbyGalleryList[PHOTO_SLOTS + 2] = { NULL };

// The game's own tables, which have no room, with ours after them
void krabbyPhotosLoaded(void) {
    memcpy(krabbyPhotoClips, D_800AD4B8, sizeof(PhotoClips) * PHOTO_CLIP_ROWS);
    memcpy(&krabbyPhotoClips[PHOTO_CLIP_ROWS], krabbyOwnClips, sizeof(krabbyOwnClips));
    memcpy(krabbyPhotoModels, D_800ADBEC, sizeof(PhotoModel) * MODEL_ROWS);
    memcpy(&krabbyPhotoModels[MODEL_ROWS], sOwnModels, sizeof(sOwnModels));
    memcpy(krabbyPoseTypes, D_800AE744, sizeof(s16) * SPECIES);
    krabbyPoseTypes[KRABBY_SLOT] = 1; // best from the front
}
