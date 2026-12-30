/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's Huffman decoding tables (inftrees.c; orig 0x458840-0x4594F1, the
 * length and distance tables and the messages at 0x485F38-0x4861FB, the fixed tables at 0x5BC970-0x5BDA13): the
 * multi-level table builder, the dynamic and fixed trees, and freeing a tree's tables. Visual C++ 5.0 Professional
 * SP3 /Od, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the
 * library's own (NOTICES.md); the structures are matching/zlib.h and matching/inftrees.h. */
#include "zlib.h"
#include "inftrees.h"

/* simplify the use of the inflate_huft type with some defines */
#define base more.Base
#define next more.Next
#define exop word.what.Exop
#define bits word.what.Bits

static int huft_build(uIntf *b, uInt n, uInt s, uIntf *d, uIntf *e, inflate_huft **t, uIntf *m, z_streamp zs);
static voidpf falloc(voidpf q, uInt n, uInt s);

/* orig 0x485F38: copy lengths for literal codes 257..285 */
static uInt cplens[31] = {3,  4,  5,  6,  7,  8,  9,  10,  11,  13,  15,  17,  19,  23,  27, 31,
                          35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0,   0};

/* orig 0x485FB8: extra bits for literal codes 257..285. Original bug, kept: 192 was meant to mark an invalid code, but
 * huft_build's + 16 + 64 overflows the byte to 16, so codes 286 and 287 (only a fixed block can hold them) decode as a match
 * of length 0, on which inflate_fast overruns the window */
static uInt cplext[31] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
                          3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 192, 192};

/* orig 0x486038: copy offsets for distance codes 0..29 */
static uInt cpdist[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,    65,    97,    129,
                          193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};

