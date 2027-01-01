#ifndef RAICHU_H
#define RAICHU_H

// Raichu, added to the Tunnel (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define RAICHU_SCALE 4.0f // 1.5 m to the tips of its ears: the Pokedex has it at 0.8 m, and the Tunnel's Pikachu is twice its own

void raichuAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);
GObj* raichuInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PhotoClips raichuPhotoRows[];
extern PhotoModel raichuModelRows[];

#endif
