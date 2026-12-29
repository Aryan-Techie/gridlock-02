# tones.py old new: the table Slimmer::TONE of shared/phone_mesh.inc, from what "lab tones" has said twice: today's picture (LAB_ES=1 LAB_TIER=0) and the phone's (GRIDLOCK_PHONE=1 besides), both with
# LAB_SIZE=320x200. How light the phone makes a material that has no pattern against how light its pattern leaves it: times how much, and how much of its hue stays. The new table is the old one times what
# comes out here, so play it once more with the new one: then all of it is one.
import re
import sys

LUM = (.25, .66, .09)


def film(x):
    return min(1, max(0, (x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14))) ** (1 / 2.2)


def graded(c, sat=.97):  # Pocket::graded by day
    c = [film(x) for x in c]
    l = c[0] * .299 + c[1] * .587 + c[2] * .114
    c = [l + (x - l) * sat for x in c]
    c = [x + (x * x * (3 - 2 * x) - x) * .24 for x in c]
    t = min(1, max(0, (l - .12) / .68))
    t = t * t * (3 - 2 * t)
    a = (1.005, 1, .995)
    b = (1.035, 1, .945)
    return [x * (p + (q - p) * t) + k * (1 - l) for x, p, q, k in zip(c, a, b, (.012, .008, .004))]


def light(px):  # which light makes this colour on the screen
    want = [p / 255 for p in px]
    x = [.3, .3, .3]
    for _ in range(400):
        x = [min(50, max(1e-4, a * (w / max(g, 1e-4)) ** .9)) for a, w, g in zip(x, want, graded(x))]
    return x


def read(f):
    return {int(m[1]): m for m in re.finditer(r'^tone (\d+) ([\d.]+) ([\d.]+) ([\d.]+) open ([\d.]+) .*colour (\d+) (\d+) (\d+)', open(f).read(), re.M)}


old, new = read(sys.argv[1]), read(sys.argv[2])
for k in sorted(old):
    a, b = ([float(q[k][i]) for i in (2, 3, 4)] for q in (old, new))
    c = [(int(old[k][i]) / 255) ** 2.2 for i in (6, 7, 8)]
    r = [p / float(old[k][5]) / q for p, q in zip(light(a), light(b))]
    want = [p * q for p, q in zip(c, r)]
    L, W = (sum(p * q for p, q in zip(LUM, v)) for v in (c, want))
    f = W / L
    d = [p - L for p in c]
    n = sum(p * p for p in d)
    s = sum((p / f - L) * q for p, q in zip(want, d)) / n if n > (.05 * L) ** 2 else 1
    print('%3d  times %.2f  hue %.2f     by channel %.2f %.2f %.2f   on the screen %s, not %s' % (k, f, min(1.2, max(.3, s)), *r, ' '.join('%.0f' % v for v in a), ' '.join('%.0f' % v for v in b)))
