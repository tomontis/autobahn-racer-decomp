#!/usr/bin/env python3
"""Adds the functions an object file defines, as matching/targets.tsv lists them for its source file, to
matching/symbols.tsv with their original addresses, so cmpfn.py checks the calls other files make to them.
External names only (static ones repeat in every object); names already listed are left alone. For ar.bin's objects: the
driver's rows (addresses from 0x10000000 up) are skipped, they belong in symbols_vd.tsv.

usage: python3 tools/matching/addtargets.py <file.obj>..."""
import os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmpfn

ROOT = cmpfn.ROOT


def main():
    if len(sys.argv) < 2 or sys.argv[1] == '-h': sys.exit(__doc__)
    path = os.path.join(ROOT, 'matching', 'symbols.tsv')
    have = set(l.split('\t')[0] for l in open(path) if not l.startswith('#'))
    rows = [l.rstrip('\n').split('\t') for l in open(os.path.join(ROOT, 'matching', 'targets.tsv'))
            if not l.startswith('#')]
    out = []
    for obj in sys.argv[1:]:
        src = os.path.splitext(os.path.basename(obj))[0]
        _, syms, _ = cmpfn.coff(obj)
        funcs = [s for s in syms if s[2] > 0 and s[4] == 2 and (s[3] >> 4) == 2 and not s[0].endswith('$fold')]    # (objalias.py's, in build/link6/)
        for w in rows:
            if len(w) < 4 or os.path.splitext(w[0])[0] != src or int(w[3], 16) >= 0x10000000: continue
            cand = [s[0] for s in funcs if w[2] in s[0]]
            if len(cand) > 1 and w[2] in cand: cand = [w[2]]
            if len(cand) != 1 or cand[0] in have: continue
            have.add(cand[0])
            out.append('%s\t%s\tdefined in %s (%s)\n' % (cand[0], w[3].upper(), w[0], w[4].split(' (')[0] if len(w) > 4 else ''))     # (without the C port's name)
    whole = open(path).read().endswith('\n')              # or the first new row would join the last one
    with open(path, 'a') as f:
        f.writelines([] if whole or not out else ['\n'])
        f.writelines(out)
    for l in out: print(l, end='')


if __name__ == '__main__':
    main()
