#!/usr/bin/env python3
# Puts what the speed test said (lines with BENCH, see shared/bench.inc) into tables, and beside it an earlier run.
#   python3 tools/phone/bench.py run.log [more runs of the same kind] [with earlier.log]     without "with": the last one in the same folder that had the same settings
#   python3 tools/phone/bench.py pasted.txt        what the button COPY THE RESULTS has put into a message: the lines in short, without BENCH before them, and often several tests one after the other
import glob, os, re, sys


def keys(s):
    return dict((k, v.strip('"')) for k, v in re.findall(r'(\w+)=("[^"]*"|\S+)', s))


class Run:
    def __init__(self, path):
        self.path, self.begin, self.place, self.cpu, self.work, self.passes, self.part, self.whole, self.heat, self.done = path, {}, {}, {}, {}, {}, {}, {}, [], False
        self.memory, self.texture, self.system, self.weight, self.offers, self.lost, self.shown, self.now = {}, [], {}, {}, '', [], [], ''

    def take(self, kind, rest):
        k = keys(rest)
        if kind == 'begin':
            self.begin = k
        elif kind == 'place':
            self.place[k['name']] = k
            k.setdefault('avg', '%.2f' % (1000 / max(.01, float(k['rate']))))
        elif kind in ('cpu', 'work'):
            place = k.pop('place')
            getattr(self, kind)[place] = {a: float(b) for a, b in k.items()}
        elif kind == 'pass':
            self.passes.setdefault(k['place'], []).append(k)
        elif kind == 'passes':  # in short: all of a place in one line, milliseconds of each alone. The words may come twice, so not as keys
            self.passes[k['place']] = [dict(name=n, alone=a) for n, a in re.findall(r' (\S+)=([-.\d]+)', rest)]
        elif kind == 'without':
            self.part.setdefault(k['place'], {})[k['part']] = k
        elif kind == 'costs':
            place = k.pop('place')
            self.part[place] = {n: dict(zip(('chip', 'spread'), v.split('~'))) for n, v in k.items()}
        elif kind in ('whole', 'memory', 'weight'):
            getattr(self, kind)[k['place']] = k
        elif kind == 'texture':
            self.texture.append(k)
        elif kind == 'show':
            self.shown.append(k)
        elif kind == 'offers':
            self.offers = rest
        elif kind == 'lost':
            self.lost.append(rest)
        elif kind == 'now':
            self.now = rest
        elif kind == 'end':
            self.done = True

    def picture(self):  # which of the two renderers has drawn it. Before 29 December 2026 there was one, and nothing was said about it
        return self.begin.get('picture', 'old')

    def same(self):  # only runs with the same settings can be compared
        return tuple(self.begin.get(k) for k in ('version', 'chip', 'screen', 'scale', 'tier', 'lite', 'look', 'near', 'pictures')) + (self.picture(),)


KINDS = 'begin|offers|lost|place|cpu|work|pass|passes|without|costs|whole|weight|memory|texture|show|now|end'


def read(path):
    """The tests in a file. A log holds one, a text from the clipboard as many as went into it."""
    out = [Run(path)]
    for l in open(path, encoding='utf-8', errors='replace'):
        r = out[-1]
        if l.startswith('heat '):
            r.heat.append(l[5:].strip())
        if m := re.match(r'meminfo +([.A-Za-z][.A-Za-z ]*?):? +(\d+)', l):  # what the system thinks the program takes, in kilobytes
            r.system.setdefault(m[1], int(m[2]) / 1000)
        m = re.search(r'BENCH (\w+) (.*)', l)
        if not m and (r.begin or l.startswith('begin ')):  # without BENCH only what stands behind the first line of a test: other tables have lines that begin with "place" too
            m = re.match(r'(%s)( .*)$' % KINDS, l)
        if not m:
            continue
        if m[1] == 'begin' and r.begin:
            out.append(r := Run(path))
        r.take(m[1], m[2].rstrip())
    return out


def numbered(q):
    """The passes of a place, each with how often the same target had its turn before: the main pass goes on after the occlusion."""
    seen = {}
    for p in q:
        n = re.sub(r'\+\d+$', '', p['name'])
        k = seen[n] = seen.get(n, -1) + 1
        yield k, dict(p, name=n)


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
    files = a[:a.index('with')] if old else a
    if len(files) == 1 and len(all_ := read(files[0])) > 1:  # one after the other: each was asked for something else
        for i, r in enumerate(all_):
            print('%s%d. ' % ('\n\n' if i else '', i + 1), end='')
            show([r], None)
        return
    show([read(p)[0] for p in files], old)


def waited(places):
    """Behind the load the chip never has to wait for the processor. Where it had to, the milliseconds are too many."""
    for n, w in places.items():
        if int(w.get('idle', 0)):
            print('CAREFUL: in %s the chip had to wait for the processor in %s pictures' % (n, w['idle']))


