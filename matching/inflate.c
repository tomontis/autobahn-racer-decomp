/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's inflater interface (inflate.c; orig 0x443C80-0x4447C0): the zlib
 * wrapper (method and flag bytes, an optional dictionary id, the adler32 trailer) around the block layer, the preset
 * dictionary and the search for a full-flush marker. Visual C++ 5.0 Professional SP3 /Od, compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * structures are matching/zlib.h and matching/infblock.h. */
#include "zlib.h"
#include "infblock.h"

struct inflate_blocks_state {
    int dummy;
};

/* the inflater's state */
struct internal_state {
    enum {
        METHOD, /* waiting for the method byte */
        FLAG,   /* waiting for the flag byte */
        DICT4,  /* four dictionary id bytes to go */
        DICT3,
        DICT2,
        DICT1,
        DICT0, /* waiting for inflateSetDictionary */
        BLOCKS, /* decompressing blocks */
        CHECK4, /* four check bytes to go */
        CHECK3,
        CHECK2,
        CHECK1,
        DONE, /* finished check, done */
        BAD   /* got an error: stay here */
    } mode;   /* +0x00 */
    union {
        uInt method; /* FLAG: the method byte */
        struct {
            uLong was;  /* computed check value */
            uLong need; /* stream check value */
        } check;     /* CHECK: the values to compare */
        uInt marker; /* BAD: inflateSync's count of marker bytes */
    } sub;           /* +0x04 */
    int nowrap;      /* +0x0C a raw stream: no zlib wrapper */
    uInt wbits;      /* +0x10 log2 of the window size (8..15) */
    inflate_blocks_statef *blocks; /* +0x14 */
};

/* orig 0x443C80 */
int inflateReset(z_streamp z)
{
    uLong c;

    if (z == Z_NULL || z->state == Z_NULL)
        return Z_STREAM_ERROR;
    z->total_in = z->total_out = 0;
    z->msg = Z_NULL;
    z->state->mode = z->state->nowrap ? BLOCKS : METHOD;
    inflate_blocks_reset(z->state->blocks, z, &c);
    return Z_OK;
}

/* orig 0x443CF0 */
int inflateEnd(z_streamp z)
{
    uLong c;

    if (z == Z_NULL || z->state == Z_NULL || z->zfree == Z_NULL)
        return Z_STREAM_ERROR;
    if (z->state->blocks != Z_NULL)
        inflate_blocks_free(z->state->blocks, z, &c);
    ZFREE(z, z->state);
    z->state = Z_NULL;
    return Z_OK;
}

/* orig 0x443D60: w is log2 of the window size (8..15), negative for a raw stream (no wrapper, no adler32) */
int inflateInit2_(z_streamp z, int w, const char *version, int stream_size)
{
    if (version == Z_NULL || version[0] != ZLIB_VERSION[0] || stream_size != sizeof(z_stream))
        return Z_VERSION_ERROR;

    if (z == Z_NULL)
        return Z_STREAM_ERROR;
    z->msg = Z_NULL;
    if (z->zalloc == Z_NULL) {
        z->zalloc = zcalloc;
        z->opaque = (voidpf)0;
    }
    if (z->zfree == Z_NULL)
        z->zfree = zcfree;
    if ((z->state = (struct internal_state *)ZALLOC(z, 1, sizeof(struct internal_state))) == Z_NULL)
        return Z_MEM_ERROR;
    z->state->blocks = Z_NULL;

    z->state->nowrap = 0;
    if (w < 0) {
        w = -w;
        z->state->nowrap = 1;
    }

    if (w < 8 || w > 15) {
        inflateEnd(z);
        return Z_STREAM_ERROR;
    }
    z->state->wbits = (uInt)w;

    if ((z->state->blocks = inflate_blocks_new(z, z->state->nowrap ? Z_NULL : adler32, (uInt)1 << w)) == Z_NULL) {
        inflateEnd(z);
        return Z_MEM_ERROR;
    }

    inflateReset(z);
    return Z_OK;
}

/* orig 0x443EC6 */
int inflateInit_(z_streamp z, const char *version, int stream_size)
{
    return inflateInit2_(z, DEF_WBITS, version, stream_size);
}

#define NEEDBYTE                \
    {                           \
        if (z->avail_in == 0)   \
            return r;           \
        r = Z_OK;               \
    }
#define NEXTBYTE (z->avail_in--, z->total_in++, *z->next_in++)

