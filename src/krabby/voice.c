#include "common.h"
#include "PR/libaudio.h"
#include "krabby/photos.h"
#include "krabby/voice.h"
#include "assets/krabby/voice.inc.c"

// Krabby's voice from the anime, in two of the game's silent sounds (396 to 399 all point to one record of silence). The
// samples stay on the cartridge. What describes them must outlive the level, as a sound can still be playing when it ends:
// it goes behind the photo buffer in the room of the unused unpacker (sys/dma.c), which is always in memory.

typedef struct KrabbyVoice {
    ALSound sounds[2];
    ALEnvelope envelopes[2];
    ALWaveTable waves[2];
    ALKeyMap key;
    s32 order;
    s32 npredictors;
    s16 book[64];
} KrabbyVoice; // at most 0x54C - sizeof(PhotoData) = 0x1AC bytes

extern u8 func_80003530[];
extern u8 krabby_voice_ROM_START[];
extern ALInstrument* auSFXPlayer;

#define VOICE ((KrabbyVoice*) (func_80003530 + sizeof(PhotoData)))

static s32 sBytes[2] = { KRABBY_WORD_BYTES, KRABBY_VOICE_BYTES };
static s32 sTimes[2] = { KRABBY_WORD_TIME, KRABBY_VOICE_TIME };

void krabbyVoiceLoaded(void) {
    KrabbyVoice* voice = VOICE;
    s32 i;

    voice->key = *auSFXPlayer->soundArray[0]->keyMap;
    voice->order = 2;
    voice->npredictors = 4;
    for (i = 0; i < 64; i++) {
        voice->book[i] = sVoiceBook[i];
    }
    for (i = 0; i < 2; i++) {
        voice->envelopes[i].attackTime = 0;
        voice->envelopes[i].decayTime = sTimes[i];
        voice->envelopes[i].releaseTime = 20000;
        voice->envelopes[i].attackVolume = 127;
        voice->envelopes[i].decayVolume = 127;

        voice->waves[i].base = krabby_voice_ROM_START;
        voice->waves[i].len = sBytes[i];
        voice->waves[i].type = AL_ADPCM_WAVE;
        voice->waves[i].flags = 1; // its addresses are real ones
        voice->waves[i].waveInfo.adpcmWave.loop = NULL;
        voice->waves[i].waveInfo.adpcmWave.book = (ALADPCMBook*) &voice->order;

        voice->sounds[i].envelope = &voice->envelopes[i];
        voice->sounds[i].keyMap = &voice->key;
        voice->sounds[i].wavetable = &voice->waves[i];
        voice->sounds[i].samplePan = AL_PAN_CENTER;
        voice->sounds[i].sampleVolume = 110; // as the other Pokemon's cries
        voice->sounds[i].flags = 1;
        auSFXPlayer->soundArray[KRABBY_WORD + i] = &voice->sounds[i];
    }
}
