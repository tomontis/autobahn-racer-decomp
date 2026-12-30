"""objalias.py <dir> <module>: for tools/matching/linkbuild.py. Each matching file declares the types it uses itself, so
one original function can have different decorated names in different files (a local class name, a return type, a
virtual or not). Before the link, every external a copy of the objects in <dir> references but none defines is
renamed to the name the object that defines it uses: found through the original address both names have in
matching/symbols.tsv (symbols_vd.tsv for d3d.vd) and targets.tsv, else (a name without a known address only)
through a unique ?Name@Class@@ prefix. A name whose address is known but defined nowhere stays unresolved: the prefix
once tied the track array (0x49E298; game.cpp's g_route, then called ?g_track@@3PAUTrackPoint@@A) to load3ds.cpp's g_track.
Code and data bytes stay as the compiler wrote them, but more than names changes: symbols are renamed and added, relocations are
pointed at other symbols (retarget, fold_keep) and duplicate sections are marked pick-any (select_any). The original's
addresses decide all of it, and the programs neither link nor get the original's layout without it (AUDIT.md M1).
An address that the original linker folded (identical functions) resolves to the copy defined here, as the
original's references do. Where an address has a regular definition and inline functions' out-of-line copies
(pick-any COMDATs), references go to the regular one, also a reference whose name only another object's inline copy
defines (a name collision of two files' own type names: car.obj's call of vecmath's 0x4098E0 had resolved to
scene3dge's copy and pulled scene3dge before matrix3dge; 2026-11-07). An object's own references to such a copy (one
only it defines, at an address with a regular definition elsewhere) are retargeted to the regular definition, so
/OPT:REF drops the copy (retarget; 2026-11-14). Identical functions the linker folds: copies in other objects than
the one whose original range holds the group's address are dropped the same way (fold_keep; 2026-11-14). Names defined
in more than one object get "pick any" COMDATs (see select_any).
A name whose address lies inside data another object defines (one view of a table starts at a field; no
file has such a view any more) becomes a label there: a new external symbol in
that object's section at the offset, so the reference resolves to the same address as in the original.
Prints the renames and the externals that stay unresolved (writes <dir>/unresolved.tsv)."""
import collections, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmpfn

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')


def symtab(path):
    d = bytearray(open(path, 'rb').read())
    symptr, nsym = struct.unpack_from('<II', d, 8)
    strtab = symptr + 18 * nsym
    out, i = [], 0
    while i < nsym:
        o = symptr + 18 * i
        if d[o:o + 4] == b'\0\0\0\0':
            off = struct.unpack_from('<I', d, o + 4)[0]
            name = d[strtab + off:d.index(b'\0', strtab + off)].decode('latin-1')
        else:
            name = d[o:o + 8].rstrip(b'\0').decode('latin-1')
        value, secno, typ, cls, naux = struct.unpack_from('<IhHBB', d, o + 8)
        out.append((i, o, name, secno, cls))
        i += 1 + naux
    return d, strtab, out


def rename(path, mapping):
    d, strtab, syms = symtab(path)
    n = 0
    for i, o, name, secno, cls in syms:
        if secno == 0 and cls == 2 and name in mapping:
            size = struct.unpack_from('<I', d, strtab)[0]
            new = mapping[name].encode('latin-1') + b'\0'
            d[strtab + size:strtab + size] = new          # the string table ends the file
            struct.pack_into('<I', d, strtab, size + len(new))
            struct.pack_into('<II', d, o, 0, size)
            n += 1
    if n: open(path, 'wb').write(bytes(d))
    return n


def comdat_selections(path):
    """section number -> COMDAT selection (1 no duplicates, 2 any, ...) of an object's COMDAT sections"""
    b = open(path, 'rb').read()
    symptr, nsym = struct.unpack_from('<II', b, 8)
    out, i = {}, 0
    while i < nsym:
        o = symptr + 18 * i
        value, secno, typ, cls, naux = struct.unpack_from('<IhHBB', b, o + 8)
        if cls == 3 and naux == 1 and value == 0 and secno > 0:
            flags = struct.unpack_from('<I', b, 20 + 40 * (secno - 1) + 36)[0]
            if flags & 0x1000: out[secno] = b[o + 18 + 14]
        i += 1 + naux
    return out


