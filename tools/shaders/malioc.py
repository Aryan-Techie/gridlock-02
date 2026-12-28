#!/usr/bin/env python3
"""What every shader costs on the Mali chips of phones: asks Arm's offline compiler (malioc) and prints a line for each.

  bash tools/shaders/malioc_get.sh                                       fetches malioc from Arm's own site into work/malioc
  LAB_ES=1 LAB_TIER=0 bash tools/lab/lab.sh shaders work/texts           writes down the shaders as a phone gets them
  python3 tools/shaders/malioc.py work/texts                             the tables
  ... -c Mali-G615,Mali-G57,Mali-G52    for these chips, the first one is the owner's
  ... -m path/to/malioc    -o folder    where malioc is, if not in work/malioc or in the PATH; keeps its full reports
  ... -k wall,look         only shaders with one of these words in their name
  ... --notes TITLE        as notes of a run on GitHub, whose files and logs cannot be read everywhere

How to read it: cycles of ONE core of the chip for ONE point (or corner), by the unit that does the work: A sums, LS memory, V values handed over from the corners, T textures. The units work side
by side, so the largest of the four is what counts, and it is named. First the longest way through the shader, then the shortest; "?" where a loop has no known end. A phone with two cores does
twice as much. r: registers of a point; more than 32 halve how many points the chip can hold. s: bytes a point spills to memory, which is always bad. h: how many percent of the sums are done
in 16 bits. discard: it throws points away; late depth: it changes the depth; reads colour: it reads the picture it draws into. A vertex shader has two halves: "place" runs for every corner,
"rest" only for those of triangles that show.
"""
import concurrent.futures as cf
import hashlib
import json
import os
import shutil
import subprocess
import sys

UNIT = (('A', ('arith_total', 'arithmetic')), ('LS', ('load_store',)), ('V', ('varying',)), ('T', ('texture',)))
HALF = {'Position': 'place', 'Varying': 'rest', 'Main': ''}
FLAG = (('modifies_coverage', 'discard'), ('uses_late_zs_update', 'late depth'), ('reads_color_buffer', 'reads colour'), ('has_side_effects', 'writes elsewhere'))


def number(x):
    return '?' if x is None else '.0' if x < .005 else ('%.2f' % x).lstrip('0') if x < 9.995 else '%.0f' % x


def way(perf, which):
    """The cycles of one way through a shader, by unit, and which unit is the limit."""
    c = dict(zip(perf['pipelines'], perf[which]['cycle_count']))
    v = [next((c[p] for p in names if p in c), 0) for _, names in UNIT]
    return v, None if None in v else UNIT[max(range(4), key=lambda i: v[i])][0]


def ask(malioc, chip, path, keep):
    """The answers of malioc about one text: a list of (half, numbers of a line), or a complaint."""
    kind = '--fragment' if path.endswith('.frag') else '--vertex'
    run = subprocess.run([malioc, '--core', chip, kind, '--format', 'json', path], capture_output=True, text=True, errors='replace')
    if keep:
        for form, more in (('json', None), ('txt', ['--detailed'])):
            text = run.stdout if more is None else subprocess.run([malioc, '--core', chip, kind, *more, path], capture_output=True, text=True, errors='replace').stdout
            with open(keep + '.' + form, 'w') as f:
                f.write(text)
    try:
        shader = json.loads(run.stdout)['shaders'][0]
        lines = []
        for v in shader['variants']:
            p = {q['name']: q['value'] for q in shader['properties'] + v['properties']}
            far, limit = way(v['performance'], 'longest_path_cycles')
            near, _ = way(v['performance'], 'shortest_path_cycles')
            spill = p.get('stack_spill_bytes') or ('yes' if p.get('has_stack_spilling') else 0)
            lines.append((HALF.get(v['name'], v['name'].lower()), tuple(far), limit or '', tuple(near), p.get('work_registers_used') or 0, spill, p.get('fp16_arithmetic'), tuple(w for k, w in FLAG if p.get(k))))
        return lines
    except (ValueError, KeyError, IndexError, TypeError) as e:
        try:
            said = [str(x) for s in json.loads(run.stdout).get('shaders', []) for x in s.get('errors', [])]
        except ValueError:
            said = []
        return ' / '.join(said) or '%s; code %d; it said: %s' % (repr(e), run.returncode, (run.stdout + run.stderr).strip()[:1500])


