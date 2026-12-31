// The added Pokemon's part of the save. The first, Krabby, has the 92 bytes that were left of its last flash page (as in this
// mod's first test ROMs); the others have the last places of the album, which is a page shorter for it.

#include "added/added.h"
#include "string.h"

#define SAVE (D_800C21B0_5F050)
#define NO_PHOTO -1
#define PLACE_RECORDS 11
#define OTHER_KIND 1e12f // farther than anything in a level, squared

typedef struct AddedPlace { // an album place
    /* 0x000 */ s32 unused;
    /* 0x004 */ s32 noPhoto; // PhotoData's unk_04: an empty place, to the original game too
    /* 0x008 */ AddedKeep records[PLACE_RECORDS];
} AddedPlace; // size = 0x3D0, a place has 0x3E0

extern UnkBigBoy* D_800C21B0_5F050;
extern s8 D_800AE4E4[]; // one for each species: its place, or -1
s32 func_800BF178_5C018(void);

static PhotoData sPhotos[ADDED_COUNT] = { { 0 } }; // every page can be up at once, in the gallery

s32 addedIndex(s32 pokemonID) {
    s32 i;

    for (i = 0; i < ADDED_COUNT; i++) {
        if (gAdded[i].pokemonID == pokemonID) {
            return i;
        }
    }
    return -1;
}

s32 addedSlot(s32 pokemonID) {
    s32 i = addedIndex(pokemonID);

    return i < 0 ? -1 : PHOTO_SLOTS + i;
}

// The report's place of a species, or of a special object: the game's own func_8009BB4C (app_render/47380.c) and ours
s32 addedPhotoSlot(s32 pokemonID) {
    if (pokemonID == PokemonID_603) {
        pokemonID = PokemonID_SHELLDER;
    }
    if (addedSlot(pokemonID) >= 0) {
        return addedSlot(pokemonID);
    }
    if (pokemonID > 0 && pokemonID <= POKEDEX_MAX) {
        return D_800AE4E4[pokemonID - 1];
    }
    switch (pokemonID) { // after the last species' slot, 62
        case PokemonID_1004:
            return 63;
        case PokemonID_1010:
            return 64;
        case PokemonID_KOFFING_SMOKE:
            return 65;
        case PokemonID_1022:
            return 66;
        case PokemonID_1018:
            return 67;
        case PokemonID_1035:
            return 68;
    }
    return -1;
}

static AddedPlace* placeOf(s32 i) {
    return (AddedPlace*) &SAVE->data.albumPhotos[ALBUM_ALL - 1 - (i - 1) / PLACE_RECORDS];
}

static AddedKeep* keepOf(s32 i) {
    return i == 0 ? (AddedKeep*) (SAVE + 1) : &placeOf(i)->records[(i - 1) % PLACE_RECORDS];
}

// never 0 or -1 over an empty or erased page: those must not pass for a photo
static s32 keepCheck(AddedKeep* keep) {
    s32 sum = 0x4B524142;
    s32* word;

    for (word = &keep->score; word < (s32*) (keep + 1); word++) {
        sum = sum * 31 + *word;
    }
    return sum;
}

static s32 isKept(s32 i) {
    return keepOf(i)->check == keepCheck(keepOf(i));
}

// the save writes back only its own size to memory, and the first record lies past it
static void keepSeal(s32 i, s32 broken) {
    AddedKeep* keep = keepOf(i);

    keep->check = keepCheck(keep) + broken;
    osWritebackDCache(keep, sizeof(AddedKeep));
}

// A photo in the album's last page moves to a free place before it; with none free it stays, out of sight, until an added
// Pokemon's photo needs its place. At boot and as a course starts: never while Oak stores photos, who has chosen places by then.
void addedMakeRoom(void) {
    s32 from;
    s32 to = 0;

    for (from = ALBUM_PLACES; from < ALBUM_ALL; from++) {
        if (SAVE->data.albumPhotos[from].photoData.unk_04.s32 == NO_PHOTO) {
            continue;
        }
        while (to < ALBUM_PLACES && SAVE->data.albumPhotos[to].photoData.unk_04.s32 != NO_PHOTO) {
            to++;
        }
        if (to < ALBUM_PLACES) {
            SAVE->data.albumPhotos[to] = SAVE->data.albumPhotos[from];
            bzero(&SAVE->data.albumPhotos[from], sizeof(AlbumPhotoData));
            SAVE->data.albumPhotos[from].photoData.unk_04.s32 = NO_PHOTO;
        }
    }
}

// The game's look at the save it has read (0: good)
s32 addedLoadSave(void) {
    s32 bad = func_800BF178_5C018();

    if (!bad) {
        addedMakeRoom();
    }
    return bad;
}

