"""krabby_voice.py <cry.ogg> <out dir>: Krabby's anime voice as an N64 sound: voice.bin (the samples, read from the cartridge
while they play), voice.inc.c (its book) and voice.wav (what the N64 will play)."""
import array
import math
import subprocess
import sys
import wave

import vadpcm

RATE = 32000            # the game's own output rate: its sounds are stored at it
PEAK = 28000            # as the game's own cries
LEVEL = 'acompressor=threshold=-26dB:ratio=3:attack=2:release=80'  # the clip's peaks stand far above the rest: as loud as they are
FIRST_WORD = 0.55       # "Krabby!", up to the pause after it


def main(src, out):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-af', LEVEL, '-ac', '1', '-ar', str(RATE), '-f', 's16le', '-'], capture_output=True, check=True).stdout
    x = array.array('h', raw)
    top = max(map(abs, x))
    x = [round(v * PEAK / top) for v in x]
    book = vadpcm.design(x)
    data = vadpcm.encode(x, book)
    y = vadpcm.decode(data, book)
    word = round(FIRST_WORD * RATE / vadpcm.FRAME) * 9
    open(out + '/voice.bin', 'wb').write(data + bytes(-len(data) % 16))
    with open(out + '/voice.inc.c', 'w') as f:
        f.write('// made by tools/voice_import/krabby_voice.py\n')
        f.write('#define KRABBY_VOICE_BYTES %d\n#define KRABBY_VOICE_TIME %d // microseconds\n' % (len(data), len(x) * 1000000 // RATE))
        f.write('#define KRABBY_WORD_BYTES %d\n#define KRABBY_WORD_TIME %d\n' % (word, word // 9 * 16 * 1000000 // RATE))
        f.write('static s16 sVoiceBook[%d] = {\n' % (len(book) * 16))
        for p in book:
            for row in p:
                f.write('    ' + ', '.join(map(str, row)) + ',\n')
        f.write('};\n')
    with wave.open(out + '/voice.wav', 'wb') as w:
        w.setnchannels(1), w.setsampwidth(2), w.setframerate(RATE)
        w.writeframes(array.array('h', y[:len(x)]).tobytes())
    noise = sum((a - b) ** 2 for a, b in zip(x, y)) or 1
    print('%d samples, %d bytes, %.1f dB above the noise' % (len(x), len(data), 10 * math.log10(sum(a * a for a in x) / noise)))


if __name__ == '__main__':
    main(*sys.argv[1:])
