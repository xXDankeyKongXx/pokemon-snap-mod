#include "common.h"
#include "PR/libaudio.h"
#include "added/voice.h"
#include "assets/krabby/voice.inc.c"
#include "assets/ponyta/voice.inc.c"
#include "assets/cubone/voice.inc.c"
#include "assets/abra/voice.inc.c"
#include "assets/beedrill/voice.inc.c"
#include "assets/venonat/voice.inc.c"
#include "assets/tentacruel/voice.inc.c"
#include "assets/pidgeotto/voice.inc.c"
#include "assets/raichu/voice.inc.c"
#include "assets/spearow/voice.inc.c"

// The samples stay on the cartridge and are read as they play.

typedef struct VoiceBook {
    s32 order;
    s32 npredictors;
    s16 book[64];
} VoiceBook;

extern u8 krabby_voice_ROM_START[];
extern u8 ponyta_voice_ROM_START[];
extern u8 cubone_voice_ROM_START[];
extern u8 abra_voice_ROM_START[];
extern u8 beedrill_voice_ROM_START[];
extern u8 venonat_voice_ROM_START[];
extern u8 tentacruel_voice_ROM_START[];
extern u8 pidgeotto_voice_ROM_START[];
extern u8 raichu_voice_ROM_START[];
extern u8 spearow_voice_ROM_START[];
extern ALInstrument* auSFXPlayer;

static VoiceBook sKrabbyBook = { 2, 4, { KRABBY_VOICE_BOOK } };
static VoiceBook sPonytaBook = { 2, 4, { PONYTA_VOICE_BOOK } };
static VoiceBook sCuboneBook = { 2, 4, { CUBONE_VOICE_BOOK } };
static VoiceBook sAbraBook = { 2, 4, { ABRA_VOICE_BOOK } };
static VoiceBook sBeedrillBook = { 2, 4, { BEEDRILL_VOICE_BOOK } };
static VoiceBook sVenonatBook = { 2, 4, { VENONAT_VOICE_BOOK } };
static VoiceBook sTentacruelBook = { 2, 4, { TENTACRUEL_VOICE_BOOK } };
static VoiceBook sPidgeottoBook = { 2, 4, { PIDGEOTTO_VOICE_BOOK } };
static VoiceBook sRaichuBook = { 2, 4, { RAICHU_VOICE_BOOK } };
static VoiceBook sSpearowBook = { 2, 4, { SPEAROW_VOICE_BOOK } };

typedef struct Voice {
    s32 pokemonID;
    s32 soundID;
    u8* samples;
    s32 bytes;
    s32 microseconds;
    s32 volume; // of 127: with it they all sound as loud as the game's own cries, about -19 dB
    VoiceBook* book;
} Voice;

static Voice sVoices[] = {
    { PokemonID_KRABBY, KRABBY_WORD, krabby_voice_ROM_START, KRABBY_WORD_BYTES, KRABBY_WORD_TIME, 110, &sKrabbyBook },
    { PokemonID_KRABBY, KRABBY_CALL, krabby_voice_ROM_START, KRABBY_VOICE_BYTES, KRABBY_VOICE_TIME, 110, &sKrabbyBook },
    { PokemonID_PONYTA, PONYTA_NEIGH, ponyta_voice_ROM_START, PONYTA_VOICE_BYTES, PONYTA_VOICE_TIME, 70, &sPonytaBook },
    { PokemonID_CUBONE, CUBONE_CALL, cubone_voice_ROM_START, CUBONE_VOICE_BYTES, CUBONE_VOICE_TIME, 120, &sCuboneBook },
    { PokemonID_ABRA, ABRA_CALL, abra_voice_ROM_START, ABRA_VOICE_BYTES, ABRA_VOICE_TIME, 105, &sAbraBook },
    { PokemonID_BEEDRILL, BEEDRILL_BUZZ, beedrill_voice_ROM_START, BEEDRILL_VOICE_BYTES, BEEDRILL_VOICE_TIME, 55, &sBeedrillBook }, // three at once
    { PokemonID_VENONAT, VENONAT_CALL, venonat_voice_ROM_START, VENONAT_VOICE_BYTES, VENONAT_VOICE_TIME, 85, &sVenonatBook },
    { PokemonID_TENTACRUEL, TENTACRUEL_CALL, tentacruel_voice_ROM_START, TENTACRUEL_VOICE_BYTES, TENTACRUEL_VOICE_TIME, 127, &sTentacruelBook },
    { PokemonID_PIDGEOTTO, PIDGEOTTO_CALL, pidgeotto_voice_ROM_START, PIDGEOTTO_VOICE_BYTES, PIDGEOTTO_VOICE_TIME, 127, &sPidgeottoBook },
    { PokemonID_RAICHU, RAICHU_CALL, raichu_voice_ROM_START, RAICHU_VOICE_BYTES, RAICHU_VOICE_TIME, 110, &sRaichuBook },
    { PokemonID_SPEAROW, SPEAROW_CALL, spearow_voice_ROM_START, SPEAROW_VOICE_BYTES, SPEAROW_VOICE_TIME, 127, &sSpearowBook },
};
#define NUM_VOICES (sizeof(sVoices) / sizeof(sVoices[0]))

static ALKeyMap sKey = { 0 };
static ALEnvelope sEnvelopes[NUM_VOICES] = { { 0 } };
static ALWaveTable sWaves[NUM_VOICES] = { { 0 } };
static ALSound sSounds[NUM_VOICES] = { { 0 } };

// As a course with one of them opens: its voices (once for each Pokemon that has any); the records never move, as a sound can still be playing when it ends
void addedVoices(s32 pokemonID) {
    s32 i;

    sKey = *auSFXPlayer->soundArray[0]->keyMap;
    for (i = 0; i < NUM_VOICES; i++) {
        if (sVoices[i].pokemonID != pokemonID) {
            continue;
        }
        sEnvelopes[i].attackTime = 0;
        sEnvelopes[i].decayTime = sVoices[i].microseconds;
        sEnvelopes[i].releaseTime = 20000;
        sEnvelopes[i].attackVolume = 127;
        sEnvelopes[i].decayVolume = 127;

        sWaves[i].base = sVoices[i].samples;
        sWaves[i].len = sVoices[i].bytes;
        sWaves[i].type = AL_ADPCM_WAVE;
        sWaves[i].flags = 1; // its addresses are real ones
        sWaves[i].waveInfo.adpcmWave.loop = NULL;
        sWaves[i].waveInfo.adpcmWave.book = (ALADPCMBook*) sVoices[i].book;

        sSounds[i].envelope = &sEnvelopes[i];
        sSounds[i].keyMap = &sKey;
        sSounds[i].wavetable = &sWaves[i];
        sSounds[i].samplePan = AL_PAN_CENTER;
        sSounds[i].sampleVolume = sVoices[i].volume;
        sSounds[i].flags = 1;
        auSFXPlayer->soundArray[sVoices[i].soundID] = &sSounds[i];
    }
}
