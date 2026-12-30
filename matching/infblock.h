/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's block-layer interface (infblock), as the library's own private
 * header is: the inflater's entry points into it. The names, the structure and many of the comments follow the
 * library's own (NOTICES.md). */
#ifndef INFBLOCK_H
#define INFBLOCK_H

struct inflate_blocks_state;
typedef struct inflate_blocks_state inflate_blocks_statef;

typedef uLong (*check_func)(uLong check, const Bytef *buf, uInt len);

inflate_blocks_statef *inflate_blocks_new(z_streamp z, check_func c, uInt w);
int inflate_blocks(inflate_blocks_statef *s, z_streamp z, int r);
void inflate_blocks_reset(inflate_blocks_statef *s, z_streamp z, uLongf *c);
int inflate_blocks_free(inflate_blocks_statef *s, z_streamp z, uLongf *c);
void inflate_set_dictionary(inflate_blocks_statef *s, const Bytef *d, uInt n);

#endif
