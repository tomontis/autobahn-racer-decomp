#!/usr/bin/env python3
"""pullsim.py <build dir> <objs.txt> [lib.lib=obj,obj,... ...]: models the linker's library search (link 6.00 as
observed) and prints the resulting member order. The model: the command-line objects are read in order, each one's
undefined externals appended (symbol-table order, first reference only) to one list; then the entry point
(_WinMainCRTStartup); then each pass walks the libraries in order (the command line's, then the default libraries
in the order the objects' and pulled members' directives name them), and each library's walk runs down the list
from its start, pulling the member that defines a still-undefined name and appending that member's own undefined
externals to the list's end, which the walk reaches later. Passes repeat until one pulls nothing. Libraries given
as lib=obj,... are built from the build directory's objects in that order (a+b for one member standing for both); the others are read from the bottle's
C:\\LINKSP4\\LIB then C:\\VC98\\LIB (names and symbol tables only). Prints one line per pulled member:
pass, library, member, the name that pulled it, its place in the list and the object or member that added it."""
import os, struct, sys

BOTTLE = (sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')), __import__('msvcenv'))[1].DRIVE_C
LIBPATH = [os.path.join(BOTTLE, 'LINKSP4', 'LIB'), os.path.join(BOTTLE, 'VC98', 'LIB')]
CMDLIBS = ['user32.lib', 'gdi32.lib', 'kernel32.lib', 'dxguid.lib']
CMDLIBS_VD = ['kernel32.lib', 'user32.lib', 'gdi32.lib', 'dxguid.lib']


def coff(b, base=0):
    """(defined names, undefined names in table order, weak aliases {name: target}, directives) of a COFF object"""
    if struct.unpack_from('<HH', b, base) == (0, 0xFFFF):          # short import object
        name = b[base + 20:b.index(b'\0', base + 20)].decode('latin1')
        typ = struct.unpack_from('<H', b, base + 18)[0] & 3
        return {'__imp_' + name} | ({name} if typ == 0 else set()), [], {}, ''
    nsec, _, symp, nsym = struct.unpack_from('<HIII', b, base + 2)
    opt = struct.unpack_from('<H', b, base + 16)[0]
    strt = base + symp + 18 * nsym
    directives = ''
    for i in range(nsec):
        o = base + 20 + opt + 40 * i
        if b[o:o + 8].rstrip(b'\0') == b'.drectve':
            sz, ptr = struct.unpack_from('<II', b, o + 16)
            directives += b[base + ptr:base + ptr + sz].decode('latin1') + ' '
    names = []
    defs, undefs, weak = set(), [], {}
    i = 0
    while i < nsym:
        o = base + symp + 18 * i
        if b[o:o + 4] == b'\0\0\0\0':
            off = struct.unpack_from('<I', b, o + 4)[0]
            n = b[strt + off:b.index(b'\0', strt + off)].decode('latin1')
        else:
            n = b[o:o + 8].rstrip(b'\0').decode('latin1')
        val, sec, typ, cls, aux = struct.unpack_from('<IhHBB', b, o + 8)
        names.append(n)
        if cls == 2 and (sec != 0 or val != 0): defs.add(n)
        elif cls == 2: undefs.append(n)
        elif cls == 105:
            tag = struct.unpack_from('<I', b, o + 18)[0]
            weak[n] = tag
        names.extend([None] * aux)
        i += 1 + aux
    weak = {n: names[t] for n, t in weak.items()}
    return defs, undefs, weak, directives


def merged(d, name):
    """a member made of several objects (a+b+c: a stand-in for one object holding their code in that order): the
    union of their definitions, their undefined names in order, first reference only"""
    defs, undefs, weak, dirs = set(), [], {}, ''
    for o in name.split('+'):
        a, u, w, r = coff(open(os.path.join(d, o), 'rb').read())
        defs |= a; weak.update(w); dirs += r
        undefs += [n for n in u if n not in undefs]
    return name, defs, [n for n in undefs if n not in defs], weak, dirs


def archive(path):
    """[(member name, defs, undefs, weak, directives)] in archive order"""
    b = open(path, 'rb').read()
    o, longn, out = 8, b'', []
    while o < len(b):
        h = b[o:o + 60]
        n = h[:16].decode('latin1').strip()
        sz = int(h[48:58])
        d = o + 60
        if n == '//': longn = b[d:d + sz]
        elif n != '/':
            nm = longn[int(n[1:]):longn.index(b'\0', int(n[1:]))].decode('latin1') if n.startswith('/') else n.rstrip('/')
            out.append((nm.rsplit('\\', 1)[-1],) + coff(b, d))
        o = d + sz + (sz & 1)
    return out


def findlib(name):
    if not name.lower().endswith('.lib'): name += '.lib'
    for p in LIBPATH:
        for f in os.listdir(p):
            if f.lower() == name.lower(): return os.path.join(p, f)
    return None


def main():
    if len(sys.argv) < 3: sys.exit(__doc__)
    d, lst = sys.argv[1:3]
    built = {}
    for a in sys.argv[3:]:
        lib, objs = a.split('=')
        built[lib.lower()] = [merged(d, o) for o in objs.split(',')]
    inlib = {p for v in built.values() for o, *_ in v for p in o.split('+')}
    objs = [o for o in open(lst).read().split() if o not in inlib]
    U, Uset, D = [], set(), set()
    origin = {}
    deflibs = []

    def add(defs, undefs, weak, directives, who=''):
        D.update(defs)
        D.update(weak)
        for n in undefs + list(weak.values()):
            if n not in D and n not in Uset:
                U.append(n); Uset.add(n); origin[n] = who
        for t in directives.split():
            if t.lower().startswith(('-defaultlib:', '/defaultlib:')):
                l = t.split(':', 1)[1].strip('"').lower()
                if not l.endswith('.lib'): l += '.lib'
                if l not in deflibs: deflibs.append(l)

    for o in objs:
        add(*coff(open(os.path.join(d, o), 'rb').read()), who=o)
    # the entry point: a DLL's (d3d.vd) is the runtime's DLL start-up
    for n in (('__DllMainCRTStartup@12',) if os.path.basename(os.path.normpath(d)) == 'd3d.vd' else ('_WinMainCRTStartup',)):
        if n not in D and n not in Uset: U.append(n); Uset.add(n)
    cache = {}
    pulled = set()
    p = 0
    while True:
        p += 1
        any_pulled = False
        j = 0
        while True:
            # a built library named +x.lib stands for a default library a later object's directive names (searched
            # after the first object's LIBC and OLDNAMES)
            libs = (CMDLIBS_VD if os.path.basename(os.path.normpath(d)) == 'd3d.vd' else CMDLIBS) + [b for b in built if not b.startswith('+')] + [l for l in deflibs if l not in CMDLIBS and l not in built] + [b for b in built if b.startswith('+')]
            if j >= len(libs): break
            lib = libs[j]
            j += 1
            if lib not in cache:
                cache[lib] = built[lib] if lib in built else (archive(findlib(lib)) if findlib(lib) else [])
                idx = {}
                for k, m in enumerate(cache[lib]):
                    for n in m[1] | set(m[3]): idx.setdefault(n, k)
                cache[lib + '#'] = idx
            idx = cache[lib + '#']
            i = 0
            while i < len(U):
                n = U[i]
                if n not in D and n in idx and (lib, idx[n]) not in pulled:
                    k = idx[n]
                    pulled.add((lib, k))
                    m = cache[lib][k]
                    print('%d %-14s %-22s %s  (#%d from %s)' % (p, lib, m[0], n, i, origin.get(n, '-')))
                    add(m[1], m[2], m[3], m[4], m[0])
                    any_pulled = True
                i += 1
        if not any_pulled: break


if __name__ == '__main__':
    main()
