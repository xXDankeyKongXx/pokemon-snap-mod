#ifndef ADDED_H
#define ADDED_H

// The Pokemon this mod adds. All of them - code, models, clips, what the photo screens need - are one segment in the
// Expansion Pak's memory (0x80400000), which the game itself never uses: it is loaded once, at boot (sys/dma.c), and stays.
// Nothing of the original game may move (tools/check_moves.py), because its unsplit data points into itself by address.

#include "added/photos.h"

extern u8 added_ROM_START[];
extern u8 added_ROM_END[];
extern u8 added_VRAM[];
extern u8 added_VRAM_END[];
extern u8 added_BSS_END[];

// The order is the save's: only ever add at the end
enum { ADDED_KRABBY, ADDED_PONYTA, ADDED_CUBONE, ADDED_ABRA, ADDED_BEEDRILL, ADDED_VENONAT, ADDED_TENTACRUEL, ADDED_PIDGEOTTO, ADDED_RAICHU, ADDED_SPEAROW, ADDED_COUNT };

typedef struct AddedPokemon {
    /* 0x00 */ s32 pokemonID;
    /* 0x04 */ s32 poseType; // which way it is best seen: D_800AE744's
    /* 0x08 */ PhotoClips* clips;
    /* 0x0C */ s32 numClips;
    /* 0x10 */ PhotoModel* models;
    /* 0x14 */ s32 numModels;
} AddedPokemon;

extern AddedPokemon gAdded[ADDED_COUNT];

void addedLoad(s32 reverb); // sys/dma.c: in the main segment
void addedStart(void);

s32 addedIndex(s32 pokemonID);
s32 addedSlot(s32 pokemonID);
s32 addedPhotoSlot(s32 pokemonID);

#endif
