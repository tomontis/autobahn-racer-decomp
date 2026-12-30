"""uncalled.py [-c]: the project's functions that their program never uses: from its start (WinMain or DllMain, the
start-up entries in .CRT$X*, d3d.vd's exports) no chain of calls and stored addresses leads to them. The chain is
followed through the relocations of the linked object files (and the linker's map, for functions with several names), and through data as well as code: a table of functions (a
class's virtual functions, zlib's configuration_table) counts as used only when something used refers to it. So a
function called only behind a condition that is never true still counts as used. Writes analysis/uncalled.tsv: "nothing"
is a function that no code or data refers to, "unused" one that only unused code or data refers to. -c writes nothing;
exit 1 when the file, or the count in matching/README.md, is not the result. Needs a finished build (linkbuild.py) that
is identical to the originals. Such functions are linked in with the rest of their object file (or, in libraries, are
part of the interface). Calls out of Microsoft's runtime are not followed; it calls the project only through WinMain,
DllMain, the start-up entries and addresses the project gives it."""
import bisect, collections, csv, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
import cmpfn, linkbuild, wholefile
EXPORTS = {0x100010E0, 0x100010F0, 0x10001100, 0x10001110}
START = {'ar.bin': '_WinMain@16', 'd3d.vd': '_DllMain@12'}
README = '**%d functions of `ar.bin` are never used:** nothing in the program calls %d of them or takes their address, and only unused functions refer to the other %d;'


def graph(folder):
    """The object files as a graph. A node is (object, section number, offset of a symbol): the function or datum from
    there to the next symbol. Returns the nodes referred to by each node ({node: [a node or a name]}), {name: [nodes]} of
    the global names, {weak name: the name that stands in for it}, {node of a function: its names}, the start-up nodes"""
    edges, names, weak, called, start = collections.defaultdict(set), collections.defaultdict(list), {}, collections.defaultdict(list), []
    for f in sorted(os.listdir(folder)):
        if not f.endswith('.obj'): continue
        secs, _, syms = cmpfn.coff(os.path.join(folder, f))
        raw = open(os.path.join(folder, f), 'rb').read(); table = struct.unpack_from('<I', raw, 8)[0]
        at = {s: {0} for s in range(1, len(secs) + 1)}
        for name, value, sec, typ, cls in syms.values():
            if sec > 0 and not (cls == 3 and name.startswith('.')):
                at[sec].add(value)
                if typ == 0x20: called[f, sec, value].append(name)
                if cls == 2: names[name].append((f, sec, value))
        at = {s: sorted(v) for s, v in at.items()}
        def node(sec, off): return f, sec, at[sec][bisect.bisect_right(at[sec], off) - 1]
        for i, (sname, data, relocs) in enumerate(secs):
            if sname.startswith('.debug') or sname == '.drectve': continue
            if sname.startswith('.CRT'): start += [(f, i + 1, v) for v in at[i + 1]]
            for off, k, _ in relocs:
                name, value, sec, typ, cls = syms[k]
                here = node(i + 1, off)
                if sec > 0 and cls != 2:                # a section's own symbol: the place is in the field
                    edges[here].add(node(sec, value + (struct.unpack_from('<i', data, off)[0] if name.startswith('.') else 0)))
                else: edges[here].add(name)
                if cls == 105: weak[name] = syms[struct.unpack_from('<I', raw, table + 18 * (k + 1))[0]][0]
    return edges, names, weak, called, start


def unused(module, rows):
    """{address: 'nothing' or 'unused'} for the never used functions among rows (of targets.tsv)"""
    folder = os.path.join('build', 'link6', module)
    edges, names, weak, called, todo = graph(folder)
    where = {}                                          # name: its address (objalias.py gives some functions several names)
    for l in open(os.path.join(folder, 'ar.map' if module == 'ar.bin' else 'd3d.map'), encoding='latin-1'):
        w = re.match(r' [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8}) ', l)
        if w: where[w[1]] = int(w[2], 16)
    def nodes(e):
        if isinstance(e, tuple): return [e]
        return names.get(e) or names.get(weak.get(e)) or of.get(where.get(e), [])
    of = collections.defaultdict(set)                   # address: the nodes that are its function, in any object
    for r in rows:
        obj = r[0].rsplit('.', 1)[0] + '.obj'
        c = {(x, n) for n, l in called.items() if n[0] == obj for x in l if r[2] in x}      # a part of the name is enough
        if len(c) > 1: c = {(x, n) for x, n in c if x == r[2]}
        if len(c) != 1: sys.exit('uncalled: %s: %d symbols for %s' % (obj, len(c), r[2]))
        x, n = c.pop(); of[int(r[3], 16)] |= {n} | set(names[x] if n in names[x] else [])      # an inline function: all its copies
    for x, a in where.items():
        if a in of: of[a] |= set(names.get(x, []))
    if not names[START[module]]: sys.exit('uncalled: no %s' % START[module])
    todo += names[START[module]] + [n for a in EXPORTS for n in of.get(a, ())]
    used = set()
    while todo:
        n = todo.pop()
        if n in used: continue
        used.add(n)
        for e in edges.get(n, ()): todo += nodes(e)
    referred = {n for l in edges.values() for e in l for n in nodes(e)}
    return {a: 'unused' if n & referred else 'nothing' for a, n in of.items() if not n & used}


def main():
    check = '-c' in sys.argv[1:]
    rows = [r for r in csv.reader(open('matching/targets.tsv', encoding='utf-8'), delimiter='\t') if len(r) > 4 and r[3] != 'addr' and not r[0].startswith('#')]
    out = ['# Written by tools/matching/uncalled.py: functions of the project that their program never uses\n'
           '# referred to by: nothing, or only code and data that is never used itself (unused)\nprogram\taddr\tfile\tname\treferred to by\n']
    bad = 0
    for m in START:
        d = 'build/link6/%s/' % m; f = d + linkbuild.MODS[m][0]
        why = 'not built' if not os.path.exists(f) else wholefile.stale(m, d, f)
        if not why and linkbuild.sha(f) != wholefile.known(m): why = 'not identical to the original'
        if why: sys.exit('uncalled: %s: %s; nothing written' % (m, why))
        mine = [r for r in rows if (int(r[3], 16) >= 0x10000000) == (m == 'd3d.vd')]
        no = unused(m, mine)
        for r in sorted(mine, key=lambda r: int(r[3], 16)):
            if int(r[3], 16) in no: out.append('%s\t%08x\t%s\t%s\t%s\n' % (m, int(r[3], 16), r[0], r[4], no[int(r[3], 16)]))
        nothing = sum(v == 'nothing' for v in no.values())
        print('%s: %d of %d functions never used, %d of them without any reference' % (m, len(no), len(mine), nothing))
        if m == 'ar.bin' and README % (len(no), nothing, len(no) - nothing) not in ' '.join(open('matching/README.md', encoding='utf-8').read().split()):
            print('uncalled: matching/README.md gives other numbers'); bad = 1
    if check:
        if open('analysis/uncalled.tsv', encoding='utf-8').read() != ''.join(out): print('uncalled: analysis/uncalled.tsv is not the result'); bad = 1
    else: open('analysis/uncalled.tsv', 'w', encoding='utf-8').write(''.join(out))
    sys.exit(bad if check else 0)


if __name__ == '__main__':
    main()
