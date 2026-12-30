/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's fast decoding loop's interface (inffast), as the library's own
 * private header is. The names, the structure and many of the comments follow the library's own (NOTICES.md). */
#ifndef INFFAST_H
#define INFFAST_H

int inflate_fast(uInt bl, uInt bd, inflate_huft *tl, inflate_huft *td, inflate_blocks_statef *s, z_streamp z);

#endif