def tables(malioc, chip, texts, keep):
    """{path: text} -> the lines of the table for this chip, and the complaints. Equal texts are asked about once and share a line, as do those of one folder that cost the same."""
    first, code = {}, {}
    for p, t in texts.items():
        code[p] = (p[-5:], hashlib.sha1(t.encode()).hexdigest())
        first.setdefault(code[p], p)
    with cf.ThreadPoolExecutor(os.cpu_count()) as pool:
        def one(p):
            to = os.path.join(keep, chip, p.replace(os.sep, '__')) if keep else None
            return ask(malioc, chip, os.path.join(ROOT, p), to)
        if keep:
            os.makedirs(os.path.join(keep, chip), exist_ok=True)
        answer = dict(zip(first, pool.map(one, first.values())))
    bad, group, also = [], {}, {}
    for p in texts:
        a = answer[code[p]]
        if os.path.dirname(first[code[p]]) != os.path.dirname(p) and not isinstance(a, str):  # it stands in the line of the first folder that has it
            also[first[code[p]]] = also.get(first[code[p]], 0) + 1
            continue
        if isinstance(a, str):
            bad.append('%s, %s: %s' % (chip, p, a))
            continue
        folder, name = os.path.split(p[:-5])
        for line in a:
            group.setdefault((p[-5:] == '.vert', line, folder), []).append((name, p))
    out = []
    for vert in (False, True):
        rows = [(k, n) for k, n in group.items() if k[0] == vert]
        if not rows:
            continue
        out.append('%-34s %5s %5s %5s %5s %-3s| %5s %5s %5s %5s |  r   s   h' % ('CORNERS' if vert else 'POINTS', 'A', 'LS', 'V', 'T', '', 'A', 'LS', 'V', 'T'))
        for (_, (half, far, limit, near, regs, spill, small, flags), folder), owners in sorted(rows, key=lambda r: -max(x or 0 for x in r[0][1][1])):
            names, more = [n for n, _ in owners], sum(also.get(p, 0) for _, p in owners)
            label = (folder + ': ' if folder else '') + (', '.join(names[:3]) + ' and %d more' % (len(names) - 3) if len(names) > 4 else ', '.join(names)) + (' (+%d)' % more if more else '') + (' ' + half if half else '')
            out.append('%-34s %5s %5s %5s %5s %-3s| %5s %5s %5s %5s | %2d %3s %3s %s' % (label, *map(number, far), limit, *map(number, near), regs, spill or '-', '-' if small is None else small, ' '.join(flags)))
    return [l.rstrip() for l in out], bad


def notes(title, lines, kind='notice'):
    """GitHub shows ten notes of a kind for every step, and cuts each after 4096 letters."""
    blocks, size = [[]], 0
    head = lines[0] if len(lines) > 1 else ''
    for l in lines:
        if size + len(l) > 3700:
            blocks.append([head] if head else [])
            size = 0
        blocks[-1].append(l[:3600])
        size += len(l) + 1
    for i, b in enumerate(blocks):
        print('::%s title=%s::%s' % (kind, (title + (' %d of %d' % (i + 1, len(blocks)) if len(blocks) > 1 else '')).replace(',', ' ').replace(':', ' '), '%0A'.join(l.replace('%', '%25') for l in b)))


def main(a):
    global ROOT
    take = lambda k: a.pop(a.index(k) + 1) if k in a and a.index(k) + 1 < len(a) else None
    chips = (take('-c') or 'Mali-G615,Mali-G57,Mali-G52').split(',')
    malioc, keep, title, only = take('-m') or os.environ.get('MALIOC') or 'work/malioc/malioc', take('-o'), take('--notes'), take('-k')
    folders = [x for x in a if not x.startswith('-')]
    malioc = shutil.which(malioc) or shutil.which('malioc')
    if not malioc or len(folders) != 1:
        sys.exit(__doc__ if len(folders) != 1 else 'malioc is not there; bash tools/shaders/malioc_get.sh fetches it')
    ROOT = folders[0]
    texts = {}
    for at, _, files in sorted(os.walk(ROOT)):
        for f in sorted(files):
            p = os.path.relpath(os.path.join(at, f), ROOT)
            if f.endswith(('.frag', '.vert')) and (not only or any(w in p for w in only.split(','))):
                texts[p] = open(os.path.join(ROOT, p), encoding='utf-8', errors='replace').read()
    if not texts:
        sys.exit('no shaders in ' + ROOT)
    wrong = []
    for chip in chips:
        lines, bad = tables(malioc, chip, texts, keep)
        wrong += bad
        if title:
            notes('%s %s' % (title, chip), lines)
        else:
            print('\n%s, cycles of one core: the longest way | the shortest\n%s' % (chip, '\n'.join(lines)))
    if wrong and title:
        notes(title + ' does not compile', wrong, 'error')
    for w in [] if title else wrong:
        print(w, file=sys.stderr)
    return 1 if wrong else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
