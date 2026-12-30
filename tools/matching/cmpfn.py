#!/usr/bin/env python3
"""Compare a function in a Visual C++ 6.0 object file with the original's bytes (matching-decompilation pilot).

usage: cmpfn.py [-q] [-a] [-s] [-r] [-w] <file.obj> <symbol-substring> <orig-address hex> [ar.bin|d3d.vd]
for example: cmpfn.py -a build/link6/ar.bin/vec3.obj '?DrawElements@LensFlare@@' 401580
The function's bytes in the object (its COMDAT or its range in .text, up to the next symbol) are compared
with the original's bytes at the address (length from analysis/inventory.tsv plus the data the original keeps after
the code before the next function, such as a switch's jump tables; trailing int3/nop padding ignored). Relocated fields (calls, global addresses) are masked on both sides: they hold link-time
addresses. Prints MATCH or the first differing offset and both disassemblies side by side, with two
similarity scores over the instruction lists (difflib ratio): "same" compares the instruction text with
displacements of relocated fields and branch targets blanked, "regs" also blanks register names (shows
how much of the rest is register choice). -q prints the summary line only; -a prints an aligned diff
(only the differing stretches, "same" text, with 2 lines of context) instead of the side-by-side listing;
-s also blanks stack displacements ([esp+0x..]) in the comparison, to see structure while the frame differs;
-r also blanks register names in the aligned diff, to leave only the structural differences; -w prints whole
instructions in the aligned diff (no column truncation), for scripts.
CMPFN_NOFRAME=1 in the environment (2026-11-27) blanks ebp-frame displacements ([ebp-0x..], [ebp+0x..]) on both
sides before scoring, so every scanner that reads "same" from -q scores frame-blind: register and instruction
changes show even where the frame layout is off (GameMain: 86.6% as is, 96.3% frame-blind). CMPFN_TEXTS output is
blanked the same way when it is set. CMPFN_DIGITS=N prints the scores with N decimals (default 1; in GameMain one
instruction is about 0.01%)."""
import difflib, os, re, struct, subprocess, sys, tempfile

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
GAME = os.path.join(ROOT, 'original_extracted', 'game', 'Program_Files')


def coff(path):
    d = open(path, 'rb').read()
    machine, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from('<HHIIIHH', d, 0)
    secs = []
    for i in range(nsec):
        o = 20 + optsz + 40 * i
        name = d[o:o + 8].rstrip(b'\0').decode('latin-1')
        size, raw, rel, _, nrel = struct.unpack_from('<IIIIH', d, o + 16)
        relocs = [struct.unpack_from('<IIH', d, rel + 10 * k) for k in range(nrel)]   # (offset, symbol, type)
        flags = struct.unpack_from('<I', d, o + 36)[0]
        # .bss (uninitialised data, no raw bytes in the file; an unpooled "" lives there) reads as zeros
        secs.append((name, b'\0' * size if flags & 0x80 or not raw else d[raw:raw + size], relocs))
    strtab = symptr + 18 * nsym
    syms, byidx, i = [], {}, 0
    while i < nsym:
        o = symptr + 18 * i
        if d[o:o + 4] == b'\0\0\0\0':
            off = struct.unpack_from('<I', d, o + 4)[0]
            name = d[strtab + off:d.index(b'\0', strtab + off)].decode('latin-1')
        else:
            name = d[o:o + 8].rstrip(b'\0').decode('latin-1')
        value, secno, typ, cls, naux = struct.unpack_from('<IhHBB', d, o + 8)
        syms.append((name, value, secno, typ, cls))
        byidx[i] = syms[-1]
        i += 1 + naux
    return secs, syms, byidx


def read_va(module, va, n):
    d = open(os.path.join(GAME, module), 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec, optsz = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 52)[0]
    for i in range(nsec):
        vsize, sva, rawsize, raw = struct.unpack_from('<IIII', d, pe + 24 + optsz + 40 * i + 8)
        if base + sva <= va < base + sva + vsize:
            off = va - base - sva                    # past the raw data (.bss): zeros, as loaded
            b = d[raw + off:raw + min(off + n, rawsize)] if off < rawsize else b''
            return b + b'\0' * (min(n, vsize - off) - len(b))