// The report's photo of a species: NULL if it has no page, unk_04 is -1 if the page is empty
PhotoData* photoSlot(s32 pokemonID) {
    s32 slot = addedPhotoSlot(pokemonID);
    s32 i = slot - PHOTO_SLOTS;
    s32* word;

    if (slot < 0) {
        return NULL;
    }
    if (i < 0) {
        return &SAVE->data.unk_180[slot];
    }
    for (word = (s32*) &sPhotos[i]; word < (s32*) &sPhotos[i + 1]; word++) {
        *word = NO_PHOTO;
    }
    if (isKept(i)) {
        memcpy(&sPhotos[i], keepOf(i)->view, sizeof(keepOf(i)->view) + sizeof(keepOf(i)->pokemons));
    }
    return &sPhotos[i];
}

// The photo's own Pokemon and one other: the nearest of its own kind, which the score counts (Oak works the old photo's score
// out again), or else the nearest of the rest. A special picture keeps what makes it special.
static void addedKeepPhoto(s32 i, PhotoData* photo) {
    AddedKeep* keep;
    PokemonPhotoData* subject = NULL;
    PokemonPhotoData* beside = NULL;
    PokemonPhotoData* one;
    f32 nearest = 0.0f;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 apart;

    if (i != 0 && placeOf(i)->noPhoto != NO_PHOTO) { // someone's photo from before the album was shortened
        bzero(placeOf(i), sizeof(AlbumPhotoData));
        placeOf(i)->noPhoto = NO_PHOTO;
    }
    keep = keepOf(i);
    memcpy(keep->view, photo, sizeof(keep->view));
    keep->score = 0;
    keep->pokemons[0].pokemonID = -1;
    keep->pokemons[1].pokemonID = -1;
    for (one = photo->pokemons; one != &photo->pokemons[12] && subject == NULL; one++) {
        if (one->pokemonID == gAdded[i].pokemonID) { // the first of its kind is the one in focus (makePhoto)
            subject = one;
        }
    }
    if (subject != NULL) {
        keep->pokemons[0] = *subject;
        for (one = photo->pokemons; one != &photo->pokemons[12]; one++) {
            if (one->pokemonID < 0 || one == subject) {
                continue;
            }
            dx = one->position.x - subject->position.x;
            dy = one->position.y - subject->position.y;
            dz = one->position.z - subject->position.z;
            apart = dx * dx + dy * dy + dz * dz;
            if (subject->specialID == SPECIAL_CUBONE && one->pokemonID == PokemonID_VILEPLUME) {
                apart = -1.0f; // what it watches, before the other Cubone
            } else if (one->pokemonID != subject->pokemonID) {
                apart += OTHER_KIND;
            }
            if (beside == NULL || apart < nearest) {
                beside = one;
                nearest = apart;
            }
        }
        if (beside != NULL) {
            keep->pokemons[1] = *beside;
        }
    }
    keepSeal(i, false);
}

void photoKeep(s32 pokemonID, PhotoData* photo) {
    s32 i = addedIndex(pokemonID);
    PhotoData* to;

    if (i >= 0) {
        addedKeepPhoto(i, photo);
        return;
    }
    to = photoSlot(pokemonID);
    if (to != NULL) {
        *to = *photo;
    }
}

void photoForget(s32 pokemonID) {
    s32 i = addedIndex(pokemonID);
    PhotoData* photo;

    if (i >= 0) {
        if (isKept(i)) {
            keepSeal(i, true);
        }
        return;
    }
    photo = photoSlot(pokemonID);
    if (photo != NULL) {
        photo->unk_04.s32 = NO_PHOTO;
    }
}

void addedForgetAll(void) {
    s32 i;

    for (i = 0; i < ADDED_COUNT; i++) {
        photoForget(gAdded[i].pokemonID);
    }
}

void photoSetScore(s32 pokemonID, s32 score) {
    s32 slot = addedPhotoSlot(pokemonID);

    if (slot >= PHOTO_SLOTS) {
        if (isKept(slot - PHOTO_SLOTS)) {
            keepOf(slot - PHOTO_SLOTS)->score = score;
            keepSeal(slot - PHOTO_SLOTS, false);
        }
    } else if (slot >= 0) {
        SAVE->data.unk_6C[slot] = score;
    }
}

s32 photoScore(s32 pokemonID) {
    s32 slot = addedPhotoSlot(pokemonID);

    if (slot >= PHOTO_SLOTS) {
        return isKept(slot - PHOTO_SLOTS) ? keepOf(slot - PHOTO_SLOTS)->score : 0;
    }
    return slot < 0 ? 0 : SAVE->data.unk_6C[slot];
}
