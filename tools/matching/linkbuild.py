"""linkbuild.py [ar.bin|d3d.vd ...] [/LINKOPTION ...] [+/COMPILEOPTION ...] [=/OLD=/NEW ...]: links the
matching decompilation with the game's linker and the owner's runtime libraries (tools/matching/link6.sh). Every
source file in matching/targets.tsv is compiled with its options (tools/matching/cl6.sh) into
build/link6/<module>/, plus the data-only files of DATA, the objects in the order of their lowest original
address (the original's link order, as far as the targets show it; the files of LIBRARIES go into static libraries, listed
in libs.txt for tools/matching/link6.sh), then linked: ar.bin as a Windows program at
0x400000, d3d.vd as a DLL at 0x10000000 with its four exports. Before the link tools/matching/objalias.py renames
references to names another file defines (aliases.txt); arguments starting with / are added to the link options (to try /OPT:NOREF and the like), arguments starting
with + to every file's compile options, =/OLD=/NEW replaces a compile option in every file's (=/O2=/Ox).
Prints the linker's messages; the map is build/link6/<module>/<name>.map. Each output then gets the original's link
time (tools/matching/stamp.py).
The old program and map are deleted first, and any failed step (compile, objalias, link, stamp) stops that program and
makes the exit code 1, so a broken build leaves nothing that could pass for a result (AUDIT.md H1, 2026-12-29).
build/link6/<module>/build.json records the SHA-256 of what was compiled, of the objects, the map and the program, the options, and anything
that isn't the standard build (added options, CL6, CL6_C2, LINKBUILD_NOLIBS); wholefile.py checks it and refuses the
latter. Every run compiles everything: a link of objects already there (once -n) can't be shown to belong to the
sources. Not recorded: which Wine and which compiler folder were used (AR_WINE_HOME, MSVC_PREFIX, MSVC_WINE; see
tools/msvcenv.sh). The compilers aren't checked here: tools/setup.py does that."""
import collections, hashlib, json, os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
MODS = {
    'ar.bin': ('ar.exe', ['/SUBSYSTEM:WINDOWS', '/RELEASE', '/BASE:0x400000', '/FIXED']),
    # d3d.vd without /RELEASE: the original's optional header has CheckSum 0 (ar.bin's is set), 2026-11-15
    'd3d.vd': ('d3d.vd', ['/DLL', '/BASE:0x10000000', '/DEF:d3dvd.def']),
}
# the import libraries (both programs import only these three DLLs) and DirectX's GUIDs, from C:\VC98\LIB.
# ar.bin: user32.lib before the objects, gdi32.lib after the static libraries (TAILLIBS), kernel32.lib only through
# LIBC's directive, no dxguid.lib (alibiobject.cpp defines the GUIDs): the original's hint/name table (the order the
# linker pulls the imports) and descriptor order (USER32, GDI32, KERNEL32) need exactly this search order
# (analysis/link6_layout.md, "The import table", 2026-11-06)
# d3d.vd: all after the driver's libraries (vdbody.lib, vdimage.lib), before LIBC: its hint/name table has the
# driver's kernel32 imports, then USER32's and GDI32's, in the first pass and the runtime's kernel32 imports after;
# no dxguid.lib either (vdbody.cpp and vdimgerr.cpp define the GUIDs; the original's Rich header counts no unmarked
# object, 2026-11-06)
LIBS = {'ar.bin': ['user32.lib'],
        'd3d.vd': []}
TAILLIBS = {'ar.bin': ['gdi32.lib'],
            'd3d.vd': ['kernel32.lib', 'user32.lib', 'gdi32.lib']}
DEF = 'LIBRARY d3d.vd\nEXPORTS\n    GetIDevices\n    GetIDriverName\n    GetILogo\n    GetIVersion\n'
# data-only files (no functions, so no rows in targets.tsv): file, options, module, library (None: an object linked
# after the module's others; a library: appended to its members)
# d3d.vd's vddata.cpp is gone: its globals are vdbody.cpp's (2026-11-05). ar.bin's dropped.cpp is empty: the object
# the original's Rich header counts that left nothing in the program, linked last (2026-11-15). d3d.vd's four
# dropped engine members (their code all dropped; the first three hold the data and relocations the original kept of
# them), pulled where vdbody.cpp's dropped references put them (2026-11-16)
DATA = [('dropped.cpp', '/O2', 'ar.bin', None),
        ('vddropped1.cpp', '/O2 /G6', 'd3d.vd', '+vd3dge.lib'),
        ('vdtexture.cpp', '/O2 /G6', 'd3d.vd', '+vd3dge.lib'),
        ('vddropped2.cpp', '/O2 /G6', 'd3d.vd', '+vd3dge.lib'),
        ('vddropped3.cpp', '/O2 /G6', 'd3d.vd', '+vd3dge.lib')]