def load_symbols(obj=None, module='ar.bin'):
    # matching/symbols.tsv (d3d.vd: symbols_vd.tsv, the driver links its own copies of the runtime):
    # <decorated name> TAB <original address hex> [TAB comment]. A name written as
    # <source file>:<name> (e.g. pick.cpp:_$E1) applies only to that file's object: the compiler's static names
    # ($E1, ... for the dynamic initialisers) repeat in every object.
    stem = os.path.splitext(os.path.basename(obj))[0] if obj else None
    m = {}
    path = os.path.join(ROOT, 'matching', 'symbols.tsv' if module == 'ar.bin' else 'symbols_vd.tsv')
    if os.path.exists(path):
        for l in open(path):
            w = l.rstrip('\n').split('\t')
            if len(w) < 2 or l.startswith('#'): continue
            name = w[0]
            if ':' in name and not name.startswith('?'):
                f, name = name.split(':', 1)
                if os.path.splitext(f)[0] != stem: continue
            m[name] = int(w[1], 16)
    return m


_pads = {}


def pad_after(obj, name):
    """Alignment padding after a data symbol, from the object's /FAsc listing: the `ORG $+n` lines right before the
    next label (inside a table ORG also skips zeros, e.g. a char array's tail; those are the symbol's own)."""
    if obj not in _pads:
        _pads[obj], cur, pend = {}, None, 0
        cod = os.path.splitext(obj)[0] + '.cod' if obj else None
        for l in (open(cod, encoding='latin-1') if cod and os.path.exists(cod) else []):
            m = re.match(r'(\S+)\s+D[BDWQT]\s', l)
            if m:
                if cur and pend: _pads[obj][cur] = pend
                cur, pend = m.group(1), 0
                continue
            m = re.match(r'\s+ORG \$\+(\d+)', l)
            if m: pend += int(m.group(1)); continue
            if re.match(r'\s+D[BDWQT]\s', l): pend = 0                 # more of the symbol's data
            elif l.strip() and not l.startswith('\t'):                  # a segment end or another label
                if cur and pend: _pads[obj][cur] = pend
                cur, pend = None, 0
    return _pads[obj].get(name, 0)


_ftargets = {}


def file_targets(obj):
    """{exact symbol: original address} of the targets.tsv rows of obj's source file (statics such as _$E11 included)."""
    if obj is None: return {}
    base = os.path.basename(obj).rsplit('.', 1)[0]
    if base not in _ftargets:
        t = {}
        for l in open(os.path.join(ROOT, 'matching', 'targets.tsv')):
            c = l.rstrip('\n').split('\t')
            if len(c) >= 5 and not l.startswith('#') and c[0].rsplit('.', 1)[0] == base:
                try: t.setdefault(c[2], int(c[3], 16))
                except ValueError: pass
        _ftargets[base] = t
    return _ftargets[base]


