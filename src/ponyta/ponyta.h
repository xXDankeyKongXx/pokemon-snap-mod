#ifndef PONYTA_H
#define PONYTA_H

// Ponyta, added to the Volcano (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define PONYTA_SCALE 2.3f // 1.4 m tall, to the game's Rapidash's 2.4: as the Pokedex has them

void ponytaPokemonAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);
void ponytaFlames(GObj* obj);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PokemonDef volcano_PokemonDefs[];
extern PokemonDef ponytaVolcanoPokemon[];
extern PhotoClips ponytaPhotoRows[];
extern PhotoModel ponytaModelRows[];

#endif
