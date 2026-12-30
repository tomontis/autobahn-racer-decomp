"""gendata.py [-w] <file in matching/> <name> [count]: writes a definition with an initialiser for a global the matching
sources only declare (for the link, tools/matching/linkbuild.py), its values read from the original's bytes.
The type comes from the file's declaration of the name (extern T name[..][..];), struct types from the file's own
struct declarations; the address from analysis/link6_undefined.tsv (or the declaration's "// 0x..." comment).
An empty first dimension takes [count], else as many elements as fit before the next known symbol.
Fields print as: char arrays as string literals when the bytes are a string followed by zeros (else bytes),
int as decimal, unsigned as hex, float as the shortest decimal that reads back as the same bits, a pointer
as 0 or the name at its address in matching/symbols.tsv (a string's text when it points at one). Trailing
zero elements and fields are left out (C fills them with zeros). Prints the definition; check the compiled
object with tools/matching/cmpdata.py. -w replaces the declaration in the file with the definition."""
import os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmpfn

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
BASIC = {'char': ('c', 1), 'unsigned char': ('u', 1), 'signed char': ('c', 1), 'short': ('i', 2),
         'unsigned short': ('u', 2), 'int': ('i', 4), 'long': ('i', 4), 'unsigned': ('u', 4),
         'unsigned int': ('u', 4), 'unsigned long': ('u', 4), 'DWORD': ('u', 4), 'float': ('f', 4),
         'double': ('d', 8), 'BOOL': ('i', 4), '__int64': ('i', 8), 'unsigned __int64': ('u', 8), 'LONG': ('i', 4),
         'HWND': ('p', 4), 'HMODULE': ('p', 4), 'HINSTANCE': ('p', 4), 'HANDLE': ('p', 4), 'HDC': ('p', 4)}


def strip(src):
    return re.sub(r'//[^\n]*|/\*.*?\*/', '', src, flags=re.S)


def dims(s):
    return [eval(x) if x.strip() else None for x in re.findall(r'\[([^\]]*)\]', s)]


class Types:
    def __init__(self, src):
        self.src = strip(src)
        self.cache = {'Vec3': [('x', 'float', [], 0), ('y', 'float', [], 0), ('z', 'float', [], 0)],
                      'Vec2': [('x', 'float', [], 0), ('y', 'float', [], 0)],
                      # the DirectX SDK's (d3dtypes.h)
                      'D3DTLVERTEX': [(n, 'float', [], 0) for n in ('sx', 'sy', 'sz', 'rhw')] +
                                     [(n, 'unsigned', [], 0) for n in ('color', 'specular')] +
                                     [(n, 'float', [], 0) for n in ('tu', 'tv')]}

    def is_ptr(self, t):
        # a function pointer typedef (typedef void (*BlendRow)(...)), or a Windows handle
        return BASIC.get(t, ('',))[0] == 'p' or bool(re.search(r'typedef[^;]*\(\s*\*\s*%s\s*\)' % re.escape(t), self.src))

    def fields(self, t):
        if t in self.cache: return self.cache[t]
        m = re.search(r'\b(?:struct|class)\s+%s\s*(?::[^{]*)?\{' % re.escape(t), self.src)
        if not m: raise ValueError('no declaration of struct %s in the file' % t)
        depth, i = 1, m.end()
        while depth:
            depth += {'{': 1, '}': -1}.get(self.src[i], 0); i += 1
        body = self.src[m.end():i - 1]
        while True:                                          # member function bodies
            b2 = re.sub(r'\{[^{}]*\}', ';', body)
            if b2 == body: break
            body = b2
        out = []
        for st in body.split(';'):
            st = ' '.join(st.split())
            if not st or '(' in st or st.startswith(('public', 'private', 'typedef', 'enum', 'static')):
                st = re.sub(r'^(public|private|protected)\s*:\s*', '', st)
                if not st or '(' in st or st.startswith(('typedef', 'enum', 'static')): continue
            m2 = re.match(r'((?:const\s+|unsigned\s+|signed\s+|struct\s+)*\w+)\s+(.*)$', st)
            if not m2: continue
            base, decls = m2.group(1).replace('struct ', '').replace('const ', '').strip(), m2.group(2)
            for d in decls.split(','):
                d = d.strip()
                ptr = d.count('*')
                m3 = re.match(r'[*&\s]*(\w+)\s*((?:\[[^\]]*\]\s*)*)$', d)
                if not m3: raise ValueError('cannot read the field %r of %s' % (st, t))
                name = m3.group(1)
                out.append((name, base, dims(d), ptr))
        self.cache[t] = out
        return out

    def size(self, base, ptr):
        if ptr or self.is_ptr(base): return 4, 4
        if base in BASIC: return BASIC[base][1], BASIC[base][1]
        size, align = 0, 1
        for name, b, ds, p in self.fields(base):
            s, a = self.size(b, p)
            n = 1
            for x in ds: n *= x
            size = (size + a - 1) // a * a + s * n
            align = max(align, a)
        return (size + align - 1) // align * align, align


