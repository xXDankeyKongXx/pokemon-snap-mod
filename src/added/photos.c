// The added Pokemon in photos: the game's own tables, which have no room, copied with ours after them

#include "added/added.h"
#include "cubone/cubone.h"
#include "photo_check/photo_check.h"

#define MODEL_ROWS 83 // D_800ADBEC's, without the 0 that ends it

extern PhotoClips D_800AD4B8[PHOTO_CLIP_ROWS];
extern PhotoModel D_800ADBEC[];
extern s16 D_800AE744[]; // one for each species' slot

s32 addedNumClipRows = 0;
PhotoClips addedPhotoClips[PHOTO_CLIP_ROWS + MAX_ADDED_ROWS] = { { 0, NULL, 0 } };
PhotoModel addedPhotoModels[MODEL_ROWS + MAX_ADDED_ROWS + 1] = { { 0, 0.0f, NULL, NULL, NULL } };
s16 addedPoseTypes[PHOTO_SLOTS + ADDED_COUNT] = { 0 };
s32 addedReportList[POKEDEX_MAX + 1] = { 0 };
PhotoData* addedGalleryList[PHOTO_SLOTS + ADDED_COUNT + 1] = { NULL };
u8 addedMarks[9 + ADDED_MARK_BYTES] = { 0 };

void addedPhotosStart(void) {
    PhotoClips* clips = &addedPhotoClips[PHOTO_CLIP_ROWS];
    PhotoModel* models = &addedPhotoModels[MODEL_ROWS];
    s32 i;
    s32 j;

    memcpy(addedPhotoClips, D_800AD4B8, sizeof(PhotoClips) * PHOTO_CLIP_ROWS);
    memcpy(addedPhotoModels, D_800ADBEC, sizeof(PhotoModel) * MODEL_ROWS);
    memcpy(addedPoseTypes, D_800AE744, sizeof(s16) * REPORT_SPECIES);
    for (i = 0; i < ADDED_COUNT; i++) {
        for (j = 0; j < gAdded[i].numClips; j++) {
            *clips++ = gAdded[i].clips[j];
        }
        for (j = 0; j < gAdded[i].numModels; j++) {
            *models++ = gAdded[i].models[j];
        }
        addedPoseTypes[PHOTO_SLOTS + i] = gAdded[i].poseType;
    }
    addedNumClipRows = clips - addedPhotoClips;
}

// photo_check's SpecialPokemonNames, with ours
char* addedSpecialNames[NUM_SPECIALS] = {
    NULL,
    "Surfing PIKACHU",
    "PIKACHU on a Ball",
    "Balloon PIKACHU",
    "Speed PIKACHU",
    "PIKACHU on a Stump",
    "Flying PIKACHU",
    "Gust-using PIDGEY",
    "JIGGLYPUFF on Stage",
    "GRAVELER's Group Dance",
    "The Rare Pokεmon MEW",
    "Fighting MAGMAR",
    "JIGGLYPUFF TRIO on Stage",
    "CUBONE watching a dance",
};

// The end of every photo's scoring (app_render/score.c)
void addedScoreDone(struct ScoreData* score) {
    cuboneScore(score);
}

// A species' row of clips
PhotoClips* photoClips(u32 pokemonID, PhotoClips* rows, s32 count) {
    if (rows == D_800AD4B8) {
        rows = addedPhotoClips;
        count = addedNumClipRows;
    }
    while (count-- > 0) {
        if (rows->pokemonID == pokemonID) {
            return rows;
        }
        rows++;
    }
    return NULL;
}

// The lists are filled again at every visit. They stay in memory between scenes, unlike the game's own, so what an earlier
// save left in them has to go: the report draws every place that is not 0.
void addedListReport(void) {
    s32 count = 0;
    s32 i;

    bzero(addedReportList, sizeof(addedReportList));
    for (i = 1; i <= POKEDEX_MAX; i++) {
        if (func_800BF3D4_5C274(i)) {
            addedReportList[count++] = i;
        }
    }
}

s32 addedListGallery(void) {
    PhotoData* photo;
    s32 count = 0;
    s32 i;

    bzero(addedGalleryList, sizeof(addedGalleryList));
    for (i = PokemonID_BULBASAUR; i <= PokemonID_1035; i++) {
        if (i > POKEDEX_MAX && i < PokemonID_1004) {
            continue;
        }
        photo = func_800BF710_5C5B0(i);
        if (photo != NULL) {
            addedGalleryList[count++] = photo;
        }
    }
    return count;
}
