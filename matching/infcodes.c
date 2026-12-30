/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's literal/length and distance decoder (infcodes.c; orig
 * 0x459500-0x45A2AF, the messages at 0x4861FC-0x48622F): a resumable state machine over the block's trees, handing
 * long stretches to inflate_fast. Visual C++ 5.0 Professional SP3 /Od, compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * structures are matching/zlib.h, infblock.h, inftrees.h, infcodes.h and infutil.h. */
#include "zlib.h"
#include "infblock.h"
#include "inftrees.h"
#include "infcodes.h"
#include "infutil.h"
#include "inffast.h"

/* simplify the use of the inflate_huft type with some defines */
#define base more.Base
#define next more.Next
#define exop word.what.Exop
#define bits word.what.Bits

/* inflate codes private state, 0x1C bytes */
struct inflate_codes_state {
    /* mode */
    enum {      /* waiting for "i:"=input, "o:"=output, "x:"=nothing */
        START,  /* x: set up for LEN */
        LEN,    /* i: get length/literal/eob next */
        LENEXT, /* i: getting length extra (have base) */
        DIST,   /* i: get distance next */
        DISTEXT, /* i: getting distance extra */
        COPY,   /* o: copying bytes in window, waiting for space */
        LIT,    /* o: got literal, waiting for output space */
        WASH,   /* o: got eob, possibly still output waiting */
        END,    /* x: got eob and all data flushed */
        BADCODE /* x: got error */
    } mode;     /* +0x00 current inflate_codes mode */

    /* mode dependent information */
    uInt len; /* +0x04 */
    union {
        struct {
            inflate_huft *tree; /* +0x08 pointer into tree */
            uInt need;          /* +0x0C bits needed */
        } code;                 /* if LEN or DIST, where in tree */
        uInt lit;               /* +0x08 if LIT, literal */
        struct {
            uInt get;  /* +0x08 bits to get for extra */
            uInt dist; /* +0x0C distance back to copy from */
        } copy;        /* if EXT or COPY, where and how much */
    } sub;             /* submode */

    /* mode independent information */
    Byte lbits;          /* +0x10 ltree bits decoded per branch */
    Byte dbits;          /* +0x11 dtree bits decoder per branch */
    inflate_huft *ltree; /* +0x14 literal/length/eob tree */
    inflate_huft *dtree; /* +0x18 distance tree */
};

/* orig 0x459500 */
inflate_codes_statef *inflate_codes_new(uInt bl, uInt bd, inflate_huft *tl, inflate_huft *td, z_streamp z)
{
    inflate_codes_statef *c;

    if ((c = (inflate_codes_statef *)ZALLOC(z, 1, sizeof(struct inflate_codes_state))) != Z_NULL) {
        c->mode = START;
        c->lbits = (Byte)bl;
        c->dbits = (Byte)bd;
        c->ltree = tl;
        c->dtree = td;
    }
    return c;
}

/* orig 0x459555. The library's own bug, kept (inflate_fast has it too): a distance that reaches back before the start
 * of the output isn't refused. With inflateInit's 32K window the copy stays inside the window; with a smaller one
 * (inflateInit2) damaged data can read in front of it */
