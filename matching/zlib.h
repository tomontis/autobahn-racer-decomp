/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's interface, as its sources saw it (the zconf.h, zlib.h and zutil.h
 * equivalents in one header): the types, the stream with the layout, checked against ar.bin, the constants and the
 * shared macros; the compressor's state is matching/deflate.h. The library's own terms: NOTICES.md. The names, the
 * structure and many of the comments follow the library's own (NOTICES.md). zlib was compiled without optimisation
 * (Visual C++ 5.0 SP3 /Od). */
#ifndef ZLIB_H
#define ZLIB_H

#include <stddef.h>
#include <string.h>
#include <stdlib.h>

#define ZLIB_VERSION "1.0.4"

/* ---- types (zconf.h) */
typedef unsigned char Byte;
typedef unsigned int uInt;
typedef unsigned long uLong;
typedef Byte Bytef;
typedef char charf;
typedef int intf;
typedef uInt uIntf;
typedef uLong uLongf;
typedef void *voidpf;
typedef void *voidp;

#define MAX_MEM_LEVEL 9
#define MAX_WBITS 15

/* ---- the stream (zlib.h) */
typedef voidpf (*alloc_func)(voidpf opaque, uInt items, uInt size);
typedef void (*free_func)(voidpf opaque, voidpf address);

struct internal_state;

typedef struct z_stream_s {
    Bytef *next_in;               /* +0x00 */
    uInt avail_in;                /* +0x04 */
    uLong total_in;               /* +0x08 */
    Bytef *next_out;              /* +0x0C */
    uInt avail_out;               /* +0x10 */
    uLong total_out;              /* +0x14 */
    char *msg;                    /* +0x18 */
    struct internal_state *state; /* +0x1C */
    alloc_func zalloc;            /* +0x20 */
    free_func zfree;              /* +0x24 */
    voidpf opaque;                /* +0x28 */
    int data_type;                /* +0x2C */
    uLong adler;                  /* +0x30 */
    uLong reserved;               /* +0x34 */
} z_stream;                       /* 0x38 */

typedef z_stream *z_streamp;

#define Z_NO_FLUSH 0
#define Z_PARTIAL_FLUSH 1
#define Z_SYNC_FLUSH 2
#define Z_FULL_FLUSH 3
#define Z_FINISH 4

#define Z_OK 0
#define Z_STREAM_END 1
#define Z_NEED_DICT 2
#define Z_ERRNO (-1)
#define Z_STREAM_ERROR (-2)
#define Z_DATA_ERROR (-3)
#define Z_MEM_ERROR (-4)
#define Z_BUF_ERROR (-5)
#define Z_VERSION_ERROR (-6)

#define Z_NO_COMPRESSION 0
#define Z_BEST_SPEED 1
#define Z_BEST_COMPRESSION 9
#define Z_DEFAULT_COMPRESSION (-1)

#define Z_FILTERED 1
#define Z_HUFFMAN_ONLY 2
#define Z_DEFAULT_STRATEGY 0

#define Z_BINARY 0
#define Z_ASCII 1
#define Z_UNKNOWN 2

#define Z_DEFLATED 8

#define Z_NULL 0

const char *zlibVersion(void);
int deflate(z_streamp strm, int flush);
int deflateEnd(z_streamp strm);
int inflate(z_streamp strm, int flush);
int inflateEnd(z_streamp strm);
int deflateSetDictionary(z_streamp strm, const Bytef *dictionary, uInt dictLength);
int deflateCopy(z_streamp dest, z_streamp source);
int deflateReset(z_streamp strm);
int deflateParams(z_streamp strm, int level, int strategy);
int inflateSetDictionary(z_streamp strm, const Bytef *dictionary, uInt dictLength);
int inflateSync(z_streamp strm);
int inflateReset(z_streamp strm);
/* ar.bin's compressor is zlib 1.0.4's compress with a mode added by ALIBI. It is called compress2 here; that name is
 * ours (zlib has a compress2 of its own only from 1.0.8 on, with a level). compress's own declaration stays, as VC5's code
 * depends on their number */
int compress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen);
int compress2(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen, int mode);    /* 2 fastest, 0 default, else best */
int uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen);
uLong adler32(uLong adler, const Bytef *buf, uInt len);
uLong crc32(uLong crc, const Bytef *buf, uInt len);
int deflateInit_(z_streamp strm, int level, const char *version, int stream_size);
int inflateInit_(z_streamp strm, const char *version, int stream_size);
int deflateInit2_(z_streamp strm, int level, int method, int windowBits, int memLevel, int strategy,
                  const char *version, int stream_size);
int inflateInit2_(z_streamp strm, int windowBits, const char *version, int stream_size);

#define deflateInit(strm, level) deflateInit_((strm), (level), ZLIB_VERSION, sizeof(z_stream))
#define inflateInit(strm) inflateInit_((strm), ZLIB_VERSION, sizeof(z_stream))
#define deflateInit2(strm, level, method, windowBits, memLevel, strategy) \
    deflateInit2_((strm), (level), (method), (windowBits), (memLevel), (strategy), ZLIB_VERSION, sizeof(z_stream))
#define inflateInit2(strm, windowBits) inflateInit2_((strm), (windowBits), ZLIB_VERSION, sizeof(z_stream))

/* ---- shared definitions (zutil.h) */
typedef unsigned char uch;
typedef uch uchf;
typedef unsigned short ush;
typedef ush ushf;
typedef unsigned long ulg;

extern const char *z_errmsg[10];

#define ERR_MSG(err) z_errmsg[Z_NEED_DICT - (err)]
#define ERR_RETURN(strm, err) return (strm->msg = (char *)ERR_MSG(err), (err))

#define DEF_WBITS MAX_WBITS
#define DEF_MEM_LEVEL 8

#define STORED_BLOCK 0
#define STATIC_TREES 1
#define DYN_TREES 2

#define MIN_MATCH 3
#define MAX_MATCH 258

#define PRESET_DICT 0x20

#define zmemcpy memcpy
#define zmemzero(dest, len) memset(dest, 0, len)

voidpf zcalloc(voidpf opaque, unsigned items, unsigned size);
void zcfree(voidpf opaque, voidpf ptr);

#define ZALLOC(strm, items, size) (*((strm)->zalloc))((strm)->opaque, (items), (size))
#define ZFREE(strm, addr) (*((strm)->zfree))((strm)->opaque, (voidpf)(addr))
#define TRY_FREE(s, p) \
    {                  \
        if (p)         \
            ZFREE(s, p); \
    }

#endif
