#ifndef SPEAROW_H
#define SPEAROW_H

// Spearow, added to the Cave (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define SPEAROW_SCALE 3.0f // 0.65 m, as the Beach's Pidgey; 0.9 m across its wings

void spearowPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);
extern PokemonDef spearowCavePokemon[]; // in place of the Cave's own table

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PhotoClips spearowPhotoRows[];
extern PhotoModel spearowModelRows[];

#endif
