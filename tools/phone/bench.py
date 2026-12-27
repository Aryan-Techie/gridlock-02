#!/usr/bin/env python3
# Puts what the speed test said (lines with BENCH, see shared/bench.inc) into tables, and beside it an earlier run.
#   python3 tools/phone/bench.py run.log [more runs of the same kind] [with earlier.log]     without "with": the last one in the same folder that had the same settings
import glob, os, re, sys


def keys(s):
    return dict((k, v.strip('"')) for k, v in re.findall(r'(\w+)=("[^"]*"|\S+)', s))


class Run:
    def __init__(self, path):
        self.path, self.begin, self.place, self.cpu, self.work, self.passes, self.part, self.whole, self.heat, self.done = path, {}, {}, {}, {}, {}, {}, {}, [], False
        self.memory, self.texture, self.system = {}, [], {}
        for l in open(path, encoding='utf-8', errors='replace'):
            if l.startswith('heat '):
                self.heat.append(l[5:].strip())
            if m := re.match(r'meminfo +([.A-Za-z][.A-Za-z ]*?):? +(\d+)', l):  # what the system thinks the program takes, in kilobytes
                self.system.setdefault(m[1], int(m[2]) / 1000)
            m = re.search(r'BENCH (\w+) (.*)', l)
            if not m:
                continue
            kind, k = m[1], keys(m[2])
            if kind == 'begin':
                self.begin = k
            elif kind == 'place':
                self.place[k['name']] = k
            elif kind in ('cpu', 'work'):
                place = k.pop('place')
                getattr(self, kind)[place] = {a: float(b) for a, b in k.items()}
            elif kind == 'pass':
                self.passes.setdefault(k['place'], []).append(k)
            elif kind == 'without':
                self.part.setdefault(k['place'], {})[k['part']] = k
            elif kind == 'whole':
                self.whole[k['place']] = k
            elif kind == 'memory':
                self.memory[k['place']] = k
            elif kind == 'texture':
                self.texture.append(k)
            elif kind == 'end':
                self.done = True

    def same(self):  # only runs with the same settings can be compared
        return tuple(self.begin.get(k) for k in ('version', 'chip', 'screen', 'scale', 'tier', 'lite', 'floor', 'near', 'pictures'))


def mean(v):
    return sum(v) / len(v)


def cell(runs, get, digits=1):
    v = [get(r) for r in runs]
    return '%.*f' % (digits, mean(v)) + (' ±%.*f' % (digits, (max(v) - min(v)) / 2) if len(v) > 1 else '')


def table(head, rows):
    w = [max(len(str(r[i])) for r in [head] + rows) for i in range(len(head))]
    for r in [head] + rows:
        print('  '.join(str(c).ljust(w[i]) if i == 0 else str(c).rjust(w[i]) for i, c in enumerate(r)).rstrip())


def main(a):
    old = a[a.index('with') + 1] if 'with' in a else None
    runs = [Run(p) for p in (a[:a.index('with')] if old else a)]
    now = runs[-1]
    if not now.begin:
        sys.exit('there is no test in ' + now.path)
    if not old:  # the last one before these that measured the same way
        for p in sorted(glob.glob(os.path.join(os.path.dirname(now.path) or '.', '*.log')), reverse=True):
            if os.path.abspath(p) not in [os.path.abspath(r.path) for r in runs] and p < runs[0].path:
                q = Run(p)
                if q.done and q.same() == now.same() and set(q.place) & set(now.place):
                    old = p
                    break
    was = Run(old) if old else None
    b = now.begin
    more = (', lite' if b['lite'] == '1' else '') + {'1': ', flat colours', '2': ', short shaders'}.get(b.get('floor'), '') + (', nothing beyond %s m' % b['near'] if b.get('near', '0') != '0' else '')
    print('%s, %s, %s %% of the lines, tier %s%s, %s pictures in each place, started in %s s' % (b['chip'], b['screen'], b['scale'], b['tier'], more, b['pictures'], b['loaded']))
    for r in runs:
        print('%s  %s' % (os.path.basename(r.path), '  ->  '.join(h.split(' ', 1)[1] if ' ' in h else h for h in r.heat)))
    names = [n for n in now.place if all(n in r.place for r in runs)]
    f = lambda n, k: (lambda r: float(r.place[n].get(k, 0)))
    head = ['place', 'a second', 'ms', 'middle', 'slowest', 'graphics', 'steps', 'scene', 'driver', 'worked', 'Mcycles', 'limit'] + (['before', 'change'] if was else [])
    rows = []
    for n in names:
        q = now.place[n]
        r = [n] + [cell(runs, f(n, k)) for k in ('rate', 'avg', 'mid', 'low', 'chip', 'steps', 'scene', 'driver', 'work', 'mcycles')] + [q['limit'] + (' broken' if 'broken' in q else '') + (' out' if 'out' in q else '')]
        if was:
            o = float(was.place[n]['avg']) if n in was.place else 0
            x = mean([float(r_.place[n]['avg']) for r_ in runs])
            r += ['%.1f' % o, '%+.0f %%' % (100 * (x / o - 1))] if o else ['', '']
        rows.append(r)
    print()
    table(head, rows)
    if was:
        print('before: milliseconds of a picture in ' + os.path.basename(old))
    parts = [p for p in dict.fromkeys(k for r in runs for pl in r.part.values() for k in pl)]
    places = [n for n in now.part]
    if parts:
        print('\nmilliseconds of the graphics chip that a picture is quicker without a part (± between the rounds)')
        key = lambda p: -mean([float(now.part[n][p]['chip']) for n in places if p in now.part[n]] or [0])
        rows = [['everything'] + ['%.1f' % float(now.whole[n]['chip']) if n in now.whole else '' for n in places]]
        for p in sorted(parts, key=key):
            rows.append([p] + ['%.1f ±%.1f' % (mean([float(r.part[n][p]['chip']) for r in runs if n in r.part and p in r.part[n]]), float(now.part[n][p]['spread'])) if p in now.part[n] else '' for n in places])
        table(['part'] + places, rows)
        print('\nand milliseconds that the thread which draws works, calls, thousands of triangles (while the graphics chip is slow the processor idles at some low clock, and its')
        print('milliseconds mean little: ask for "floor" as well to see what a part costs it)')
        what = lambda q: '%.2f %5s %5.0f' % (float(q['work']), q['calls'], float(q['triangles']) / 1000)
        rows = [['everything'] + [what(now.whole[n]) if n in now.whole else '' for n in places]]
        table(['part'] + places, rows + [[p] + [what(now.part[n][p]) if p in now.part[n] else '' for n in places] for p in sorted(parts, key=key)])
    if now.memory:
        print('\nmegabytes with the graphics chip')
        table(['place', 'textures', 'buffers', 'of them', 'city near', 'city far'], [[n] + [m[k] for k in ('textures', 'buffers', 'of', 'nearcity', 'farcity')] for n, m in now.memory.items()])
        print('the largest textures: ' + ', '.join('%s %s' % (t['name'], t['mb']) for t in now.texture[:14]))
    if now.system:
        print('the program as the system counts it, megabytes: ' + ', '.join('%s %.0f' % (k, v) for k, v in sorted(now.system.items(), key=lambda q: -q[1])[:9]))
    if any(not r.done for r in runs):
        print('one of the runs did not get to its end')


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    if len(sys.argv) < 2:
        sys.exit(open(__file__, encoding='utf-8').read().split('\nimport')[0])
    main(sys.argv[1:])
