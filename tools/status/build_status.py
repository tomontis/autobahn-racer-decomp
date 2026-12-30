#!/usr/bin/env python3
"""Writes the data behind the project status page (status/README.md): every function of ar.bin and d3d.vd
with its port state and matching result, the matching results, and the check suites.

usage: python3 tools/status/build_status.py [--no-compile]
  Compiles each matching target (matching/targets.tsv) with the game's compiler (tools/matching/cl6.sh, a
  copy per option set in status/build/) and compares it with the original (tools/matching/cmpfn.py -q, and -s
  for the stack-blind score). --no-compile reuses the objects already in status/build/, if they are the current
  sources' (their .done file holds the hash of the source, the headers, the options and the compile scripts).
A file that doesn't compile ends the run with exit code 1, and no CSV file is written (AUDIT.md H1, 2026-12-29: the
object of an earlier run had been compared instead).
Inputs: analysis/inventory.tsv (ar.bin), analysis/export_d3d/bodies.tsv (d3d.vd), ports/*.tsv (live ports and
how each was verified), analysis/vdcrt_pairs.tsv (d3d.vd's runtime functions), matching/targets.tsv,
status/checks.tsv and status/plan.tsv (kept by hand).
Outputs: status/functions.csv, status/matching.csv, status/checks.csv (checks.tsv plus the relocation check
and the whole-file comparison made here), status/plan.csv; prints a summary. The originals must be the known ones. Exit
code 1 when a function or a whole file differs; whole files not built from the current sources only show as "not run"."""
from concurrent.futures import ThreadPoolExecutor
import csv, datetime, glob, hashlib, os, re, shutil, subprocess, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'matching'))
import cmpfn, linkbuild, wholefile

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
OUT = os.path.join(ROOT, 'status')


def tsv(path):
    rows = [l.rstrip('\n').split('\t') for l in open(os.path.join(ROOT, path)) if l.strip() and not l.startswith('#')]
    return [dict(zip(rows[0], r + [''] * (len(rows[0]) - len(r)))) for r in rows[1:]]   # empty last fields


JOBS = 8
VERIFIED = ('both', 'selftest', 'screenshot', 'checkpoints', 'none')      # ports/*.tsv, verified_by
# the finished lists of the originals' functions; one changed on purpose gets its new SHA-256 here (shasum -a 256)
LISTS = {'analysis/inventory.tsv': '24bd5ad2e5ce4de4ef26ea6e941d3d5569321cf6573511903266736751d7a14a',
         'analysis/export_d3d/bodies.tsv': '537371ce296bf43a0a4a6e2ac1fe877dff822c83e84ed7a8c119e9c501a96e6f',
         'analysis/vdcrt_pairs.tsv': 'b4d707c2ab38825b7b6269d3f4acaa770088d179bbdf938fa5851d5a09c36185'}
STATES = {('ar.bin', 'byte-identical'): 1502, ('ar.bin', 'rebuilt'): 272, ('ar.bin', 'kept original'): 134, ('ar.bin', 'compiler-generated'): 669,
          ('d3d.vd', 'byte-identical'): 269, ('d3d.vd', 'rebuilt'): 187, ('d3d.vd', 'kept original'): 56, ('d3d.vd', 'compiler-generated'): 4}
UNCHECKED = 65      # references of functions whose name cmpfn.py finds in no table
NAMES = {'symbols.tsv': 2134, 'symbols_vd.tsv': 498}      # rows of the tables of names: one lost by accident is an error
PORTS = '25e186f0f4f11740a72397c1b95c49c9c8c95d3e8615343217ccda1e7aaa6dcf'      # SHA-256 of ports/*.tsv in the order of their names (finished: the C port is frozen)
COMMENTS = 2500      # addresses in the source's comments that comments() must at least find to compare (about 2,660 on 2026-12-30)
ROWS = {'ar.bin': 1502, 'd3d.vd': 269}      # functions in matching/targets.tsv: a row lost by accident is an error


OPERATORS = {'4': '=', '5': '>>', '6': '<<', '8': '==', '9': '!=', 'A': '[]', 'D': '*', 'G': '-', 'H': '+', 'K': '/', 'X': '*=', 'Y': '+=', 'Z': '-='}
COMPILERS = {'_G': 'deleting destructor', '_E': 'deleting destructor', '_H': 'constructor iterator', '_I': 'destructor iterator', '_D': 'destructor'}
# targets.tsv's names that describe the function or give the original's form instead of repeating the symbol's name
NAMED_OTHERWISE = {0x4048F0, 0x404920, 0x410E20, 0x415A50, 0x420A00, 0x420B10, 0x42C4D0, 0x464EB0, 0x464ED0, 0x100055B0, 0x100055C0, 0x100055D0,
                   0x1000DDF0, 0x10015590, 0x100155E0}


