#!/usr/bin/env python3
"""Check the programs' statically linked runtime against static runtime libraries, byte for byte (comparison only).

usage: crtcheck.py <library.lib>[,<library.lib>...] [out.tsv]   (e.g. SP4's LIBC.LIB and the first release's LIBCI.LIB)
The linker places each library object's code section as one block, so the unit compared is a whole code section of
an archive member (trailing int3/nop padding trimmed, relocated fields masked). Each unit is looked for at the start
addresses of the programs' runtime functions (status/functions.csv, system CRT), less the offsets of the unit's own
symbols (a section can begin with an entry label the inventory doesn't list). Short units (a jump or a call to
another function) match look-alikes, so placements are then checked through their relocations: every relocated
field (calls and data references) implies an address for its target (an external by name, a static by its member's
section), and every placed unit defines its own symbols. Placements that are unique by their bytes are anchors; at an
address with several candidates the one that agrees with the anchors (and contradicts nothing) is kept. A runtime
function is identical when its whole range lies in kept placements that contradict nothing (one section, or
consecutive ones with padding between: the inventory sometimes merges two). Writes one line per
runtime function (module, address, inventory name and size, state, result, library member and symbol at that address)
and prints the counts and the relocation checks. Nothing but names and results is written out.
Results: identical, conflict (the bytes match but a relocation points elsewhere), partial (a unit starts there but the
function runs past its end, other than padding), not-found. The exit code is 1 when an original isn't the known file;
the results are for reading and don't change it."""
import csv, hashlib, os, struct, sys, tempfile
from collections import Counter, defaultdict
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmpfn

ROOT = cmpfn.ROOT


def members(lib):
    d = open(lib, 'rb').read()
    assert d[:8] == b'!<arch>\n', lib
    o, longnames, out = 8, b'', []
    while o + 60 <= len(d):
        h = d[o:o + 60]
        name, size = h[:16].decode('latin-1').strip(), int(h[48:58].decode())
        data = d[o + 60:o + 60 + size]
        if name == '//':
            longnames = data
        elif name != '/':
            if name.startswith('/'):
                k = int(name[1:])
                e = min([i for i in (longnames.find(b'\0', k), longnames.find(b'\n', k)) if i >= 0] or [len(longnames)])
                name = longnames[k:e].decode('latin-1')
            out.append((name.rstrip('/'), data))
        o += 60 + size + (size & 1)
    return out


def units(libs):
    """One per code section of every i386 member: (member, section number, bytes, mask,
    relocs[(offset, type, key, value)], names{offset: name}, defs{key: offset})."""
    out = []
    folder = tempfile.TemporaryDirectory(prefix='crtcheck'); tmp = folder.name      # removed when this returns
    allm = [(os.path.basename(lib) + ':' + n, d) for lib in libs.split(',') for (n, d) in members(lib)]
    for k, (mname, data) in enumerate(allm):
        if data[:2] != b'\x4c\x01':
            continue
        p = os.path.join(tmp, '%d.obj' % k)
        open(p, 'wb').write(data)
        nsec, optsz = struct.unpack_from('<H', data, 2)[0], struct.unpack_from('<H', data, 16)[0]
        flags = [struct.unpack_from('<I', data, 20 + optsz + 40 * i + 36)[0] for i in range(nsec)]
        secs, syms, byidx = cmpfn.coff(p)

        def key(n, sec, cls):
            # a symbol defined in a section of this member is located through that section; others by name
            return ('sec', mname, sec) if sec > 0 else ('ext', n)
        for si, (sname, b, relocs) in enumerate(secs):
            if not flags[si] & 0x20 or not b:                # IMAGE_SCN_CNT_CODE
                continue
            m = bytearray(b'\xff' * len(b))
            rl = []
            for (off, symi, typ) in relocs:
                for j in range(4):
                    if off + j < len(m): m[off + j] = 0
                if typ in (6, 0x14) and symi in byidx:     # DIR32, REL32
                    n, v, sec, t, cls = byidx[symi]
                    rl.append((off, typ, key(n, sec, cls), v if sec > 0 else 0))
            raw = b
            while b and b[-1:] in (b'\xcc', b'\x90') and m[len(b) - 1]:
                b, m = b[:-1], m[:-1]
            names = {}
            for (n, v, sec, t, cls) in syms:
                if sec == si + 1 and cls in (2, 3) and not n.startswith('.') and not n.startswith('$'):
                    names.setdefault(v, n)
            defs = {('sec', mname, si + 1): 0}
            for (n, v, sec, t, cls) in syms:
                if sec == si + 1 and cls == 2: defs[('ext', n)] = v
            out.append((mname, si + 1, bytes(b), bytes(m), [r for r in rl if r[0] + 4 <= len(raw)], names, defs, raw))
    return out


def masked_eq(a, b, m):
    n = len(m)
    if len(a) < n: return False
    mi = int.from_bytes(m, 'little')
    return int.from_bytes(a[:n], 'little') & mi == int.from_bytes(b, 'little') & mi


def facts(mod, a, u):
    """What a placement of unit u at a says: [(key, address)], its own symbols and its relocations' targets."""
    out = [(k, a + v) for k, v in u[6].items()]
    orig = cmpfn.read_va(mod, a, len(u[7])) or b''
    for (off, typ, k, v) in u[4]:
        if off + 4 > len(orig): continue
        field = struct.unpack_from('<I', orig, off)[0]
        addend = struct.unpack_from('<I', u[7], off)[0]
        if typ == 6:
            t = (field - addend) & 0xffffffff
        else:
            t = (a + off + 4 + field - addend) & 0xffffffff
        out.append((k, (t - v) & 0xffffffff))
    return out


