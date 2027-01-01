#ifndef PIDGEOTTO_H
#define PIDGEOTTO_H

// Pidgeotto, added to the Beach (added/added.h)

#include "app_level/app_level.h"
#include "world/world.h"
#include "added/photos.h"

#define PIDGEOTTO_SCALE 2.0f // 1.3 m with its crest; the Pidgey have the same and are half as tall

struct ScoreData;

void pidgeottoAdd(WorldBlock* block, WorldBlock* blockB, PokemonDef* def);
GObj* pidgeottoInit(s32 objID, u16 id, WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn);
void pidgeottoScore(struct ScoreData* score);

GObj* pokemonAddOne(WorldBlock* block, WorldBlock* blockB, ObjectSpawn* spawn, PokemonDef* def);

extern PhotoClips pidgeottoPhotoRows[];
extern PhotoModel pidgeottoModelRows[];

#endif
