#ifndef CUBONE_H
#define CUBONE_H

// Cubone, added to the River (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define CUBONE_SCALE 4.0f // as tall as the game's Pikachu: the Pokedex has both at 0.4 m

void cubonePokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

void cuboneScore(struct ScoreData* score);

extern PokemonDef cuboneRiverPokemon[];
extern PhotoClips cubonePhotoRows[];
extern PhotoModel cuboneModelRows[];

#endif