def check_relocs(relocs, value, end, data, byidx, secs, mine, theirs, addr, module, obj=None, fsec=None, depth=0):
    """Each relocated field of the object must hold, in the original, the address of the same thing: named
    symbols from matching/symbols.tsv, absolute symbols by value, the compiler's float constants (__real@...)
    and string literals ($SG..., ??_C@...) by the bytes stored at the original's address. Returns (ok,
    unchecked names, wrong descriptions)."""
    names = load_symbols(obj, module)
    ok, unchecked, wrong = 0, [], []
    for off, si, typ in relocs:
        if not value <= off < end: continue
        o = off - value
        if o + 4 > len(theirs): wrong.append('+0x%x beyond the original' % o); continue
        name, svalue, secno, _, _ = byidx[si]
        # VC5 C names a file's static data <name>$S<n> (the number changes with the source): looked up as
        # <file>:<name> without the suffix
        if name not in names and re.search(r'\$S\d+$', name) and secno > 0:
            name = re.sub(r'\$S\d+$', '', name)
        a = struct.unpack_from('<i', mine, o)[0]
        f = struct.unpack_from('<I', theirs, o)[0]
        orig = f if typ == 6 else (addr + o + 4 + struct.unpack_from('<i', theirs, o)[0]) & 0xffffffff
        if typ not in (6, 0x14): unchecked.append('%s (type %d)' % (name, typ)); continue
        target = (orig - a) & 0xffffffff     # the original's address of the symbol itself
        if name in names:
            good = names[name] == target
            if good and secno > 0 and depth < 2 and secs[secno - 1][0].startswith(('.data', '.rdata')):
                # a named data symbol of this object (a static table): its bytes up to the next symbol in its
                # section (or the original's next known name, whichever is first: the file's data need not be in
                # the original's order) must be the original's too, each pointer in it checked the same way
                sdata, srel = secs[secno - 1][1], secs[secno - 1][2]
                nxt = min([v for (_, v, sn, _, _) in byidx.values() if sn == secno and v > svalue] + [len(sdata)] +
                          [svalue + k - target for k in names.values() if k > target])
                nxt -= pad_after(obj, name) if nxt < len(sdata) else 0
                n = nxt - svalue
                ob = read_va(module, target, n) or b''
                mask = set(k for r, _, _ in srel if svalue <= r < nxt for k in range(r - svalue, r - svalue + 4))
                if len(ob) != n or any(sdata[svalue + k] != ob[k] for k in range(n) if k not in mask):
                    good = False
                else:
                    _, _, w2 = check_relocs(srel, svalue, nxt, None, byidx, secs, sdata[svalue:nxt], ob, target,
                                            module, obj, None, depth + 1)
                    if w2: wrong.extend('%s%s' % (name, w) for w in w2); continue
        elif secno == -1: good = svalue == target
        elif secno > 0 and name in file_targets(obj):
            # a static of this file with its own targets.tsv row (an $E start-up stub, a local function): that
            # address; the section's layout need not be the original's yet (one /Ox code block per file)
            good = file_targets(obj)[name] == target
        elif fsec is not None and secno == fsec:
            # the function's own section (a switch's jump tables): the original's function start minus the
            # function's offset in the section, plus the symbol's
            good = (addr - value + svalue) & 0xffffffff == target
        elif name.startswith('__real@'):
            n = 8 if name.startswith('__real@8') else 4
            sdata = secs[secno - 1][1]
            good = read_va(module, target, n) == sdata[svalue:svalue + n]
        elif (name.startswith('$SG') or name.startswith('??_C@')) and secno > 0:
            # a string literal (unpooled $SG, or pooled ??_C@): the original must hold the same bytes, NUL included
            sdata = secs[secno - 1][1]
            s = sdata[svalue:sdata.index(b'\0', svalue) + 1]
            good = read_va(module, target, len(s)) == s
        elif name.startswith('$L') and secno > 0:
            # a compiler label: the function's EH handler stub (mov eax, funcinfo; jmp handler); compare its
            # bytes with the original's outside relocated fields
            sec, srel = secs[secno - 1][1], secs[secno - 1][2]
            skip = set(k for r, _, _ in srel if svalue <= r < svalue + 10 for k in range(r - svalue, r - svalue + 4))
            ob = read_va(module, target, 10) or b''
            good = len(ob) == 10 and all(sec[svalue + k] == ob[k] for k in range(10) if k not in skip)
        else:
            unchecked.append(name); continue
        if good: ok += 1
        else: wrong.append('+0x%x %s: original points at %08x' % (o, name, target))
    return ok, sorted(set(unchecked)), wrong


def orig_bytes(addr, module):
    path = os.path.join(GAME, module)
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec, optsz = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
    base, imgsize = struct.unpack_from('<I', d, pe + 52)[0], struct.unpack_from('<I', d, pe + 80)[0]
    size = None
    inv = os.path.join(ROOT, 'analysis', 'inventory.tsv' if module == 'ar.bin' else 'export_d3d/bodies.tsv')
    for l in open(inv):
        w = l.split('\t')
        if w and re.match(r'^[0-9a-f]{8}$', w[0]) and int(w[0], 16) == addr:
            if module == 'ar.bin':
                size = int(w[1])
            else:   # bodies.tsv: addr, name, size, thunk, ranges; Ghidra counts a tail-jumped body in, so the first range
                m = re.match(r'([0-9a-f]{8})-([0-9a-f]{8})', w[4]) if len(w) > 4 else None
                size = int(m.group(2), 16) - int(m.group(1), 16) + 1 if m and int(m.group(1), 16) == addr else int(w[2])
            break
    if size is None:
        # not in the inventory (a body Ghidra merged into another or missed): up to the next known symbol's address
        path = os.path.join(ROOT, 'matching', 'symbols.tsv' if module == 'ar.bin' else 'symbols_vd.tsv')
        nxt = [int(w[1], 16) for w in (l.split('\t') for l in open(path) if not l.startswith('#'))
               if len(w) > 1 and re.match(r'^[0-9A-Fa-f]{6,8}$', w[1]) and int(w[1], 16) > addr]
        if nxt and min(nxt) - addr < 4096:
            size = min(nxt) - addr
    for i in range(nsec):
        o = pe + 24 + optsz + 40 * i
        vsize, va, rawsize, raw = struct.unpack_from('<IIII', d, o + 8)
        if base + va <= addr < base + va + vsize:
            off = raw + addr - base - va
            return d[off:off + (size or 4096)], (base, base + imgsize), size


