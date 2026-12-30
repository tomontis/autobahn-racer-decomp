/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's fast decoding loop (inffast.c; orig 0x45AAF0-0x45B10B, the
 * messages at 0x486274-0x4862A7): literals and matches without per-code input or output checks, run while 258 window
 * bytes and 10 input bytes are free. Visual C++ 5.0 Professional SP3 /Od, compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * structures are matching/zlib.h, infblock.h, inftrees.h, infcodes.h and infutil.h. */
#include "zlib.h"
#include "infblock.h"
#include "inftrees.h"
#include "infcodes.h"
#include "infutil.h"
#include "inffast.h"

struct inflate_codes_state {
    int dummy;
};

/* simplify the use of the inflate_huft type with some defines */
#define base more.Base
#define next more.Next
#define exop word.what.Exop
#define bits word.what.Bits

/* macros for bit input with no checking and for returning unused bytes. The original's bug, kept: UNGRAB doesn't check
 * that the returned bytes came from this input buffer; bits left from the one before can take p in front of it. ar.dat's
 * members are unpacked from one buffer, so there it can't happen */
#define GRABBITS(j)                          \
    {                                        \
        while (k < (j)) {                    \
            b |= ((uLong)NEXTBYTE) << k;     \
            k += 8;                          \
        }                                    \
    }
#define UNGRAB               \
    {                        \
        n += (c = k >> 3);   \
        p -= c;              \
        k &= 7;              \
    }

/* orig 0x45AAF0: called with m >= 258 and n >= 10. A distance beyond the output so far isn't refused, see
 * inflate_codes */
int inflate_fast(uInt bl, uInt bd, inflate_huft *tl, inflate_huft *td, inflate_blocks_statef *s, z_streamp z)
{
    inflate_huft *t; /* temporary pointer */
    uInt e;          /* extra bits or operation */
    uLong b;         /* bit buffer */
    uInt k;          /* bits in bit buffer */
    Bytef *p;        /* input data pointer */
    uInt n;          /* bytes available there */
    Bytef *q;        /* output window write pointer */
    uInt m;          /* bytes to end of window or read pointer */
    uInt ml;         /* mask for literal/length tree */
    uInt md;         /* mask for distance tree */
    uInt c;          /* bytes to copy */
    uInt d;          /* distance back to copy from */
    Bytef *r;        /* copy source pointer */

    /* load input, output, bit values */
    LOAD

    /* initialize masks */
    ml = inflate_mask[bl];
    md = inflate_mask[bd];

    /* do until not enough input or output space for fast loop */
    do { /* assume called with m >= 258 && n >= 10 */
        /* get literal/length code */
        GRABBITS(20) /* max bits for literal/length code */
        if ((e = (t = tl + ((uInt)b & ml))->exop) == 0) {
            DUMPBITS(t->bits)
            *q++ = (Byte)t->base;
            m--;
            continue;
        }
        do {
            DUMPBITS(t->bits)
            if (e & 16) {
                /* get extra bits for length */
                e &= 15;
                c = t->base + ((uInt)b & inflate_mask[e]);
                DUMPBITS(e)

                /* decode distance base of block to copy */
                GRABBITS(15); /* max bits for distance code */
                e = (t = td + ((uInt)b & md))->exop;
                do {
                    DUMPBITS(t->bits)
                    if (e & 16) {
                        /* get extra bits to add to distance base */
                        e &= 15;
                        GRABBITS(e) /* get extra bits (up to 13) */
                        d = t->base + ((uInt)b & inflate_mask[e]);
                        DUMPBITS(e)

                        /* do the copy */
                        m -= c;
                        if ((uInt)(q - s->window) >= d) /* offset before dest */
                        {                               /*  just copy */
                            r = q - d;
                            *q++ = *r++;
                            c--; /* minimum count is three, */
                            *q++ = *r++;
                            c--; /*  so unroll loop a little */
                        } else   /* else offset after destination */
                        {
                            e = d - (q - s->window); /* bytes from offset to end */
                            r = s->end - e;          /* pointer to offset */
                            if (c > e)               /* if source crosses, */
                            {
                                c -= e; /* copy to end of window */
                                do {
                                    *q++ = *r++;
                                } while (--e);
                                r = s->window; /* copy rest from start of window */
                            }
                        }
                        do { /* copy all or what's left */
                            *q++ = *r++;
                        } while (--c);
                        break;
                    } else if ((e & 64) == 0)
                        e = (t = t->next + ((uInt)b & inflate_mask[e]))->exop;
                    else {
                        z->msg = (char *)"invalid distance code";
                        UNGRAB
                        UPDATE
                        return Z_DATA_ERROR;
                    }
                } while (1);
                break;
            }
            if ((e & 64) == 0) {
                if ((e = (t = t->next + ((uInt)b & inflate_mask[e]))->exop) == 0) {
                    DUMPBITS(t->bits)
                    *q++ = (Byte)t->base;
                    m--;
                    break;
                }
            } else if (e & 32) {
                UNGRAB
                UPDATE
                return Z_STREAM_END;
            } else {
                z->msg = (char *)"invalid literal/length code";
                UNGRAB
                UPDATE
                return Z_DATA_ERROR;
            }
        } while (1);
    } while (m >= 258 && n >= 10);

    /* not enough input or output: restore pointers and return */
    UNGRAB
    UPDATE
    return Z_OK;
}
