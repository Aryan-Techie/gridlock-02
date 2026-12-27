#!/usr/bin/env python3
# What the graphics chip of a phone did during the speed test, by its own counters: how fast it ran, whether it was busy with corners or with points, what it fetched from
# memory and wrote back, and which of its units were in use. A time says that something is slow, these say why. Nothing has to be rooted, but the maker of the
# phone must have left its counters open to the shell (Mali chips of MediaTek have them).
# Of the columns: corner%, point%, core% are shares of the time in which it worked on corners, on points, and in which its cores did anything; arith%, tex%, l/s% how busy the units for
# sums, textures and memory were; "of tex", "of l/s", "of tile" and "l/sMB", "tileMB" who asked for the bytes, before the cache; a warp is sixteen points or corners at a time, kwarps those
# of points; fat% how many of all of them needed more than 32 registers, which halves their number in the core; stall% how often the chip could not write because the memory was behind: it
# doubles by turns, half a second at a time, and the same picture takes a third longer then.
#   python3 tools/phone/counters.py record out.pb 75        75 seconds of them, beside the test, or until "stop"; tools/phone/bench.sh does it when it is asked for "counters"
#   python3 tools/phone/counters.py read out.pb test.log    every place of the test, every pass of a picture and every part that was left out, if the test was asked to "trace"
#   python3 tools/phone/counters.py list                    all the counters there are
import os, re, struct, subprocess, sys
from bisect import bisect_left, bisect_right

# short name: the name the driver gives it, and whether its values add up (sum) or are a share of something (mean)
WANT = {
    'cycles': ('GPU active cycles', 'sum'), 'corners': ('Vertex iterator active', 'sum'), 'points': ('Fragment iterator active', 'sum'), 'bins': ('Tiler active cycles', 'sum'),
    'core': ('Execution core active cycles', 'sum'), 'fcore': ('Fragment active cycles', 'sum'), 'vcore': ('Non-fragment active cycles', 'sum'), 'starved': ('Fragment front-end starvation cycles', 'sum'),
    'read': ('Output external read bytes', 'sum'), 'write': ('Output external write bytes', 'sum'), 'texread': ('Texture read bytes from external memory', 'sum'),
    'lsread': ('Load/store read bytes from external memory', 'sum'), 'feread': ('Front-end read bytes from external memory', 'sum'), 'lswrite': ('Load/store write bytes', 'sum'),
    'tilewrite': ('Tile buffer write bytes', 'sum'), 'prims': ('Total input primitives', 'sum'), 'seen': ('Visible primitives', 'sum'), 'vpos': ('Position shader thread invocations', 'sum'),
    'vvar': ('Varying shader thread invocations', 'sum'), 'threads': ('Fragment threads', 'sum'), 'pixels': ('Pixels', 'sum'), 'arith': ('Arithmetic unit utilization', 'mean'),
    'texture': ('Texture unit utilization', 'mean'), 'varying': ('Varying unit utilization', 'mean'), 'loadstore': ('Load/store unit utilization', 'mean'), 'rstall': ('Output external read stall rate', 'mean'),
    'wstall': ('Output external write stall rate', 'mean'), 'nocode': ('Instruction cache misses', 'sum'), 'warps': ('Fragment warps', 'sum'), 'fat': ('Warps using more than 32 registers', 'sum'),
    'texstall': ('Texture filtering stalls', 'sum'), 'samples': ('Texture samples', 'sum'), 'late': ('Late ZS tested quads', 'sum'), 'quads': ('Rasterized fine quads', 'sum'),
    'cores': ('Shader core count', 'mean')}
# What the driver gives as the mean of the shader cores, not as their sum
EACH = {'texread', 'lsread', 'feread', 'lswrite', 'tilewrite', 'threads', 'warps', 'fat', 'samples', 'late', 'quads'}