def select_any(path, names):
    """Marks the COMDAT sections that define these names "pick any" (selection 2), as a function defined inline in a
    shared header gets: the linker then keeps the first copy in link order instead of reporting a duplicate."""
    d = bytearray(open(path, 'rb').read())
    symptr, nsym = struct.unpack_from('<II', d, 8)
    secs = set(secno for i, o, name, secno, cls in symtab(path)[2] if name in names and secno > 0)
    n, i = 0, 0
    while i < nsym:
        o = symptr + 18 * i
        value, secno, typ, cls, naux = struct.unpack_from('<IhHBB', d, o + 8)
        if cls == 3 and naux == 1 and value == 0 and secno in secs:
            a = o + 18
            if d[a + 14] in (1, 2, 4):              # nodup, any, same size: comdat
                if d[a + 14] != 2: d[a + 14] = 2; n += 1
        i += 1 + naux
    if n: open(path, 'wb').write(bytes(d))
    return n


def add_label(path, name, secno, value):
    """Appends an external symbol (name, section, offset) to the object's symbol table; existing indices stay."""
    d = bytearray(open(path, 'rb').read())
    symptr, nsym = struct.unpack_from('<II', d, 8)
    strtab = symptr + 18 * nsym
    size = struct.unpack_from('<I', d, strtab)[0]
    raw = name.encode('latin-1')
    if len(raw) <= 8: rec = raw.ljust(8, b'\0')
    else:
        rec = struct.pack('<II', 0, size)
        d[strtab + size:strtab + size] = raw + b'\0'
        struct.pack_into('<I', d, strtab, size + len(raw) + 1)
    rec += struct.pack('<IhHBB', value, secno, 0, 2, 0)
    d[strtab:strtab] = rec
    struct.pack_into('<I', d, 12, nsym + 1)
    open(path, 'wb').write(bytes(d))


def retarget(path, old, new):
    """Points every relocation of the object that refers to its symbol `old` at a new external `new` (an undefined
    symbol appended to the table); `old`'s definition stays, unreferenced. Returns the relocations changed."""
    d = open(path, 'rb').read()
    symptr, nsym = struct.unpack_from('<II', d, 8)
    idx = [i for i, o, name, secno, cls in symtab(path)[2] if name == old]
    if len(idx) != 1: return 0
    add_label(path, new, 0, 0)                      # secno 0: an undefined external, index nsym
    d = bytearray(open(path, 'rb').read())
    nsec = struct.unpack_from('<H', d, 2)[0]
    n = 0
    for s in range(nsec):
        h = 20 + 40 * s
        rptr, = struct.unpack_from('<I', d, h + 24)
        nrel, = struct.unpack_from('<H', d, h + 32)
        for r in range(nrel):
            o = rptr + 10 * r
            if struct.unpack_from('<I', d, o + 4)[0] == idx[0]:
                struct.pack_into('<I', d, o + 4, nsym); n += 1
    open(path, 'wb').write(bytes(d))
    return n


def data_extents(path):
    """(name, section number, offset, size) of the data symbols an object defines: up to the next symbol in its
    section, or the section's end."""
    d = open(path, 'rb').read()
    nsec = struct.unpack_from('<H', d, 2)[0]
    names = [d[20 + 40 * i:28 + 40 * i].rstrip(b'\0') for i in range(nsec)]
    sizes = [struct.unpack_from('<I', d, 20 + 40 * i + 16)[0] for i in range(nsec)]
    syms = [(name, secno, struct.unpack_from('<I', d, o + 8)[0])
            for i, o, name, secno, cls in symtab(path)[2]
            if secno > 0 and names[secno - 1] in (b'.data', b'.bss', b'.rdata')]
    out = []
    for name, secno, value in syms:
        nxt = [v for n, s, v in syms if s == secno and v > value]
        out.append((name, secno, value, (min(nxt) if nxt else sizes[secno - 1]) - value))
    return out


