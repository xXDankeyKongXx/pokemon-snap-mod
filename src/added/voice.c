#include "common.h"
#include "PR/libaudio.h"
#include "added/voice.h"
#include "assets/krabby/voice.inc.c"
#include "assets/ponyta/voice.inc.c"

// The samples stay on the cartridge and are read as they play.

typedef struct VoiceBook {
    s32 order;
    s32 npredictors;
    s16 book[64];
} VoiceBook;

extern u8 krabby_voice_ROM_START[];
extern u8 ponyta_voice_ROM_START[];
extern ALInstrument* auSFXPlayer;

static VoiceBook sKrabbyBook = { 2, 4, { KRABBY_VOICE_BOOK } };
static VoiceBook sPonytaBook = { 2, 4, { PONYTA_VOICE_BOOK } };

typedef struct Voice {
    s32 soundID;
    u8* samples;
    s32 bytes;
    s32 microseconds;
    VoiceBook* book;
} Voice;

static Voice sVoices[] = {
    { KRABBY_WORD, krabby_voice_ROM_START, KRABBY_WORD_BYTES, KRABBY_WORD_TIME, &sKrabbyBook },
    { KRABBY_CALL, krabby_voice_ROM_START, KRABBY_VOICE_BYTES, KRABBY_VOICE_TIME, &sKrabbyBook },
    { PONYTA_NEIGH, ponyta_voice_ROM_START, PONYTA_VOICE_BYTES, PONYTA_VOICE_TIME, &sPonytaBook },
};
#define NUM_VOICES (sizeof(sVoices) / sizeof(sVoices[0]))

static ALKeyMap sKey = { 0 };
static ALEnvelope sEnvelopes[NUM_VOICES] = { { 0 } };
static ALWaveTable sWaves[NUM_VOICES] = { { 0 } };
static ALSound sSounds[NUM_VOICES] = { { 0 } };

// As a course with one of them opens; the records never move, as a sound can still be playing when it ends
void addedVoices(void) {
    s32 i;

    sKey = *auSFXPlayer->soundArray[0]->keyMap;
    for (i = 0; i < NUM_VOICES; i++) {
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
        sSounds[i].sampleVolume = 110; // as the other Pokemon's cries
        sSounds[i].flags = 1;
        auSFXPlayer->soundArray[sVoices[i].soundID] = &sSounds[i];
    }
}
