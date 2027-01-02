#!/usr/bin/env python3
"""setup.py: checks, and on request installs, everything the byte-matching build needs from outside the project
(BUILDING.md; 2026-12-29).

  python3 tools/setup.py                        checks only; changes nothing
  python3 tools/setup.py --compilers <source>...  also makes the compilers' Wine prefix and fills it from your own discs
  python3 tools/setup.py --game [<source>...]     also copies the game's six files from your own disc or installation, and makes
                                                  matching/vdlogo.h, the driver's logo, from your d3d.vd

A <source> is a disc image (.iso, or a raw .mdf/.bin/.img) or a folder; give several at once, in any order. Files are found
by name and accepted only with the exact SHA-256 in tools/setup_files.tsv, so the folder layout doesn't matter.
Nothing is downloaded. A file that is already in place is never replaced: a wrong one is reported, and it is up to you to
move it away. Only matching/vdlogo.h is made again by --game when it is wrong. Exit code 0 only when the matching build has everything."""
import argparse, hashlib, os, shutil, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import msvcenv

GAME = os.path.join(msvcenv.ROOT, 'original_extracted', 'game', 'Program_Files')
MEDIA = {'vc6': 'Visual C++ 6.0 Professional (German), disc 1', 'vc6sp4': 'Visual Studio 6.0 Service Pack 4 (German or English)',
         'vs97d3': 'Visual Studio 97 Professional, disc 3', 'vs97sp3': 'Visual Studio 97 Service Pack 3',
         'game': "the game's disc"}
LOGO = os.path.join(msvcenv.ROOT, 'matching', 'vdlogo.h')      # not part of the project: a picture from the original
LOGO_AT, LOGO_SIZE = 0x190B4, 96 * 96 * 4                       # in d3d.vd
LINKER, PATCH_AT, PATCH = 'LINKNAT/BIN/LINK.EXE', 429233, (b'T', b'N')      # MSVCRT.dll -> MSVCRN.dll


def rows():
    r = []
    for l in open(os.path.join(msvcenv.ROOT, 'tools', 'setup_files.tsv'), encoding='utf-8'):
        if l.startswith('#'): continue
        g, p, n, h, m, mp = l.rstrip('\n').split('\t')
        first = next((x for x in r if x['group'] == g and x['path'] == p), None)
        if first: first['good'][h] = int(n); first['names'].add(os.path.basename(mp).upper()); continue
        r.append(dict(group=g, path=p, good={h: int(n)}, medium=m, names={os.path.basename(mp).upper(), os.path.basename(p).upper()},
                      dest=os.path.join(GAME if g == 'game' else msvcenv.DRIVE_C, p)))
    return r            # good: the accepted versions, SHA-256 -> size


def sha(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''): h.update(b)
    return h.hexdigest()


def state(r):
    if not os.path.isfile(r['dest']): return 'missing'
    return 'ok' if os.path.getsize(r['dest']) in r['good'].values() and sha(r['dest']) in r['good'] else 'wrong'


def plain_iso(image, tmp):
    """an image bsdtar can read: itself, or for a raw image (2352 or 2448 bytes per sector) its 2048-byte data copied out"""
    sync = b'\0' + b'\xff' * 10 + b'\0'
    with open(image, 'rb') as f:
        head = f.read(5000)
        if head[:12] != sync: return image
        size = next((n for n in (2352, 2448) if head[n:n + 12] == sync), None)
        if not size: raise SystemExit('setup: %s: unknown raw sector size' % image)
        at = 24 if head[15] == 2 else 16
        out = os.path.join(tmp, 'plain.iso')
        print('  raw image, %d bytes per sector: copying its data to a temporary ISO' % size)
        f.seek(0)
        with open(out, 'wb') as o:
            for b in iter(lambda: f.read(size * 4096), b''):
                o.write(b''.join(b[k + at:k + at + 2048] for k in range(0, len(b) - size + 1, size)))
    return out


