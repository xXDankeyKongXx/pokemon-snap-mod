"""The N64's compressed sound (VADPCM, 16 samples in 9 bytes): design() a book of 4 predictors, encode(), decode()."""
FRAME, HALF, PREDICTORS = 16, 8, 4


def clip(v):
    return max(-32768, min(32767, v))


def _half(book, prev, steps):
    """8 samples from the 2 before them and 8 scaled steps, as the RSP's ADPCM command does it"""
    c1, c2 = book
    out = []
    for i in range(HALF):
        acc = c1[i] * prev[0] + c2[i] * prev[1] + (steps[i] << 11)
        for j in range(i):
            acc += c2[i - 1 - j] * steps[j]
        out.append(clip(acc >> 11))
    return out


def decode(data, book):
    out, prev = [], [0, 0]
    for at in range(0, len(data), 9):
        scale, which = data[at] >> 4, data[at] & 15
        steps = [((n ^ 8) - 8) << scale for b in data[at + 1:at + 9] for n in (b >> 4, b & 15)]
        for h in (0, HALF):
            got = _half(book[which], prev, steps[h:h + HALF])
            out += got
            prev = got[-2:]
    return out


def _book(a1, a2):
    """x[n] = a1 x[n-1] + a2 x[n-2], run on for 8 samples from (prev2, prev1) = (1, 0) and (0, 1)"""
    rows = []
    for p2, p1 in ((1.0, 0.0), (0.0, 1.0)):
        row = []
        for _ in range(HALF):
            p2, p1 = p1, a1 * p1 + a2 * p2
            row.append(clip(round(p1 * 2048)))
        rows.append(row)
    return rows


def _solve(s):
    r00, r01, r02, r11, r12, r22 = s
    det = r11 * r22 - r12 * r12
    if det <= 1e-6 * (r11 * r22 + 1):
        a1, a2 = (r01 / r11 if r11 else 0.0), 0.0
    else:
        a1, a2 = (r01 * r22 - r02 * r12) / det, (r02 * r11 - r01 * r12) / det
    a2 = max(-0.98, min(0.98, a2))       # a filter that dies away
    return max(-(0.99 - a2), min(0.99 - a2, a1)), a2


def design(x, rounds=20):
    stats = []
    for at in range(2, len(x) - FRAME, FRAME):
        s = [0.0] * 6
        for n in range(at, at + FRAME):
            a, b, c = x[n], x[n - 1], x[n - 2]
            for k, v in enumerate((a * a, a * b, a * c, b * b, b * c, c * c)):
                s[k] += v
        if s[0] > FRAME * 100:           # silence has nothing to teach
            stats.append(s)
    error = lambda s, a1, a2: s[0] - 2 * a1 * s[1] - 2 * a2 * s[2] + a1 * a1 * s[3] + 2 * a1 * a2 * s[4] + a2 * a2 * s[5]
    if not stats:
        return [_book(0.0, 0.0)] * PREDICTORS
    order = sorted(stats, key=lambda s: s[1] / s[3] if s[3] else 0)
    groups = [order[len(order) * i // PREDICTORS:len(order) * (i + 1) // PREDICTORS] for i in range(PREDICTORS)]
    for _ in range(rounds):
        best = [_solve([sum((s[k] / s[0]) for s in g) for k in range(6)]) if g else (0.0, 0.0) for g in groups]
        groups = [[] for _ in range(PREDICTORS)]
        for s in stats:
            groups[min(range(PREDICTORS), key=lambda p: error(s, *best[p]))].append(s)
    return [_book(*b) for b in best]


def encode(x, book):
    data, prev = bytearray(), [0, 0]
    x = list(x) + [0] * (-len(x) % FRAME)
    for at in range(0, len(x), FRAME):
        best = None
        for which, (c1, c2) in enumerate(book):
            for scale in range(13):
                p, noise, nibbles = prev, 0, []
                for h in (0, HALF):
                    steps, out = [], []
                    for i in range(HALF):
                        acc = c1[i] * p[0] + c2[i] * p[1]
                        for j in range(i):
                            acc += c2[i - 1 - j] * steps[j]
                        want = x[at + h + i]
                        n = max(-8, min(7, (want - (acc >> 11) + (1 << scale >> 1)) >> scale))
                        steps.append(n << scale)
                        nibbles.append(n & 15)
                        out.append(clip((acc + (steps[i] << 11)) >> 11))
                        noise += (want - out[i]) ** 2
                    p = out[-2:]
                    if best and noise >= best[0]:
                        break
                else:
                    best = (noise, scale, which, nibbles, p)
        _, scale, which, nibbles, prev = best
        data.append(scale << 4 | which)
        data += bytes(a << 4 | b for a, b in zip(nibbles[::2], nibbles[1::2]))
    return bytes(data)
