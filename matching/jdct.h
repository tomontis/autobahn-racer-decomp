/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's DCT interface, shared by the DCT managers and the DCT
 * routines (matching/jcdctmgr.c, jddctmgr.c, the jidct*.c and jfdct*.c files) only, as the library's own private
 * header is: the multiplier and work types, the routines' entry points and the descaling macros. The names, the
 * structure and many of the comments follow the library's own (NOTICES.md). */
#ifndef JDCT_H
#define JDCT_H

typedef int DCTELEM;           /* a forward DCT's work value */
typedef int ISLOW_MULT_TYPE;   /* an inverse DCT's multiplier (the dequantization table's entries) */
typedef int IFAST_MULT_TYPE;
#define IFAST_SCALE_BITS 2     /* the fast multipliers' fraction bits */

/* the sample range limit table seen from an IDCT: centered on 0 */
#define IDCT_range_limit(cinfo) ((cinfo)->sample_range_limit + CENTERJSAMPLE)
#define RANGE_MASK (MAXJSAMPLE * 4 + 3)

void jpeg_fdct_islow(DCTELEM *data);
void jpeg_fdct_ifast(DCTELEM *data);
void jpeg_idct_islow(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                     JDIMENSION output_col);
void jpeg_idct_ifast(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                     JDIMENSION output_col);
void jpeg_idct_4x4(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                   JDIMENSION output_col);
void jpeg_idct_2x2(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                   JDIMENSION output_col);
void jpeg_idct_1x1(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                   JDIMENSION output_col);

#define ONE ((long)1)
#define CONST_SCALE (ONE << CONST_BITS)
#define FIX(x) ((long)((x) * CONST_SCALE + 0.5))
#define DESCALE(x, n) (((x) + (ONE << ((n)-1))) >> (n))

#endif