def unpack(image, names, tmp):
    """the image's files with one of these names, in a new folder"""
    d = os.path.join(tmp, 'files'); os.makedirs(d)
    iso = plain_iso(image, tmp)
    q = subprocess.run(['bsdtar', '-tf', iso], capture_output=True)
    if q.returncode: raise SystemExit('setup: bsdtar cannot read %s: %s' % (image, q.stderr.decode(errors='replace').strip()))
    want = [l for l in q.stdout.split(b'\n') if l.rsplit(b'/', 1)[-1].decode('latin-1').upper() in names]
    if want:
        lst = os.path.join(tmp, 'list'); open(lst, 'wb').write(b'\n'.join(want) + b'\n')
        subprocess.run(['bsdtar', '-C', d, '-xf', iso, '-T', lst], check=True)
    return d


def search(folder, names, sizes):
    for dp, _, fs in os.walk(folder):
        for f in fs:
            p = os.path.join(dp, f)
            if f.upper() in names and not os.path.islink(p) and os.path.getsize(p) in sizes: yield p


def install(need, sources, cab):
    """copies the needed files found in the sources into place; cab: also look inside InstallShield's DATA1.CAB"""
    names = {x for r in need for x in r['names']} | ({'DATA1.CAB'} if cab else set())
    sizes = {n for r in need for n in r['good'].values()}
    for s in sources:
        print('source: ' + s)
        if not os.path.exists(s): raise SystemExit('setup: %s does not exist' % s)
        n = 0
        with tempfile.TemporaryDirectory(prefix='setup-') as tmp:
            d = s if os.path.isdir(s) else unpack(s, names, tmp)
            places = [d]
            if cab:
                for dp, _, fs in list(os.walk(d)):
                    for f in fs:
                        if f.upper() != 'DATA1.CAB': continue
                        if not shutil.which('unshield'): raise SystemExit('setup: unshield is needed for DATA1.CAB (BUILDING.md, section 1)')
                        x = os.path.join(tmp, 'cab%d' % len(places)); os.makedirs(x); places.append(x)
                        subprocess.run(['unshield', '-d', x, 'x', os.path.join(dp, f)], check=True, stdout=subprocess.DEVNULL)
            for place in places:
                for p in search(place, names, sizes):
                    h = sha(p)
                    for r in [r for r in need if h in r['good'] and not os.path.exists(r['dest'])]:
                        os.makedirs(os.path.dirname(r['dest']), exist_ok=True)
                        shutil.copyfile(p, r['dest']); n += 1
        print('  %d files installed' % n)


def make_prefix():
    """a new Wine prefix without a display driver, so nothing can open a window; Mono and Gecko are not offered"""
    if os.path.isdir(msvcenv.DRIVE_C): return
    print('making the Wine prefix %s' % msvcenv.PREFIX)
    env = dict(os.environ, WINEDEBUG='-all', **msvcenv.ENV)
    q = subprocess.run(msvcenv.RUN + ['wineboot', '--init'], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                       stdin=subprocess.DEVNULL)
    subprocess.run([os.path.join(msvcenv.wine_home(), 'bin', 'wineserver'), '-w'], env=env)
    if q.returncode or not os.path.isdir(msvcenv.DRIVE_C): raise SystemExit('setup: wineboot failed')


def patch_linker(rs):
    src = next(r for r in rs if r['path'] == 'LINKSP4/BIN/LINK.EXE'); dst = next(r for r in rs if r['path'] == LINKER)
    if state(dst) != 'missing' or state(src) != 'ok': return
    b = bytearray(open(src['dest'], 'rb').read())
    assert b[PATCH_AT:PATCH_AT + 1] == PATCH[0]
    b[PATCH_AT:PATCH_AT + 1] = PATCH[1]
    os.makedirs(os.path.dirname(dst['dest']), exist_ok=True)
    open(dst['dest'], 'wb').write(b); print('made ' + LINKER)


def make_logo(rs):
    """matching/vdlogo.h, which vdexports.cpp includes, from the user's own d3d.vd (only from the exact one)"""
    vd = next(r for r in rs if r['group'] == 'game' and r['path'] == 'd3d.vd')
    if state(vd) != 'ok' or logo_state(vd) == 'ok': return
    open(LOGO, 'w').write(logo_text(vd))
    print('made matching/vdlogo.h')


def logo_state(vd):
    if not os.path.exists(LOGO): return 'missing'
    return 'ok' if state(vd) != 'ok' or open(LOGO).read() == logo_text(vd) else 'wrong'      # without d3d.vd: not checked


