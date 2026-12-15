"""The light 'alphabet' of a score, the way deep-light/decoder.py writes it down from a camera, worked out from the
score itself: i a blink (<0.2 s), a a flash (<0.45 s), O a long glow (<3 s), U a steady glow, X a burst (3 or more
lights at once); a space after 0.6 s without a new light, ' / ' after 1.5 s. Each letter with the time (ms) it
appears: the flash's start."""
import math

def half_time(f):
    """from the flash's start until it falls below half its peak (ms): rise, hold, then exp(-3 b / decay) = 1/2"""
    return f['rise'] + f['hold'] + f['decay'] * math.log(2) / 3

def letters(flashes, together_ms=34):
    fl = sorted(flashes, key=lambda f: f['t'])
    groups, i = [], 0
    while i < len(fl):
        j = i
        while j + 1 < len(fl) and fl[j + 1]['t'] - fl[i]['t'] <= together_ms:
            j += 1
        groups.append(fl[i:j + 1])
        i = j + 1
    out, last = [], None
    for g in groups:
        t = g[0]['t']
        if last is not None:
            gap = t - last
            if gap > 1500:
                while out and out[-1][1] == ' ':
                    out.pop()
                out += [(t, ' '), (t, '/'), (t, ' ')]
            elif gap > 600:
                out.append((t, ' '))
        last = t
        if len(g) >= 3:
            out.append((t, 'X'))
        else:
            for f in g:
                d = half_time(f) / 1000
                out.append((t, 'i' if d < 0.2 else 'a' if d < 0.45 else 'O' if d < 3 else 'U'))
    return out