# Static libraries the original was linked with (analysis/link6_layout.md, "The libraries"): the game's own objects
# go on the command line, ALIBI and the 3D engine come from libraries after them, so the linker pulls their members
# in the order of first reference (tools/matching/pullsim.py models it) and the runtime's members after. Each
# library: its name and the first source file of each run of members, in the original's order; a library takes
# every file from its first one up to the next library's (in the order of the lowest original address), and
# EXTRA names files that belong to a library outside that range (ALIBI's Track, pulled in the second pass).
LIBRARIES = {'ar.bin': [('alibi.lib', 'alibiimage.cpp'), ('3dge.lib', 'nodes3dge.cpp'), ('3dgex.lib', 'pick.cpp')],
             # d3d.vd's engine classes (planes, string, rsqrt table, the device and texture manager bases, matrix
             # inverse, light, material) follow LIBC's first pass in the original: a library that a later object's
             # directive names (vdbody.cpp's #pragma comment(lib), its vdprim part), so it is searched after LIBC; a leading + has
             # link6.sh build it without putting it on the command line
             # the driver's body (one object, vdbody.cpp) and the ALIBI image files come from libraries on the command
             # line, searched before libci and LIBC: only vdexports.obj precedes the DLL entry in the original
             # (analysis/link6_layout.md, "d3d.vd's runtime order needs a library")
             'd3d.vd': [('vdbody.lib', 'vdbody.cpp'), ('vdimage.lib', 'vdimage.cpp'), ('+vd3dge.lib', 'vdplanes.cpp')]}
EXTRA = {'alibiquat.cpp': 'alibi.lib'}
# LINKBUILD_NOLIBS=1 in the environment links every file as an object (the earlier way, for comparisons)


def sources():
    files = collections.OrderedDict()
    for l in open(os.path.join(ROOT, 'matching', 'targets.tsv')):
        c = l.rstrip('\n').split('\t')
        if len(c) < 5 or l.startswith('#') or c[0] == 'file': continue
        a = int(c[3], 16)
        f = files.setdefault(c[0], {'mod': 'd3d.vd' if a >= 0x10000000 else 'ar.bin', 'opts': c[1], 'min': a})
        if f['opts'] != c[1]: sys.exit('linkbuild: %s has two option sets (%s, %s)' % (c[0], f['opts'], c[1]))
        f['min'] = min(f['min'], a)
    for f in sorted(os.listdir(os.path.join(ROOT, 'matching'))):
        if f.endswith(('.c', '.cpp')) and f not in files and f not in [x[0] for x in DATA] and \
           not open(os.path.join(ROOT, 'matching', f), encoding='latin-1').readline().startswith('// AN OLD DRAFT'):
            sys.exit('linkbuild: matching/%s is neither in targets.tsv nor in DATA, so nothing would compile it' % f)
    for f, opts, mod, lib in DATA:
        files[f] = {'mod': mod, 'opts': opts, 'min': 0xFFFFFFFF, 'lib': lib}
    return files


def names():
    """stops at a name with two rows in a table of names: objalias.py would take the first, cmpfn.py the last"""
    for f in ('symbols.tsv', 'symbols_vd.tsv'):
        n = collections.Counter(l.split('\t')[0] for l in open(os.path.join(ROOT, 'matching', f)) if '\t' in l and not l.startswith('#'))
        two = [k for k, v in n.items() if v > 1]
        if two: sys.exit('linkbuild: matching/%s has more than one row for %s' % (f, ' '.join(two)))


def sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()


def link_inputs():
    """The files besides the sources that decide the result: the name and address tables objalias.py uses (targets.tsv
    without its notes) and the build's own scripts."""
    r = {}
    for f in ('symbols.tsv', 'symbols_vd.tsv'): r['matching/' + f] = sha(os.path.join(ROOT, 'matching', f))
    rows = ['\t'.join(l.rstrip('\n').split('\t')[:4]) for l in open(os.path.join(ROOT, 'matching', 'targets.tsv'))
            if not l.startswith('#')]
    r['matching/targets.tsv'] = hashlib.sha256('\n'.join(rows).encode()).hexdigest()
    for f in ('matching/linkbuild.py', 'matching/cl6.sh', 'matching/link6.sh', 'matching/objalias.py', 'matching/cmpfn.py',
              'matching/stamp.py', 'msvcenv.sh', 'wineenv.sh'):
        r['tools/' + f] = sha(os.path.join(ROOT, 'tools', f))
    return r


def outputs(d):
    """the object files and the map of a finished link, which unlinked.py reads"""
    return {f: sha(os.path.join(d, f)) for f in sorted(os.listdir(d)) if f.endswith(('.obj', '.map'))}


def special():
    """what makes this run another than the standard build"""
    return [a for a in sys.argv[1:] if a.startswith(('/', '+', '='))] + \
           ['%s=%s' % (k, os.environ[k]) for k in ('CL6', 'CL6_C2', 'LINKBUILD_NOLIBS') if os.environ.get(k)]


def compile_one(job):
    f, opts, d = job
    shutil.copy(os.path.join(ROOT, 'matching', f), d)
    obj = os.path.join(d, os.path.splitext(f)[0] + '.obj')
    if os.path.exists(obj): os.remove(obj)          # a failed compile must not leave the last object in place
    r = subprocess.run([os.path.join(ROOT, 'tools', 'matching', 'cl6.sh'), os.path.join(d, f)] + opts.split(),
                       capture_output=True, text=True)
    obj = os.path.join(d, os.path.splitext(f)[0] + '.obj')
    return f, os.path.exists(obj), (r.stdout + r.stderr).strip()