def show(runs, old):
    now = runs[-1]
    if not now.begin:
        sys.exit('there is no test in ' + now.path)
    if not old:  # the last one before these that measured the same way
        for p in sorted(glob.glob(os.path.join(os.path.dirname(now.path) or '.', '*.log')), reverse=True):
            if os.path.abspath(p) not in [os.path.abspath(r.path) for r in runs] and p < runs[0].path:
                q = read(p)[0]
                if q.done and q.same() == now.same() and set(q.place) & set(now.place):
                    old = p
                    break
    was = read(old)[0] if old else None
    b = now.begin
    more = (', lite' if b['lite'] == '1' else '') + (', ' + b['look'] if b.get('look', 'own') != 'own' else '') + (', nothing beyond %s m' % b['near'] if b.get('near', '0') != '0' else '')
    print('%s PICTURE. %s, %s, %s %% of the lines, tier %s%s, %s pictures in each place, started in %s s, built %s' % (now.picture().upper(), b['chip'], b['screen'], b['scale'], b['tier'], more, b['pictures'], b['loaded'], b.get('built', '?')))
    if b.get('fell'):
        print('THE NEW PICTURE HAD NOT GOT THROUGH ITS START BEFORE: ' + b['fell'])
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
    if now.weight:
        print('\nmilliseconds of the graphics chip at full speed (behind a load that keeps it there; ± between the turns)')
        table(['place', 'picture', 'main pass', 'a second'], [[n, '%s ±%s' % (w['chip'], w['spread']), w['main'], '%.0f at most' % (1000 / max(.1, float(w['chip'])))] for n, w in now.weight.items()])
        waited(now.weight)
    if now.passes:
        print('\nmilliseconds of the graphics chip for every pass, drawn alone (they overlap in a picture; of a chip with time to spare they say little)')
        names = list(dict.fromkeys((p['name'], k) for q in now.passes.values() for k, p in numbered(q)))
        cells = {n: {(p['name'], k): p['alone'] for k, p in numbered(q)} for n, q in now.passes.items()}
        table(['pass'] + list(now.passes), [[a + (' again' if k else '')] + [cells[n].get((a, k), '') for n in now.passes] for a, k in names])
    if now.shown:
        print('\nshown, not measured: ' + ', '.join('%s %s %s a second' % (q['place'], q['look'], q['rate']) for q in now.shown))
    for r in runs:
        for l in r.lost:
            print('LOST: ' + l)
    parts = [p for p in dict.fromkeys(k for r in runs for pl in r.part.values() for k in pl)]
    places = [n for n in now.part]
    if parts:
        print('\nmilliseconds of the graphics chip that a picture is quicker without a part, or done otherwise; with a minus it is slower (± between the rounds)')
        key = lambda p: -mean([float(now.part[n][p]['chip']) for n in places if p in now.part[n]] or [0])
        own = lambda w: float(w['chip']) - float(w.get('load', 0))  # as on the phone's page: without the work that kept the chip awake
        rows = [['everything'] + ['%.1f' % own(now.whole[n]) if n in now.whole else '' for n in places]]
        for p in sorted(parts, key=key):
            rows.append([p] + ['%.1f ±%.1f' % (mean([float(r.part[n][p]['chip']) for r in runs if n in r.part and p in r.part[n]]), float(now.part[n][p]['spread'])) if p in now.part[n] else '' for n in places])
        table(['part'] + places, rows)
        waited(now.whole)
    if parts and all('work' in q for pl in now.part.values() for q in pl.values()):  # not in the short text
        print('\nand milliseconds that the thread which draws works, calls, thousands of triangles (while the graphics chip is slow the processor idles at some low clock, and its')
        print('milliseconds mean little: ask for "floor" as well to see what a part costs it)')
        what = lambda q: '%.2f %5s %5.0f' % (float(q['work']), q['calls'], float(q['triangles']) / 1000)
        rows = [['everything'] + [what(now.whole[n]) if n in now.whole else '' for n in places]]
        table(['part'] + places, rows + [[p] + [what(now.part[n][p]) if p in now.part[n] else '' for n in places] for p in sorted(parts, key=key)])
    if now.memory:
        print('\nmegabytes with the graphics chip')
        table(['place', 'textures', 'buffers', 'of them', 'city near', 'city far'], [[n] + [m.get(k, '') for k in ('textures', 'buffers', 'of', 'nearcity', 'farcity')] for n, m in now.memory.items()])
        if now.texture:
            print('the largest textures: ' + ', '.join('%s %s' % (t['name'], t['mb']) for t in now.texture[:14]))
    if now.system:
        print('the program as the system counts it, megabytes: ' + ', '.join('%s %.0f' % (k, v) for k, v in sorted(now.system.items(), key=lambda q: -q[1])[:9]))
    if now.offers:
        print('the driver offers: ' + now.offers)
    if any(not r.done for r in runs):
        print('one of the runs did not get to its end' + (', it was at ' + now.now if now.now else ''))


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    if len(sys.argv) < 2:
        sys.exit(open(__file__, encoding='utf-8').read().split('\nimport')[0])
    main(sys.argv[1:])
