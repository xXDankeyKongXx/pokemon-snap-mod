#ifndef KRABBY_PHOTOS_H
#define KRABBY_PHOTOS_H

// Krabby in photos: the report's page, the picture drawn again from its photo, and the score.

#include "common.h"
#include "more_funcs/more_funcs.h"

typedef struct PhotoModel { // a row of D_800ADBEC
    /* 0x00 */ u32 pokemonID;
    /* 0x04 */ f32 scale;
    /* 0x08 */ UnkEC64Arg3* model;
    /* 0x0C */ Texture*** textures;
    /* 0x10 */ void (*render)(GObj*);
} PhotoModel;

typedef struct PhotoClip {
    /* 0x00 */ f32 poseID;
    /* 0x04 */ AnimCmd** modelAnims;
    /* 0x08 */ AnimCmd*** matAnims;
} PhotoClip;

typedef struct PhotoClips { // a row of D_800AD4B8
    /* 0x00 */ u32 pokemonID;
    /* 0x04 */ PhotoClip* clips;
    /* 0x08 */ s32 count;
} PhotoClips;

#define PHOTO_CLIP_ROWS 67 // D_800AD4B8's
#define PHOTO_SLOTS 69     // the save's: 63 species and 6 PKMN Signs
#define KRABBY_SLOT 69
#define MOUND_ID 152       // the first number past the Pokedex

// The report's photo of Krabby. The save has no slot for him, but its last flash page has 92 bytes to spare, which the
// game already loads and writes. So he keeps the camera and himself with one more Pokemon; not the items and the smoke.
typedef struct KrabbyKeep {
    /* 0x00 */ s32 check;
    /* 0x04 */ s32 score;
    /* 0x08 */ s32 view[8]; // the photo's first 0x20 bytes
    /* 0x28 */ PokemonPhotoData pokemons[2];
} KrabbyKeep; // size = 0x58

// always in memory (resident.inc.c)
#define photoSlot func_800A1A74 // the name of the function it replaces
PhotoData* photoSlot(s32 pokemonID);
void krabbyKeepPhoto(PhotoData* photo);
void krabbyForget(void);
void photoSetScore(s32 pokemonID, s32 score);
s32 photoScore(s32 pokemonID);
PhotoClips* photoClips(u32 pokemonID, PhotoClips* rows, s32 count);
void photoViewerStart(s32 bank, s32* sprites);
void photoHeap(SceneSetup* setup);

// in Krabby's segment (photos.c), loaded on the Beach and wherever photos are shown
void krabbyPhotosLoaded(void);
extern PhotoClips krabbyOwnClips[2];
extern PhotoModel krabbyPhotoModels[];
extern PhotoClips krabbyPhotoClips[PHOTO_CLIP_ROWS + 2];
extern s16 krabbyPoseTypes[KRABBY_SLOT + 1];
extern s32 krabbyReportList[POKEDEX_MAX + 1];
extern PhotoData* krabbyGalleryList[PHOTO_SLOTS + 2];

#endif