def read_obj(path):
    """sections (1-based: flags, bytes, relocations (offset, symbol index, type)) and symbols by index (name, secno,
    class, weak external's default symbol index or None)"""
    b = open(path, 'rb').read()
    nsec, symptr, nsym = struct.unpack_from('<H', b, 2)[0], *struct.unpack_from('<II', b, 8)
    secs = {}
    for s in range(nsec):
        h = 20 + 40 * s
        size, raw, rel, _, nrel = struct.unpack_from('<IIIIH', b, h + 16)
        flags = struct.unpack_from('<I', b, h + 36)[0]
        secs[s + 1] = (flags, b[raw:raw + size] if raw else b'', [struct.unpack_from('<IIH', b, rel + 10 * k) for k in range(nrel)])
    strtab = symptr + 18 * nsym
    syms, i = {}, 0
    while i < nsym:
        o = symptr + 18 * i
        if b[o:o + 4] == b'\0\0\0\0':
            off = struct.unpack_from('<I', b, o + 4)[0]
            name = b[strtab + off:b.index(b'\0', strtab + off)].decode('latin-1')
        else:
            name = b[o:o + 8].rstrip(b'\0').decode('latin-1')
        value, secno, typ, cls, naux = struct.unpack_from('<IhHBB', b, o + 8)
        weak = struct.unpack_from('<I', b, o + 18)[0] if cls == 105 and naux else None
        syms[i] = (name, secno, cls, weak)
        i += 1 + naux
    return secs, syms