# and those whose class is another than the symbol's (folded with it, or the source's class is a part or a stand-in of the one named)
OTHER_CLASS = {0x402960, 0x437B50, 0x45B830, 0x10002000}


def fits(symbol, name, other_class=False):
    """whether the name column says the same as the symbol: its class, and the function's name, the operator, or what kind of function it is.
    symbol is the object's; of a global object's start-up code (_$E1 ...) it says nothing, so any name passes there"""
    c = re.match(r'(?:\?\?_?[A-Z0-9]|\??\w+@)([A-Za-z_]\w*)(?:@|$)', symbol)      # ?f@Class@, ??0Class@
    if c and not other_class and not re.search(r'\b' + c[1] + r'\b', name): return False
    m = re.match(r'\?\?(_?\w)', symbol)
    if not m:
        m = re.match(r'[?_]*([A-Za-z]\w*|\$E)', symbol)       # $E: the start-up code of a global object
        return bool(m) and (m[1] == '$E' or m[1] in name or m[1] in name.replace(' ', '_'))
    if m[1] == '0': return bool(re.search(r'(\w+)::\1\b|constructor', name))
    if m[1] == '1': return '~' in name or 'destructor' in name
    if m[1] in COMPILERS: return COMPILERS[m[1]] in name
    return m[1] in OPERATORS and bool(re.search(re.escape('operator' + OPERATORS[m[1]]) + r'(?![=+*/<>-])', name))


def startup(obj):
    """{symbol: words its name needs} for the start-up code of global objects (_$E1 ...), from the object's references: what is handed to
    atexit is the destructor's call; what other start-up code calls is the constructor's call, or the registration if it calls atexit
    itself; what nothing in the file calls is the initialiser. With each the variables (global ones and functions' own static ones) that it,
    or the start-up code it calls or hands over, refers to"""
    secs, syms, byidx = cmpfn.coff(obj)
    refs, code = {}, {s[0] for s in syms if s[3] >> 4 == 2}
    for name, value, secno, typ, _ in syms:
        if secno <= 0 or typ >> 4 != 2: continue
        end = min([s[1] for s in syms if s[2] == secno and s[1] > value and s[3] >> 4 == 2] + [len(secs[secno - 1][1])])
        refs[name] = [(byidx[i][0], t) for r, i, t in secs[secno - 1][2] if value <= r < end]
    stub = {n for n in refs if n.startswith('_$E')}
    exits = {n for n in refs if any(x == '_atexit' for x, _ in refs[n])}
    given = {x for n in exits for x, t in refs[n] if t == 6 and x in stub}
    called = {x for n in stub for x, t in refs[n] if t == 0x14 and x in stub}
    def variables(n, seen):
        seen.add(n)
        for x, _ in refs[n]:
            if x in stub and x not in seen: variables(x, seen)
        return {m[1] for k in seen for x, _ in refs[k] if x not in code for m in [re.match(r'(?:_?\?|_)([a-zA-Z]\w*)(?:@|$|\$S)', x)] if m}
    kind = {n: ('destructor',) if n in given else ('registration',) if n in called and n in exits else ('constructor',) if n in called
            else ('initialiser', 'start-up') for n in stub}
    def group(n):
        g = {n}
        while True:
            more = g | {x for k in g for x, _ in refs[k] if x in stub} | {k for k in stub for x, _ in refs[k] if x in g}
            if more == g: return min(g)
            g = more
    return {n: (kind[n], variables(n, set()), group(n)) for n in stub}


def called(sym):
    """what a table's text may call a symbol: {Class::name} or {name}, for a function's own static also the function"""
    s = re.sub(r'^\w+\.\w+:', '', sym)
    owner = re.search(r'@\?\w+@?\?\?(\w+)@(\w*)@', s)
    inside = {owner[2] + '::' + owner[1] if owner[2] and not owner[2].isdigit() else owner[1]} if owner else set()
    m = re.match(r'\?\?(_?\w)(?:\?\$)?(\w+)@', s)
    if m: return inside | ({m[2] + '::' + m[2]} if m[1] == '0' else {m[2] + '::~' + m[2]} if m[1] == '1' else {m[2] + '::operator'})
    m = re.match(r'_?\?(\w+)@(\w*)@', s)
    if m: return inside | {m[2] + '::' + m[1] if m[2] and not owner else m[1]}
    return inside | {re.sub(r'@\d+$', '', s.lstrip('_'))}