def trim(b):
    while b and b[-1] in (0x90, 0xCC): b = b[:-1]
    return b


def trailing_data(addr, size, module):
    """Bytes of data (a switch's jump and index tables) the original keeps after the function's code, before the
    next known function: the inventory's size leaves them out. 0 when the gap holds only alignment padding."""
    if module != 'ar.bin': return 0
    nxt = []
    for l in open(os.path.join(ROOT, 'analysis', 'inventory.tsv')):
        w = l.split('\t')
        if w and re.match(r'^[0-9a-f]{8}$', w[0]) and int(w[0], 16) > addr: nxt.append(int(w[0], 16))
    for l in open(os.path.join(ROOT, 'matching', 'symbols.tsv')):
        w = l.split('\t')
        if not l.startswith('#') and len(w) > 1 and re.match(r'^[0-9A-Fa-f]{6,8}$', w[1]) and int(w[1], 16) > addr:
            nxt.append(int(w[1], 16))
    if not nxt or not addr + size < min(nxt) <= addr + size + 4096: return 0
    gap = trim(read_va(module, addr + size, min(nxt) - addr - size) or b'')
    if not gap or re.fullmatch(rb'(\x8d\x49\x00|\x8d\xa4\x24\x00\x00\x00\x00|\x8b\xff)*', gap): return 0
    return len(gap)