def fields(b):
    """One message in the wire format of protocol buffers: number, kind and value of its fields."""
    i, n = 0, len(b)

    def var():
        nonlocal i
        r = s = 0
        while True:
            c = b[i]
            i += 1
            r |= (c & 127) << s
            s += 7
            if c < 128:
                return r
    while i < n:
        k = var()
        f, w = k >> 3, k & 7
        if w == 0:
            yield f, var()
        elif w == 1:
            yield f, b[i:i + 8]
            i += 8
        elif w == 2:
            l = var()
            yield f, b[i:i + l]
            i += l
        elif w == 5:
            yield f, b[i:i + 4]
            i += 4
        else:
            raise ValueError('not a trace')


def first(b, k, other=None):
    return next((v for f, v in fields(b) if f == k), other)


def names(descriptor):
    o = {}
    for f, v in fields(descriptor):
        if f == 1:
            o[first(v, 1, 0)] = first(v, 2, b'').decode()
    return o


def adb(*a, **k):
    return subprocess.run(['adb', *a], check=True, stdout=subprocess.PIPE, env=dict(os.environ, MSYS_NO_PATHCONV='1'), **k).stdout


START = '(LD_LIBRARY_PATH=/vendor/lib64/$(getprop ro.board.platform):/vendor/lib64:/system/lib64 timeout %d gpu_counter_producer >/dev/null 2>&1 &); sleep 1.5; '


def offered():
    """Every counter the driver knows: number and name."""
    b = adb('exec-out', START % 5 + 'perfetto --query-raw | cat')
    for f, v in fields(b):
        if f == 2:
            d = first(v, 1, b'')
            if first(d, 1) == b'gpu.counters':
                return names(first(d, 5, b''))
    sys.exit('this phone does not show the counters of its graphics chip')


def record(out, seconds):
    by = {n: i for i, n in offered().items()}
    ids = [by[n] for n, _ in WANT.values() if n in by]
    lost = [n for n, _ in WANT.values() if n not in by]
    if lost:
        print('not offered: ' + ', '.join(lost), file=sys.stderr)
    cfg = ('buffers { size_kb: 32768 fill_policy: RING_BUFFER }\ndata_sources { config { name: "gpu.counters" gpu_counter_config { counter_period_ns: 1000000 %s } } }\n'
           'duration_ms: %d\nwrite_into_file: true\nfile_write_period_ms: 1000\n') % (' '.join('counter_ids: %d' % i for i in ids), seconds * 1000)
    T = '/data/misc/perfetto-traces/gridlock.pb'
    adb('shell', 'rm -f %s; %s perfetto --txt -c - -o %s 2>&1 | tail -1' % (T, START % (seconds + 6), T), input=cfg.encode())
    with open(out, 'wb') as f:
        f.write(adb('exec-out', 'cat %s; rm -f %s' % (T, T)))
    print('%s, %d bytes' % (out, os.path.getsize(out)))


class Trace:
    def __init__(self, path):
        self.t, self.v = {}, {}
        name, clock, skew = {}, 6, {}  # clock: which one the samples go by; skew: how far each of the phone's clocks is behind the one of the test, seconds
        for f, p in fields(open(path, 'rb').read()):
            if f != 1:
                continue
            at, events = 0, []
            for g, v in fields(p):
                if g == 8:
                    at = v * 1e-9
                if g == 52:
                    events.append(v)
                if g == 58:
                    clock = v
                if g == 6 and not skew:
                    now = {q[1]: q[2] for q in (dict(fields(w)) for h, w in fields(v) if h == 1)}
                    skew = {k: (now[3] - x) * 1e-9 for k, x in now.items() if 3 in now}
            for e in events:
                for g, v in fields(e):
                    if g == 1:
                        name.update(names(v))
                    if g == 2:
                        q = dict(fields(v))
                        x = q[2] if 2 in q else struct.unpack('<d', q[3])[0] if 3 in q else 0
                        self.t.setdefault(q.get(1, 0), []).append(at + skew.get(clock, 0))
                        self.v.setdefault(q.get(1, 0), []).append(x)
        by = {n: i for i, n in name.items()}
        self.id = {k: by[n] for k, (n, _) in WANT.items() if by.get(n) in self.t}

    def between(self, a, b):
        """What was counted from a to b. A sample tells of the time since the one before it; at the edges it is shared out."""
        o = {}
        for k, i in self.id.items():
            t, v = self.t[i], self.v[i]
            s = w = 0
            for j in range(max(1, bisect_left(t, a)), min(len(t), bisect_right(t, b) + 1)):
                span = t[j] - t[j - 1]
                part = max(0, min(b, t[j]) - max(a, t[j - 1]))
                if span <= 0 or part <= 0:
                    continue
                if WANT[k][1] == 'sum':
                    s += v[j] * part / span
                else:
                    s, w = s + v[j] * part, w + part
            o[k] = s if WANT[k][1] == 'sum' else s / w if w else 0
        for k in EACH & o.keys():
            o[k] *= o.get('cores') or 1
        return o