def fold_keep(d, objs, mod):
    """The linker folds identical functions (COMDAT code sections, /OPT:ICF) and keeps one copy; which one depends on
    the whole set of sections (tools/matching/survivors.py), and ours differed from the original's in places (the
    codecs' deleting destructor stayed in alibiapp.obj, 0x20 bytes before its original place in codecs.obj). Here the
    folding is simulated (sections equal in bytes and relocations, targets compared by their own fold class until
    stable) and, for each class whose names with a known original address (matching/symbols.tsv) all have one
    address, the copy of the object whose original code range (its targets.tsv rows) holds that address is kept:
    every reference to another object's copy of the class (weak externals too: ??_E -> ??_G) is retargeted to the
    kept copy's name (one whose first definition in link order is that object's), so /OPT:REF drops those copies.
    Inside the kept object the linker still chooses among its own copies. Code bytes are unchanged; only which
    identical copy stays (and where) changes. ar.bin 2026-11-14: the codecs' deleting destructor back in codecs.obj
    (it was alibiapp's), the empty destructors at car.obj's 0x409480 (they were game.obj's): 12.0% -> 20.1% of the
    code bytes at the original address; d3d.vd unchanged (49.3%). Left: car.obj's empty constructors (the original's
    copy follows GVertex's constructor; car.obj has no identical copy there). Inside the kept object, the copy whose
    place in its section order lies between its neighbours' original addresses (place(): the tightest bracket, copies
    with an external name only) is kept and the object's other copies' names retargeted to it (2026-11-14: d3d.vd's
    deleting destructor of Node, Mode and TexRec after TexMgr::Create, Vec2's empty constructor before DrawTriangles
    and the empty destructors at ClipHead's 0x10002000: everything up to 0x100055B0 in place, ar.bin unchanged)."""
    addr = {}
    for l in open(os.path.join(ROOT, 'matching', 'symbols_vd.tsv' if mod == 'd3d.vd' else 'symbols.tsv')):
        c = l.rstrip('\n').split('\t')
        if len(c) >= 2 and not l.startswith('#'):
            try: addr.setdefault(c[0], int(c[1], 16))
            except ValueError: pass
    rng, tsym = {}, collections.defaultdict(list)
    for l in open(os.path.join(ROOT, 'matching', 'targets.tsv')):
        c = l.rstrip('\n').split('\t')
        if len(c) < 5 or l.startswith('#') or c[0] == 'file': continue
        try: a = int(c[3], 16)
        except ValueError: continue
        if (a >= 0x10000000) != (mod == 'd3d.vd'): continue
        o = c[0].rsplit('.', 1)[0] + '.obj'
        lo, hi = rng.get(o, (a, a)); rng[o] = (min(lo, a), max(hi, a))
        tsym[(o, a)].append(c[2])
    data = {f: read_obj(os.path.join(d, f)) for f in objs}
    where = {}                                       # name -> (object, section) of a COMDAT code definition
    for f in objs:
        secs, syms = data[f]
        for i, (name, secno, cls, weak) in syms.items():
            if cls == 2 and secno > 0 and secs[secno][0] & 0x1020 == 0x1020: where.setdefault(name, (f, secno))
    keys = [(f, s) for f in objs for s, (flags, raw, rel) in data[f][0].items() if flags & 0x1020 == 0x1020]
    def target(f, idx):                              # externals by name (the linker resolves them so), statics per object
        name, secno, cls, weak = data[f][1][idx]
        if cls == 105 and weak is not None: return ('N', data[f][1][weak][0])
        return ('N', name) if cls == 2 else ('L', f, secno, name)
    cls_of = {k: hash((data[k[0]][0][k[1]][1], tuple((o, t) for o, i, t in data[k[0]][0][k[1]][2]))) for k in keys}
    n = len(set(cls_of.values()))
    while True:
        def tk(f, idx):
            t = target(f, idx)
            return ('S', cls_of[where[t[1]]]) if t[0] == 'N' and t[1] in where else t
        new = {k: hash((cls_of[k], tuple(tk(k[0], i) for o, i, t in data[k[0]][0][k[1]][2]))) for k in keys}
        m = len(set(new.values())); cls_of = new
        if m == n: break
        n = m
    groups = collections.defaultdict(list)
    for k in keys: groups[cls_of[k]].append(k)
    # link order (linkbuild.py: by each file's lowest original address): a pick-any name resolves to its first copy
    order = sorted(objs, key=lambda f: rng.get(f, (1 << 32,))[0])
    first = {}
    for f in order:
        for i, (nm, secno, c, w) in data[f][1].items():
            if c == 2 and secno > 0: first.setdefault(nm, f)
    tnames = collections.defaultdict(list)          # object -> (targets name prefix, original address)
    for (o, a), ts in tsym.items():
        for t in ts: tnames[o].append((t, a))
    def known_at(f, nm):
        if nm in addr: return addr[nm]
        for t, a in tnames.get(f, ()):
            if nm == t or (t.endswith('@@') and nm.startswith(t)): return a
        return None
    def place(f, skip, a, want=()):
        """the one section of skip (the class's copies in f) whose neighbours in f's section order bracket a, or None"""
        secs, syms = data[f]
        code = sorted(s for s, (flags, raw, rel) in secs.items() if flags & 0x20)
        ka = {}
        for i, (nm, secno, c, w) in syms.items():
            if c == 2 and secno > 0 and secno not in ka:
                v = known_at(f, nm)
                # only addresses inside the object's own original range: a pick-any copy whose original survivor is
                # another object's (lights3dge's ??_GLight, game.obj's 0x420B50) says nothing about this object's order
                if v is not None and (f not in rng or rng[f][0] <= v <= rng[f][1]): ka[secno] = v
        hit = []
        for j, s in enumerate(code):
            if s not in skip: continue
            lo = next((ka[t] for t in reversed(code[:j]) if t not in skip and t in ka), None)
            hi = next((ka[t] for t in code[j + 1:] if t not in skip and t in ka), None)
            # an open side (the copy is the object's first or last section with a known neighbour) brackets too, but a
            # closed bracket wins: car.obj's empty destructors, whose original survivor is the object's last code
            # (after GVertex's and MathMatrix's constructors at 0x409420/0x409470; 2026-11-15)
            if (lo is None or lo < a) and (hi is None or a < hi) and (lo, hi) != (None, None):
                hit.append(((hi - lo) if lo is not None and hi is not None else 1 << 40, s))
        if not hit: return None
        best = [s for w, s in hit if w == min(hit)[0]]   # the tightest bracket; copies side by side share it
        named = [s for s in best if any(t in nm for i, (nm, secno, c, w) in syms.items() if secno == s for t in want)]
        return (named or best)[0]
    plan, renames = [], []
    for g, members in groups.items():
        if len(members) < 2: continue
        names = {k: [nm for i, (nm, secno, c, w) in data[k[0]][1].items() if c == 2 and secno == k[1]] for k in members}
        # one vote per distinct name: copies of one name in several objects are pick-any duplicates (lights3dge's and
        # scene3dge's ??_GLight, game.obj's address, had tied the DirLight/PointLight pair's 0x460420; 2026-11-15)
        known = collections.Counter(addr[nm] for nm in set(nm for k in members for nm in names[k]) if nm in addr).most_common()
        if not known or (len(known) > 1 and known[0][1] == known[1][1]): continue
        a = known[0][0]                              # the address most names share (the rest were not folded there)
        # a member whose own known address is elsewhere was not folded there by the original's linker (sprites3dge's
        # ??1SpriteElem at 0x461770, a ret like the empty destructors at 0x409480, called from ~Sprites): it is left out
        # of the group, its references untouched (retargeting them had let /OPT:REF drop it, 2026-11-14)
        members = [k for k in members if not (any(addr.get(nm) not in (None, a) for nm in names[k]) and
                                               not any(addr.get(nm) == a for nm in names[k]))]
        if len(members) < 2: continue
        owners = [f for f, (lo, hi) in rng.items() if lo <= a <= hi and f in data]
        if len(owners) != 1: continue
        mine = [k for k in members if k[0] == owners[0]]
        want = tsym.get((owners[0], a), [])
        cand = ([k for k in mine if any(t in nm for nm in names[k] for t in want)] or
                [k for k in mine if any(addr.get(nm) == a for nm in names[k])] or mine)
        if not cand: continue
        keep = cand[0]
        mine_first = [nm for nm in names[keep] if first.get(nm) == keep[0]]
        alln = set(nm for k in members for nm in names[k])
        if not mine_first:
            # every name of the owner's copy is first defined in another object (pick-any duplicates of a shared
            # header's inline in library members, whose pull order and ICF choice this model does not know: the 3DS
            # files' PtrList<T>::Remove at 0x4651E0 stayed sceneloader3dge's after an unrelated change in game.obj,
            # 2026-11-15). The owner's copy (place() picks it as below) gets a name of its own and every reference goes
            # to it, so the other copies are unreferenced and /OPT:REF drops them.
            at = place(owners[0], set(k[1] for k in members if k[0] == owners[0] and names[k]), a, want)
            pk = (owners[0], at) if at is not None and (owners[0], at) in members else keep
            if not names[pk]: continue
            own = names[pk][0] + '$fold'
            renames.append((pk[0], pk[1], names[pk][0], own))
            plan.append((own, pk[0], alln))
            continue
        keepname = ([nm for nm in mine_first if any(t in nm for t in want)] or mine_first)[0]
        # every name whose first definition in link order is another object's (a pick-any name the owner also
        # defines resolves there: alibiapp's ??_GListNode before codecs'); names the owner defines first stay, so
        # inside the owner object the linker's own choice is kept (forcing one there moved d3d.vd's vdbody copies:
        # 49.3% -> 5.1% of its code at the original address)
        drop = set(nm for nm in alln if first.get(nm) != owners[0])
        # inside the owner: the copy whose place in the object's section order lies between the original addresses of
        # its neighbours (the nearest code sections before and after it that are not of the class and have a known
        # address) is the original's survivor; the other copies' names are retargeted to it too. d3d.vd: the
        # deleting destructor shared by Node, Mode and TexRec, at 0x10005E70 between TexMgr::Create and Upload (TexRec's
        # copy); ours kept Node's, emitted after the start-up stubs at 0x10002200 (2026-11-14)
        # (only copies with an external name: the linker leaves static ones, such as start-up stubs that are a bare
        # ret, where they are)
        at = place(owners[0], set(k[1] for k in members if k[0] == owners[0] and names[k]), a, want)
        if at is not None and (owners[0], at) in members:
            pk = (owners[0], at)
            pnames = [nm for nm in names[pk] if first.get(nm) == owners[0]]
            if pnames:
                keepname = pnames[0]
                drop |= set(nm for k in members if k != pk for nm in names[k] if nm not in names[pk])
        if drop: plan.append((keepname, keep[0], drop))
    for f, secno, old, new in renames:
        p = os.path.join(d, f)
        b, strtab, syms = symtab(p)
        for i, o, name, sn, cls in syms:
            if name == old and sn == secno and cls == 2:
                size = struct.unpack_from('<I', b, strtab)[0]
                raw = new.encode('latin-1') + b'\0'
                b[strtab + size:strtab + size] = raw
                struct.pack_into('<I', b, strtab, size + len(raw))
                struct.pack_into('<II', b, o, 0, size)
        open(p, 'wb').write(bytes(b))
    for keepname, keepobj, drop in plan:
        total = 0
        for f in objs:
            p = os.path.join(d, f)
            secs, syms = read_obj(p)
            olds = set(i for i, (nm, secno, c, w) in syms.items()
                       if nm in drop or (c == 105 and w is not None and syms[w][0] in drop))
            hits = [(s, r) for s, (flags, raw, rel) in secs.items() for r, (o, i, t) in enumerate(rel) if i in olds]
            if not hits: continue
            own = [i for i, (nm, secno, c, w) in syms.items() if nm == keepname and c == 2 and secno > 0]
            if own: tgt = own[0]                    # (another object's copy of the name resolves to the first: the kept one)
            else:
                tgt = struct.unpack_from('<I', open(p, 'rb').read(), 12)[0]
                add_label(p, keepname, 0, 0)        # an undefined external, index nsym
            b = bytearray(open(p, 'rb').read())
            for s, r in hits:
                o = struct.unpack_from('<I', b, 20 + 40 * (s - 1) + 24)[0] + 10 * r
                struct.pack_into('<I', b, o + 4, tgt)
            open(p, 'wb').write(bytes(b)); total += len(hits)
        print('fold keep %s (%s): %d references from %d names' % (keepname, keepobj, total, len(drop)))


