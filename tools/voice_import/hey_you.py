"""hey_you.py <Hey You, Pikachu! (US).z64> <clip> <out.wav>: one of its 310 sounds, numbered in the order they lie in the ROM
(135 is Abra), as a WAV for voice.py. Voices play at 16 kHz."""
import array
import struct
import sys
import wave

import vadpcm

BANK, SAMPLES = 0x84F5F0, 0x860C80
RATE = 16000


def clips(d):
    """(start, bytes, book) of every sample."""
    u32 = lambda o: struct.unpack_from('>I', d, BANK + o)[0]
    s16 = lambda o: struct.unpack_from('>h', d, BANK + o)[0]
    bank, found = u32(4), {}
    for i in [u32(bank + 8)] + [u32(bank + 12 + 4 * k) for k in range(s16(bank))]:
        for k in range(s16(i + 14)) if i else ():
            table = u32(u32(i + 16 + 4 * k) + 8)
            book = u32(table + 16)
            order, predictors = u32(book), u32(book + 4)
            found[u32(table)] = u32(table + 4), [[[s16(book + 8 + 2 * (8 * (p * order + j) + n)) for n in range(8)]
                                                  for j in range(order)] for p in range(predictors)]
    return [(at, *found[at]) for at in sorted(found)]


def main(rom, number, out):
    d = open(rom, 'rb').read()
    at, size, book = clips(d)[int(number)]
    at += SAMPLES
    y = vadpcm.decode(d[at:at + size // 9 * 9], book)
    with wave.open(out, 'wb') as w:
        w.setnchannels(1), w.setsampwidth(2), w.setframerate(RATE)
        w.writeframes(array.array('h', [max(-32768, min(32767, round(v))) for v in y]).tobytes())


if __name__ == '__main__':
    main(*sys.argv[1:])