COLUMNS = (  # what a line says of one picture: heading, width, digits, value
    ('ms', 7, 2, lambda o, g, n, s: s * 1000 / n), ('MHz', 5, 0, lambda o, g, n, s: g('cycles') / 1e6 / s), ('Mcycles', 8, 1, lambda o, g, n, s: g('cycles') / 1e6 / n),
    ('corner%', 8, 0, lambda o, g, n, s: 100 * g('corners') / g('cycles')), ('point%', 7, 0, lambda o, g, n, s: 100 * g('points') / g('cycles')), ('core%', 6, 0, lambda o, g, n, s: 100 * g('core') / g('cycles')),
    ('arith%', 7, 0, lambda o, g, n, s: g('arith')), ('tex%', 5, 0, lambda o, g, n, s: g('texture')), ('l/s%', 5, 0, lambda o, g, n, s: g('loadstore')),
    ('readMB', 7, 1, lambda o, g, n, s: g('read') / 1e6 / n), ('of tex', 7, 1, lambda o, g, n, s: g('texread') / 1e6 / n), ('of l/s', 7, 1, lambda o, g, n, s: g('lsread') / 1e6 / n),
    ('of tile', 8, 1, lambda o, g, n, s: g('feread') / 1e6 / n), ('writeMB', 8, 1, lambda o, g, n, s: g('write') / 1e6 / n), ('l/sMB', 7, 1, lambda o, g, n, s: g('lswrite') / 1e6 / n),
    ('tileMB', 7, 1, lambda o, g, n, s: g('tilewrite') / 1e6 / n), ('kprims', 7, 0, lambda o, g, n, s: g('prims') / 1e3 / n), ('kseen', 6, 0, lambda o, g, n, s: g('seen') / 1e3 / n),
    ('kpos', 6, 0, lambda o, g, n, s: g('vpos') / 1e3 / n), ('kvar', 6, 0, lambda o, g, n, s: g('vvar') / 1e3 / n), ('kwarps', 7, 0, lambda o, g, n, s: g('warps') / 1e3 / n),
    ('Mpixel', 7, 2, lambda o, g, n, s: g('pixels') / 1e6 / n), ('fat%', 5, 0, lambda o, g, n, s: 100 * g('fat') / (g('warps') + (g('vpos') + g('vvar')) / 16 or 1)),
    ('stall%', 7, 0, lambda o, g, n, s: g('wstall')))
HEAD = '%-14s' % '' + ''.join(h.rjust(w) for h, w, _, _ in COLUMNS)


def line(name, o, seconds, n):
    """n pictures took so many seconds and counted o"""
    g = lambda k: o.get(k, 0) or (1 if k == 'cycles' else 0)
    return '%-14s' % name + ''.join('%*.*f' % (w, d, f(o, g, n, seconds)) for _, w, d, f in COLUMNS)


def keys(s):
    return dict(re.findall(r'(\w+)=("[^"]*"|\S+)', s))


