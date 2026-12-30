#!/usr/bin/env python3
"""unlinked.py [-w]: the compiled functions the linked programs don't contain, compared with the originals (2026-12-29).

wholefile.py says nothing about them: a function whose identical copy the linker kept from another object, or which
nothing calls, can be wrong and both programs still come out identical (AUDIT.md M3). For each one this looks for its
code in the originals, first at the address its name has (symbols.tsv, symbols_vd.tsv, targets.tsv), then at every
function start of its own program, then (d3d.vd's) of ar.bin, which has the same ALIBI sources. A name with a known
address must have its code there (but for the compiler's deleting destructors, of which the linker keeps one for many):
the code of another function doesn't count. Any other name
without an address is an error, unless the function is empty. The addresses in the three tables are compared with the
linker's maps too, so exchanged addresses of two functions with the same code are noticed. A name given for one file only
is compared with that file's in the map. Left out are the names the map lacks (static data, names that objalias.py
replaces); build_status.py checks these wherever a function of targets.tsv refers to them. The numbers of functions per verdict in matching/README.md and
status/checks.tsv are compared with the result.
  same        the original has exactly this code there: bytes equal, every reference to the same thing
  empty       a few bytes without any reference (all of them only a return), and no address known for its name: equal
              to any such function of the original, so nothing is shown by it
  code        bytes equal, but some references are to things the tables don't name (listed with the original's address
              and its name there). Counts only at the address that has this function's own name, and only if each such
              reference is one of SAME_THING below; any other is an error (a call of the wrong function looks like this)
  options     the driver's file is compiled with other options than ar.bin's; compiled with ar.bin's (into
              build/unlinked), the same source gives exactly ar.bin's code (references as above)
  compiler    a deleting destructor for arrays, made by the compiler; there is no source line for it
  stand-in    not the original's code: placeholders this project added (matching/README.md)
  UNVERIFIED  no such code in either program: nothing shows that the body is right
Reads build/link6 (after tools/matching/linkbuild.py; it must be the standard build of the current sources and
identical to the originals: wholefile.py). -w writes analysis/unlinked.tsv. Exit code 1 if, without -w, that table isn't
the result, if an address is wrong, if a function is
UNVERIFIED that ACCEPTED below doesn't name, if an ACCEPTED one is gone, changed or verified now, if a reference isn't to
what it should be, or if the number of placeholders isn't STANDINS."""
import collections, hashlib, concurrent.futures, os, re, shutil, struct, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmpfn, linkbuild, wholefile

ROOT = os.path.realpath(cmpfn.ROOT)
STANDIN = re.compile(r'^\?(Unused\w+|Unreferenced\w+|Dropped_\w+|PrintMessage|MipChainPixels)@@|^\?Pad@\?\$FoldPad@\$0')
STANDINS = 27                             # as many as matching/README.md says
OPTIONS = ('/Ox /Oa', '/Ox /Oa /GX')      # what ar.bin's counterparts of these files are compiled with (targets.tsv)
# (object, decorated name up to the first @@): why there is nothing to compare it with, and the start of the SHA-256 of
# its code (references zeroed) and of the names it refers to when it was read, so that a later change is noticed. Each is marked at its source.
ACCEPTED = {
    ('vdimgerr.obj', '??0AppInfo@@'): ("the source is ar.bin's (42C2A0) but for the last statement (there the DirectX version, here 0), which changes the registers throughout", "62b6cb85a787"),
    ('vdimgerr.obj', '?Normalize@@'): ("ar.bin's Rect has an out-of-line copy constructor, d3d.vd has none; with it declared the source gives ar.bin 42BC30", "db8356270b02"),
    ('load3dskeys.obj', '??_GSceneLoader@@'): ("ar.bin has sceneloader3dge.cpp's; this file declares LoaderBase differently, for Loader3DS's own destructor", "007e2e4509f8"),
}

# (the reference's name up to the first @@, its address in ar.bin): what the original has there under another name
SAME_THING = {
    ('?AppWindow@@', 0x42CE90),         # App_GetWindow of alibiapp.cpp
    ('?g_unused_list@@', 0x5B4F30),     # g_windows of alibiapp.cpp
    ('$T', 0x476858),                   # Cpu_HasMMX's table for __try, made by the compiler (its number changes)
}


# targets.tsv's functions that the linker's map doesn't have under their own name: objalias.py gives them another's
NOT_IN_MAP = {0x409470, 0x409480, 0x460420, 0x10002000, 0x100055C0, 0x10005E70}


