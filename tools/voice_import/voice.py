"""voice.py <cry.ogg> <out dir> <NAME> [seconds of the first word]: an anime voice as an N64 sound: voice.bin (the samples, read from the cartridge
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


def main(src, out, name, first=None):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-af', LEVEL, '-ac', '1', '-ar', str(RATE), '-f', 's16le', '-'], capture_output=True, check=True).stdout
    x = array.array('h', raw)
    top = max(map(abs, x))
    x = [round(v * PEAK / top) for v in x]
    book = vadpcm.design(x)
    data = vadpcm.encode(x, book)
    y = vadpcm.decode(data, book)
    open(out + '/voice.bin', 'wb').write(data + bytes(-len(data) % 16))
    with open(out + '/voice.inc.c', 'w') as f:
        f.write('// made by tools/voice_import/voice.py\n')
        f.write('#define %s_VOICE_BYTES %d\n#define %s_VOICE_TIME %d // microseconds\n' % (name, len(data), name, len(x) * 1000000 // RATE))
        if first:
            word = round(float(first) * RATE / vadpcm.FRAME) * 9
            f.write('#define %s_WORD_BYTES %d\n#define %s_WORD_TIME %d\n' % (name, word, name, word // 9 * 16 * 1000000 // RATE))
        f.write('#define %s_VOICE_BOOK \\\n' % name)
        f.write(', \\\n'.join('    ' + ', '.join(map(str, row)) for p in book for row in p) + '\n')
    with wave.open(out + '/voice.wav', 'wb') as w:
        w.setnchannels(1), w.setsampwidth(2), w.setframerate(RATE)
        w.writeframes(array.array('h', y[:len(x)]).tobytes())
    noise = sum((a - b) ** 2 for a, b in zip(x, y)) or 1
    print('%d samples, %d bytes, %.1f dB above the noise' % (len(x), len(data), 10 * math.log10(sum(a * a for a in x) / noise)))


if __name__ == '__main__':
    main(*sys.argv[1:])