def source():
    """the files of matching/ with source (aiupdate.cpp is an old draft)"""
    return [f for x in ('cpp', 'c', 'h') for f in sorted(glob.glob(os.path.join(ROOT, 'matching', '*.' + x))) if os.path.basename(f) != 'aiupdate.cpp']


def comments(at, full):
    """the addresses in the source's comments against the tables (symbols.tsv, symbols_vd.tsv) and the objects' own names for
    targets.tsv's. Before the code ('// orig 0x...', at the first such line of a comment): a function with that address must
    be defined, up to the next such comment, inside a class too. Behind a declaration or a one-line function: the name
    declared must have it. '(its initialiser', '(inline' or '(the scalar deleting destructor' after the address says that the
    compiler made that code; then it must be such code's (the tables' _$E numbers, or ??_G). Not noticed: a variable that no
    table has, an exchange among functions of one name, an operator's address instead of such code's, a list's addresses
    after the first. Returns the number of comments compared, and what is wrong"""
    where, n = {}, 0
    at = {int(a, 16): {w.split('::')[-1] for w in s} for a, s in at.items()}
    for a, s in full.items(): at.setdefault(int(a, 16), set()).update(w.split('::')[-1] for w in called(s) if w)
    for a, s in at.items():
        for w in s: where.setdefault((w, a >= 0x10000000), set()).add(a)
    odd = []
    for f in source():
        s = open(f, encoding='latin-1').read()
        code = re.sub(r'//[^\n]*|/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m[0]), s, flags=re.S)       # the same places, without comments
        heads = []
        for m in re.finditer(r'(?:^[ \t]*//[^\n]*\n)+|^/\*.*?\*/', s, re.M | re.S):
            h = re.search(r'^[ \t]*(?://|/\*) orig 0x([0-9A-Fa-f]{6,8})\b(?!-0x)( \((?:its initialiser|inline|the scalar deleting destructor)\b)?', m[0], re.M)
            if h: heads.append((m.end(), m.start(), h))
        for i, (end, start, h) in enumerate(heads):
            n += 1
            have, body = at.get(int(h[1], 16), set()), code[end:heads[i + 1][1] if i + 1 < len(heads) else len(code)]
            name = '(?<!\\w)_*(?:%s)' % '|'.join(r'operator\b[^(]*(?:\(\))?' if w == 'operator' else re.escape(w) + ('' if w[-1] != 'A' else '|' + re.escape(w[:-1])) for w in have)   # (windows.h's ...A)
            made = h[2] and all(w == 'operator' or w.startswith('$E') for w in have)
            if not have or not made and not re.search(r'^[ \t]*(?!return\b|if\b|while\b|for\b|else\b|switch\b|[ \t])[^\n;=]*%s\s*(?:\((?!\w*\)?;)[^;{}]*\{|(?:\[[^\]]*\]\s*)*(?:=|;))' % name, body, re.M):
                odd.append('%s: orig 0x%s (%s)' % (os.path.basename(f), h[1], ' '.join(sorted(have)) or 'not in the tables'))
        for m in re.finditer(r'^(?![ \t]*(?://|/\*|\*))(.*?\S)[ \t]*(?://|/\*) (?:orig )?0x([0-9A-Fa-f]{6,8})\b(?!-0x|\w)(?:, 0x[0-9A-Fa-f]{6,8})*', s, re.M):
            decl, a = m[1], int(m[2], 16)
            w = re.search(r'(\boperator\b|~?\w+)[^\w(]*\((?!\*)', decl.split('=')[0]) if '(' in decl.split('=')[0] and 'operator' not in decl else None
            w = 'operator' if 'operator' in decl else w[1] if w else (re.findall(r'\w+', re.sub(r'\[[^\]]*\]', '', re.split(r'[=,(]', decl)[0])) or [''])[-1]
            known = where.get((w, a >= 0x10000000))
            if known is None or '(' not in decl and decl[0] in ' \t' and not (w.startswith('g_') or 'static' in decl): continue     # (a member)
            n += 1
            if a not in known: odd.append('%s: %s, 0x%s (%s)' % (os.path.basename(f), w, m[2], ' '.join('0x%X' % x for x in sorted(known))[:60]))
    return n, odd


def run_targets(compile_):
    # Compiles (one per file and option set), then compares, each in a pool (2026-12-28; serial before: same results and
    # row order, minutes instead of seconds). The frame-blind score is only computed where the function differs.
    ts = tsv('matching/targets.tsv')
    full, objects = {}, set()
    def where(t):
        stem = os.path.splitext(t['file'])[0]           # .cpp and .c sources
        return stem, os.path.join(OUT, 'build', stem + '_' + re.sub(r'\W', '', t['options']))
    def current(t):
        h = hashlib.sha256()
        h.update(t['options'].encode())
        for f in [os.path.join(ROOT, 'matching', t['file']), os.path.join(ROOT, 'tools', 'matching', 'cl6.sh'), os.path.join(ROOT, 'tools', 'msvcenv.sh')] + \
                 sorted(glob.glob(os.path.join(ROOT, 'matching', '*.h'))):
            h.update(os.path.basename(f).encode() + b'\0' + open(f, 'rb').read())
        return h.hexdigest()
    def build(t):
        """compiles; returns None, or the compiler's messages when there is no object"""
        stem, d = where(t)
        os.makedirs(d, exist_ok=True)
        obj, now = os.path.join(d, stem + '.obj'), current(t)
        for f in [obj, os.path.join(d, stem + '.cod'), os.path.join(d, '.done')] + glob.glob(os.path.join(d, '*.h')):   # nothing of an earlier run
            if os.path.exists(f): os.remove(f)
        for f in [t['file']] + glob.glob(os.path.join(ROOT, 'matching', '*.h')):
            shutil.copy(os.path.join(ROOT, 'matching', os.path.basename(f)), d)
        r = subprocess.run([os.path.join(ROOT, 'tools', 'matching', 'cl6.sh'), os.path.join(d, t['file'])]
                           + t['options'].split(), capture_output=True, text=True, errors='replace')
        if r.returncode or not os.path.exists(obj): return (r.stdout + r.stderr).strip() or 'no output'
        open(os.path.join(d, '.done'), 'w').write(now)
    def usable(t):
        stem, d = where(t)
        try: return open(os.path.join(d, '.done')).read() == current(t) and os.path.exists(os.path.join(d, stem + '.obj'))
        except OSError: return False
    def compare(t):
        stem, d = where(t)
        obj = os.path.join(d, stem + '.obj')
        objects.add(obj)
        cmp = os.path.join(ROOT, 'tools', 'matching', 'cmpfn.py')
        q = subprocess.run(['python3', cmp, '-q', obj, t['symbol'], t['addr']], capture_output=True, text=True).stdout
        r = dict(addr=t['addr'].lower().rjust(8, '0'), name=t['name'], file='matching/' + t['file'],
                 options=t['options'], note=t['note'])
        full[r['addr']] = (re.search(r'^(?:MATCH|DIFFER) (\S+) at ', q, re.M) or ['', ''])[1]     # the object's symbol
        m = re.search(r'^MATCH .*\((\d+) bytes, \d+ masked; relocations (\d+) checked(?:, unchecked: (.*)\))?', q, re.M)
        if m:
            r['unchecked'] = len((m.group(3) or '').split())
            r.update(result='byte-identical', size=m.group(1), rebuilt=m.group(1), same_pct='100.0',
                     stackblind_pct='100.0', relocs=m.group(2), relocs_wrong='0')
        elif re.search(r'^DIFFER .*bytes equal but (\d+) relocations point elsewhere', q, re.M):   # the right code, a wrong call or global
            size = '' ; w = re.search(r'bytes equal but (\d+) relocations', q).group(1)
            m = re.search(r'relocations (\d+) checked', q)
            r.update(result='wrong target', size=size, rebuilt=size, same_pct='100.0', stackblind_pct='100.0',
                     relocs=str(int(m.group(1)) + int(w)) if m else w, relocs_wrong=w)
        else:
            s = subprocess.run(['python3', cmp, '-q', '-s', obj, t['symbol'], t['addr']], capture_output=True, text=True).stdout
            m = re.search(r'rebuilt (\d+) bytes, original (\d+); same ([\d.]+)%', q)
            ms = re.search(r'same ([\d.]+)%', s)
            mr = re.search(r'relocations (\d+) checked, (\d+) wrong', q)
            if not m:
                raise SystemExit('build_status: no result for %s %s: %s' % (t['file'], t['symbol'], q or 'no output'))
            r.update(result='differs', size=m.group(2), rebuilt=m.group(1), same_pct=m.group(3),
                     stackblind_pct=ms.group(1) if ms else '', relocs=mr.group(1) if mr else '',
                     relocs_wrong=mr.group(2) if mr else '')
        return r
    with ThreadPoolExecutor(JOBS) as ex:
        one = list({where(t)[1]: t for t in ts}.values())       # one compile per file and option set
        if compile_:
            bad = [(t, msg) for t, msg in zip(one, ex.map(build, one)) if msg]
            if bad:
                for t, msg in bad: print('%s (%s): not compiled\n%s' % (t['file'], t['options'], msg))
                raise SystemExit('build_status: FAILED: %d of %d files not compiled; no CSV written' % (len(bad), len(one)))
        else:
            old = [t['file'] for t in one if not usable(t)]
            if old: raise SystemExit('build_status: FAILED: --no-compile, but no current object for ' + ' '.join(old[:8]))
        done = list(ex.map(compare, ts))
    # the tables' names against the objects': targets.tsv has only a part of most symbols, which a renamed function can still contain
    odd = ['%s at %s (%s)' % (r['name'], r['addr'], full[r['addr']]) for r in done
           if not fits(full[r['addr']], r['name'], int(r['addr'], 16) in OTHER_CLASS) and int(r['addr'], 16) not in NAMED_OTHERWISE]
    if odd: raise SystemExit('build_status: FAILED: in matching/targets.tsv the name does not fit the symbol (or NAMED_OTHERWISE, OTHER_CLASS): ' + '; '.join(odd[:8]))
    kinds = {}
    for t in ts:
        a = t['addr'].lower().rjust(8, '0')
        if not full[a].startswith('_$E'): continue
        o = os.path.join(where(t)[1], where(t)[0] + '.obj')
        if o not in kinds: kinds[o] = startup(o)
        words, its, _ = kinds[o][full[a]]
        if not any(re.search(r'(?<![a-z])' + w, t['name']) for w in words): odd.append('%s at %s (%s: %s)' % (t['name'], a, full[a], ' or '.join(words)))
        if its and not its & set(re.findall(r'\w+', t['name'])): odd.append('%s at %s (%s: of %s)' % (t['name'], a, full[a], ' or '.join(sorted(its))))
    if odd: raise SystemExit('build_status: FAILED: matching/targets.tsv names start-up code for what it is not: ' + '; '.join(odd[:8]))
    names = set()
    for o in objects:                                       # name, and file:name (the file without its extension)
        for s in cmpfn.coff(o)[1]:
            n = re.sub(r'\$S\d+$', '', s[0])                 # Visual C++ 5.0 numbers its statics: _name$S123
            names |= {n, os.path.basename(o)[:-4] + ':' + n}
    odd = [w for f in ('symbols.tsv', 'symbols_vd.tsv') for l in open(os.path.join(ROOT, 'matching', f)) if l.strip() and not l.startswith('#')
           for w in [l.split('\t')[0]] if re.sub(r'^(\w+)\.\w+:', r'\1:', w) not in names]
    if odd: raise SystemExit('build_status: FAILED: matching/symbols.tsv or symbols_vd.tsv has names that no object has: ' + ' '.join(odd[:8]))
    odd = []                                                # their text columns: start-up code as above; another variable's name than the row's own
    texts, at, groups = [], {}, {}
    for f in ('symbols.tsv', 'symbols_vd.tsv'):
        for l in open(os.path.join(ROOT, 'matching', f)):
            if l.startswith('#') or not l.strip(): continue
            name, a, text = (l.rstrip('\n').split('\t') + ['', ''])[:3]
            m = re.match(r'(\w+)\.\w+:(_\$E\d+)$', name)
            for o in [o for o in objects if m and os.path.basename(o) == m[1] + '.obj']:
                if o not in kinds: kinds[o] = startup(o)
                words, its, _ = kinds[o].get(m[2], ((), set(), ''))
                if not any(re.search(r'(?<![a-z])' + w, text) for w in words) or its and not its & set(re.findall(r'\w+', text)):
                    odd.append('%s %s (%s%s)' % (name, a, ' or '.join(words), ' of ' + ' or '.join(sorted(its)) if its else ''))
            texts.append((name, a, text))
            at.setdefault(a.lower().rjust(8, '0'), set()).update(called(name))
            own, said = re.findall(r'(?<![a-zA-Z0-9])g_\w+', re.sub(r'@.*', '', name)), re.findall(r'\bg_\w+', text)
            if own and said and own[0] not in said: odd.append('%s %s (says %s)' % (name, a, ' '.join(said)))
    in_objects = {n for s in full.values() for n in called(s)}
    words = {w for n in names for w in re.findall(r'[A-Za-z]\w*', n)}       # and every word of the source's code
    for f in source(): words.update(re.findall(r'\w+', re.sub(r'//.*', '', open(f, encoding='latin-1').read())))
    known = {n for s in at.values() for n in s if '::' in n or '_' in n}    # a text with names of functions or variables, but not its own
    for name, a, text in texts:
        said = set(re.findall(r'(?<![\w:])(?:[A-Za-z]\w*::)?~?[A-Za-z]\w*(?!\w|::)', text))
        if said & known and not said & at[a.lower().rjust(8, '0')] and '_$E' not in name:
            odd.append('%s %s (says %s)' % (name, a, ' '.join(sorted(said & known))))
        gone = {n for n in said if '::' in n} - known - in_objects      # a function renamed since
        gone |= {n for n in said if '_' in n and '::' not in n and re.search('[a-z]', n)} - known - words
        if gone: odd.append('%s %s (says %s, which nothing has)' % (name, a, ' '.join(sorted(gone))))
    # the start-up code of one object, joined by its calls: every row that names a global variable names the same one
    rows = [(os.path.join(where(t)[1], where(t)[0] + '.obj'), full[t['addr'].lower().rjust(8, '0')], t['name']) for t in ts]
    rows += [(o, m[2], text) for name, a, text in texts for m in [re.match(r'(\w+)\.\w+:(_\$E\d+)$', name)] if m
             for o in objects if os.path.basename(o) == m[1] + '.obj']
    for o, stub, text in rows:
        if stub.startswith('_$E'): groups.setdefault((o, kinds[o][stub][2]), []).append((stub, set(re.findall(r'\bg_\w+', text))))
    for (o, _), g in groups.items():
        said = [s for _, s in g if s]
        if said and not set.intersection(*said): odd.append('%s %s (one object, but %s)' % (os.path.basename(o), ' '.join(sorted({n for n, _ in g})), ' and '.join(sorted(set.union(*said)))))
    if odd: raise SystemExit('build_status: FAILED: the text column of matching/symbols.tsv or symbols_vd.tsv names something else: ' + '; '.join(odd[:8]))
    port = {l.split('\t')[1] for f in glob.glob(os.path.join(ROOT, 'ports', '*.tsv')) for l in open(f) if l.count('\t') > 1}
    odd = ['%s %s' % (t['addr'], n) for t in ts for n in re.findall(r'(?<![\w:])[A-Za-z]\w*(?!\w|::)', t['name'])
           if '_' in n and re.search('[a-z]', n) and n not in words | port]
    if odd: raise SystemExit('build_status: FAILED: matching/targets.tsv has names that neither the source nor ports/ has: ' + '; '.join(odd[:8]))
    n, odd = comments(at, full)
    if n < COMMENTS: raise SystemExit('build_status: FAILED: only %d addresses in comments of matching/ compared, not %d (COMMENTS)' % (n, COMMENTS))
    if odd: raise SystemExit('build_status: FAILED: addresses in comments of matching/ that are not those of the code or variable beside them: ' + '; '.join(odd[:8]))
    have = {g for n in names for g in re.findall(r'(?<![a-zA-Z0-9])g_\w+', re.sub(r'@.*', '', n))}         # variables named in the text columns
    odd = [w + ' (' + f + ')' for f, col in (('targets.tsv', 4), ('symbols.tsv', 2), ('symbols_vd.tsv', 2)) for l in open(os.path.join(ROOT, 'matching', f))
           if l.strip() and not l.startswith('#') for w in re.findall(r'\bg_\w+', (l.rstrip('\n').split('\t') + ['', '', ''])[col]) if w not in have]
    if odd: raise SystemExit('build_status: FAILED: variables named in the tables that no object has: ' + ' '.join(odd[:8]))
    return done


def main():
    if os.environ.get('CL6') or os.environ.get('CL6_C2'): raise SystemExit('build_status: FAILED: CL6 or CL6_C2 is set, so not the standard compiler')
    compile_ = '--no-compile' not in sys.argv
    for m in ROWS:
        p = os.path.join(cmpfn.GAME, m)
        if not os.path.exists(p) or linkbuild.sha(p) != wholefile.known(m): raise SystemExit('build_status: FAILED: %s is missing or not the original' % p)
    n = {m: len({int(t['addr'], 16) for t in tsv('matching/targets.tsv') if (int(t['addr'], 16) >= 0x10000000) == (m == 'd3d.vd')}) for m in ROWS}
    if n != ROWS: raise SystemExit('build_status: FAILED: matching/targets.tsv has %s functions, not %s (ROWS)' % (n, ROWS))
    twice = len(tsv('matching/targets.tsv')) - sum(n.values())
    if twice: raise SystemExit('build_status: FAILED: matching/targets.tsv has %d rows with an address that another row has' % twice)
    odd = [f for f, want in LISTS.items() if hashlib.sha256(open(os.path.join(ROOT, f), 'rb').read()).hexdigest() != want]
    if odd: raise SystemExit('build_status: FAILED: changed (if on purpose, see LISTS): ' + ' '.join(odd))
    if hashlib.sha256(b''.join(open(f, 'rb').read() for f in sorted(glob.glob(os.path.join(ROOT, 'ports', '*.tsv'))))).hexdigest() != PORTS:
        raise SystemExit('build_status: FAILED: a table in ports/ changed (if on purpose, see PORTS)')
    n = {f: sum(1 for l in open(os.path.join(ROOT, 'matching', f)) if l.strip() and not l.startswith('#')) for f in NAMES}
    if n != NAMES: raise SystemExit('build_status: FAILED: rows of the tables of names: %s, not %s (NAMES)' % (n, NAMES))
    matching = run_targets(compile_)
    mby = {m['addr']: m for m in matching}

    ports = {}
    for f in glob.glob(os.path.join(ROOT, 'ports', '*.tsv')):
        for p in tsv(os.path.relpath(f, ROOT)):
            if p['addr'].lower() in ports: raise SystemExit('build_status: FAILED: %s is in ports/ twice (%s)' % (p['addr'], os.path.relpath(f, ROOT)))
            ports[p['addr'].lower()] = p
    vdcrt = {r['vd_addr'].lower() for r in tsv('analysis/vdcrt_pairs.tsv')}

    rows = []
    def add(module, addr, size, system, kind, name, port_state, verified):
        m = mby.get(addr)
        state = port_state
        if m and port_state in ('rebuilt', 'written, not live'):   # a matching source counts whether or not the port is live
            state = 'byte-identical' if m['result'] == 'byte-identical' else 'matching'
        p = ports.get(addr)
        rows.append(dict(module=module, addr=addr, size=size, system=system, kind=kind,
                         name=m['name'] if m else p['name'] if p else name, state=state,     # the source's name before the C port's
                         verified=verified,
                         match_pct=m['same_pct'] if m else ''))

    for r in tsv('analysis/inventory.tsv'):
        a, p = r['addr'].lower(), ports.get(r['addr'].lower())
        if r['kind'] in ('unwind', 'eh-handler'):
            st, kind = 'compiler-generated', 'compiler EH'
        elif r['kind'] in ('seh-filter', 'seh-handler'):
            st, kind = 'compiler-generated', 'compiler EH'  # the __except filter and handler of 0x42BF00 (compiled with it)
        elif p or r['ported'].startswith('yes'):
            st, kind = 'rebuilt', 'runtime' if r['kind'] == 'crt' else 'game code'
        elif r['kind'] == 'crt':
            st, kind = 'kept original', 'runtime'
        else:
            st, kind = 'written, not live', 'game code'
        add('ar.bin', a, r['size'], r['system'], kind, r['name'], st, (p or {}).get('verified_by', '').strip())

    for line in open(os.path.join(ROOT, 'analysis', 'export_d3d', 'bodies.tsv')):
        w = line.rstrip('\n').split('\t')
        a, name, size = w[0].lower(), w[1], int(w[2])
        # Ghidra counts three functions that are only jumped to as the tail of the jump: their own rows
        for lo, hi in (r.split('-') for r in w[4].split(',')[1:]):
            if lo in mby:
                n = int(hi, 16) - int(lo, 16) + 1
                size -= n
                add('d3d.vd', lo, n, 'D3D driver', 'game code', mby[lo]['name'], 'rebuilt', (ports.get(lo) or {}).get('verified_by', '').strip())
        p = ports.get(a)
        if name.startswith('Unwind@'):
            st, kind, system = 'compiler-generated', 'compiler EH', 'compiler EH'
        elif p:
            runtime = a in vdcrt
            st, kind, system = 'rebuilt', 'runtime' if runtime else 'game code', 'CRT' if runtime else 'D3D driver'
        else:
            st, kind, system = 'kept original', 'runtime', 'CRT'
        add('d3d.vd', a, size, system, kind, name, st, (p or {}).get('verified_by', '').strip())

    os.makedirs(OUT, exist_ok=True)
    def write(name, rs, cols):
        with open(os.path.join(OUT, name), 'w', newline='') as f:
            w = csv.DictWriter(f, fieldnames=cols, lineterminator='\n')
            w.writeheader()
            for r in rs: w.writerow({c: r.get(c, '') for c in cols})
    write('functions.csv', rows, ['module', 'addr', 'size', 'system', 'kind', 'name', 'state', 'verified', 'match_pct'])
    for m in matching: m['module'] = 'd3d.vd' if m['addr'].startswith('1') else 'ar.bin'
    write('matching.csv', matching, ['addr', 'module', 'name', 'result', 'size', 'rebuilt', 'same_pct',
                                     'stackblind_pct', 'relocs', 'relocs_wrong', 'options', 'file', 'note'])
    checks = tsv('status/checks.tsv')
    if os.path.exists(os.path.join(ROOT, 'status', 'checks_port.tsv')): checks += tsv('status/checks_port.tsv')   # not in the published copy
    # the whole-file comparison is made here, so that its row can't be older than the program in build/link6/
    q = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'matching', 'wholefile.py')], capture_output=True, text=True)
    whole = [l for l in q.stdout.splitlines() if l.startswith(('ar.bin ', 'd3d.vd '))]
    same = sum(' IDENTICAL ' in l for l in whole)
    if len(whole) != 2: raise SystemExit('build_status: FAILED: wholefile.py gave no result: ' + (q.stderr.strip().split('\n')[-1] or q.stdout.strip()))
    w = next(r for r in checks if r['id'] == 'whole_files')
    w.update(passed=str(same), total='2', date=datetime.datetime.now().strftime('%Y-%m-%d %H:%M'),
             state='pass' if same == 2 and not q.returncode else 'fail' if ' DIFFERS' in q.stdout else 'not run')
    if w['state'] != 'pass': w['detail'] = '; '.join(whole)
    # Relocations are compared by position, so only byte-identical functions give a meaningful count: in one that
    # differs, a scheduling change shifts every later field.
    identical = [m for m in matching if m['result'] in ('byte-identical', 'wrong target') and m['relocs']]
    total = sum(int(m['relocs']) for m in identical)
    wrong = sum(int(m['relocs_wrong']) for m in identical if m['relocs_wrong'])
    left = sum(m.get('unchecked', 0) for m in identical)
    checks.append(dict(id='match_relocs', check='Matching: call and global targets',
                       scope='tools/matching/cmpfn.py: each relocated field of the byte-identical functions points '
                             'at the original\'s target; %d more names it cannot check, and the contents of tables '
                             'used only from other files, are covered only by the whole-file comparison' % left,
                       passed=str(total - wrong), total=str(total), state='pass' if not wrong else 'fail',
                       date=datetime.datetime.now().strftime('%Y-%m-%d %H:%M'),
                       detail='%d functions; the count of each is in the matching table' % len(identical)))
    write('checks.csv', checks, ['id', 'check', 'scope', 'passed', 'total', 'state', 'date', 'detail'])
    if os.path.exists(os.path.join(ROOT, 'status', 'plan.tsv')):   # not in the published copy
        write('plan.csv', tsv('status/plan.tsv'), ['step', 'work', 'state', 'date', 'result'])

    lost = set(mby) - {r['addr'] for r in rows if r['state'] in ('byte-identical', 'matching')}
    if lost: raise SystemExit('build_status: FAILED: no row, or a wrong state, in functions.csv for ' + ' '.join(sorted(lost)) + ' (a row missing in ports/?)')
    known = {r['addr'] for r in rows} | set(mby) | vdcrt      # and the launcher's, which has no list
    odd = ['%s (%s)' % (a, p['verified_by']) for a, p in sorted(ports.items()) if a not in known and not a.startswith('launcher:') or p['verified_by'] not in VERIFIED]
    if odd: raise SystemExit('build_status: FAILED: ports/ has an address that no list of functions has, or an unknown verified_by: ' + ' '.join(odd[:8]))
    lost = set(mby) - set(ports) - {'0042bf80', '10015650'}      # the port has no row for these two
    if lost: raise SystemExit('build_status: FAILED: no row in ports/ for ' + ' '.join(sorted(lost)))
    from collections import Counter
    c = Counter((r['module'], r['state']) for r in rows)
    if all(m['result'] == 'byte-identical' for m in matching):
        if dict(c) != STATES: raise SystemExit('build_status: FAILED: functions.csv has %s, not %s (STATES; a row missing in ports/?)' % (dict(c), STATES))
        if left != UNCHECKED: raise SystemExit('build_status: FAILED: %d references with a name in no table, not %d (UNCHECKED; a row missing in symbols.tsv?)' % (left, UNCHECKED))
    for k in sorted(c): print('%-8s %-20s %5d' % (k[0], k[1], c[k]))
    for m in matching: print('%-26s %s %s%%' % (m['name'], m['result'], m['same_pct']))
    print('whole files: %s (%s)' % (w['state'], '; '.join(whole)))
    bad = [m for m in matching if m['result'] != 'byte-identical']
    if bad:
        raise SystemExit('build_status: FAILED: %d of %d functions differ or refer to a wrong address: %s'
                         % (len(bad), len(matching), ', '.join('%s (%s)' % (m['name'], m['addr']) for m in bad[:8])))
    if w['state'] == 'fail': raise SystemExit('build_status: FAILED: a whole file differs')


if __name__ == '__main__':
    main()