def fmt_float(b, double=False):
    v = struct.unpack('<d' if double else '<f', b)[0]
    for p in range(1, 18):
        s = '%.*g' % (p, v)
        if struct.pack('<d' if double else '<f', float(s)) == b: break
    if 'e' in s and 1e-4 <= abs(v) < 1e9:                 # 1e+01 reads better as 10.0
        for d in range(0, 18):
            t = '%.*f' % (d, v)
            if struct.pack('<d' if double else '<f', float(t)) == b: s = t; break
    if 'e' not in s and '.' not in s and 'n' not in s: s += '.0'
    return s + ('' if double else 'f')


def cstr(b):
    out, hexesc = '', False
    for c in b:
        if c in (0x22, 0x5c): e = '\\' + chr(c)
        elif 0x20 <= c < 0x7f: e = chr(c)
        elif c in (9, 10, 13): e = {9: '\\t', 10: '\\n', 13: '\\r'}[c]
        else: e = '\\x%02x' % c
        if hexesc and e[0] in '0123456789abcdefABCDEF': out += '" "'     # a hex escape would take this digit
        out += e
        hexesc = e.startswith('\\x')
    return '"%s"' % out


class Gen:
    def __init__(self, types, module):
        self.t, self.module = types, module
        self.syms = {}
        for name, a in cmpfn.load_symbols(None, module).items(): self.syms.setdefault(a, name)

    def ptr(self, b):
        v = struct.unpack('<I', b)[0]
        if v == 0: return '0'
        s = self.syms.get(v)
        if s:   # the source name: ?Name@@... -> Name, ?Name@Class@@... -> Class::Name, _Name (C) -> Name
            m = re.match(r'\?(\w+)@(\w+)@@', s) or re.match(r'\?(\w+)@@', s)
            n = (m.group(2) + '::' + m.group(1) if m.lastindex == 2 else m.group(1)) if m else s.lstrip('_')
            return n if re.search(r'@@[YQ]', s) or not s.startswith('?') and not s.startswith('_g') else '&' + n
        raw = cmpfn.read_va(self.module, v, 256)
        if raw and 0 in raw and all(0x20 <= c < 0x7f or c in (9, 10, 13) for c in raw[:raw.index(0)]) and raw.index(0):
            return cstr(raw[:raw.index(0)])
        return '(void *)0x%X /* unknown */' % v

    def value(self, b, base, ds, ptr):
        """Text for an object of type base (with array dims ds, ptr levels) from bytes b; None if all zero."""
        if not any(b): return None
        if ds:
            n, rest = ds[0], ds[1:]
            es = len(b) // n
            if not rest and not ptr and base in ('char', 'unsigned char'):
                z = b.find(b'\0')
                if z > 0 and not any(b[z:]) and base == 'char': return cstr(b[:z])
                k = len(b.rstrip(b'\0'))
                return '{' + ', '.join(str(c) if base == 'unsigned char' else '%d' % (c - 256 if c > 127 else c) for c in b[:k]) + '}'
            items = [self.value(b[i * es:(i + 1) * es], base, rest, ptr) for i in range(n)]
            while items and items[-1] is None: items.pop()
            return '{' + ', '.join(x if x is not None else ('0' if not rest and (ptr or base in BASIC) else '{0}') for x in items) + '}'
        if ptr or self.t.is_ptr(base): return self.ptr(b)
        if base in BASIC:
            k, s = BASIC[base]
            if k == 'f': return fmt_float(b)
            if k == 'd': return fmt_float(b, True)
            v = int.from_bytes(b, 'little', signed=(k in 'ic'))
            t = '0x%X' % v if k == 'u' and v > 9 else str(v)
            return t + ('ui64' if k == 'u' else 'i64') if s == 8 else t
        out, off = [], 0
        for name, fb, fds, fp in self.t.fields(base):
            s, a = self.t.size(fb, fp)
            n = 1
            for x in fds: n *= x
            off = (off + a - 1) // a * a
            out.append(self.value(b[off:off + s * n], fb, fds, fp))
            off += s * n
        while out and out[-1] is None: out.pop()
        return '{' + ', '.join(x if x is not None else '0' for x in out) + '}'


def section(module, addr):
    """'.rdata', '.data' (initialised) or '.bss' (past the last initialised byte of .data) for an address."""
    d = open(os.path.join(cmpfn.GAME, module), 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec, optsz = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 52)[0]
    for k in range(nsec):
        o = pe + 24 + optsz + 40 * k
        name = d[o:o + 8].rstrip(b'\0').decode()
        vsize, va, rawsize, raw = struct.unpack_from('<IIII', d, o + 8)
        if base + va <= addr < base + va + vsize:
            if name == '.data' and addr >= base + va + len(d[raw:raw + rawsize].rstrip(b'\0')): return '.bss'
            return name


