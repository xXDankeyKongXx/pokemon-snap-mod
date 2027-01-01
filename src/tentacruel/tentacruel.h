#ifndef TENTACRUEL_H
#define TENTACRUEL_H

// Tentacruel and its whirlpool, added to the Beach (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define TENTACRUEL_SCALE 5.0f // 4.3 m from its top to the tips of its tentacles: a giant (the Pokedex has 1.6 m)

void tentacruelAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);
GObj* tentacruelInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn);
GObj* whirlpoolInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn);
void whirlpoolRemove(GObj* obj);
void beachSetupScene(SceneSetup* setup);
void whirlpoolItem(GObj* item, GroundResult* ground);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PhotoClips tentacruelPhotoRows[];
extern PhotoModel tentacruelModelRows[];

#endif