def misplaced(mod, d):
    """messages about the functions of targets.tsv whose address isn't the map's for that name and object file"""
    at, out = {}, []
    for l in open(os.path.join(d, 'ar.map' if mod == 'ar.bin' else 'd3d.map'), encoding='latin-1'):
        w = re.match(r' \d{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) .*?([^\s:]+)$', l.rstrip())
        if w: at.setdefault(w[3], {})[w[1]] = int(w[2], 16)
    for l in open(os.path.join(ROOT, 'matching', 'targets.tsv'), encoding='utf-8'):
        c = l.rstrip('\n').split('\t')
        if l.startswith('#') or len(c) < 5 or c[3] == 'addr' or (int(c[3], 16) >= 0x10000000) != (mod == 'd3d.vd'): continue
        f, a = c[0].rsplit('.', 1)[0] + '.obj', int(c[3], 16)
        names = {s[0] for s in OBJECTS.setdefault((mod, f), cmpfn.coff(os.path.join(d, f))[1]) if s[2] > 0 and s[3] >> 4 == 2 and c[2] in s[0]}
        if len(names) > 1: names &= {c[2]}
        found = {at.get(f, {}).get(n) for n in names} - {None}
        if found != {a} and not (not found and a in NOT_IN_MAP):
            out.append('%s of %s is at %s, targets.tsv says %X' % (c[2], f, ' '.join('%X' % x for x in found) or 'no address in the map', a))
    table = 'symbols.tsv' if mod == 'ar.bin' else 'symbols_vd.tsv'
    for l in open(os.path.join(ROOT, 'matching', table), encoding='utf-8'):       # the names given for one file only
        w = re.match(r'(\w+)\.\w+:([^\t]+)\t([0-9A-Fa-f]{6,8})\b', l)
        if not w: continue
        found = {x for n, x in at.get(w[1] + '.obj', {}).items() if re.sub(r'\$S\d+$', '', n) == w[2]}      # Visual C++ 5.0 numbers its statics
        if found and found != {int(w[3], 16)}:
            out.append('%s of %s is at %s, %s says %s' % (w[2], w[1] + '.obj', ' '.join('%X' % x for x in sorted(found)), table, w[3]))
    return out


# what matching/README.md says about the verdicts
README = ('**%(all)d compiled functions aren\'t in the linked programs**', '%(same)d have the original\'s exact code at a known place, and %(code)d more except',
          '%(empty)d are empty functions', '%(options)d give `ar.bin`\'s exact code', '(%(driver)d of them in the driver', '%(compiler)d are deleting destructors', 'and %(stand-in)d are the placeholders',
          '%(UNVERIFIED)d differ from the original')
# and its row in status/checks.tsv
CHECKS = '\t%(all)d\t%(all)d\tpass\t', '\t%(code)d are the original\'s code (%(options)d of them with other compiler options), %(empty)d empty, %(compiler)d made by the compiler, %(stand-in)d placeholders, %(UNVERIFIED)d marked exceptions'
OBJECTS = {}


def image(module):
    d = open(os.path.join(cmpfn.GAME, module), 'rb').read()
    if hashlib.sha256(d).hexdigest() != wholefile.known(module): sys.exit('unlinked: %s in %s is not the original' % (module, cmpfn.GAME))
    pe = struct.unpack_from('<I', d, 0x3c)[0]; opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 52)[0]
    vsize, va, rawsize, raw = struct.unpack_from('<IIII', d, pe + 24 + opt + 8)      # .text, the first section
    return base + va, d[raw:raw + min(vsize, rawsize)]


def starts(module, base, text):
    s = set(range(base, base + len(text), 16))
    for f in ('matching/symbols.tsv', 'matching/symbols_vd.tsv', 'matching/targets.tsv'):
        for l in open(os.path.join(ROOT, f)):
            for w in l.split('\t')[1:4]:
                if re.fullmatch(r'[0-9A-Fa-f]{6,8}', w) and base <= int(w, 16) < base + len(text): s.add(int(w, 16))
    return sorted(s)


def linked(d):
    here, names = set(), set()
    for f in os.listdir(d) if os.path.isdir(d) else []:
        if not f.endswith('.map'): continue
        for l in open(os.path.join(d, f), encoding='latin-1'):
            m = re.match(r' \d{4}:[0-9a-f]{8}\s+(\S+)\s+[0-9a-f]{8} .*?([^\s:]+)$', l.rstrip())
            if m: here.add((m[1], m[2])); names.add(m[1])
    return here, names


