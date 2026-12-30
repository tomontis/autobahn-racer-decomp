/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's block-layer state and the bit-buffer and window macros shared by
 * infblock, infcodes and inffast (infutil), as the library's own private header is: the layout, checked against
 * ar.bin. Needs infblock.h, inftrees.h and infcodes.h first. The names, the structure and many of the comments
 * follow the library's own (NOTICES.md). */
#ifndef INFUTIL_H
#define INFUTIL_H

typedef enum {
    TYPE,   /* get type bits (3, including end bit) */
    LENS,   /* get lengths for stored */
    STORED, /* processing stored block */
    TABLE,  /* get table lengths */
    BTREE,  /* get bit lengths tree for a dynamic block */
    DTREE,  /* get length, distance trees for a dynamic block */
    CODES,  /* processing fixed or dynamic block */
    DRY,    /* output remaining window bytes */
    DONE,   /* finished last block, done */
    BAD     /* got a data error: stuck here */
} inflate_block_mode;

/* inflate blocks semi-private state, 0x3C bytes */
struct inflate_blocks_state {
    inflate_block_mode mode; /* +0x00 */
    union {
        uInt left; /* +0x04 if STORED, bytes left to copy */
        struct {
            uInt table;       /* +0x04 table lengths (14 bits) */
            uInt index;       /* +0x08 index into blens (or border) */
            uIntf *blens;     /* +0x0C bit lengths of codes */
            uInt bb;          /* +0x10 bit length tree depth */
            inflate_huft *tb; /* +0x14 bit length decoding tree */
        } trees;              /* if DTREE, decoding info for trees */
        struct {
            inflate_huft *tl;            /* +0x04 */
            inflate_huft *td;            /* +0x08 trees to free */
            inflate_codes_statef *codes; /* +0x0C */
        } decode; /* if CODES, current state */
    } sub;        /* submode */
    uInt last;    /* +0x18 true if this block is the last block */

    /* mode independent information */
    uInt bitk;          /* +0x1C bits in bit buffer */
    uLong bitb;         /* +0x20 bit buffer */
    Bytef *window;      /* +0x24 sliding window */
    Bytef *end;         /* +0x28 one byte after sliding window */
    Bytef *read;        /* +0x2C window read pointer */
    Bytef *write;       /* +0x30 window write pointer */
    check_func checkfn; /* +0x34 check function */
    uLong check;        /* +0x38 check on output */
};

/* the bit buffer and the window, through the locals b, k (bit buffer and its bit count), p, n (input and the bytes
 * left there) and q, m (window write pointer and the bytes writable before the read pointer or the window's end) */
#define UPDBITS          \
    {                    \
        s->bitb = b;     \
        s->bitk = k;     \
    }
#define UPDIN                               \
    {                                       \
        z->avail_in = n;                    \
        z->total_in += p - z->next_in;      \
        z->next_in = p;                     \
    }
#define UPDOUT        \
    {                 \
        s->write = q; \
    }
#define UPDATE {UPDBITS UPDIN UPDOUT}
#define LEAVE                           \
    {                                   \
        UPDATE                          \
        return inflate_flush(s, z, r);  \
    }
#define LOADIN              \
    {                       \
        p = z->next_in;     \
        n = z->avail_in;    \
        b = s->bitb;        \
        k = s->bitk;        \
    }
#define NEEDBYTE       \
    {                  \
        if (n)         \
            r = Z_OK;  \
        else           \
            LEAVE      \
    }
#define NEXTBYTE (n--, *p++)
#define NEEDBITS(j)                          \
    {                                        \
        while (k < (j)) {                    \
            NEEDBYTE;                        \
            b |= ((uLong)NEXTBYTE) << k;     \
            k += 8;                          \
        }                                    \
    }
#define DUMPBITS(j)   \
    {                 \
        b >>= (j);    \
        k -= (j);     \
    }
#define WAVAIL (uInt)(q < s->read ? s->read - q - 1 : s->end - q)
#define LOADOUT               \
    {                         \
        q = s->write;         \
        m = (uInt)WAVAIL;     \
    }
#define WRAP                                            \
    {                                                   \
        if (q == s->end && s->read != s->window) {      \
            q = s->window;                              \
            m = (uInt)WAVAIL;                           \
        }                                               \
    }
#define FLUSH                       \
    {                               \
        UPDOUT                      \
        r = inflate_flush(s, z, r); \
        LOADOUT                     \
    }
#define NEEDOUT                \
    {                          \
        if (m == 0) {          \
            WRAP               \
            if (m == 0) {      \
                FLUSH          \
                WRAP           \
                if (m == 0)    \
                    LEAVE      \
            }                  \
        }                      \
        r = Z_OK;              \
    }
#define OUTBYTE(a)          \
    {                       \
        *q++ = (Byte)(a);   \
        m--;                \
    }
#define LOAD {LOADIN LOADOUT}

/* masks for the low n bits */
extern uInt inflate_mask[17];

int inflate_flush(inflate_blocks_statef *s, z_streamp z, int r);

#endif
