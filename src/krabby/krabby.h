#ifndef KRABBY_H
#define KRABBY_H

// Krabby, added to the Beach. Everything of his is in a segment of its own, loaded with the level at krabby_VRAM: nothing
// of the original game may move (tools/check_moves.py), because its unsplit data points into itself by address.

#include "app_level/app_level.h"
#include "world/world.h"

extern u8 krabby_ROM_START[];
extern u8 krabby_ROM_END[];
extern u8 krabby_VRAM[];
extern u8 krabby_VRAM_END[];

void krabbyLoaded(void);
void krabbyPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PokemonDef beachPokemonData[17];
extern PokemonDef krabbyBeachPokemon[];

#endif
