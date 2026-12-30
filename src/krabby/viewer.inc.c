// More of Krabby that is always in memory: in the room left in 47380.c by a function that now uses photoClips

#include "krabby/krabby.h"
#include "krabby/photos.h"
#include "ld_addrs.h"

void func_8009D21C(s32 bankID, s32* spritesDesc);

// A species' row of clips. Ours are only in memory where Krabby is, but nowhere else is he photographed.
PhotoClips* photoClips(u32 pokemonID, PhotoClips* rows, s32 count) {
    if (pokemonID == PokemonID_KRABBY) {
        return &krabbyOwnClips[0];
    }
    if (pokemonID == MOUND_ID) {
        return &krabbyOwnClips[1];
    }
    while (count-- > 0) {
        if (rows->pokemonID == pokemonID) {
            return rows;
        }
        rows++;
    }
    return NULL;
}

// A screen that draws photos opens: it gets Krabby's segment too, below its heap (photoHeap)
void photoViewerStart(s32 bank, s32* sprites) {
    func_8009D21C(bank, sprites);
    osInvalICache(krabby_VRAM, krabby_ROM_END - krabby_ROM_START);
    osInvalDCache(krabby_VRAM, krabby_ROM_END - krabby_ROM_START);
    dmaReadRom(krabby_ROM_START, krabby_VRAM, krabby_ROM_END - krabby_ROM_START);
    krabbyPhotosLoaded();
}

void photoHeap(SceneSetup* setup) {
    setup->gtlSetup.heapBase = krabby_VRAM_END;
    setup->gtlSetup.heapSize = (uintptr_t) window_VRAM - (uintptr_t) krabby_VRAM_END;
}
