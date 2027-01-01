#ifndef ADDED_VOICE_H
#define ADDED_VOICE_H

#include "common.h"

// The added Pokemon's voices (Abra's from Hey You, Pikachu!, the others' from the anime), in the game's silent sounds (396 to
// 399 all point to one record of silence). A course sets up its own ones as it opens, so those of different courses share a
// number.
#define PONYTA_NEIGH 396 // its whole call
#define CUBONE_CALL 397  // "Cubone!"
#define ABRA_CALL 396    // "Abra!", in the Tunnel
#define RAICHU_CALL 397  // in the Tunnel too
#define BEEDRILL_BUZZ 396 // its wings, in the River with Cubone
#define VENONAT_CALL 398 // in the River too
#define SPEAROW_CALL 396 // in the Cave
#define TENTACRUEL_CALL 396 // on the Beach with Krabby
#define PIDGEOTTO_CALL 397  // as well
#define KRABBY_WORD 398  // "Krabby!"
#define KRABBY_CALL 399  // the whole clip

void addedVoices(s32 pokemonID);
void EnvSound_PlaySoundInt(GObj* obj, u8 category, s32 soundID, u8 pitchModifier, u8 hearingRange);
s32 EnvSound_GetSoundHandle(s32 soundId);

#endif
