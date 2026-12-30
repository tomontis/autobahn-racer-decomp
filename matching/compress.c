/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's one-shot compressor (compress.c; orig 0x439FD0-0x43A0D6, the
 * version strings at 0x4846F0-0x484705), changed by ALIBI to take a mode instead of compress's fixed default level:
 * 2 is the fastest level, 0 the default, anything else the best. The name compress2 is ours: zlib has a function of
 * that name only from 1.0.8 on, with a level instead of the mode. Visual C++ 5.0 Professional SP3 /Od, compared with
 * ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own
 * (NOTICES.md); the types are matching/zlib.h. */
#include "zlib.h"

/* orig 0x439FD0: *destLen is the capacity in, the packed size out; mode as described above, not a compression level */
int compress2(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen, int mode)
{
    z_stream stream;
    int err;

    stream.next_in = (Bytef *)source;
    stream.avail_in = (uInt)sourceLen;
    stream.next_out = dest;
    stream.avail_out = (uInt)*destLen;
    if ((uLong)stream.avail_out != *destLen)
        return Z_BUF_ERROR;

    stream.zalloc = (alloc_func)0;
    stream.zfree = (free_func)0;
    stream.opaque = (voidpf)0;

    if (mode == 2)
        err = deflateInit(&stream, Z_BEST_SPEED);
    else if (mode != 0)
        err = deflateInit(&stream, Z_BEST_COMPRESSION);
    else
        err = deflateInit(&stream, Z_DEFAULT_COMPRESSION);
    if (err != Z_OK)
        return err;

    err = deflate(&stream, Z_FINISH);
    if (err != Z_STREAM_END) {
        deflateEnd(&stream);
        return err == Z_OK ? Z_BUF_ERROR : err;
    }
    *destLen = stream.total_out;

    err = deflateEnd(&stream);
    return err;
}