def read(path, log):
    t = Trace(path)
    passes, blocks, parts = {}, {}, {}
    todo = []
    for l in open(log, encoding='utf-8', errors='replace'):
        m = re.search(r'BENCH (\w+) (.*)', l)
        if not m:
            continue
        kind, k = m[1], keys(m[2])
        if kind == 'span':
            todo.append((k['place'], float(k['from']), float(k['till']), int(k['pictures'])))
        elif kind == 'pass':
            passes[k['place'], int(k['i'])] = k['name']
        elif kind == 'beat' and k['how'] == 'alone':
            at = float(k['at'])
            for i, a, b in re.findall(r' (\d+):([\d.]+):([\d.]+)', m[2]):
                blocks.setdefault((k['place'], int(i)), []).append((at + float(a) / 1000, at + float(b) / 1000))
        elif kind == 'turns':
            t2 = lambda q: [tuple(map(float, x.split(':'))) + (int(k['pictures']),) for x in q.split('/')]
            parts.setdefault(k['place'], []).append((k['part'], t2(k['whole']), t2(k['without'])))
    print('A picture in every place\n' + HEAD)
    for name, a, b, n in todo:
        print(line(name, t.between(a, b), b - a, n))

    def add(list_):
        o, s, n = {}, 0, 0
        for q in list_:
            for k, v in t.between(q[0], q[1]).items():
                o[k] = o.get(k, 0) + (v if WANT[k][1] == 'sum' else v * (q[1] - q[0]))
            s, n = s + q[1] - q[0], n + (q[2] if len(q) > 2 else 1)
        return {k: v if WANT[k][1] == 'sum' else v / (s or 1) for k, v in o.items()}, s, n
    seen = None
    for (place, i), l in blocks.items():
        if place != seen:
            print('\n%s, every pass by itself\n%s' % (place, HEAD))
            seen = place
        o, s, n = add(l)
        if s:
            print(line(passes.get((place, i), str(i)), o, s, n))
    SAVED = (('readMB', 'read', 1e6), ('writeMB', 'write', 1e6), ('l/sMB', 'lswrite', 1e6), ('kprims', 'prims', 1e3), ('kpos', 'vpos', 1e3), ('kwarps', 'warps', 1e3))
    for place, l in parts.items():
        o, s, n = add([x for q in l for x in q[1]])
        print('\n%s, pictures that stand still\n%s\n%s' % (place, HEAD, line('everything', o, s, n)))
        rows = []
        for part, whole, without in l:
            w, v = ([t.between(x[0], x[1]) for x in q] for q in (whole, without))
            n = whole[0][2]
            (a, da), (b, db) = (quick([x['cycles'] / 1e6 / n for x in q]) for q in (w, v))
            rows.append((a - b, '%-14s%8.1f%6.1f' % (part, a - b, (da * da + db * db) ** .5) + ''.join('%9.1f' % ((sum(x[k] for x in w) / len(w) - sum(x[k] for x in v) / len(v)) / u / n) for _, k, u in SAVED)))
        print('\n%s, what a picture is spared without a part\n%-14s%8s%6s' % (place, '', 'Mcycles', '+-') + ''.join(h.rjust(9) for h, _, _ in SAVED))
        for _, r in sorted(rows, reverse=True):
            print(r)


def quick(v):
    """The mean of the quickest third, and how far that lies apart: see Bench::quick() in shared/bench.inc"""
    v = sorted(v)[:(len(v) + 2) // 3]
    return sum(v) / len(v), (v[-1] - v[0]) / 2


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['record'] and len(a) == 3:
        record(a[1], int(a[2]))
    elif a[:1] == ['read'] and len(a) == 3:
        read(a[1], a[2])
    elif a[:1] == ['stop']:
        subprocess.run(['adb', 'shell', 'pkill -INT -x perfetto'])
    elif a[:1] == ['list']:
        for i, n in sorted(offered().items()):
            print(i, n)
    else:
        sys.exit(open(__file__, encoding='utf-8').read().split('\nimport')[0])
