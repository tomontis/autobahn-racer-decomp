#!/usr/bin/env python3
"""Adds the import slots an object file calls through (__imp__Name@N) to matching/symbols.tsv, by the name's slot in
ar.bin's import address table, so cmpfn.py checks those relocations. Names already listed are left alone.

usage: python3 tools/matching/addimports.py <file.obj>..."""
import os, re, struct, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
GAME = os.path.join(ROOT, 'original_extracted', 'game', 'Program_Files', 'ar.bin')


def iat():
    d = open(GAME, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    base = struct.unpack_from('<I', d, pe + 52)[0]
    n, o = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
    secs = [struct.unpack_from('<IIII', d, pe + 24 + o + 40 * i + 8) for i in range(n)]
    def off(rva):
        for vs, va, rs, raw in secs:
            if va <= rva < va + max(vs, rs): return raw + rva - va
    slots, p = {}, off(struct.unpack_from('<I', d, pe + 24 + 104)[0])
    while True:
        ilt, _, _, name, first = struct.unpack_from('<5I', d, p); p += 20
        if not name: break
        k = 0
        while True:
            e = struct.unpack_from('<I', d, off(ilt or first) + 4 * k)[0]
            if not e: break
            if not e & 0x80000000:
                slots[d[off(e) + 2:d.index(b'\0', off(e) + 2)].decode()] = base + first + 4 * k
            k += 1
    return slots


def obj_imports(path):
    d = open(path, 'rb').read()
    symptr, nsym = struct.unpack_from('<II', d, 8)
    strtab = symptr + 18 * nsym
    names, i = set(), 0
    while i < nsym:
        raw = d[symptr + 18 * i:symptr + 18 * i + 8]
        if raw[:4] == b'\0\0\0\0':
            o = strtab + struct.unpack_from('<I', raw, 4)[0]
            name = d[o:d.index(b'\0', o)].decode()
        else:
            name = raw.rstrip(b'\0').decode()
        if name.startswith('__imp__'): names.add(name)
        i += 1 + d[symptr + 18 * i + 17]
    return names


def main():
    if len(sys.argv) < 2 or sys.argv[1] == '-h': sys.exit(__doc__)
    path = os.path.join(ROOT, 'matching', 'symbols.tsv')
    have = {l.split('\t')[0] for l in open(path) if l.strip()}
    slots, add = iat(), []
    for obj in sys.argv[1:]:
        for n in sorted(obj_imports(obj) - have):
            fn = re.sub(r'@\d+$', '', n[len('__imp__'):])
            if fn in slots:
                add.append('%s\t%X\timport: %s' % (n, slots[fn], fn)); have.add(n)
            else:
                print('addimports: %s is not imported by ar.bin' % n)
    if add:
        whole = open(path).read().endswith('\n')          # or the first new row would join the last one
        with open(path, 'a') as f: f.write(('' if whole else '\n') + '\n'.join(add) + '\n')
    for a in add: print('added', a.replace('\t', ' '))


if __name__ == '__main__':
    main()
