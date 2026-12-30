// Matching decompilation: d3d.vd's string and inverse square root table, the object at orig 0x100154F0-0x100156A9 (one
// file: the engine library's pull order puts the table right after the strings, and nothing earlier refers to it): two
// global objects with empty constructors and destructors, the String class (a new'd copy of a text), and a static
// object whose constructor fills the table. Visual C++ 6.0 SP4 /O2 /G6, compared with d3d.vd by
// tools/matching/cmpfn.py.
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <iostream.h>
#include "string3dge.h"

// Objects nothing refers to, with empty inline constructors and destructors
struct Unknown100154F0 {
    Unknown100154F0() {}
    ~Unknown100154F0() {}
};
Unknown100154F0 g_unused_100154F0;      // initialiser orig 0x100154F0 (.bss name: bucket 245, before the table)
struct Unknown10015530 {
    Unknown10015530() {}
    ~Unknown10015530() {}
};
Unknown10015530 g_unused_10015530;      // initialiser orig 0x10015530 (.bss name: bucket 184, first)


// orig 0x10015570: no text
String::String() { str = 0; }

// orig 0x10015580
String::~String() { delete str; }

// orig 0x10015590: a new copy of t (the old text freed)
void String::operator=(const char *t)
{
    delete str;
    str = new char[strlen(t) + 1];
    strcpy(str, t);
}

// orig 0x100155E0: a new copy of o's text (the old text leaks; the text read once)
void String::operator=(const String &o)
{
    const char *t = o.str;
    str = new char[strlen(t) + 1];
    strcpy(str, t);
}

// Not in d3d.vd (dropped): e.g. "3DGE: File '%s' not found": the message on cout, then exit(1) (ar.bin's Fatal3DGE,
// 0x45B250, in the same place in its file). Its references pulled the runtime's vsprintf and formatter (output.obj's
// data stays: its lookup table and "(null)" strings, 0x10017CB0-0x10017D03, and their pointers at 0x100274D0) and
// the old iostream's endl and flush, in the engine library's pass
void Fatal3DGE(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    cout << buf << endl << flush;
    exit(1);
}

// Not in d3d.vd (dropped): a number written to cout. The original's Rich header counts one more libci and one more LIBC
// member than the rest of this link pulls; an int inserter (libci ostrint.obj, which calls sprintf) is exactly that
// pair (unsigned, short, unsigned long and pointer inserters pull the same two). Where the original had it is not
// known; its code and the runtime's are dropped, so only the counts and LINK's .reloc reserve see it.
void UnusedNumberOut(int n)
{
    cout << n;
}

// The inverse square root table. Entry i is for the float with bits 0x3F000000 | i << 11 (0.5 up to 2): the bits of
// 1/sqrt of it, cut to the top 12 mantissa bits (rounded up from three quarters), without the sign and exponent; entry
// 0x1000 (1.0, whose result has none) becomes 0x7FF800
unsigned g_rsqrt_table[0x2000];         // 0x1002C65C

struct RsqrtTable {
    RsqrtTable();
};

RsqrtTable g_make_rsqrt;                // 0x1003465C (initialiser orig 0x10015630; .bss name: bucket 788, after the
                                        // table, as ar.bin's g_make_isqrt)

// orig 0x10015650
// (the float and its bits through unions; the index set before the table pointer: the other way round VC6 swaps them)
RsqrtTable::RsqrtTable()
{
    union { unsigned u; float f; } a, b;
    int i = 0;
    unsigned *t = g_rsqrt_table;
    for (; i < 0x2000; i++) {
        a.u = (i | 0x7E000) << 11;
        b.f = (float)(1.0 / sqrt(a.f));
        *t++ = (b.u + 0x200) & 0x7FF800;
    }
    g_rsqrt_table[0x1000] = 0x7FF800;
}