def main():
    quiet = '-q' in sys.argv
    aligned = '-a' in sys.argv
    nostack = '-s' in sys.argv
    noreg = '-r' in sys.argv
    wide = '-w' in sys.argv
    args = [a for a in sys.argv[1:] if a not in ('-q', '-a', '-s', '-r', '-w')]
    if len(args) < 3: sys.exit(__doc__)
    obj, want, addr = args[0], args[1], int(args[2], 16)
    module = args[3] if len(args) > 3 else ('d3d.vd' if addr >= 0x10000000 else 'ar.bin')
    secs, syms, byidx = coff(obj)
    # functions: external (class 2) or static (class 3, e.g. the dynamic initialisers $E1, ...)
    cand = [s for s in syms if want in s[0] and s[2] > 0 and s[4] in (2, 3) and (s[3] >> 4) == 2]
    if len(cand) > 1 and any(s[0] == want for s in cand):   # a C name that prefixes another: take the exact one
        cand = [s for s in cand if s[0] == want]
    if len(cand) != 1:
        sys.exit('cmpfn: %d functions match %r: %s' % (len(cand), want, [s[0] for s in cand]))
    name, value, secno, _, _ = cand[0]
    sname, data, relocs = secs[secno - 1]
    ends = sorted(s[1] for s in syms if s[2] == secno and s[1] > value and (s[3] >> 4) == 2)
    end = ends[0] if ends else len(data)
    mine = bytearray(data[value:end])
    mask = set()
    fields = []
    for r, si, typ in relocs:
        if not value <= r < end: continue
        s = byidx.get(si)
        if s and typ == 6 and (s[2] == -1 or s[0] == '__except_list'):
            # a 32-bit address of an absolute symbol, known already, so filled in, not masked: one defined here, or
            # fs:__except_list (an external the CRT defines as absolute 0)
            v = s[1] if s[2] == -1 else 0
            struct.pack_into('<I', mine, r - value, (struct.unpack_from('<I', mine, r - value)[0] + v) & 0xffffffff)
            continue
        mask.update(range(r - value, r - value + 4))
        fields.append(r - value)
    ob, image, osize = orig_bytes(addr, module)
    theirs = bytearray(ob)
    mine, theirs = trim(bytes(mine)), trim(bytes(theirs))
    tail = trailing_data(addr, osize, module) if osize else 0
    if tail:
        # the original's tables are part of the comparison whatever our size (before 2026-11-07 they were taken in
        # only when ours covered them with identical bytes, so a longer or shorter build was scored on code alone)
        theirs = trim(bytes(read_va(module, addr, osize + tail)))
    if osize and len(mine) > len(theirs):
        # data the inventory leaves out after the code (a switch's jump tables): taken in when identical, a masked field
        # only when the original holds an address inside the function there (a jump table's entry). 2026-11-09: masked
        # entries taken in unchecked made any longer GameMain look like the original's size
        ext = read_va(module, addr, len(mine))
        def entry_ok(f):
            v = struct.unpack_from('<I', ext, f)[0] if f + 4 <= len(ext) else 0
            return addr <= v < addr + len(mine)
        if ext and len(ext) == len(mine) and all(i in mask or mine[i] == ext[i] for i in range(len(theirs), len(mine))) \
                and all(entry_ok(f) for f in fields if len(theirs) <= f < len(mine)):
            theirs = ext
    # relocations in the original: absolute addresses inside the image and call/jmp rel32 to other functions
    # are masked where the object has a relocation at the same offset
    n = max(len(mine), len(theirs))
    first = None
    for i in range(n):
        if i in mask: continue
        a = mine[i] if i < len(mine) else None
        b = theirs[i] if i < len(theirs) else None
        if a != b: first = i; break
    rok, runchecked, rwrong = check_relocs(relocs, value, end, data, byidx, secs, mine, theirs, addr, module, obj,
                                           secno)
    rnote = '; relocations %d checked%s' % (rok, ', unchecked: ' + ' '.join(runchecked) if runchecked else '')
    if first is None and not rwrong:
        print('MATCH %s at %08x (%d bytes, %d masked%s)' % (name, addr, len(theirs), len(mask), rnote))
        return 0
    if first is None:
        print('DIFFER %s at %08x: bytes equal but %d relocations point elsewhere (same 100%%): %s'
              % (name, addr, len(rwrong), '; '.join(rwrong)))
        return 1
    # CMPFN_WRONG=1 (2026-12-06): also list the wrong relocations of a differing function (stderr), e.g. to find
    # source slips by their addends (GameMain: a loop bound and a line index)
    if os.environ.get('CMPFN_WRONG') and rwrong and len(mine) == len(theirs):
        sys.stderr.write('WRONG: %s\n' % '; '.join(rwrong))
    def dis(b, org):
        fd, p = tempfile.mkstemp(suffix='.bin')
        os.write(fd, b); os.close(fd)
        out = subprocess.run(['i686-w64-mingw32-objdump', '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel',
                              '--adjust-vma=0x%x' % org, p], capture_output=True, text=True).stdout
        os.remove(p)
        # one line per instruction (objdump continues long ones on a line without text)
        return [re.sub(r'^\s*([0-9a-f]+):\s+', r'\1 ', l) for l in out.split('\n')
                if re.match(r'^\s*[0-9a-f]+:\t[0-9a-f ]+\t\S', l)]
    l1, l2 = dis(bytes(mine), 0), dis(bytes(theirs), 0)
    def text(l):
        t = re.sub(r'^[0-9a-f]+ (?:[0-9a-f]{2} )+\s*', '', l).strip()
        t = re.sub(r'\b(call|j[a-z]+)\s+0x[0-9a-f]+', r'\1 X', t)
        return re.sub(r'ds:0x[0-9a-f]+', 'ds:X', t)
    def starts(l):
        return [int(x.split()[0], 16) for x in l] + [1 << 30]
    # relocated operands print as different numbers (object: the addend; original: the address): blank
    # the numbers of an object instruction that come from its relocated bytes (those that change when the
    # bytes are refilled; an immediate stored to a global stays), and image addresses in the original
    s1 = starts(l1)[:-1] + [len(mine)]
    alt = bytearray(mine)
    for k in mask:
        if k < len(alt): alt[k] ^= 0x5A
    la = dis(bytes(alt), 0)
    # pair the two listings by start offset (2026-11-15: requiring equal instruction counts lost every pairing
    # in a function whose trailing data decodes differently once refilled, GameMain's, so each relocated
    # instruction had all its numbers blanked, a stored immediate 0 too)
    sa = starts(la)[:-1] + [len(alt)]
    s1set = {s: i for i, s in enumerate(s1[:-1])}
    pair = {s1set[sa[j]]: j for j in range(len(la)) if sa[j] in s1set and sa[j + 1] - sa[j] == s1[s1set[sa[j]] + 1] - sa[j]}
    num = r'0x[0-9a-f]+'
    def blank(i, t):
        if not any(k in mask for k in range(s1[i], s1[i + 1])): return t
        ta = text(la[pair[i]]) if i in pair else ''
        na, nb = re.findall(num, t), re.findall(num, ta)
        if len(na) != len(nb): return re.sub(num, 'X', t)
        it = iter(zip(na, nb))
        # a relocated displacement with a negative addend prints as [reg-X]; the original's address is [reg+X]
        return re.sub(r'-X\]', '+X]', re.sub(num, lambda m: (lambda p: 'X' if p[0] != p[1] else p[0])(next(it)), t))
    t1 = [blank(i, text(l)) for i, l in enumerate(l1)]
    t2 = [re.sub(r'0x[0-9a-f]+', lambda m: 'X' if image[0] <= int(m.group(0), 16) < image[1] else m.group(0), text(l))
          for l in l2]
    if nostack:
        t1 = [re.sub(r'\[esp\+0x[0-9a-f]+\]', '[esp+S]', t) for t in t1]
        t2 = [re.sub(r'\[esp\+0x[0-9a-f]+\]', '[esp+S]', t) for t in t2]
    if os.environ.get('CMPFN_NOFRAME'):
        t1 = [re.sub(r'\[ebp([+-])0x[0-9a-f]+\]', r'[ebp\1F]', t) for t in t1]
        t2 = [re.sub(r'\[ebp([+-])0x[0-9a-f]+\]', r'[ebp\1F]', t) for t in t2]
    def noregs(t):
        return re.sub(r'\b(e?[abcd]x|e?[sd]i|e?[sb]p|[abcd][lh])\b', 'R', t)
    if os.environ.get('CMPFN_TEXTS'):
        # tools/c2w/simsched.py: both sides' masked instruction texts and offsets, as JSON
        import json
        json.dump({'mine': t1, 'theirs': t2, 'mine_at': starts(l1)[:-1], 'theirs_at': starts(l2)[:-1]},
                  open(os.environ['CMPFN_TEXTS'], 'w'))
    same = difflib.SequenceMatcher(None, t1, t2, autojunk=False).ratio()
    regs = difflib.SequenceMatcher(None, [noregs(t) for t in t1], [noregs(t) for t in t2], autojunk=False).ratio()
    # same size: the relocated fields usually sit at the same offsets, so their check already means something
    rdiff = ('; relocations %d checked, %d wrong%s' % (rok, len(rwrong), ', unchecked: ' + ' '.join(runchecked)
             if runchecked else '')) if len(mine) == len(theirs) else ''
    # CMPFN_DIGITS=N: N decimals in the scores (default 1; for large functions where one instruction is 0.01%)
    nd = int(os.environ.get('CMPFN_DIGITS') or 1)
    print(('DIFFER %%s at %%08x: first difference at +0x%%x (rebuilt %%d bytes, original %%d; same %%.%df%%%%, '
           'regs %%.%df%%%%%%s)' % (nd, nd))
          % (name, addr, first, len(mine), len(theirs), 100 * same, 100 * regs, rdiff))
    if quiet: return 1
    if aligned:
        if noreg: t1, t2 = [noregs(t) for t in t1], [noregs(t) for t in t2]
        sm = difflib.SequenceMatcher(None, t1, t2, autojunk=False)
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == 'equal': continue
            print('--- rebuilt %s / original %s' % (l1[i1].split()[0] if i1 < len(l1) else 'end',
                                                   l2[j1].split()[0] if j1 < len(l2) else 'end'))
            for k in range(max(0, i1 - 2), i1): print('  %-56s' % t1[k])
            for k in range(max(i2 - i1, j2 - j1)):
                a = t1[i1 + k] if i1 + k < i2 else ''
                b = t2[j1 + k] if j1 + k < j2 else ''
                print('* %-56s | %s' % ((a, b) if wide else (a[:56], b[:60])))
        return 1
    for i in range(max(len(l1), len(l2))):
        a = l1[i] if i < len(l1) else ''
        b = l2[i] if i < len(l2) else ''
        print('%-58s | %s' % ((a, b) if os.environ.get('CMPFN_FULL') else (a[:58], b[:70])))   # CMPFN_FULL=1: untruncated (ehseq.py)
    return 1


if __name__ == '__main__':
    sys.exit(main())
