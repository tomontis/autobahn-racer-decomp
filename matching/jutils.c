/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's utilities (jutils; orig 0x44A840-0x44A90F, the table at
 * 0x476F78): rounding, row and block copies, zeroing, and the zigzag-to-natural order (64 entries and 16 more for
 * corrupt data). Visual C++ 5.0 Professional SP3 /Ox (memcpy and memset inline), compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * table's values are the original's. */
#include "jpegint.h"

/* orig 0x476F78 */
const int jpeg_natural_order[DCTSIZE2 + 16] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63
};

/* orig 0x44A840: a / b rounded up (a >= 0, b > 0) */
long jdiv_round_up(long a, long b)
{
    return (a + b - 1L) / b;
}

/* orig 0x44A850: a rounded up to a multiple of b */
long jround_up(long a, long b)
{
    a += b - 1L;
    return a - (a % b);
}

/* orig 0x44A870: num_rows sample rows copied (num_cols samples each) */
void jcopy_sample_rows(JSAMPARRAY input_array, int source_row, JSAMPARRAY output_array, int dest_row, int num_rows,
                       JDIMENSION num_cols)
{
    JSAMPROW inptr, outptr;
    size_t count = (size_t)(num_cols * sizeof(JSAMPLE));
    int row;

    input_array += source_row;
    output_array += dest_row;
    for (row = num_rows; row > 0; row--) {
        inptr = *input_array++;
        outptr = *output_array++;
        memcpy(outptr, inptr, count);
    }
}

/* orig 0x44A8C0: num_blocks coefficient blocks copied */
void jcopy_block_row(JBLOCKROW input_row, JBLOCKROW output_row, JDIMENSION num_blocks)
{
    memcpy(output_row, input_row, num_blocks * (DCTSIZE2 * sizeof(JCOEF)));
}

/* orig 0x44A8F0 */
void jzero_far(void *target, size_t bytestozero)
{
    memset(target, 0, bytestozero);
}
