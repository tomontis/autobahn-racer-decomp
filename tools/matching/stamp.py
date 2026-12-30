#!/usr/bin/env python3
"""stamp.py [ar.bin|d3d.vd ...]: give the linked programs (build/link6/<module>/) the original's link time.

LINK 6.00 writes the current time into the PE header (and into a DLL's export directory) and has no option to set
it, so the matching build writes the originals' times afterwards: ar.bin 2001-03-08 17:30:43 UTC (0x3AA7C1C3),
d3d.vd 2000-09-21 18:47:36 UTC (0x39CA57C8, also its export directory's stamp). ar.bin was linked with /RELEASE,
so its header checksum is recomputed after the change (the PE checksum: 16-bit one's-complement sum of the file
with the checksum field taken as zero, plus the file size); d3d.vd's is 0 (linked without /RELEASE) and stays so.
Run after tools/matching/linkbuild.py; prints what it changed. Run from the project root."""
import os, struct, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
STAMPS = {'ar.bin': ('ar.exe', 0x3AA7C1C3), 'd3d.vd': ('d3d.vd', 0x39CA57C8)}


def pe_checksum(d, off):
    s = 0
    for i in range(0, len(d) - len(d) % 2, 2):
        if off <= i < off + 4: continue
        s += d[i] | d[i + 1] << 8
        s = (s & 0xFFFF) + (s >> 16)
    if len(d) % 2: s += d[-1]; s = (s & 0xFFFF) + (s >> 16)
    return (s + len(d)) & 0xFFFFFFFF


def stamp(mod):
    name, ts = STAMPS[mod]
    path = os.path.join(ROOT, 'build', 'link6', mod, name)
    d = bytearray(open(path, 'rb').read())
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    old = struct.unpack_from('<I', d, pe + 8)[0]
    struct.pack_into('<I', d, pe + 8, ts)
    done = ['header %08X -> %08X' % (old, ts)]
    nsec, optsz = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
    rva = struct.unpack_from('<I', d, pe + 0x78)[0]                  # the export directory
    if rva:
        for i in range(nsec):
            vs, va, rs, raw = struct.unpack_from('<IIII', d, pe + 24 + optsz + 40 * i + 8)
            if va <= rva < va + vs:
                o = raw + rva - va + 4
                done.append('exports %08X -> %08X' % (struct.unpack_from('<I', d, o)[0], ts))
                struct.pack_into('<I', d, o, ts)
    ck = pe + 88
    if struct.unpack_from('<I', d, ck)[0]:                         # linked with /RELEASE: recompute
        new = pe_checksum(d, ck)
        done.append('checksum %08X -> %08X' % (struct.unpack_from('<I', d, ck)[0], new))
        struct.pack_into('<I', d, ck, new)
    open(path, 'wb').write(d)
    print('%s: %s' % (mod, ', '.join(done)))


if __name__ == '__main__':
    for m in sys.argv[1:] or list(STAMPS):
        stamp(m)
