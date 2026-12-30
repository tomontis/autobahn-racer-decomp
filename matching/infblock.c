/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's block layer (infblock.c; orig 0x453500-0x454AD4, the code length
 * order and the messages at 0x485E78-0x485F37): block headers, stored blocks and the dynamic blocks' code length
 * trees, with the compressed data handed to inflate_codes. Visual C++ 5.0 Professional SP3 /Od, compared with ar.bin
 * by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md);
 * the structures are matching/zlib.h, infblock.h, inftrees.h, infcodes.h and infutil.h. */
#include "zlib.h"
#include "infblock.h"
#include "inftrees.h"
#include "infcodes.h"
#include "infutil.h"

struct inflate_codes_state {
    int dummy;
};

/* orig 0x485E78: the order of the bit length code lengths */
static uInt border[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

/* orig 0x453500: back to TYPE, freeing the block's tables; *c gets the check value */
void inflate_blocks_reset(inflate_blocks_statef *s, z_streamp z, uLongf *c)
{
    if (s->checkfn != Z_NULL)
        *c = s->check;
    if (s->mode == BTREE || s->mode == DTREE)
        ZFREE(z, s->sub.trees.blens);
    if (s->mode == CODES) {
        inflate_codes_free(s->sub.decode.codes, z);
        inflate_trees_free(s->sub.decode.td, z);
        inflate_trees_free(s->sub.decode.tl, z);
    }
    s->mode = TYPE;
    s->bitk = 0;
    s->bitb = 0;
    s->read = s->write = s->window;
    if (s->checkfn != Z_NULL)
        z->adler = s->check = (*s->checkfn)(0L, Z_NULL, 0);
}

/* orig 0x4535E0: w is the window size */
inflate_blocks_statef *inflate_blocks_new(z_streamp z, check_func c, uInt w)
{
    inflate_blocks_statef *s;

    if ((s = (inflate_blocks_statef *)ZALLOC(z, 1, sizeof(struct inflate_blocks_state))) == Z_NULL)
        return s;
    if ((s->window = (Bytef *)ZALLOC(z, 1, w)) == Z_NULL) {
        ZFREE(z, s);
        return Z_NULL;
    }
    s->end = s->window + w;
    s->checkfn = c;
    s->mode = TYPE;
    inflate_blocks_reset(s, z, &s->check);
    return s;
}

/* orig 0x453682. Original bug, kept: bad data in the dynamic tables leaves blens allocated, a bad repeat the tree of bit
 * lengths (tb) too, as does a reset while the lengths are read */
int inflate_blocks(inflate_blocks_statef *s, z_streamp z, int r)
{
    uInt t;   /* temporary storage */
    uLong b;  /* bit buffer */
    uInt k;   /* bits in bit buffer */
    Bytef *p; /* input data pointer */
    uInt n;   /* bytes available there */
    Bytef *q; /* output window write pointer */
    uInt m;   /* bytes to end of window or read pointer */

    /* copy input/output information to locals (UPDATE macro restores) */
    LOAD

    /* process input based on current state */
    while (1)
        switch (s->mode) {
        case TYPE:
            NEEDBITS(3)
            t = (uInt)b & 7;
            s->last = t & 1;
            switch (t >> 1) {
            case 0: /* stored */
                DUMPBITS(3)
                t = k & 7; /* go to byte boundary */
                DUMPBITS(t)
                s->mode = LENS; /* get length of stored block */
                break;
            case 1: /* fixed */
            {
                uInt bl, bd;
                inflate_huft *tl, *td;

                inflate_trees_fixed(&bl, &bd, &tl, &td);
                s->sub.decode.codes = inflate_codes_new(bl, bd, tl, td, z);
                if (s->sub.decode.codes == Z_NULL) {
                    r = Z_MEM_ERROR;
                    LEAVE
                }
                s->sub.decode.tl = Z_NULL; /* don't try to free these */
                s->sub.decode.td = Z_NULL;
            }
                DUMPBITS(3)
                s->mode = CODES;
                break;
            case 2: /* dynamic */
                DUMPBITS(3)
                s->mode = TABLE;
                break;
            case 3: /* illegal */
                DUMPBITS(3)
                s->mode = BAD;
                z->msg = (char *)"invalid block type";
                r = Z_DATA_ERROR;
                LEAVE
            }
            break;
        case LENS:
            NEEDBITS(32)
            if ((((~b) >> 16) & 0xffff) != (b & 0xffff)) {
                s->mode = BAD;
                z->msg = (char *)"invalid stored block lengths";
                r = Z_DATA_ERROR;
                LEAVE
            }
            s->sub.left = (uInt)b & 0xffff;
            b = k = 0; /* dump bits */
            s->mode = s->sub.left ? STORED : (s->last ? DRY : TYPE);
            break;
        case STORED:
            if (n == 0)
                LEAVE
            NEEDOUT
            t = s->sub.left;
            if (t > n)
                t = n;
            if (t > m)
                t = m;
            zmemcpy(q, p, t);
            p += t;
            n -= t;
            q += t;
            m -= t;
            if ((s->sub.left -= t) != 0)
                break;
            s->mode = s->last ? DRY : TYPE;
            break;
        case TABLE:
            NEEDBITS(14)
            s->sub.trees.table = t = (uInt)b & 0x3fff;
            if ((t & 0x1f) > 29 || ((t >> 5) & 0x1f) > 29) {
                s->mode = BAD;
                z->msg = (char *)"too many length or distance symbols";
                r = Z_DATA_ERROR;
                LEAVE
            }
            t = 258 + (t & 0x1f) + ((t >> 5) & 0x1f);
            if (t < 19)
                t = 19;
            if ((s->sub.trees.blens = (uIntf *)ZALLOC(z, t, sizeof(uInt))) == Z_NULL) {
                r = Z_MEM_ERROR;
                LEAVE
            }
            DUMPBITS(14)
            s->sub.trees.index = 0;
            s->mode = BTREE;
        case BTREE:
            while (s->sub.trees.index < 4 + (s->sub.trees.table >> 10)) {
                NEEDBITS(3)
                s->sub.trees.blens[border[s->sub.trees.index++]] = (uInt)b & 7;
                DUMPBITS(3)
            }
            while (s->sub.trees.index < 19)
                s->sub.trees.blens[border[s->sub.trees.index++]] = 0;
            s->sub.trees.bb = 7;
            t = inflate_trees_bits(s->sub.trees.blens, &s->sub.trees.bb, &s->sub.trees.tb, z);
            if (t != Z_OK) {
                r = t;
                if (r == Z_DATA_ERROR)
                    s->mode = BAD;
                LEAVE
            }
            s->sub.trees.index = 0;
            s->mode = DTREE;
        case DTREE:
            while (t = s->sub.trees.table, s->sub.trees.index < 258 + (t & 0x1f) + ((t >> 5) & 0x1f)) {
                inflate_huft *h;
                uInt i, j, c;

                t = s->sub.trees.bb;
                NEEDBITS(t)
                h = s->sub.trees.tb + ((uInt)b & inflate_mask[t]);
                t = h->word.what.Bits;
                c = h->more.Base;
                if (c < 16) {
                    DUMPBITS(t)
                    s->sub.trees.blens[s->sub.trees.index++] = c;
                } else /* c == 16..18 */
                {
                    i = c == 18 ? 7 : c - 14;
                    j = c == 18 ? 11 : 3;
                    NEEDBITS(t + i)
                    DUMPBITS(t)
                    j += (uInt)b & inflate_mask[i];
                    DUMPBITS(i)
                    i = s->sub.trees.index;
                    t = s->sub.trees.table;
                    if (i + j > 258 + (t & 0x1f) + ((t >> 5) & 0x1f) || (c == 16 && i < 1)) {
                        s->mode = BAD;
                        z->msg = (char *)"invalid bit length repeat";
                        r = Z_DATA_ERROR;
                        LEAVE
                    }
                    c = c == 16 ? s->sub.trees.blens[i - 1] : 0;
                    do {
                        s->sub.trees.blens[i++] = c;
                    } while (--j);
                    s->sub.trees.index = i;
                }
            }
            inflate_trees_free(s->sub.trees.tb, z);
            s->sub.trees.tb = Z_NULL;
            {
                uInt bl, bd;
                inflate_huft *tl, *td;
                inflate_codes_statef *c;

                bl = 9; /* must be <= 9 for lookahead assumptions */
                bd = 6; /* must be <= 9 for lookahead assumptions */
                t = s->sub.trees.table;
                t = inflate_trees_dynamic(257 + (t & 0x1f), 1 + ((t >> 5) & 0x1f), s->sub.trees.blens, &bl, &bd,
                                          &tl, &td, z);
                if (t != Z_OK) {
                    if (t == (uInt)Z_DATA_ERROR)
                        s->mode = BAD;
                    r = t;
                    LEAVE
                }
                if ((c = inflate_codes_new(bl, bd, tl, td, z)) == Z_NULL) {
                    inflate_trees_free(td, z);
                    inflate_trees_free(tl, z);
                    r = Z_MEM_ERROR;
                    LEAVE
                }
                ZFREE(z, s->sub.trees.blens);
                s->sub.decode.codes = c;
                s->sub.decode.tl = tl;
                s->sub.decode.td = td;
            }
            s->mode = CODES;
        case CODES:
            UPDATE
            if ((r = inflate_codes(s, z, r)) != Z_STREAM_END)
                return inflate_flush(s, z, r);
            r = Z_OK;
            inflate_codes_free(s->sub.decode.codes, z);
            inflate_trees_free(s->sub.decode.td, z);
            inflate_trees_free(s->sub.decode.tl, z);
            LOAD
            if (!s->last) {
                s->mode = TYPE;
                break;
            }
            if (k > 7) /* return unused byte, if any */
            {
                k -= 8;
                n++;
                p--; /* can always return one */
            }
            s->mode = DRY;
        case DRY:
            FLUSH
            if (s->read != s->write)
                LEAVE
            s->mode = DONE;
        case DONE:
            r = Z_STREAM_END;
            LEAVE
        case BAD:
            r = Z_DATA_ERROR;
            LEAVE
        default:
            r = Z_STREAM_ERROR;
            LEAVE
        }
}

/* orig 0x454A58 */
int inflate_blocks_free(inflate_blocks_statef *s, z_streamp z, uLongf *c)
{
    inflate_blocks_reset(s, z, c);
    ZFREE(z, s->window);
    ZFREE(z, s);
    return Z_OK;
}

/* orig 0x454A9E: a preset dictionary straight into the window */
void inflate_set_dictionary(inflate_blocks_statef *s, const Bytef *d, uInt n)
{
    zmemcpy((charf *)s->window, d, n);
    s->read = s->write = s->window + n;
}