def functions(path):
    """(name, body without padding, masked offsets, relocations, ...) of every function of an object"""
    secs, syms, byidx = cmpfn.coff(path)
    for name, value, secno, typ, cls in syms:
        if secno <= 0 or typ >> 4 != 2 or not secs[secno - 1][0].startswith('.text'): continue
        data, relocs = secs[secno - 1][1:]
        end = min([s[1] for s in syms if s[2] == secno and s[1] > value and s[3] >> 4 == 2] + [len(data)])
        mine, mask = bytearray(data[value:end]), set()
        for r, si, t in relocs:
            if not value <= r < end: continue
            s = byidx[si]
            if t == 6 and (s[2] == -1 or s[0] == '__except_list'):
                v = struct.unpack_from('<I', mine, r - value)[0] + (s[1] if s[2] == -1 else 0)
                struct.pack_into('<I', mine, r - value, v & 0xffffffff)
            else: mask.update(range(r - value, r - value + 4))
        yield name, cmpfn.trim(bytes(mine)), mask, (relocs, value, end, data, byidx, secs, secno)


def fingerprint(mine, mask, rel):
    relocs, value, end, _, byidx, _, _ = rel
    names = [re.sub(r'\d+$', '', n) if n.startswith('$') else n for n in (byidx[s][0] for r, s, _ in relocs if value <= r < end)]
    return hashlib.sha256(bytes(0 if i in mask else c for i, c in enumerate(mine)) + '\n'.join(names).encode()).hexdigest()[:12]


TABLE, MAPS = cmpfn.load_symbols, {}


def symbols(obj, m, real=TABLE, maps=MAPS):
    """cmpfn's table plus the linker's: the programs are identical to the originals, so are the map's addresses"""
    if m not in maps:
        maps[m] = {}
        for l in open(os.path.join(ROOT, 'build', 'link6', m, 'ar.map' if m == 'ar.bin' else 'd3d.map'), encoding='latin-1'):
            w = re.match(r' \d{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) ', l)
            if w: maps[m].setdefault(w[1], int(w[2], 16))
    t = dict(maps[m]); t.update(real(obj, m)); t.pop('??_C@_00A@?$AA@', None)     # "" is at many places: compared by its byte
    return t


def ident1(n): return re.sub(r'(@@).*', r'\1', n)
def ident(n): return {ident1(n)}


def called(m, t={}):
    """{address: names} of a program, from the tables and the map"""
    if m not in t:
        t[m] = collections.defaultdict(set)
        for n, a in symbols(None, m).items(): t[m][a].add(n)
        for l in open(os.path.join(ROOT, 'matching', 'targets.tsv')):
            c = l.split('\t')
            if len(c) > 4 and re.fullmatch(r'[0-9A-Fa-f]{6,8}', c[3]): t[m][int(c[3], 16)].add(c[2])
    return t[m]


def place(relocs, value, end, byidx, mine, theirs, a, name):
    for r, si, t in relocs:
        if value <= r < end and byidx[si][0] == name:
            o = r - value; v = struct.unpack_from('<i', theirs, o)[0]
            return (v if t == 6 else a + o + 4 + v) - struct.unpack_from('<i', mine, o)[0] & 0xffffffff


def told(m, un):
    return ' '.join('%s = %X%s' % (n, x, ' (%s)' % min(called(m)[x], key=len) if called(m).get(x) else '') for n, x in un)


def find(obj, fn, m, img, at, first=True):
    """the best place for a function's code in program m: ((wrong, unchecked, not where its name is), m, address, ...)"""
    name, mine, mask, (relocs, value, end, data, byidx, secs, secno) = fn
    base, text = img[m]; best = None
    rx = re.compile(b''.join(b'[\\s\\S]' if i in mask else re.escape(mine[i:i + 1]) for i in range(len(mine))))
    known = own = cmpfn.load_symbols(obj, m).get(name)
    if own is None and m == 'd3d.vd' and cmpfn.load_symbols(obj, 'ar.bin').get(name): return None     # only ar.bin has it: compared there
    if known is None and first: known = cmpfn.file_targets(obj).get(name)
    if known is not None and not base <= known < base + len(text): known = None
    for a in ([known] if known else []) + at[m]:
        o = a - base; n = o + len(mine)
        if not rx.match(text, o) or a % 16 == 0 and text[n:(n + 15) & ~15].strip(b'\x90\xcc'): continue    # the original goes on
        ok, un, wrong = cmpfn.check_relocs(relocs, value, end, data, byidx, secs, mine, text[o:n], a, m, obj, secno)
        if un and not ident(name) & {ident1(x) for x in called(m).get(a, ())}: continue       # a look-alike: its references decide
        k = (len(wrong), len(un), a != known)
        # the code of another function: only the compiler's deleting destructors may be folded with one
        if own is not None and a != own and not name.startswith(('??_G', '??_E')):
            if len(mine) > 1 or mask: continue
        un = [(u, place(relocs, value, end, byidx, mine, text[o:n], a, u)) for u in un]
        if best is None or k < best[0]: best = (k, m, a, un, wrong)
        if k == (0, 0, False) or not mask: break
    return best


