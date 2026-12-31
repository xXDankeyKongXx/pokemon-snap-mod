#ifndef BEEDRILL_H
#define BEEDRILL_H

// Beedrill, added to the River (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define BEEDRILL_SCALE 2.2f // 1.3 m with its wings up: the Pokedex has it at 1 m, Metapod at 0.7

GObj* beedrillInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn);
s32 beedrillAllHit(void);
void beedrillAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PhotoClips beedrillPhotoRows[];
extern PhotoModel beedrillModelRows[];

#endif