/* orig 0x4860B0: extra bits for distance codes */
static uInt cpdext[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

#define BMAX 15   /* maximum bit length of any code (16 for explode) */
#define N_MAX 288 /* maximum number of codes in any set */

/* orig 0x4588A9: the decoding tables for the code lengths b[0..n-1]: values below s are simple, the others take their
 * base and extra bits from d and e; *t gets the first table, *m its index width. Returns Z_OK, Z_BUF_ERROR (an
 * incomplete code), Z_DATA_ERROR (over-subscribed) or Z_MEM_ERROR. A tree's tables are linked through the entry in
 * front of each. */
static int huft_build(uIntf *b, uInt n, uInt s, uIntf *d, uIntf *e, inflate_huft **t, uIntf *m, z_streamp zs)
{
    uInt a;                  /* counter for codes of length k */
    uInt c[BMAX + 1];        /* bit length count table */
    uInt f;                  /* i repeats in table every f entries */
    int g;                   /* maximum code length */
    int h;                   /* table level */
    register uInt i;         /* counter, current code */
    register uInt j;         /* counter */
    register int k;          /* number of bits in current code */
    int l;                   /* bits per table (returned in m) */
    register uIntf *p;       /* pointer into c[], b[], or v[] */
    inflate_huft *q;         /* points to current table */
    struct inflate_huft_s r; /* table entry for structure assignment */
    inflate_huft *u[BMAX];   /* table stack */
    uInt v[N_MAX];           /* values in order of bit length */
    register int w;          /* bits before this table == (l * h) */
    uInt x[BMAX + 1];        /* bit offsets, then code stack */
    uIntf *xp;               /* pointer into x */
    int y;                   /* number of dummy codes added */
    uInt z;                  /* number of entries in current table */

    /* counts for each bit length */
    p = c;
#define C0 *p++ = 0;
#define C2 C0 C0 C0 C0
#define C4 C2 C2 C2 C2
    C4 /* clear c[] (BMAX + 1 is 16) */
    p = b;
    i = n;
    do {
        c[*p++]++; /* all entries <= BMAX */
    } while (--i);
    if (c[0] == n) /* null input: all zero length codes. Original bug, kept: the callers don't check for the NULL table, so
                    * a damaged dynamic block makes the decoder read through it instead of failing with Z_DATA_ERROR */
    {
        *t = (inflate_huft *)Z_NULL;
        *m = 0;
        return Z_OK;
    }

    /* minimum and maximum length, bound *m by those */
    l = *m;
    for (j = 1; j <= BMAX; j++)
        if (c[j])
            break;
    k = j; /* minimum code length */
    if ((uInt)l < j)
        l = j;
    for (i = BMAX; i; i--)
        if (c[i])
            break;
    g = i; /* maximum code length */
    if ((uInt)l > i)
        l = i;
    *m = l;

    /* adjust last length count to fill out codes, if needed */
    for (y = 1 << j; j < i; j++, y <<= 1)
        if ((y -= c[j]) < 0)
            return Z_DATA_ERROR;
    if ((y -= c[i]) < 0)
        return Z_DATA_ERROR;
    c[i] += y;

    /* starting offsets into the value table for each length */
    x[1] = j = 0;
    p = c + 1;
    xp = x + 2;
    while (--i) { /* i == g from above */
        *xp++ = (j += *p++);
    }

    /* a table of values in order of bit lengths */
    p = b;
    i = 0;
    do {
        if ((j = *p++) != 0)
            v[x[j]++] = i;
    } while (++i < n);

    /* the Huffman codes and for each, the table entries */
    x[0] = i = 0;                  /* first Huffman code is zero */
    p = v;                         /* grab values in bit order */
    h = -1;                        /* no tables yet: level -1 */
    w = -l;                        /* bits decoded == (l * h) */
    u[0] = (inflate_huft *)Z_NULL; /* just to keep compilers happy */
    q = (inflate_huft *)Z_NULL;    /* ditto */
    z = 0;                         /* ditto */

    /* go through the bit lengths (k already is bits in shortest code) */
    for (; k <= g; k++) {
        a = c[k];
        while (a--) {
            /* here i is the Huffman code of length k bits for value *p; tables up to the required level */
            while (k > w + l) {
                h++;
                w += l; /* previous table always l bits */

                /* minimum size table less than or equal to l bits */
                z = (z = g - w) > (uInt)l ? l : z;   /* table size upper limit */
                if ((f = 1 << (j = k - w)) > a + 1) /* try a k-w bit table */
                {                                    /* too few codes for k-w bit table */
                    f -= a + 1;                      /* deduct codes from patterns left */
                    xp = c + k;
                    if (j < z)
                        while (++j < z) /* try smaller tables up to z bits */
                        {
                            if ((f <<= 1) <= *++xp)
                                break; /* enough codes to use up j bits */
                            f -= *xp;  /* else deduct codes from patterns */
                        }
                }
                z = 1 << j; /* table entries for j-bit table */

                /* allocate and link in new table */
                if ((q = (inflate_huft *)ZALLOC(zs, z + 1, sizeof(inflate_huft))) == Z_NULL) {
                    if (h)
                        inflate_trees_free(u[0], zs);
                    return Z_MEM_ERROR; /* not enough memory */
                }
                *t = q + 1; /* link to list for huft_free() */
                *(t = &(q->next)) = Z_NULL;
                u[h] = ++q; /* table starts after link */

                /* connect to last table, if there is one */
                if (h) {
                    x[h] = i;         /* save pattern for backing up */
                    r.bits = (Byte)l; /* bits to dump before this table */
                    r.exop = (Byte)j; /* bits in this table */
                    r.next = q;       /* pointer to this table */
                    j = i >> (w - l); /* (get around Turbo C bug) */
                    u[h - 1][j] = r;  /* connect to last table */
                }
            }

            /* table entry in r */
            r.bits = (Byte)(k - w);
            if (p >= v + n)
                r.exop = 128 + 64; /* out of values: invalid code */
            else if (*p < s) {
                r.exop = (Byte)(*p < 256 ? 0 : 32 + 64); /* 256 is end-of-block */
                r.base = *p++;                           /* simple code is just the value */
            } else {
                r.exop = (Byte)(e[*p - s] + 16 + 64); /* non-simple: look up in lists */
                r.base = d[*p++ - s];
            }

            /* fill code-like entries with r */
            f = 1 << (k - w);
            for (j = i >> w; j < z; j += f)
                q[j] = r;

            /* backwards increment the k-bit code i */
            for (j = 1 << (k - 1); i & j; j >>= 1)
                i ^= j;
            i ^= j;

            /* backup over finished tables */
            while ((i & ((1 << w) - 1)) != x[h]) {
                h--; /* don't need to update q */
                w -= l;
            }
        }
    }

    /* Z_BUF_ERROR if we were given an incomplete table */
    return y != 0 && g != 1 ? Z_BUF_ERROR : Z_OK;
}

/* orig 0x458840: the tree of a dynamic block's 19 bit length codes */
int inflate_trees_bits(uIntf *c, uIntf *bb, inflate_huft **tb, z_streamp z)
{
    int r;

    r = huft_build(c, 19, 19, (uIntf *)Z_NULL, (uIntf *)Z_NULL, tb, bb, z);
    if (r == Z_DATA_ERROR)
        z->msg = (char *)"oversubscribed dynamic bit lengths tree";
    else if (r == Z_BUF_ERROR) {
        inflate_trees_free(*tb, z);
        z->msg = (char *)"incomplete dynamic bit lengths tree";
        r = Z_DATA_ERROR;
    }
    return r;
}

/* orig 0x459163: a dynamic block's literal/length and distance trees (the distance tree's messages say
 * literal/length too) */
int inflate_trees_dynamic(uInt nl, uInt nd, uIntf *c, uIntf *bl, uIntf *bd, inflate_huft **tl, inflate_huft **td,
                          z_streamp z)
{
    int r;

    /* literal/length tree */
    if ((r = huft_build(c, nl, 257, cplens, cplext, tl, bl, z)) != Z_OK) {
        if (r == Z_DATA_ERROR)
            z->msg = (char *)"oversubscribed literal/length tree";
        else if (r == Z_BUF_ERROR) {
            inflate_trees_free(*tl, z);
            z->msg = (char *)"incomplete literal/length tree";
            r = Z_DATA_ERROR;
        }
        return r;
    }

    /* distance tree */
    if ((r = huft_build(c + nl, nd, 0, cpdist, cpdext, td, bd, z)) != Z_OK) {
        if (r == Z_DATA_ERROR)
            z->msg = (char *)"oversubscribed literal/length tree";
        else if (r == Z_BUF_ERROR) {
            inflate_trees_free(*td, z);
            z->msg = (char *)"incomplete literal/length tree";
            r = Z_DATA_ERROR;
        }
        inflate_trees_free(*tl, z);
        return r;
    }

    return Z_OK;
}

/* the fixed tables, built once */
static int fixed_built = 0;          /* orig 0x5BDA10 */
#define FIXEDH 530                   /* number of hufts used by fixed tables */
static inflate_huft fixed_mem[FIXEDH]; /* orig 0x5BC978 */
static uInt fixed_bl;                /* orig 0x5BDA0C */
static uInt fixed_bd;                /* orig 0x5BDA08 */
static inflate_huft *fixed_tl;       /* orig 0x5BC974 */
static inflate_huft *fixed_td;       /* orig 0x5BC970 */

/* orig 0x45945F: the fixed tables' allocator, carving entries off the end of fixed_mem; q points at the count left */
static voidpf falloc(voidpf q, uInt n, uInt s)
{
    *(intf *)q -= n + s - s; /* s-s to avoid warning */
    return (voidpf)(fixed_mem + *(intf *)q);
}

/* orig 0x45926D */
int inflate_trees_fixed(uIntf *bl, uIntf *bd, inflate_huft **tl, inflate_huft **td)
{
    /* build fixed tables if not already (multiple overlapped executions ok) */
    if (!fixed_built) {
        int k;           /* temporary variable */
        unsigned c[288]; /* length list for huft_build */
        z_stream z;      /* for falloc function */
        int f = FIXEDH;  /* number of hufts left in fixed_mem */

        /* fake z_stream for memory routines */
        z.zalloc = falloc;
        z.zfree = Z_NULL;
        z.opaque = (voidpf)&f;

        /* literal table */
        for (k = 0; k < 144; k++)
            c[k] = 8;
        for (; k < 256; k++)
            c[k] = 9;
        for (; k < 280; k++)
            c[k] = 7;
        for (; k < 288; k++)
            c[k] = 8;
        fixed_bl = 7;
        huft_build(c, 288, 257, cplens, cplext, &fixed_tl, &fixed_bl, &z);

        /* distance table */
        for (k = 0; k < 30; k++)
            c[k] = 5;
        fixed_bd = 5;
        huft_build(c, 30, 0, cpdist, cpdext, &fixed_td, &fixed_bd, &z);

        fixed_built = 1;
    }
    *bl = fixed_bl;
    *bd = fixed_bd;
    *tl = fixed_tl;
    *td = fixed_td;
    return Z_OK;
}

/* orig 0x45947F: frees the tables huft_build made, through the links in front of each, the last one made first */
int inflate_trees_free(inflate_huft *t, z_streamp z)
{
    register inflate_huft *p, *q, *r;

    /* reverse linked list */
    p = Z_NULL;
    q = t;
    while (q != Z_NULL) {
        r = (q - 1)->next;
        (q - 1)->next = p;
        p = q;
        q = r;
    }
    /* go through linked list, freeing from the allocated (t[-1]) address */
    while (p != Z_NULL) {
        q = (--p)->next;
        ZFREE(z, p);
        p = q;
    }
    return Z_OK;
}
