// The part of Krabby that is always in memory, in the room of a day-and-night light function nothing in the game calls
// (4D400.c) - the report's photos are read in every level and in the lab, where his own segment is not loaded.

#include "krabby/krabby.h"
#include "krabby/photos.h"
#include "string.h"

#ifndef KRABBY_PHOTO_BUFFER
#define KRABBY_PHOTO_BUFFER ((PhotoData*) func_80003530) // in the room of an unused unpacker (sys/dma.c)
extern u8 func_80003530[];
#endif

#define KEEP ((KrabbyKeep*) (D_800C21B0_5F050 + 1))
#define NO_PHOTO -1

extern UnkBigBoy* D_800C21B0_5F050; // the save
s32 func_8009BB4C(s32 pkmnID);

static s32 keepCheck(KrabbyKeep* keep);

// The report's photo of a species: NULL if it has no page, unk_04 is -1 if the page is empty
PhotoData* photoSlot(s32 pokemonID) {
    s32 slot = func_8009BB4C(pokemonID);
    KrabbyKeep* keep = KEEP;
    PhotoData* photo = KRABBY_PHOTO_BUFFER;
    s32* word;

    if (slot < 0) {
        return NULL;
    }
    if (slot != KRABBY_SLOT) {
        return &D_800C21B0_5F050->data.unk_180[slot];
    }
    if (keep->check != keepCheck(keep)) {
        photo->unk_04.s32 = NO_PHOTO;
        return photo;
    }
    for (word = (s32*) photo; word < (s32*) (photo + 1); word++) {
        *word = -1;
    }
    memcpy(photo, keep->view, sizeof(keep->view) + sizeof(keep->pokemons));
    return photo;
}

// never 0 or -1 over an empty or erased page: those must not pass for a photo
static s32 keepCheck(KrabbyKeep* keep) {
    s32 sum = 0x4B524142;
    s32* word;

    for (word = &keep->score; word < (s32*) (keep + 1); word++) {
        sum = sum * 31 + *word;
    }
    return sum;
}

// the save writes back only its own size to memory, and this lies past it
static void keepSeal(KrabbyKeep* keep, s32 broken) {
    keep->check = keepCheck(keep) + broken;
    osWritebackDCache(keep, sizeof(KrabbyKeep));
}

void krabbyKeepPhoto(PhotoData* photo) {
    KrabbyKeep* keep = KEEP;
    PokemonPhotoData* to = keep->pokemons;
    PokemonPhotoData* from;
    s32 others;

    memcpy(keep->view, photo, sizeof(keep->view));
    keep->pokemons[1].pokemonID = -1;
    for (others = false; others != 2; others++) {
        for (from = photo->pokemons; from != &photo->pokemons[12]; from++) {
            if (from->pokemonID >= 0 && (from->pokemonID != PokemonID_KRABBY) == others && to != &keep->pokemons[2]) {
                *to++ = *from;
            }
        }
    }
    keepSeal(keep, false);
}

void krabbyForget(void) {
    keepSeal(KEEP, true);
}

void photoSetScore(s32 pokemonID, s32 score) {
    s32 slot = func_8009BB4C(pokemonID);

    if (slot == KRABBY_SLOT) {
        KEEP->score = score;
        keepSeal(KEEP, false);
    } else if (slot >= 0) {
        D_800C21B0_5F050->data.unk_6C[slot] = score;
    }
}

s32 photoScore(s32 pokemonID) {
    s32 slot = func_8009BB4C(pokemonID);

    if (slot == KRABBY_SLOT) {
        return KEEP->check == keepCheck(KEEP) ? KEEP->score : 0;
    }
    return slot < 0 ? 0 : D_800C21B0_5F050->data.unk_6C[slot];
}

