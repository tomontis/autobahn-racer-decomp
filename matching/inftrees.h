/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's Huffman decoding tables (inftrees), as the library's own private
 * header is: the table entry, checked against ar.bin and the builders' entry points. The names, the structure and
 * many of the comments follow the library's own (NOTICES.md). */
#ifndef INFTREES_H
#define INFTREES_H

typedef struct inflate_huft_s inflate_huft;

/* a table entry, 8 bytes; a table is allocated with one more entry in front that links the tree's tables */
struct inflate_huft_s {
    union {
        struct {
            Byte Exop; /* number of extra bits or operation */
            Byte Bits; /* number of bits in this code or subcode */
        } what;
        Bytef *pad; /* pads the entry to 8 bytes */
    } word;         /* +0 */
    union {
        uInt Base;          /* literal, length base, or distance base */
        inflate_huft *Next; /* the next level's table */
    } more;                 /* +4 */
};

int inflate_trees_bits(uIntf *c, uIntf *bb, inflate_huft **tb, z_streamp z);
int inflate_trees_dynamic(uInt nl, uInt nd, uIntf *c, uIntf *bl, uIntf *bd, inflate_huft **tl, inflate_huft **td,
                          z_streamp z);
int inflate_trees_fixed(uIntf *bl, uIntf *bd, inflate_huft **tl, inflate_huft **td);
int inflate_trees_free(inflate_huft *t, z_streamp z);

#endif
