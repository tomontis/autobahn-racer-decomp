/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's utilities (zutil.c; orig 0x44FA10-0x44FA5F, the message table at
 * 0x485C28): the version string, the error messages and the default allocator on the C library's calloc and free.
 * Visual C++ 5.0 Professional SP3 /Od, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and
 * many of its comments follow the library's own (NOTICES.md); the structures are matching/zlib.h. */
#include "zlib.h"

struct internal_state {
    int dummy;
};

/* orig 0x485C28: indexed by Z_NEED_DICT - err */
const char *z_errmsg[10] = {
    "need dictionary",      /* Z_NEED_DICT       2  */
    "stream end",           /* Z_STREAM_END      1  */
    "",                     /* Z_OK              0  */
    "file error",           /* Z_ERRNO         (-1) */
    "stream error",         /* Z_STREAM_ERROR  (-2) */
    "data error",           /* Z_DATA_ERROR    (-3) */
    "insufficient memory",  /* Z_MEM_ERROR     (-4) */
    "buffer error",         /* Z_BUF_ERROR     (-5) */
    "incompatible version", /* Z_VERSION_ERROR (-6) */
    ""
};

/* orig 0x44FA10 */
const char *zlibVersion(void)
{
    return ZLIB_VERSION;
}

/* orig 0x44FA1A */
voidpf zcalloc(voidpf opaque, unsigned items, unsigned size)
{
    if (opaque)
        items += size - size; /* uses opaque */
    return (voidpf)calloc(items, size);
}

/* orig 0x44FA43 */
void zcfree(voidpf opaque, voidpf ptr)
{
    free(ptr);
    if (opaque)
        return; /* uses opaque */
}
