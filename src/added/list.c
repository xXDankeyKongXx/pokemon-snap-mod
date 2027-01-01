// Every added Pokemon, and what the photo screens need to know of it

#include "added/added.h"
#include "krabby/krabby.h"
#include "ponyta/ponyta.h"
#include "cubone/cubone.h"
#include "abra/abra.h"
#include "beedrill/beedrill.h"
#include "venonat/venonat.h"
#include "tentacruel/tentacruel.h"
#include "pidgeotto/pidgeotto.h"
#include "raichu/raichu.h"
#include "spearow/spearow.h"

AddedPokemon gAdded[ADDED_COUNT] = {
    { PokemonID_KRABBY, 1, krabbyPhotoRows, 2, krabbyModelRows, 2 },
    { PokemonID_PONYTA, 1, ponytaPhotoRows, 1, ponytaModelRows, 1 },
    { PokemonID_CUBONE, 1, cubonePhotoRows, 1, cuboneModelRows, 1 },
    { PokemonID_ABRA, 1, abraPhotoRows, 1, abraModelRows, 1 },
    { PokemonID_BEEDRILL, 1, beedrillPhotoRows, 1, beedrillModelRows, 1 },
    { PokemonID_VENONAT, 1, venonatPhotoRows, 1, venonatModelRows, 1 },
    { PokemonID_TENTACRUEL, 1, tentacruelPhotoRows, 2, tentacruelModelRows, 2 },
    { PokemonID_PIDGEOTTO, 1, pidgeottoPhotoRows, 1, pidgeottoModelRows, 1 },
    { PokemonID_RAICHU, 1, raichuPhotoRows, 1, raichuModelRows, 1 },
    { PokemonID_SPEAROW, 1, spearowPhotoRows, 1, spearowModelRows, 1 },
};

// Once, at boot (sys/dma.c): the segment is in memory, the game's own tables too
void addedStart(void) {
    addedPhotosStart();
}