def recompile(job):
    f, i = job
    d = os.path.join(ROOT, 'build', 'unlinked', str(i)); obj = os.path.join(d, f + '.obj')
    os.makedirs(d, exist_ok=True)
    if os.path.exists(obj): os.remove(obj)
    for h in os.listdir(os.path.join(ROOT, 'matching')):
        if h.endswith('.h') or h == f + '.cpp': shutil.copy(os.path.join(ROOT, 'matching', h), d)
    subprocess.run([os.path.join(ROOT, 'tools', 'matching', 'cl6.sh'), os.path.join(d, f + '.cpp')] + OPTIONS[i].split(), capture_output=True)
    if os.path.exists(obj): return obj      # else its functions stay UNVERIFIED, each with its name in the table
    print('unlinked: note: %s.cpp does not compile with %s, so that comparison is left out' % (f, OPTIONS[i]))


def main():
    cmpfn.load_symbols = symbols
    img = {m: image(m) for m in ('ar.bin', 'd3d.vd')}
    at = {m: starts(m, *img[m]) for m in img}
    rows = []; wrong = False
    for mod in img:
        d = os.path.join(ROOT, 'build', 'link6', mod); here, names = linked(d)
        if not here: sys.exit('unlinked: no linker map in %s; run tools/matching/linkbuild.py first' % d)
        why = wholefile.stale(mod, d + '/', os.path.join(d, linkbuild.MODS[mod][0]))
        if why: sys.exit('unlinked: %s is STALE: %s' % (mod, why))
        if linkbuild.sha(os.path.join(d, linkbuild.MODS[mod][0])) != wholefile.known(mod): sys.exit('unlinked: %s is not identical to the original, so its map\'s addresses mean nothing; see wholefile.py' % mod)
        symbols(None, mod)
        for n, a in sorted(TABLE(None, mod).items()):       # the table of names against the linker's map
            if MAPS[mod].get(n, a) != a: print('WRONG ADDRESS: %s is at %X, the table of names says %X' % (n, MAPS[mod][n], a)); wrong = True
        for x in misplaced(mod, d): print('WRONG ADDRESS: ' + x); wrong = True
        for f in sorted(x for x in os.listdir(d) if x.endswith('.obj')):
            obj = os.path.join(d, f)
            for name, mine, mask, rel in functions(obj):
                if (name, f) in here: continue
                best = None
                for m in ((mod,) if mod == 'ar.bin' else (mod, 'ar.bin')):
                    b = find(obj, (name, mine, mask, rel), m, img, at, m == mod)
                    if b and (best is None or b[0][:2] < best[0][:2]): best = b
                    if best and best[0][:2] == (0, 0): break
                rows.append([mod, f, name, len(mine), name in names, best, bool(mask),
                             fingerprint(mine, mask, rel)])
    # the files with functions not found so: once more with the options of ar.bin's counterparts
    again = {}
    todo = {(r[1][:-4], r[2]) for r in rows if (r[5] is None or r[5][4]) and not STANDIN.search(r[2]) and not r[2].startswith('??_E')}
    files = sorted({f for f, _ in todo if os.path.exists(os.path.join(ROOT, 'matching', f + '.cpp'))})
    for d, _, hs in os.walk(os.path.join(ROOT, 'build', 'unlinked')):       # no header of an earlier run
        for h in hs:
            if h.endswith('.h'): os.remove(os.path.join(d, h))
    with concurrent.futures.ThreadPoolExecutor(6) as ex:
        for obj in ex.map(recompile, [(f, i) for f in files for i in range(len(OPTIONS))]):
            if not obj: continue
            f, i = os.path.basename(obj)[:-4], int(os.path.basename(os.path.dirname(obj)))
            for fn in functions(obj):
                if (f, fn[0]) not in todo: continue
                b = find(obj, fn, 'ar.bin', img, at, False)
                if b and not b[4] and ((f, fn[0]) not in again or b[0] < again[f, fn[0]][0][0]): again[f, fn[0]] = (b, OPTIONS[i])
    count, seen, bad = collections.Counter(), set(), wrong; out = []
    for mod, f, name, size, dup, best, refs, code in rows:
        key = (f, re.sub(r'(@@).*', r'\1', name))
        if STANDIN.search(name): v, a, note = 'stand-in', '', 'placeholder of this project'
        elif best and not best[4]:
            v, a = ('code' if best[3] else 'empty' if size <= 16 and not refs and best[0][2] else 'same'), '%s %X' % (best[1], best[2])
            note = 'references not checked: ' + told(best[1], best[3]) if best[3] else ''
        elif name.startswith('??_E'): v, a, note = 'compiler', '', ''
        elif (f[:-4], name) in again:
            b, o = again[f[:-4], name]; v, a = 'options', 'ar.bin %X' % b[2]
            note = 'with ' + o + ('; references not checked: ' + told('ar.bin', b[3]) if b[3] else '')
        else:
            v, a = 'UNVERIFIED', ''
            note = ACCEPTED.get(key, ('',))[0]; seen.add(key)
            if best: note += (' ' if note else '') + '(equal bytes at %s %X, but: %s)' % (best[1], best[2], '; '.join(best[4])[:150])
            if key not in ACCEPTED: bad = True
            elif code != ACCEPTED[key][1]: print('ACCEPTED but changed since: %s %s, code %s' % (key + (code,))); bad = True
        if v in ('same', 'code', 'options') and not name.startswith(('??_G', '??_E')) and not any(name in symbols(f, m) or name in cmpfn.file_targets(f) for m in img):
            v, note = 'UNVERIFIED', 'the tables have no address for this name'; bad = True
        count[(mod, v)] += 1; out.append((mod, f, name, str(size), 'other object' if dup else 'nowhere', v, a, note))
    means = collections.defaultdict(set)
    for b in [r[5] for r in rows if r[5]] + [b for b, _ in again.values()]:
        for n, x in b[3]:
            means[b[1], n].add(x)
            if (re.sub(r'^\$T\d+$', '$T', ident1(n)), x) not in SAME_THING:
                print('WRONG REFERENCE: %s, where %s has %s' % (n, b[1], told(b[1], [(n, x)]).split(' = ')[1])); bad = True
    for k, x in means.items():
        if len(x) > 1: print('CONTRADICTION: %s in %s is %s' % (k[1], k[0], ' and '.join('%X' % y for y in sorted(x)))); bad = True
    if sum(v for k, v in count.items() if k[1] == 'stand-in') != STANDINS: print('PLACEHOLDERS: not %d' % STANDINS); bad = True
    n = collections.Counter(r[5] for r in out); n['all'] = len(out); n['driver'] = count['d3d.vd', 'options']
    text = ' '.join(open(os.path.join(ROOT, 'matching', 'README.md'), encoding='utf-8').read().split())
    for x in README:
        if not re.search(r'(?<!\d)' + re.escape(x % n), text): print('matching/README.md does not say: ' + x % n); bad = True
    row = [l for l in open(os.path.join(ROOT, 'status', 'checks.tsv'), encoding='utf-8') if l.startswith('unlinked\t')]
    for x in CHECKS:
        x = x % dict(n, code=n['same'] + n['code'] + n['options'])
        if len(row) != 1 or x not in row[0]: print('status/checks.tsv, row unlinked, does not say: ' + x.strip()); bad = True
    for k in sorted(count): print('%-7s %-11s %4d' % (k + (count[k],)))
    for r in out:
        if '-v' in sys.argv or r[5] == 'UNVERIFIED' or 'not checked' in r[7]: print('\t'.join(r))
    for k in sorted(set(ACCEPTED) - seen): print('ACCEPTED but not unverified any more: %s %s' % k); bad = True
    table = ('# Compiled functions that are not in the linked programs (made by tools/matching/unlinked.py -w, which explains the verdicts)\n'
             '# program\tobject\tfunction\tbytes\tname linked from\tverdict\tfound at\tnote\n' + ''.join('\t'.join(r) + '\n' for r in out))
    path = os.path.join(ROOT, 'analysis', 'unlinked.tsv')
    if '-w' in sys.argv: open(path, 'w').write(table)
    elif not os.path.exists(path) or open(path).read() != table: print('analysis/unlinked.tsv is not this result (-w writes it)'); bad = True
    return bad


if __name__ == '__main__':
    sys.exit(main())
