#ifndef ABRA_H
#define ABRA_H

// Abra, added to the Tunnel (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define ABRA_SCALE 4.2f // standing, twice as tall as Pikachu: the Pokedex has them at 0.9 and 0.4 m

s32 pikachuPestered(GObj* pikachu);
void abraPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PokemonDef abraTunnelPokemon[];
extern PhotoClips abraPhotoRows[];
extern PhotoModel abraModelRows[];

#endif
