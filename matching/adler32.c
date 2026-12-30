/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's Adler-32 (adler32.c; orig 0x44FA60-0x44FCDF): the two sums kept
 * below 65521, reduced every 5552 bytes (the most that can't overflow 32 bits), 16 bytes at a time in the inner
 * loop. Visual C++ 5.0 Professional SP3 /Od, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure
 * and many of its comments follow the library's own (NOTICES.md); the structures are matching/zlib.h. */
#include "zlib.h"

#define BASE 65521L /* largest prime smaller than 65536 */
#define NMAX 5552

#define DO1(buf, i)  \
    {                \
        s1 += buf[i]; \
        s2 += s1;    \
    }
#define DO2(buf, i) \
    DO1(buf, i);    \
    DO1(buf, i + 1);
#define DO4(buf, i) \
    DO2(buf, i);    \
    DO2(buf, i + 2);
#define DO8(buf, i) \
    DO4(buf, i);    \
    DO4(buf, i + 4);
#define DO16(buf) \
    DO8(buf, 0);  \
    DO8(buf, 8);

/* orig 0x44FA60: 1 for no buffer */
uLong adler32(uLong adler, const Bytef *buf, uInt len)
{
    unsigned long s1 = adler & 0xffff;
    unsigned long s2 = (adler >> 16) & 0xffff;
    int k;

    if (buf == Z_NULL)
        return 1L;

    while (len > 0) {
        k = len < NMAX ? len : NMAX;
        len -= k;
        while (k >= 16) {
            DO16(buf);
            buf += 16;
            k -= 16;
        }
        if (k != 0)
            do {
                s1 += *buf++;
                s2 += s1;
            } while (--k);
        s1 %= BASE;
        s2 %= BASE;
    }
    return (s2 << 16) | s1;
}
