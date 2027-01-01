#ifndef ADDED_PHOTOS_H
#define ADDED_PHOTOS_H

// The added Pokemon in photos: the report's page, the picture drawn again from its photo, and the score.

#include "common.h"
#include "more_funcs/more_funcs.h"
#include "added/album.h"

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

#define PHOTO_CLIP_ROWS 67  // D_800AD4B8's
#define PHOTO_SLOTS 69      // the save's: 63 species and 6 PKMN Signs. The added Pokemon's follow
#define REPORT_SPECIES 63   // the original report's
#define MOUND_ID 152        // the first number past the Pokedex
#define WHIRLPOOL_ID 153    // Tentacruel's
#define LAST_PHOTO_ID WHIRLPOOL_ID
#define MAX_ADDED_ROWS 16   // clip and model rows of the added Pokemon


// The report's photo of an added Pokemon: the camera, the Pokemon itself and one more; not the items and the smoke
typedef struct AddedKeep {
    /* 0x00 */ s32 check;
    /* 0x04 */ s32 score;
    /* 0x08 */ s32 view[8]; // the photo's first 0x20 bytes
    /* 0x28 */ PokemonPhotoData pokemons[2];
} AddedKeep; // size = 0x58

// save.c
s32 addedLoadSave(void);
void addedMakeRoom(void);
PhotoData* photoSlot(s32 pokemonID);
void photoKeep(s32 pokemonID, PhotoData* photo);
void photoForget(s32 pokemonID);
void addedForgetAll(void);
void photoSetScore(s32 pokemonID, s32 score);
s32 photoScore(s32 pokemonID);

// photos.c
void addedPhotosStart(void);
void addedListReport(void);
s32 addedListGallery(void);
PhotoClips* photoClips(u32 pokemonID, PhotoClips* rows, s32 count);
extern s32 addedNumClipRows;
extern PhotoClips addedPhotoClips[];
extern PhotoModel addedPhotoModels[];
extern s16 addedPoseTypes[];
extern s32 addedReportList[];
extern u8 addedMarks[]; // a bit for each slot (camera_check)
#define ADDED_MARK_BYTES 7 // past the original's 9: 128 slots
extern PhotoData* addedGalleryList[];


// Oak's special pictures: his own 12, then ours
#define SPECIAL_CUBONE 13
#define SPECIAL_PIDGEOTTO 14
#define NUM_SPECIALS 15
struct ScoreData;
void addedScoreDone(struct ScoreData* score);
struct UIElement;
void addedSpecialWow(struct UIElement* text, s32 specialID, char* wow);
void addedSpecialWhat(struct UIElement* text, s32 specialID, char* end);
extern char* addedSpecialNames[NUM_SPECIALS];

#endif
