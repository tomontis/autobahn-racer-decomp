/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's one-shot decompressor (uncompr.c; orig 0x43A0E0-0x43A197, the
 * version string at 0x484708). Visual C++ 5.0 Professional SP3 /Od, compared with ar.bin by tools/matching/cmpfn.py.
 * Its names, structure and many of its comments follow the library's own (NOTICES.md); the types are
 * matching/zlib.h. */
#include "zlib.h"

/* orig 0x43A0E0: *destLen is the capacity in, the unpacked size out. Original bug (zlib 1.0.4's), kept: when the input
 * ends early or the output doesn't fit, inflate returns Z_OK, so this does too and leaves *destLen as it was */
int uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen)
{
    z_stream stream;
    int err;

    stream.next_in = (Bytef *)source;
    stream.avail_in = (uInt)sourceLen;
    /* source > 64K on a 16-bit machine */
    if ((uLong)stream.avail_in != sourceLen)
        return Z_BUF_ERROR;

    stream.next_out = dest;
    stream.avail_out = (uInt)*destLen;
    if ((uLong)stream.avail_out != *destLen)
        return Z_BUF_ERROR;

    stream.zalloc = (alloc_func)0;
    stream.zfree = (free_func)0;

    err = inflateInit(&stream);
    if (err != Z_OK)
        return err;

    err = inflate(&stream, Z_FINISH);
    if (err != Z_STREAM_END) {
        inflateEnd(&stream);
        return err;
    }
    *destLen = stream.total_out;

    err = inflateEnd(&stream);
    return err;
}