def make(f, name, count=None):
    """(span of the declaration in the file's text, the definition, address, size) for name's extern declaration in
    matching/f.
    The definition keeps the declaration's type; .rdata data gets "extern const" (a const object at namespace
    scope is otherwise internal), .data loses a const, .bss data has no initialiser."""
    src = open(os.path.join(ROOT, 'matching', f), encoding='latin-1').read()
    m = re.search(r'^extern\s+((?:const\s+|unsigned\s+|struct\s+|::)*\w+(?:\s+__int64)?)\s*(\**)\s*(?:const\s+)?\b%s\b((?:\[[^\]]*\])*)\s*;([^\n]*)' % re.escape(name), src, re.M)
    if not m: raise ValueError('no extern declaration of %s in %s' % (name, f))
    base, ptr, ds, comment = m.group(1).replace('struct ', '').replace('::', ''), len(m.group(2)), dims(m.group(3)), m.group(4)
    pointee = 'const ' if ptr and 'const' in base else ''      # const char *: the pointer itself is not const
    base = base.replace('const ', '').strip()
    addr, size, module = None, None, 'd3d.vd' if f.startswith('vd') else 'ar.bin'
    for l in open(os.path.join(ROOT, 'analysis', 'link6_undefined.tsv')):
        c = l.rstrip('\n').split('\t')
        if l.startswith('#') or len(c) < 5 or not c[1]: continue
        if re.match(r'(\?%s@@|_%s$)' % (re.escape(name), re.escape(name)), c[4]):
            addr, size, module = int(c[1], 16), int(c[2]), c[0]
    if addr is None:
        a = re.search(r'0x([0-9A-Fa-f]{6,8})', comment)
        if not a: raise ValueError('no address for %s' % name)
        addr = int(a.group(1), 16)
    types = Types(src)
    es, _ = types.size(base, ptr)
    for x in ds[1:]: es *= x
    if ds == [None] and not ptr and base == 'char' and not count:
        # char name[] = "...": the string's own length (string literals of the file follow it)
        raw = cmpfn.read_va(module, addr, size or 4096)
        if 0 in raw: ds[0] = raw.index(0) + 1
    if ds and ds[0] is None:
        ds[0] = count or (size // es if size else 1)
    n = 1
    for x in ds: n *= x
    total = types.size(base, ptr)[0] * n
    sec = section(module, addr)
    decl = '%s%s%s %s%s%s' % ('extern const ' if sec == '.rdata' else '', pointee, base, '*' * ptr, name, ''.join('[%d]' % x for x in ds))
    v = None if sec == '.bss' else Gen(types, module).value(cmpfn.read_va(module, addr, total), base, ds, ptr)
    if v is None: return m.span(), '%s;%s' % (decl, comment), addr, total
    if ds and v.startswith('{') and len(v) > 100:
        # one element a line
        items, depth, cur = [], 0, ''
        instr, esc = False, False
        for ch in v[1:-1]:
            if instr:
                instr = esc or ch != '"'
                esc = not esc and ch == '\\'
            elif ch == '"': instr = True
            elif ch == ',' and depth == 0: items.append(cur.strip()); cur = ''; continue
            else: depth += {'{': 1, '}': -1}.get(ch, 0)
            cur += ch
        items.append(cur.strip())
        if all(x[0] not in '{"' for x in items):
            lines, cur = [], ''                              # numbers: as many a line as fit in 100 columns
            for x in items:
                if len(cur) + len(x) + 2 > 96: lines.append(cur.rstrip()); cur = ''
                cur += x + ', '
            items = lines + [cur.rstrip()[:-1]] if cur else lines
            return m.span(), '%s = {%s\n%s};' % (decl, comment, ''.join('    %s\n' % x for x in items)), addr, total
        return m.span(), '%s = {%s\n%s};' % (decl, comment, ''.join('    %s,\n' % x for x in items)), addr, total
    return m.span(), '%s = %s;%s' % (decl, v, comment), addr, total


def main():
    write = '-w' in sys.argv
    args = [a for a in sys.argv[1:] if a != '-w']
    if len(args) < 2: sys.exit(__doc__)
    f, name = args[0], args[1]
    span, text, _, _ = make(f, name, int(args[2], 0) if len(args) > 2 else None)
    if write:
        path = os.path.join(ROOT, 'matching', f)
        src = open(path, encoding='latin-1').read()
        open(path, 'w', encoding='latin-1').write(src[:span[0]] + text + src[span[1]:])
    print(text)


if __name__ == '__main__':
    main()
