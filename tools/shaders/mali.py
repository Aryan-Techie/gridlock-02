"""The table of mali.sh. Reads what the compiler says about each shader and writes a line for it, the longest first.

steps  instructions, all branches together: the length of the text, not of the way through it
A V T  cycles of one core of the chip for one point or corner: sums, values handed over from the corners, textures. The units work side by side, the largest counts. 64 sums a cycle here; the
       owner's G615 has units that are twice as wide
LS     times it goes to memory. Mesa fetches the numbers of uniform blocks from there, Arm's own driver has them at hand: only what is far above that says something
reg    64: it needs more than 32 registers, and the chip can hold half as many points at once
spill  registers written to memory and read again, because even 64 are not enough. Always bad
place  runs for every corner of a triangle, rest: only for corners of triangles that show, point: for every point
"""
import re
import sys

# what a program of the phone's renderer may take: steps for a point as section 3 of docs/reports/phone_renderer.md has it, steps for a corner, both halves together. There is far less to a corner than to all the points of
# its triangle, so the second are only a little above what the programs of part 2b need; the end of section 13 holds them against the design. By the first word of the name
LIMITS = {'plain': (60, 195), 'land': (60, 200), 'front': (170, 200), 'cut': (110, 255), 'tree': (110, 400), 'sitting': (60, 95), 'crowd': (60, 310), 'sky': (40, 195), 'last': (45, 40)}
HALF = {'POSITION': 'place', 'VARYING': 'rest', 'FRAGMENT': 'point', 'VERTEX': 'corner'}


def main(a):
    only = a[a.index('-k') + 1].split(',') if '-k' in a else ['']
    most = float(a[a.index('-m') + 1]) if '-m' in a else 0
    limits = {} if '-l' not in a else LIMITS
    name, rows, bad, corner = '', {}, [], {}
    for l in sys.stdin:
        if l.startswith('DRIVER '):
            print('\n' + l[7:].strip())
        elif l.startswith('ASK '):
            name = l[4:].strip()
        elif l.startswith('REFUSED '):
            bad.append('%s: %s' % (name, l[8:].strip()))
        elif l.startswith('MESA_SHADER_') and any(w in name for w in only):
            n = {k: float(v) for v, k in re.findall(r'([\d.]+) (instrs|fma|cvt|sfu|arith|v|t|ls|ldst|threads)\b', l)}
            spill = re.search(r'(\d+):(\d+) spills', l)
            half = HALF.get(l.split()[0][12:], l.split()[0][12:].lower())
            if n['instrs'] < 1:
                continue
            line = (half, int(n['instrs']), max(n.get(k, 0) for k in ('fma', 'cvt', 'sfu', 'arith')), n['v'], n['t'], n.get('ls', n.get('ldst')), int(64 / n['threads']), spill.group(0).split()[0] if spill and spill.group(0) != '0:0 spills' else '')
            rows.setdefault(line, []).append(name)
            own = limits.get(re.split(r'[_ ]', name.split('phone/')[1])[0]) if 'phone/' in name else None
            if (most or own) and half == 'point' and (line[1] > (own[0] if own else most) or line[6] > 32 or line[7]):
                bad.append('%s: %d steps, %d registers, spills %s' % (name, line[1], line[6], line[7] or 'nothing'))
            if own and half != 'point':
                corner[name] = corner.get(name, 0) + line[1]
                if corner[name] > own[1] or line[6] > 32 or line[7]:
                    bad.append('%s: %d steps for a corner, %d registers, spills %s' % (name, corner[name], line[6], line[7] or 'nothing'))
    print('%-58s %6s %6s %6s %6s %5s %4s  %s' % ('', 'steps', 'A', 'V', 'T', 'LS', 'reg', 'spill'))
    for half in ('point', 'corner', 'place', 'rest'):
        for line, names in sorted(((r, n) for r, n in rows.items() if r[0] == half), key=lambda q: -q[0][1]):
            print('%-6s %-51s %6d %6.2f %6.2f %6.2f %5d %4d  %s' % ((half, ', '.join(names[:2]) + (' and %d more' % (len(names) - 2) if len(names) > 2 else '')) + line[1:]))
    for b in bad:
        print('BROKEN ' + b)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
