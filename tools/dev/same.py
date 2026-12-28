# same.py a b [out]: are the pictures of two folders (or two files) the same, point for point? Subfolders too. Says of each that is not how many points differ and by how much at most;
# out: a folder for the differences, made bright. Ends with 1 if anything differs or is missing. For a change that must not be seen: pictures before, pictures after.
import os
import sys
from PIL import Image, ImageChops


def files(d):
    return {os.path.relpath(os.path.join(at, f), d) for at, _, fs in os.walk(d) for f in fs if f.endswith('.png')} if os.path.isdir(d) else {''}


a, b = sys.argv[1:3]
out = sys.argv[3] if len(sys.argv) > 3 else None
A, B, bad = files(a), files(b), 0
for f in sorted(A | B):
    if f not in A or f not in B:
        print('%-46s only in %s' % (f, a if f in A else b))
        bad += 1
        continue
    p, q = (Image.open(os.path.join(d, f) if f else d).convert('RGB') for d in (a, b))
    if p.size != q.size:
        print('%-46s %dx%d against %dx%d' % ((f,) + p.size + q.size))
        bad += 1
        continue
    d = ImageChops.difference(p, q)
    if d.getbbox():
        most = ImageChops.lighter(ImageChops.lighter(*d.split()[:2]), d.split()[2])  # of the three colours
        h = most.histogram()
        n, k = p.size[0] * p.size[1], max(i for i in range(256) if h[i])
        print('%-46s %.3f %% of the points differ, by %d of 255 at the most, %.3f %% by more than 8; box %s' % (f or a, 100 * (n - h[0]) / n, k, 100 * sum(h[9:]) / n, d.getbbox()))
        bad += 1
        if out:
            os.makedirs(os.path.join(out, os.path.dirname(f)), exist_ok=True)
            most.point(lambda v: min(255, v * 8)).save(os.path.join(out, f or 'difference.png'))
print('%d pictures, %s' % (len(A | B), 'all the same' if not bad else '%d of them not the same' % bad))
sys.exit(1 if bad else 0)
