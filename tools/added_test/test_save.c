// The added Pokemon's part of the save, on this computer (run.sh)
#include "added/added.h"
extern int printf(const char*, ...);
static long long sSave[0x1F400 / 8];
UnkBigBoy* D_800C21B0_5F050 = (UnkBigBoy*) sSave;
AddedPokemon gAdded[ADDED_COUNT] = { { PokemonID_KRABBY }, { PokemonID_PONYTA } };
static int sLow, sHigh, sLoads;
void osWritebackDCache(void* a, s32 n) { sLow = (u8*) a - (u8*) sSave; sHigh = sLow + n; }
void* memcpy(void* a, const void* b, unsigned n) { char* x = a; const char* y = b; while (n--) *x++ = *y++; return a; }
void bzero(void* a, int n) { char* x = a; while (n--) *x++ = 0; }
s32 func_800BF178_5C018(void) { return sLoads; }
s8 D_800AE4E4[POKEDEX_MAX]; // filled in main: species 1 at 0, the rest nowhere
#include "added/save.c"

static int sBad;
#define CHECK(x) if (!(x)) { sBad++; printf("FAILED line %d: %s\n", __LINE__, #x); }
#define ALBUM(i) (D_800C21B0_5F050->data.albumPhotos[i])
#define KRABBY PokemonID_KRABBY
#define PONYTA PokemonID_PONYTA

static PhotoData shot;

static void emptySave(void) {
    s32 i;
    for (i = 0; i < 0x1F400 / 4; i++) ((s32*) sSave)[i] = 0;
    for (i = 0; i < ALBUM_ALL; i++) ALBUM(i).photoData.unk_04.s32 = -1;
}

static void one(s32 id, s32 score) { // everything a photo of one of ours goes through
    s32 i;
    shot.levelID = SCENE_BEACH; shot.unk_04.f32 = 33.0f; shot.unk_08.x = 12.5f; shot.unk_14.z = -7.0f;
    for (i = 0; i < 12; i++) shot.pokemons[i].pokemonID = -1;
    shot.pokemons[0].pokemonID = PokemonID_PIDGEY;
    shot.pokemons[1].pokemonID = id; shot.pokemons[1].unk_00_13 = 5; shot.pokemons[1].yaw = 1.5f;
    CHECK(photoSlot(id)->unk_04.s32 == -1 && photoScore(id) == 0);
    sLow = sHigh = 0;
    photoKeep(id, &shot);
    CHECK(sHigh - sLow >= sizeof(AddedKeep) && sLow >= 0x10A20 + 54 * 0x3E0); // or the save's own check of what it wrote fails
    photoSetScore(id, score);
    CHECK(photoScore(id) == score);
    CHECK(photoSlot(id)->levelID == SCENE_BEACH && photoSlot(id)->unk_04.f32 == 33.0f);
    CHECK(photoSlot(id)->unk_08.x == 12.5f && photoSlot(id)->unk_14.z == -7.0f);
    CHECK(photoSlot(id)->pokemons[0].pokemonID == id && photoSlot(id)->pokemons[0].unk_00_13 == 5 && photoSlot(id)->pokemons[0].yaw == 1.5f);
    CHECK(photoSlot(id)->pokemons[1].pokemonID == PokemonID_PIDGEY && photoSlot(id)->pokemons[2].pokemonID == -1);
    CHECK(photoSlot(id)->items[0].itemType == -1 && photoSlot(id)->items[5].itemType == -1);
}