int inflate_codes(inflate_blocks_statef *s, z_streamp z, int r)
{
    uInt j;                                        /* temporary storage */
    inflate_huft *t;                               /* temporary pointer */
    uInt e;                                        /* extra bits or operation */
    uLong b;                                       /* bit buffer */
    uInt k;                                        /* bits in bit buffer */
    Bytef *p;                                      /* input data pointer */
    uInt n;                                        /* bytes available there */
    Bytef *q;                                      /* output window write pointer */
    uInt m;                                        /* bytes to end of window or read pointer */
    Bytef *f;                                      /* pointer to copy strings from */
    inflate_codes_statef *c = s->sub.decode.codes; /* codes state */

    /* copy input/output information to locals (UPDATE macro restores) */
    LOAD

    /* process input and output based on current state */
    while (1)
        switch (c->mode) { /* waiting for "i:"=input, "o:"=output, "x:"=nothing */
        case START:        /* x: set up for LEN */
            if (m >= 258 && n >= 10) {
                UPDATE
                r = inflate_fast(c->lbits, c->dbits, c->ltree, c->dtree, s, z);
                LOAD
                if (r != Z_OK) {
                    c->mode = r == Z_STREAM_END ? WASH : BADCODE;
                    break;
                }
            }
            c->sub.code.need = c->lbits;
            c->sub.code.tree = c->ltree;
            c->mode = LEN;
        case LEN: /* i: get length/literal/eob next */
            j = c->sub.code.need;
            NEEDBITS(j)
            t = c->sub.code.tree + ((uInt)b & inflate_mask[j]);
            DUMPBITS(t->bits)
            e = (uInt)(t->exop);
            if (e == 0) /* literal */
            {
                c->sub.lit = t->base;
                c->mode = LIT;
                break;
            }
            if (e & 16) /* length */
            {
                c->sub.copy.get = e & 15;
                c->len = t->base;
                c->mode = LENEXT;
                break;
            }
            if ((e & 64) == 0) /* next table */
            {
                c->sub.code.need = e;
                c->sub.code.tree = t->next;
                break;
            }
            if (e & 32) /* end of block */
            {
                c->mode = WASH;
                break;
            }
            c->mode = BADCODE; /* invalid code */
            z->msg = (char *)"invalid literal/length code";
            r = Z_DATA_ERROR;
            LEAVE
        case LENEXT: /* i: getting length extra (have base) */
            j = c->sub.copy.get;
            NEEDBITS(j)
            c->len += (uInt)b & inflate_mask[j];
            DUMPBITS(j)
            c->sub.code.need = c->dbits;
            c->sub.code.tree = c->dtree;
            c->mode = DIST;
        case DIST: /* i: get distance next */
            j = c->sub.code.need;
            NEEDBITS(j)
            t = c->sub.code.tree + ((uInt)b & inflate_mask[j]);
            DUMPBITS(t->bits)
            e = (uInt)(t->exop);
            if (e & 16) /* distance */
            {
                c->sub.copy.get = e & 15;
                c->sub.copy.dist = t->base;
                c->mode = DISTEXT;
                break;
            }
            if ((e & 64) == 0) /* next table */
            {
                c->sub.code.need = e;
                c->sub.code.tree = t->next;
                break;
            }
            c->mode = BADCODE; /* invalid code */
            z->msg = (char *)"invalid distance code";
            r = Z_DATA_ERROR;
            LEAVE
        case DISTEXT: /* i: getting distance extra */
            j = c->sub.copy.get;
            NEEDBITS(j)
            c->sub.copy.dist += (uInt)b & inflate_mask[j];
            DUMPBITS(j)
            c->mode = COPY;
        case COPY: /* o: copying bytes in window, waiting for space */
            f = (uInt)(q - s->window) < c->sub.copy.dist ? s->end - (c->sub.copy.dist - (q - s->window))
                                                          : q - c->sub.copy.dist;
            while (c->len) {
                NEEDOUT
                OUTBYTE(*f++)
                if (f == s->end)
                    f = s->window;
                c->len--;
            }
            c->mode = START;
            break;
        case LIT: /* o: got literal, waiting for output space */
            NEEDOUT
            OUTBYTE(c->sub.lit)
            c->mode = START;
            break;
        case WASH: /* o: got eob, possibly more output */
            FLUSH
            if (s->read != s->write)
                LEAVE
            c->mode = END;
        case END:
            r = Z_STREAM_END;
            LEAVE
        case BADCODE: /* x: got error */
            r = Z_DATA_ERROR;
            LEAVE
        default:
            r = Z_STREAM_ERROR;
            LEAVE
        }
}

/* orig 0x45A296 */
void inflate_codes_free(inflate_codes_statef *c, z_streamp z)
{
    ZFREE(z, c);
}
