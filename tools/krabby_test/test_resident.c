// The save's extra record, on this computer: make test from tools/krabby_test/run.sh
#define KRABBY_PHOTO_BUFFER (&sBuffer)
#include "krabby/photos.h"
extern int printf(const char*, ...);
static PhotoData sBuffer;
static long long sSave[0x1F400 / 8];
UnkBigBoy* D_800C21B0_5F050 = (UnkBigBoy*) sSave;
u8 krabby_ROM_START[1], krabby_ROM_END[1], krabby_VRAM[1], krabby_VRAM_END[1], window_VRAM[1];
PhotoClips krabbyOwnClips[2] = { { PokemonID_KRABBY, NULL, 7 }, { MOUND_ID, NULL, 2 } };
static int sFlushed;
void osWritebackDCache(void* a, s32 n) { sFlushed = a == (u8*) sSave + sizeof(UnkBigBoy) && n >= sizeof(KrabbyKeep); }
void osInvalDCache(void* a, s32 n) {}
void osInvalICache(void* a, s32 n) {}
void dmaReadRom(void* a, void* b, u32 c) {}
void krabbyPhotosLoaded(void) {}
void* memcpy(void* a, const void* b, unsigned n) { char* x = a; const char* y = b; while (n--) *x++ = *y++; return a; }
void func_8009D21C(s32 a, s32* b) {}
s32 func_8009BB4C(s32 id) { return id == PokemonID_KRABBY ? KRABBY_SLOT : id == 1 ? 0 : id == PokemonID_1035 ? 68 : -1; }
#include "krabby/resident.inc.c"
#include "krabby/viewer.inc.c"

static int sBad;
#define CHECK(x) if (!(x)) { sBad++; printf("FAILED line %d: %s\n", __LINE__, #x); }
int main(void) {
    static PhotoData shot;
    s32 i, *page = (s32*) ((u8*) sSave + sizeof(UnkBigBoy));
    CHECK(sizeof(UnkBigBoy) == 0x1F2A4 && sizeof(UnkBigBoy) + sizeof(KrabbyKeep) <= 0x1F300);
    CHECK(photoSlot(1) == &D_800C21B0_5F050->data.unk_180[0]);
    CHECK(photoSlot(PokemonID_1035) == &D_800C21B0_5F050->data.unk_180[68]);
    CHECK(photoSlot(2) == NULL);
    // whatever a save without him has there is not a photo
    CHECK(photoSlot(PokemonID_KRABBY)->unk_04.s32 == -1 && photoScore(PokemonID_KRABBY) == 0);
    for (i = 0; i < 23; i++) page[i] = -1;
    CHECK(photoSlot(PokemonID_KRABBY)->unk_04.s32 == -1 && photoScore(PokemonID_KRABBY) == 0);

    shot.levelID = SCENE_BEACH; shot.unk_04.f32 = 33.0f; shot.unk_08.x = 12.5f; shot.unk_14.z = -7.0f;
    for (i = 0; i < 12; i++) shot.pokemons[i].pokemonID = -1;
    shot.pokemons[0].pokemonID = PokemonID_KRABBY; shot.pokemons[0].unk_00_13 = 5; shot.pokemons[0].yaw = 1.5f;
    shot.pokemons[1].pokemonID = PokemonID_PIDGEY;
    shot.pokemons[2].pokemonID = PokemonID_KRABBY; shot.pokemons[2].position.x = 99.0f;
    sFlushed = 0;
    krabbyKeepPhoto(&shot);
    CHECK(sFlushed); // or the save's own check of what it wrote fails
    photoSetScore(PokemonID_KRABBY, 4321);
    sBuffer.pokemons[0].pokemonID = 7; // only the save counts
    CHECK(photoScore(PokemonID_KRABBY) == 4321);
    CHECK(photoSlot(PokemonID_KRABBY) == &sBuffer && sBuffer.levelID == SCENE_BEACH && sBuffer.unk_04.f32 == 33.0f);
    CHECK(sBuffer.unk_08.x == 12.5f && sBuffer.unk_14.z == -7.0f);
    CHECK(sBuffer.pokemons[0].pokemonID == PokemonID_KRABBY && sBuffer.pokemons[0].unk_00_13 == 5 && sBuffer.pokemons[0].yaw == 1.5f);
    CHECK(sBuffer.pokemons[1].pokemonID == PokemonID_KRABBY && sBuffer.pokemons[1].position.x == 99.0f); // his friend first: it scores
    CHECK(sBuffer.pokemons[2].pokemonID == -1 && sBuffer.pokemons[11].pokemonID == -1);
    CHECK(sBuffer.items[0].itemType == -1 && sBuffer.items[5].itemType == -1);
    CHECK(sBuffer.effects[0].textureID == 0xFF || sBuffer.effects[0].textureID == -1);
    shot.pokemons[2].pokemonID = -1;
    krabbyKeepPhoto(&shot);
    CHECK(photoSlot(PokemonID_KRABBY)->pokemons[1].pokemonID == PokemonID_PIDGEY);
    page[7] ^= 4; // damage
    CHECK(photoSlot(PokemonID_KRABBY)->unk_04.s32 == -1);
    page[7] ^= 4;
    CHECK(photoSlot(PokemonID_KRABBY)->unk_04.s32 != -1);
    sFlushed = 0;
    krabbyForget();
    CHECK(sFlushed && photoSlot(PokemonID_KRABBY)->unk_04.s32 == -1 && photoScore(PokemonID_KRABBY) == 0);
    photoSetScore(1, 55); CHECK(photoScore(1) == 55 && D_800C21B0_5F050->data.unk_6C[0] == 55);
    photoSetScore(2, 55); CHECK(photoScore(2) == 0);
    for (i = 23; i < 40; i++) CHECK(page[i] == 0); // nothing past the page
    { static PhotoClips rows[2] = { { 5, NULL, 1 }, { 6, NULL, 1 } };
      CHECK(photoClips(6, rows, 2) == &rows[1] && photoClips(7, rows, 2) == NULL);
      CHECK(photoClips(PokemonID_KRABBY, rows, 2) == &krabbyOwnClips[0] && photoClips(MOUND_ID, rows, 2) == &krabbyOwnClips[1]); }
    printf(sBad ? "%d FAILED\n" : "OK\n", sBad);
    return sBad != 0;
}
