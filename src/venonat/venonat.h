#ifndef VENONAT_H
#define VENONAT_H

// Venonat, added to the River (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define VENONAT_SCALE 1.5f // 0.9 m tall, as in the Pokedex; it still fits the log

void venonatAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);
GObj* venonatInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PhotoClips venonatPhotoRows[];
extern PhotoModel venonatModelRows[];

#endif