int main(void) {
    memset(D_800AE4E4, -1, sizeof(D_800AE4E4));
    D_800AE4E4[0] = 0;
    s32 i, *page = (s32*) ((u8*) sSave + sizeof(UnkBigBoy)), *place;
    CHECK(sizeof(UnkBigBoy) == 0x1F2A4 && sizeof(UnkBigBoy) + sizeof(AddedKeep) <= 0x1F300 && sizeof(ALBUM(0)) == 0x3E0);
    CHECK(addedIndex(KRABBY) == 0 && addedIndex(PONYTA) == 1 && addedIndex(1) == -1 && addedSlot(PONYTA) == 70 && addedSlot(1) == -1);
    emptySave();
    CHECK(photoSlot(1) == &D_800C21B0_5F050->data.unk_180[0]);
    CHECK(photoSlot(PokemonID_1035) == &D_800C21B0_5F050->data.unk_180[68]);
    CHECK(photoSlot(2) == NULL);
    one(KRABBY, 4321);
    CHECK(page[0] != 0); // where the first test ROMs kept him: those saves still work
    CHECK(photoSlot(PONYTA)->unk_04.s32 == -1);
    one(PONYTA, 1234);
    CHECK(photoScore(KRABBY) == 4321 && photoSlot(KRABBY)->pokemons[0].pokemonID == KRABBY); // both at once
    CHECK(photoSlot(KRABBY) != photoSlot(PONYTA) && photoSlot(PONYTA)->pokemons[0].pokemonID == PONYTA);
    for (i = 0; i < ALBUM_ALL; i++) CHECK(ALBUM(i).photoData.unk_04.s32 == -1); // empty places to the original game
    for (i = 0; i < 0x3E0 / 4 * 59; i++) if (((s32*) &ALBUM(0))[i] != 0 && ((s32*) &ALBUM(0))[i] != -1) CHECK(!"only the last place");
    for (i = 23; i < 40; i++) CHECK(page[i] == 0); // nothing past the page

    // the one beside it is kept with it: another Ponyta before any other kind (the score counts them), else the nearest
    for (i = 0; i < 12; i++) shot.pokemons[i].pokemonID = -1;
    shot.pokemons[0].pokemonID = PONYTA; shot.pokemons[0].position.x = 1000.0f; shot.pokemons[0].position.z = 2000.0f;
    shot.pokemons[1].pokemonID = PONYTA; shot.pokemons[1].position.x = 4000.0f; shot.pokemons[1].position.z = 2000.0f;
    shot.pokemons[2].pokemonID = PokemonID_VULPIX; shot.pokemons[2].position.x = 1000.0f; shot.pokemons[2].position.z = -900.0f;
    shot.pokemons[3].pokemonID = PokemonID_RAPIDASH; shot.pokemons[3].position.x = 1120.0f; shot.pokemons[3].position.z = 2000.0f;
    photoKeep(PONYTA, &shot);
    CHECK(photoSlot(PONYTA)->pokemons[0].pokemonID == PONYTA && photoSlot(PONYTA)->pokemons[0].position.x == 1000.0f);
    CHECK(photoSlot(PONYTA)->pokemons[1].pokemonID == PONYTA && photoSlot(PONYTA)->pokemons[1].position.x == 4000.0f);
    shot.pokemons[1].pokemonID = PokemonID_CHARMANDER;
    photoKeep(PONYTA, &shot);
    CHECK(photoSlot(PONYTA)->pokemons[1].pokemonID == PokemonID_RAPIDASH && photoSlot(PONYTA)->pokemons[2].pokemonID == -1);
    for (i = 1; i < 4; i++) shot.pokemons[i].pokemonID = -1; // alone
    photoKeep(PONYTA, &shot);
    CHECK(photoSlot(PONYTA)->pokemons[0].pokemonID == PONYTA && photoSlot(PONYTA)->pokemons[1].pokemonID == -1);
    shot.pokemons[0].pokemonID = PokemonID_PIDGEY;

    photoForget(PONYTA);
    CHECK(photoSlot(PONYTA)->unk_04.s32 == -1 && photoScore(PONYTA) == 0 && photoScore(KRABBY) == 4321);
    page[7] ^= 4; // damage
    CHECK(photoSlot(KRABBY)->unk_04.s32 == -1);
    page[7] ^= 4;
    CHECK(photoSlot(KRABBY)->unk_04.s32 != -1);
    addedForgetAll();
    CHECK(photoSlot(KRABBY)->unk_04.s32 == -1 && photoScore(KRABBY) == 0);
    photoSetScore(1, 55); CHECK(photoScore(1) == 55 && D_800C21B0_5F050->data.unk_6C[0] == 55);
    photoSetScore(2, 55); CHECK(photoScore(2) == 0);
    photoKeep(1, &shot); CHECK(photoSlot(1)->pokemons[0].pokemonID == PokemonID_PIDGEY);
    photoForget(1); CHECK(photoSlot(1)->unk_04.s32 == -1);
    // whatever a save without ours has there is not a photo
    for (i = 0; i < 23; i++) page[i] = -1;
    CHECK(photoSlot(KRABBY)->unk_04.s32 == -1 && photoScore(KRABBY) == 0);

    // a save with a full tenth page: its photos move to free places, comments and all
    emptySave();
    for (i = 0; i < 6; i++) { ALBUM(54 + i).photoData.unk_04.s32 = 100 + i; ALBUM(54 + i).comment.text[0] = 7 + i; }
    ALBUM(0).photoData.unk_04.s32 = 1; ALBUM(2).photoData.unk_04.s32 = 1;
    sLoads = 0;
    CHECK(addedLoadSave() == 0);
    CHECK(ALBUM(1).photoData.unk_04.s32 == 100 && ALBUM(3).photoData.unk_04.s32 == 101 && ALBUM(7).photoData.unk_04.s32 == 105);
    CHECK(ALBUM(1).comment.text[0] == 7 && ALBUM(7).comment.text[0] == 12);
    for (i = 54; i < 60; i++) CHECK(ALBUM(i).photoData.unk_04.s32 == -1 && ALBUM(i).comment.text[0] == 0);
    CHECK(photoSlot(PONYTA)->unk_04.s32 == -1);
    // no room: a photo stays where it is, unseen, until an added Pokemon needs the place
    emptySave();
    for (i = 0; i < 60; i++) ALBUM(i).photoData.unk_04.s32 = 100 + i;
    CHECK(addedLoadSave() == 0 && ALBUM(59).photoData.unk_04.s32 == 159 && ALBUM(3).photoData.unk_04.s32 == 103);
    CHECK(photoSlot(PONYTA)->unk_04.s32 == -1);
    ALBUM(3).photoData.unk_04.s32 = -1; // one deleted since: the next course start uses its place
    addedMakeRoom();
    CHECK(ALBUM(3).photoData.unk_04.s32 == 154 && ALBUM(54).photoData.unk_04.s32 == -1 && ALBUM(59).photoData.unk_04.s32 == 159);
    one(PONYTA, 77);
    CHECK(ALBUM(59).photoData.unk_04.s32 == -1 && ALBUM(58).photoData.unk_04.s32 == 158);
    // a save that can't be read is left to the game
    emptySave(); ALBUM(59).photoData.unk_04.s32 = 5; sLoads = 1;
    CHECK(addedLoadSave() == 1 && ALBUM(59).photoData.unk_04.s32 == 5);
    printf(sBad ? "%d FAILED\n" : "OK\n", sBad);
    return sBad != 0;
}
