/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's literal/length and distance decoder interface (infcodes), as the
 * library's own private header is. The names, the structure and many of the comments follow the library's own
 * (NOTICES.md). */
#ifndef INFCODES_H
#define INFCODES_H

struct inflate_codes_state;
typedef struct inflate_codes_state inflate_codes_statef;

inflate_codes_statef *inflate_codes_new(uInt bl, uInt bd, inflate_huft *tl, inflate_huft *td, z_streamp z);
int inflate_codes(inflate_blocks_statef *s, z_streamp z, int r);
void inflate_codes_free(inflate_codes_statef *c, z_streamp z);

#endif
