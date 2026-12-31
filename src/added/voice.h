#ifndef ADDED_VOICE_H
#define ADDED_VOICE_H

#include "common.h"

// The added Pokemon's voices from the anime, in the game's silent sounds (396 to 399 all point to one record of silence)
#define PONYTA_NEIGH 396 // its whole call
#define CUBONE_CALL 397  // "Cubone!"
#define KRABBY_WORD 398  // "Krabby!"
#define KRABBY_CALL 399  // the whole clip

void addedVoices(void);
void EnvSound_PlaySoundInt(GObj* obj, u8 category, s32 soundID, u8 pitchModifier, u8 hearingRange);
s32 EnvSound_GetSoundHandle(s32 soundId);

#endif