def main():
    if len(sys.argv) < 3: sys.exit(__doc__)
    d, mod = sys.argv[1], sys.argv[2]
    objs = sorted(f for f in os.listdir(d) if f.endswith('.obj'))
    defined, used, defs = {}, collections.defaultdict(set), collections.defaultdict(list)
    pickany = collections.defaultdict(list)     # name -> per definition: an inline copy (pick-any COMDAT) or not
    for f in objs:
        sel = comdat_selections(os.path.join(d, f))
        for i, o, name, secno, cls in symtab(os.path.join(d, f))[2]:
            if cls != 2: continue
            if secno > 0 or secno == -1:
                defined.setdefault(name, f); defs[name].append(f); pickany[name].append(sel.get(secno) == 2)
            elif secno == 0: used[name].add(f)
    dups = {n: fs for n, fs in defs.items() if len(fs) > 1}
    for f in objs:
        k = select_any(os.path.join(d, f), set(n for n, fs in dups.items() if f in fs))
        if k: print('select any: %s (%d sections)' % (f, k))
    for n, fs in sorted(dups.items()): print('duplicate %s: %s (the first in link order is kept)' % (n, ' '.join(fs)))
    addr = {}
    for l in open(os.path.join(ROOT, 'matching', 'symbols_vd.tsv' if mod == 'd3d.vd' else 'symbols.tsv')):
        c = l.rstrip('\n').split('\t')
        if len(c) >= 2 and not l.startswith('#'):
            try: addr.setdefault(c[0], int(c[1], 16))
            except ValueError: pass
    byaddr = collections.defaultdict(list)
    for name in defined:
        if name in addr: byaddr[addr[name]].append(name)
    for l in open(os.path.join(ROOT, 'matching', 'targets.tsv')):
        c = l.rstrip('\n').split('\t')
        if len(c) < 5 or l.startswith('#') or c[0] == 'file': continue
        a = int(c[3], 16)
        if (a >= 0x10000000) != (mod == 'd3d.vd'): continue
        o = c[0].rsplit('.', 1)[0] + '.obj'
        hits = [n for n, f in defined.items() if f == o and c[2] in n]
        if len(hits) == 1 and hits[0] not in byaddr[a]: byaddr[a].append(hits[0])
    mapping, left = {}, []
    # a reference to a function declared as an ordinary external whose decorated name only an inline function's
    # out-of-line copy in another object has (a pick-any COMDAT under that file's own type names; car.cpp and
    # scene3dge.cpp both call the vector module's matrix MathMatrix): renamed to the name of the regular definition
    # at its original address, which the original's references reach (vecmath's 0x4098E0 and 0x4094B0). Renaming the
    # copy instead is no model: LINK rejects a regular definition and a pick-any copy under one name (LNK2005).
    regular = collections.defaultdict(set)
    for name, flags in pickany.items():
        if name in addr and not all(flags): regular[addr[name]].add(name)
    for name in sorted(used):
        if name in defined and all(pickany[name]) and name in addr:
            others = sorted(regular.get(addr[name], set()) - {name})
            if len(others) == 1: mapping[name] = others[0]
    for name in sorted(used):
        if name in mapping: continue
        if name in defined or name.startswith('__imp_'): continue
        target = None
        if name in addr and byaddr.get(addr[name]):
            # a regular definition before an inline function's copy (see above)
            cands = byaddr[addr[name]]
            target = ([c for c in cands if not all(pickany.get(c, [True]))] or cands)[0]
        elif name not in addr:      # a known address that nothing here defines is left unresolved (or a label below)
            m = re.match(r'(\?[^@]+@[^@]+@@)', name) or re.match(r'(\?[^@?][^@]*@@)', name)
            hits = [n for n in defined if m and n.startswith(m.group(1))]
            if len(hits) == 1: target = hits[0]
        if target: mapping[name] = target
        else: left.append(name)
    n = sum(rename(os.path.join(d, f), mapping) for f in objs)
    for k, v in mapping.items(): print('alias %s -> %s' % (k, v))
    # An object's own references to its inline function's out-of-line copy (a pick-any COMDAT only it defines) whose
    # original address has a regular definition in another object: retargeted to that definition. The copy is then
    # unreferenced and /OPT:REF drops it, as the original's linker kept one copy of a shared header's inline and every
    # object called it (scene3dge's UpdateWorld calls TranslationMatrix(const Vec3 &) out of line: vecmath's 0x4098E0,
    # where the copy under scene3dge's own type name had stayed in scene3dge.obj, 0x30 bytes; 2026-11-14).
    for f in objs:
        p = os.path.join(d, f)
        sel = comdat_selections(p)
        for i, o, name, secno, cls in symtab(p)[2]:
            if cls != 2 or secno <= 0 or sel.get(secno) != 2 or name not in addr or defs[name] != [f]: continue
            others = sorted(regular.get(addr[name], set()) - {name})
            if len(others) == 1 and defined.get(others[0]) != f:
                k = retarget(p, name, others[0])
                if k: print('retarget %s: %s -> %s (%d relocations)' % (f, name, others[0], k))
    fold_keep(d, objs, mod)
    inside = []
    for f in objs:
        for dn, secno, value, size in data_extents(os.path.join(d, f)):
            if dn in addr and defined.get(dn) == f: inside.append((addr[dn], size, f, secno, value, dn))
    labels, still = 0, []
    for name in left:
        a = addr.get(name)
        hit = [x for x in inside if a is not None and x[0] < a < x[0] + x[1]]
        if len(hit) == 1:
            o, size, f, secno, value, dn = hit[0]
            add_label(os.path.join(d, f), name, secno, value + a - o)
            print('label %s = %s+0x%X (%s)' % (name, dn, a - o, f)); labels += 1
        else: still.append(name)
    left = still
    print('%d names aliased (%d references), %d labels; %d left' % (len(mapping), n, labels, len(left)))
    with open(os.path.join(d, 'unresolved.tsv'), 'w') as fo:
        fo.write('# name\toriginal address\treferenced by\n')
        for name in left:
            fo.write('%s\t%s\t%s\n' % (name, '%X' % addr[name] if name in addr else '', ' '.join(sorted(used[name]))))


if __name__ == '__main__':
    main()