def logo_text(vd):
    b = open(vd['dest'], 'rb').read()[LOGO_AT:LOGO_AT + LOGO_SIZE]
    return (("// d3d.vd's logo (GetILogo returns it): 96 x 96 pixels, 32 bits each, 0x100190B4 (g_logo_pixels in vdexports.cpp).\n"
                "// Made by tools/setup.py from the user's own d3d.vd. Don't publish this file.\n")
            + ''.join(','.join('0x%02X' % x for x in b[i:i + 16]) + ',\n' for i in range(0, LOGO_SIZE, 16)))


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--compilers', nargs='+', metavar='SOURCE', default=[]); a.add_argument('--game', nargs='*', metavar='SOURCE')
    a = a.parse_args()
    bad = False
    print('Programs')
    wine = msvcenv.wine_home()
    if wine and not os.access(os.path.join(wine, 'bin', 'wine'), os.X_OK):
        print('  no bin/wine in %s (AR_WINE_HOME)' % wine); wine = None
    for name, where, use in ([('wine', wine and os.path.join(wine, 'bin', 'wine'), True)]
                             + [(n, shutil.which(n), True) for n in ('zsh', 'python3', 'bsdtar')]
                             + [(n, shutil.which(n), False) for n in ('unshield', 'swiftc', 'cmake', 'i686-w64-mingw32-gcc')]):
        why = {'unshield': 'only for --game from a disc', 'swiftc': 'only for the checkpoints'}.get(name, 'only for the C port and the checkpoints')
        print('  %-22s %s' % (name, where or 'MISSING' + ('' if use else ' (%s)' % why))); bad |= use and not where
    if a.compilers and msvcenv.DRIVE_C.startswith(msvcenv.BOTTLE): raise SystemExit('setup: --compilers fills the free Wine prefix; unset MSVC_WINE')
    if a.compilers and not wine: raise SystemExit('setup: install Wine first (BUILDING.md), or set AR_WINE_HOME')

    rs = rows()
    if a.compilers:
        make_prefix(); mine = [r for r in rs if r['group'] == 'compiler']
        install([r for r in mine if r['medium'] != 'made' and state(r) == 'missing'], a.compilers, False)
        patch_linker(mine); os.makedirs(os.path.join(msvcenv.DRIVE_C, 'work'), exist_ok=True)
    if a.game is not None:
        install([r for r in rs if r['group'] == 'game' and state(r) == 'missing'], a.game, True); make_logo(rs)

    for g, title, place, opt in (('compiler', 'Compilers', msvcenv.DRIVE_C, '--compilers'), ('game', 'Game files', GAME, '--game')):
        mine = [r for r in rs if r['group'] == g]; st = [(r, state(r)) for r in mine]
        print('%s in %s' % (title, place)); print('  %d of %d files correct' % (sum(s == 'ok' for _, s in st), len(mine)))
        for w in ('wrong', 'missing'):
            for m in dict.fromkeys(r['medium'] for r, s in st if s == w):
                fs = [r['path'] for r, s in st if s == w and r['medium'] == m]; bad = True
                src = 'made from LINKSP4/BIN/LINK.EXE' if m == 'made' else 'from ' + MEDIA[m]
                print('  %s, %s: %s%s' % (w.upper(), src, ', '.join(fs[:4]), ' and %d more' % (len(fs) - 4) if len(fs) > 4 else ''))
        if any(s == 'missing' for _, s in st): print('  install them with: python3 tools/setup.py %s <disc image or folder>...' % opt)
    logo = logo_state(next(r for r in rs if r['group'] == 'game' and r['path'] == 'd3d.vd'))
    if logo != 'ok': print('  %s: matching/vdlogo.h' % logo.upper() + ' (made from d3d.vd by: python3 tools/setup.py --game)'); bad = True
    if not os.path.isdir(os.path.join(msvcenv.DRIVE_C, 'work')): print('  MISSING: the empty folder %s/work' % msvcenv.DRIVE_C); bad = True
    print('NOT READY' if bad else 'READY: python3 tools/matching/linkbuild.py ar.bin d3d.vd && python3 tools/matching/wholefile.py')
    return bad


if __name__ == '__main__':
    sys.exit(main())