def main():
    for l in open(os.path.join(ROOT, 'tools', 'setup_files.tsv')):
        c = l.rstrip('\n').split('\t')
        if c[0] == 'game' and c[1] in ('ar.bin', 'd3d.vd') and hashlib.sha256(open(os.path.join(cmpfn.GAME, c[1]), 'rb').read()).hexdigest() != c[3]: sys.exit('crtcheck: %s is not the original' % c[1])
    if len(sys.argv) < 2 or sys.argv[1] == '-h': sys.exit(__doc__)
    libs = sys.argv[1]
    outp = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'analysis', 'crt_libc_check.tsv')
    us = units(libs)
    rows = [r for r in csv.DictReader(open(os.path.join(ROOT, 'status', 'functions.csv'))) if r['system'] == 'CRT']
    by_mod = defaultdict(list)
    for r in rows: by_mod[r['module']].append(r)
    report = Counter()
    res = []
    for mod, rs in sorted(by_mod.items()):
        starts = sorted({int(r['addr'], 16) for r in rs})
        cand = defaultdict(list)                 # address -> [unit index]
        where = defaultdict(list)                # unit index -> [address]
        for ui, u in enumerate(us):
            # the section may start before the first function the inventory lists (an entry label ahead of it):
            # try it at every start less each of its symbols' offsets
            for a in sorted({x - v for x in starts for v in u[5]}):
                if masked_eq(cmpfn.read_va(mod, a, len(u[2])) or b'', u[2], u[3]):
                    cand[a].append(ui); where[ui].append(a)
        F = {(a, ui): facts(mod, a, us[ui]) for a in cand for ui in cand[a]}
        anchors = [(a, cand[a][0]) for a in cand if len(cand[a]) == 1 and len(where[cand[a][0]]) == 1]
        ev = defaultdict(Counter)
        for p in anchors:
            for k, v in F[p]: ev[k][v] += 1

        def score(p):
            agree = conflict = 0
            for k, v in F[p]:
                if k in ev:
                    top = ev[k].most_common(1)[0][0]
                    if top == v: agree += 1
                    else: conflict += 1
            return agree, conflict
        chosen = {}
        for a in cand:
            best = sorted(cand[a], key=lambda ui: (score((a, ui))[1], -score((a, ui))[0], -len(us[ui][2])))
            chosen[a] = best[0]
        # a unit appears once in a link: keep it where it agrees best
        byunit = defaultdict(list)
        for a, ui in chosen.items(): byunit[ui].append(a)
        for ui, al in byunit.items():
            if len(al) > 1:
                keep = sorted(al, key=lambda a: (score((a, ui))[1], -score((a, ui))[0]))[0]
                for a in al:
                    if a != keep:
                        alt = [x for x in cand[a] if x != ui]
                        if alt: chosen[a] = sorted(alt, key=lambda x: (score((a, x))[1], -score((a, x))[0]))[0]
                        else: del chosen[a]
        # final relocation check over the kept placements
        ev2 = defaultdict(Counter)
        for a, ui in chosen.items():
            for k, v in F[(a, ui)]: ev2[k][v] += 1
        bad = set()
        for a, ui in chosen.items():
            for k, v in F[(a, ui)]:
                if ev2[k].most_common(1)[0][0] == v:
                    report[(mod, 'ok')] += 1
                else:
                    report[(mod, 'wrong')] += 1; bad.add(a)
        spans = [(a, a + len(us[ui][2]), ui) for a, ui in chosen.items()]
        for r in rs:
            a, size = int(r['addr'], 16), int(r['size'] or 0)
            cover = [(s, e, ui) for (s, e, ui) in spans if s <= a < e]
            if not cover:
                res.append([mod, r['addr'], r['name'], str(size), r['state'], 'not-found', '', '']); continue
            s, e, ui = max(cover, key=lambda t: t[1] - t[0])
            # past this section's end: padding, or the next placed section (the inventory may merge two)
            pos, over, conflict = e, False, s in bad
            while pos < a + size:
                nxt = [(s2, e2) for (s2, e2, u2) in spans if s2 <= pos < e2]
                if nxt:
                    conflict |= nxt[0][0] in bad
                    pos = nxt[0][1]; continue
                if (cmpfn.read_va(mod, pos, 1) or b'\0')[0] in (0xcc, 0x90):
                    pos += 1; continue
                over = True; break
            kind = 'partial' if over else ('conflict' if conflict else 'identical')
            res.append([mod, r['addr'], r['name'], str(size), r['state'], kind, us[ui][0], us[ui][5].get(a - s, '')])
        report[(mod, 'placed')] = len(chosen)
        report[(mod, 'anchors')] = len(anchors)
    with open(outp, 'w') as f:
        f.write('module\taddr\tname\tsize\tstate\tresult\tlibrary member\tlibrary symbol\n')
        for x in res: f.write('\t'.join(x) + '\n')
    c = Counter((x[0], x[4], x[5]) for x in res)
    for k in sorted(c): print('%-7s %-14s %-10s %4d' % (k[0], k[1], k[2], c[k]))
    for mod in sorted(by_mod):
        print('%s: %d sections placed (%d anchors), relocation targets %d consistent, %d not' % (
            mod, report[(mod, 'placed')], report[(mod, 'anchors')], report[(mod, 'ok')], report[(mod, 'wrong')]))
    print('written', outp)


if __name__ == '__main__':
    main()