/* orig 0x443EE1: the wrapper's states around the block layer; f is only range-checked */
int inflate(z_streamp z, int f)
{
    int r;
    uInt b;

    if (z == Z_NULL || z->state == Z_NULL || z->next_in == Z_NULL || f < 0)
        return Z_STREAM_ERROR;
    r = Z_BUF_ERROR;
    while (1)
        switch (z->state->mode) {
        case METHOD:
            NEEDBYTE
            if (((z->state->sub.method = NEXTBYTE) & 0xf) != Z_DEFLATED) {
                z->state->mode = BAD;
                z->msg = (char *)"unknown compression method";
                z->state->sub.marker = 5;
                break;
            }
            if ((z->state->sub.method >> 4) + 8 > z->state->wbits) {
                z->state->mode = BAD;
                z->msg = (char *)"invalid window size";
                z->state->sub.marker = 5;
                break;
            }
            z->state->mode = FLAG;
        case FLAG:
            NEEDBYTE
            b = NEXTBYTE;
            if (((z->state->sub.method << 8) + b) % 31) {
                z->state->mode = BAD;
                z->msg = (char *)"incorrect header check";
                z->state->sub.marker = 5;
                break;
            }
            if (!(b & PRESET_DICT)) {
                z->state->mode = BLOCKS;
                break;
            }
            z->state->mode = DICT4;
        case DICT4:
            NEEDBYTE
            z->state->sub.check.need = (uLong)NEXTBYTE << 24;
            z->state->mode = DICT3;
        case DICT3:
            NEEDBYTE
            z->state->sub.check.need += (uLong)NEXTBYTE << 16;
            z->state->mode = DICT2;
        case DICT2:
            NEEDBYTE
            z->state->sub.check.need += (uLong)NEXTBYTE << 8;
            z->state->mode = DICT1;
        case DICT1:
            NEEDBYTE
            z->state->sub.check.need += (uLong)NEXTBYTE;
            z->adler = z->state->sub.check.need;
            z->state->mode = DICT0;
            return Z_NEED_DICT;
        case DICT0:
            z->state->mode = BAD;
            z->msg = (char *)"need dictionary";
            z->state->sub.marker = 0;
            return Z_STREAM_ERROR;
        case BLOCKS:
            r = inflate_blocks(z->state->blocks, z, r);
            if (r == Z_DATA_ERROR) {
                z->state->mode = BAD;
                z->state->sub.marker = 0;
                break;
            }
            if (r != Z_STREAM_END)
                return r;
            r = Z_OK;
            inflate_blocks_reset(z->state->blocks, z, &z->state->sub.check.was);
            if (z->state->nowrap) {
                z->state->mode = DONE;
                break;
            }
            z->state->mode = CHECK4;
        case CHECK4:
            NEEDBYTE
            z->state->sub.check.need = (uLong)NEXTBYTE << 24;
            z->state->mode = CHECK3;
        case CHECK3:
            NEEDBYTE
            z->state->sub.check.need += (uLong)NEXTBYTE << 16;
            z->state->mode = CHECK2;
        case CHECK2:
            NEEDBYTE
            z->state->sub.check.need += (uLong)NEXTBYTE << 8;
            z->state->mode = CHECK1;
        case CHECK1:
            NEEDBYTE
            z->state->sub.check.need += (uLong)NEXTBYTE;

            if (z->state->sub.check.was != z->state->sub.check.need) {
                z->state->mode = BAD;
                z->msg = (char *)"incorrect data check";
                z->state->sub.marker = 5;
                break;
            }
            z->state->mode = DONE;
        case DONE:
            return Z_STREAM_END;
        case BAD:
            return Z_DATA_ERROR;
        default:
            return Z_STREAM_ERROR;
        }
}

/* orig 0x4445A7: only right after inflate asked for it (Z_NEED_DICT); the window keeps the dictionary's tail */
int inflateSetDictionary(z_streamp z, const Bytef *dictionary, uInt dictLength)
{
    uInt length = dictLength;

    if (z == Z_NULL || z->state == Z_NULL || z->state->mode != DICT0)
        return Z_STREAM_ERROR;

    if (adler32(1L, dictionary, dictLength) != z->adler)
        return Z_DATA_ERROR;
    z->adler = 1L;

    if (length >= ((uInt)1 << z->state->wbits)) {
        length = (1 << z->state->wbits) - 1;
        dictionary += dictLength - length;
    }
    inflate_set_dictionary(z->state->blocks, dictionary, length);
    z->state->mode = BLOCKS;
    return Z_OK;
}

/* orig 0x444665: input skipped up to a full-flush marker (00 00 FF FF), then a restart at a block boundary with the
 * totals kept */
int inflateSync(z_streamp z)
{
    uInt n;
    Bytef *p;
    uInt m;
    uLong r, w;

    if (z == Z_NULL || z->state == Z_NULL)
        return Z_STREAM_ERROR;
    if (z->state->mode != BAD) {
        z->state->mode = BAD;
        z->state->sub.marker = 0;
    }
    if ((n = z->avail_in) == 0)
        return Z_BUF_ERROR;
    p = z->next_in;
    m = z->state->sub.marker;

    while (n && m < 4) {
        if (*p == (Byte)(m < 2 ? 0 : 0xff))
            m++;
        else if (*p)
            m = 0;
        else
            m = 4 - m;
        p++, n--;
    }

    z->total_in += p - z->next_in;
    z->next_in = p;
    z->avail_in = n;
    z->state->sub.marker = m;

    if (m != 4)
        return Z_DATA_ERROR;
    r = z->total_in;
    w = z->total_out;
    inflateReset(z);
    z->total_in = r;
    z->total_out = w;
    z->state->mode = BLOCKS;
    return Z_OK;
}
