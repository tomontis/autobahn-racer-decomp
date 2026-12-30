"""wholefile.py: the linked matching build (build/link6/) against the originals, the complete files byte for byte
(2026-12-29, the day both became identical). Prints per program IDENTICAL with the SHA-256, or the number of unequal
bytes per section with the first addresses. The originals must be the known ones (SHA-256 in tools/setup_files.tsv). A program is only compared when it belongs to the current sources:
linkbuild.py's build.json must hold the hashes of matching/'s sources and headers, of the tables and scripts the link
uses, and of the program itself, and it must be the standard build with targets.tsv's options; otherwise STALE or NOT
BUILT, whatever its bytes (AUDIT.md H1: timestamps of the .c and
.cpp files alone had let a broken header pass). Exit code 0 only when both are current and identical.
Build with tools/matching/linkbuild.py first. Runs from any folder."""
import collections, hashlib, json, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
import cmpfn, linkbuild


def stale(m, d, prog):
    """why the program in d is not the current sources' build, or None"""
    try: b = json.load(open(d + 'build.json'))
    except (OSError, ValueError): return 'no build.json (linkbuild.py did not finish)'
    if b['program'] != linkbuild.sha(prog): return 'the program is not the one linkbuild.py wrote'
    if 'how' not in b or b['how']['special']: return 'not the standard build: %s' % ' '.join(b.get('how', {}).get('special', ['old record']))
    opts = {f: v['opts'] for f, v in linkbuild.sources().items() if v['mod'] == m}
    if b['how']['options'] != opts: return 'compiled with other options than targets.tsv has now'
    if b.get('outputs') != linkbuild.outputs(d): return 'its object files or map changed since the link'
    want = {f for f, v in linkbuild.sources().items() if v['mod'] == m} | {h for h in os.listdir('matching') if h.endswith('.h')}
    now = {f: linkbuild.sha('matching/' + f) if os.path.exists('matching/' + f) else None for f in want}
    diff = sorted(f for f in want | set(b['sources']) if now.get(f) != b['sources'].get(f))
    diff += sorted(f for f, h in linkbuild.link_inputs().items() if b['inputs'].get(f) != h)
    return 'changed since the build: %s%s' % (' '.join(diff[:5]), ' ...' if len(diff) > 5 else '') if diff else None


def known(m):
    """the original's SHA-256 as tools/setup_files.tsv has it"""
    for l in open('tools/setup_files.tsv'):
        c = l.rstrip('\n').split('\t')
        if c[:2] == ['game', m]: return c[3]


def main():
    bad = 0
    for m, (name, _) in linkbuild.MODS.items():
        d = 'build/link6/%s/' % m; f = d + name; p = os.path.join(cmpfn.GAME, m)
        if not os.path.exists(f): print(m, 'NOT BUILT:', f, 'is missing'); bad = 1; continue
        why = stale(m, d, f)
        if why: print(m, 'STALE, not compared:', why); bad = 1; continue
        if not os.path.exists(p): print(m, 'NOT COMPARED: the original is missing:', p); bad = 1; continue
        if linkbuild.sha(p) != known(m): print(m, 'NOT COMPARED: the file in', cmpfn.GAME, 'is not the original'); bad = 1; continue
        o, r = open(p, 'rb').read(), open(f, 'rb').read()
        if o == r: print(m, 'IDENTICAL', len(o), 'bytes, SHA-256', hashlib.sha256(o).hexdigest()); continue
        bad = 1; pe = struct.unpack_from('<I', o, 0x3c)[0]; n = struct.unpack_from('<H', o, pe + 6)[0]
        q = pe + 24 + struct.unpack_from('<H', o, pe + 20)[0]; base = struct.unpack_from('<I', o, pe + 52)[0]
        sec = [(o[q + 40*i:q + 40*i + 8].rstrip(b'\0').decode(),) + struct.unpack_from('<IIII', o, q + 40*i + 8) for i in range(n)]
        c = collections.defaultdict(list)
        for i in range(min(len(o), len(r))):
            if o[i] != r[i]:
                s = next((s for s in sec if s[4] <= i < s[4] + s[3]), None)
                c[s[0] if s else 'header'].append(base + s[2] + i - s[4] if s else i)
        print(m, 'DIFFERS: sizes', len(o), len(r)); [print('  ', k, len(v), [hex(a) for a in v[:8]]) for k, v in c.items()]
    return bad


if __name__ == '__main__':
    sys.exit(main())
