"""hear.py <recording.raw> <rate> <clip.wav>: where a clip is heard in a recording of the game, and how surely (1 = it alone)"""
import sys, wave
import numpy as np
r = np.fromfile(sys.argv[1], '<i2').reshape(-1, 2).mean(1); rate = float(sys.argv[2])
w = wave.open(sys.argv[3]); c = np.frombuffer(w.readframes(10**7), '<i2').astype(float); cr = w.getframerate()
n = int(len(c) * rate / cr); c = np.interp(np.arange(n) * cr / rate, np.arange(len(c)), c); c = c[:int(rate * .5)]
r = np.diff(r); c = np.diff(c)                      # the waves are low: listen above them
N = 1 << int(np.ceil(np.log2(len(r) + len(c))))
x = np.fft.irfft(np.fft.rfft(r, N) * np.conj(np.fft.rfft(c, N)), N)[:len(r) - len(c)]
e = np.cumsum(np.r_[0, r * r]); e = np.sqrt((e[len(c):] - e[:-len(c)])[:len(x)] * (c @ c)) + 1
s = x / e; print('%.1f s recorded' % (len(r) / rate))
for _ in range(6):
    i = int(np.argmax(s)); print('%.2f s: %.2f' % (i / rate, s[i])); s[max(0, i - int(rate * .4)):i + int(rate * .4)] = 0
