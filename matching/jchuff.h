/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's Huffman encoding interface (matching/jchuff.c only in this
 * build, which has no progressive encoder), as the library's own private header is: the derived code table and its
 * builder. The names, the structure and many of the comments follow the library's own (NOTICES.md). */
#ifndef JCHUFF_H
#define JCHUFF_H

/* a table's code and code length for each symbol (length 0: no code) */
typedef struct {
    unsigned int ehufco[256]; /* +0x000 */
    char ehufsi[256];         /* +0x400 */
} c_derived_tbl;              /* 0x500 */

void jpeg_make_c_derived_tbl(j_compress_ptr cinfo, JHUFF_TBL *htbl, c_derived_tbl **pdtbl);

#endif
