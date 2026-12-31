#ifndef KRABBY_H
#define KRABBY_H

// Krabby, added to the Beach (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

void krabbyPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PokemonDef beachPokemonData[17];
extern PokemonDef krabbyBeachPokemon[];
extern PhotoClips krabbyPhotoRows[];
extern PhotoModel krabbyModelRows[];

#endif