def main():
    args = [a for a in sys.argv[1:] if not a.startswith(('/', '+', '='))]
    cextra = ' '.join(a[1:] for a in sys.argv[1:] if a.startswith('+'))
    subst = dict(a[1:].split('=', 1) for a in sys.argv[1:] if a.startswith('='))
    extra = [a for a in sys.argv[1:] if a.startswith('/')]
    mods = args or list(MODS)
    if [m for m in mods if m not in MODS]: sys.exit('linkbuild: unknown program in %s' % mods)
    failed = []
    files = sources(); names()
    for f in files.values(): f['opts'] = ' '.join(subst.get(o, o) for o in f['opts'].split())
    for m in mods:
        d = os.path.join(ROOT, 'build', 'link6', m)
        os.makedirs(d, exist_ok=True)
        out, opts = MODS[m]
        record = os.path.join(d, 'build.json')
        for o in (out, os.path.splitext(out)[0] + '.map'):       # never leave an earlier program behind
            if os.path.exists(os.path.join(d, o)): os.remove(os.path.join(d, o))
        inputs = link_inputs()
        hs = [h for h in os.listdir(os.path.join(ROOT, 'matching')) if h.endswith('.h')]
        for h in os.listdir(d):
            if h.endswith('.h') and h not in hs: os.remove(os.path.join(d, h))
        for h in hs: shutil.copy(os.path.join(ROOT, 'matching', h), d)
        fs = sorted([f for f, v in files.items() if v['mod'] == m], key=lambda f: files[f]['min'])
        keep = set(os.path.splitext(f)[0] for f in fs)
        for o in os.listdir(d):                     # files merged or removed since (objalias reads every .obj)
            stem, ext = os.path.splitext(o)
            if ext in ('.obj', '.cod', '.cpp', '.c') and stem not in keep: os.remove(os.path.join(d, o))
        if os.path.exists(record): os.remove(record)
        bad = []
        with ThreadPoolExecutor(4) as ex:
            for f, ok, msg in ex.map(compile_one, [(f, files[f]['opts'] + ' ' + cextra, d) for f in fs]):
                if not ok: bad.append(f); print('%s: not compiled\n%s' % (f, msg))
        if bad:
            print('FAILED %s: %d of %d files not compiled, not linked' % (m, len(bad), len(fs))); failed.append(m); continue
        sources_ = {f: sha(os.path.join(d, f)) for f in fs + hs}      # the copies the compiler read
        how = {'options': {f: files[f]['opts'] for f in fs}, 'special': special()}
        if m == 'd3d.vd': open(os.path.join(d, 'd3dvd.def'), 'w').write(DEF)
        lib, libs = None, collections.OrderedDict()
        starts = {} if os.environ.get('LINKBUILD_NOLIBS') else dict((f, n) for n, f in LIBRARIES.get(m, []))
        objs = []
        for f in fs:
            lib = starts.get(f, lib)
            o = os.path.splitext(f)[0] + '.obj'
            if f in [x[0] for x in DATA]:
                to = files[f]['lib'] if starts else None
            else:
                to = EXTRA.get(f, lib) if starts else None
            if to: libs.setdefault(to, []).append(o)
            else: objs.append(o)
        open(os.path.join(d, 'libs.txt'), 'w').write(''.join('%s %s\n' % (n, ' '.join(v)) for n, v in libs.items()))
        opts = opts + extra + LIBS[m]
        print('== %s: %d objects' % (m, len(objs)), flush=True)
        r = subprocess.run(['python3', os.path.join(ROOT, 'tools', 'matching', 'objalias.py'), d, m], capture_output=True, text=True)
        open(os.path.join(d, 'aliases.txt'), 'w').write(r.stdout + r.stderr)
        print((r.stdout + r.stderr).strip().splitlines()[-1] if (r.stdout + r.stderr).strip() else 'objalias: no output')
        if r.returncode: print('FAILED %s: objalias.py' % m); failed.append(m); continue
        env = dict(os.environ, LINK6_TAIL=' '.join(TAILLIBS.get(m, [])))
        r = subprocess.run([os.path.join(ROOT, 'tools', 'matching', 'link6.sh'), d, out] + opts + ['--'] + objs, env=env)
        if r.returncode or not os.path.exists(os.path.join(d, out)):
            print('FAILED %s: not linked' % m); failed.append(m); continue
        # the original's link time (LINK 6 has no option for it)
        if subprocess.run(['python3', os.path.join(ROOT, 'tools', 'matching', 'stamp.py'), m]).returncode:
            os.remove(os.path.join(d, out)); print('FAILED %s: stamp.py' % m); failed.append(m); continue
        json.dump({'sources': sources_, 'how': how, 'inputs': inputs, 'program': sha(os.path.join(d, out)), 'outputs': outputs(d)}, open(record, 'w'), indent=1)
    if failed: sys.exit('linkbuild: FAILED: ' + ' '.join(failed))


if __name__ == '__main__':
    main()
