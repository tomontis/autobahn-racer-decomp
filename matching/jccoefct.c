/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's compression coefficient buffer controller (jccoefct; orig
 * 0x4562D0-0x45665F): one MCU's blocks at a time through the forward DCT and the entropy encoder, with dummy blocks
 * past the right and bottom edges, resumable after the encoder suspends. Built without the full-image buffer (error
 * 4, bad buffer mode). Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its
 * names, structure and many of its comments follow the library's own (NOTICES.md); the structures are
 * matching/jpegint.h. */
#include "jpegint.h"

typedef struct {
    struct jpeg_c_coef_controller pub;            /* +0x00 */
    JDIMENSION iMCU_row_num;                      /* +0x08 */
    JDIMENSION mcu_ctr;                           /* +0x0C */
    int MCU_vert_offset;                          /* +0x10 */
    int MCU_rows_per_iMCU_row;                    /* +0x14 */
    JBLOCKROW MCU_buffer[C_MAX_BLOCKS_IN_MCU];    /* +0x18 */
    jvirt_barray_ptr whole_image[MAX_COMPONENTS]; /* +0x40 */
} my_c_coef_controller;                           /* 0x68 */

typedef my_c_coef_controller *my_c_coef_ptr;

static boolean compress_data(j_compress_ptr cinfo, JSAMPIMAGE input_buf);

/* orig 0x4563A0: MCU rows in this iMCU row: 1 for an interleaved scan, else the component's block rows (fewer in
 * the last one) */
static void start_iMCU_row(j_compress_ptr cinfo)
{
    my_c_coef_ptr coef = (my_c_coef_ptr)cinfo->coef;

    if (cinfo->comps_in_scan > 1) {
        coef->MCU_rows_per_iMCU_row = 1;
    } else {
        if (coef->iMCU_row_num < (cinfo->total_iMCU_rows - 1))
            coef->MCU_rows_per_iMCU_row = cinfo->cur_comp_info[0]->v_samp_factor;
        else
            coef->MCU_rows_per_iMCU_row = cinfo->cur_comp_info[0]->last_row_height;
    }
    coef->mcu_ctr = 0;
    coef->MCU_vert_offset = 0;
}

/* orig 0x456340: from the first iMCU row, pass-through only */
static void start_pass_coef(j_compress_ptr cinfo, int pass_mode)
{
    my_c_coef_ptr coef = (my_c_coef_ptr)cinfo->coef;

    coef->iMCU_row_num = 0;
    start_iMCU_row(cinfo);
    switch (pass_mode) {
    case JBUF_PASS_THRU:
        if (coef->whole_image[0] != NULL)
            ERREXIT(cinfo, JERR_BAD_BUFFER_MODE);
        coef->pub.compress_data = compress_data;
        break;
    default:
        ERREXIT(cinfo, JERR_BAD_BUFFER_MODE);
        break;
    }
}

/* orig 0x4563F0: the iMCU row's MCUs from where a suspension left off; blocks past the right edge are zeroed with
 * the DC of the block on their left, dummy block rows at the bottom with the DC of the block before them */
static boolean compress_data(j_compress_ptr cinfo, JSAMPIMAGE input_buf)
{
    my_c_coef_ptr coef = (my_c_coef_ptr)cinfo->coef;
    JDIMENSION MCU_col_num;
    JDIMENSION last_MCU_col = cinfo->MCUs_per_row - 1;
    JDIMENSION last_iMCU_row = cinfo->total_iMCU_rows - 1;
    int blkn, bi, ci, yindex, yoffset, blockcnt;
    JDIMENSION ypos, xpos;
    jpeg_component_info *compptr;

    for (yoffset = coef->MCU_vert_offset; yoffset < coef->MCU_rows_per_iMCU_row; yoffset++) {
        for (MCU_col_num = coef->mcu_ctr; MCU_col_num <= last_MCU_col; MCU_col_num++) {
            blkn = 0;
            for (ci = 0; ci < cinfo->comps_in_scan; ci++) {
                compptr = cinfo->cur_comp_info[ci];
                blockcnt = (MCU_col_num < last_MCU_col) ? compptr->MCU_width : compptr->last_col_width;
                xpos = MCU_col_num * compptr->MCU_sample_width;
                ypos = yoffset * DCTSIZE;
                for (yindex = 0; yindex < compptr->MCU_height; yindex++) {
                    if (coef->iMCU_row_num < last_iMCU_row || yoffset + yindex < compptr->last_row_height) {
                        (*cinfo->fdct->forward_DCT)(cinfo, compptr, input_buf[ci], coef->MCU_buffer[blkn], ypos, xpos,
                                                    (JDIMENSION)blockcnt);
                        if (blockcnt < compptr->MCU_width) {
                            jzero_far((void *)coef->MCU_buffer[blkn + blockcnt],
                                      (compptr->MCU_width - blockcnt) * sizeof(JBLOCK));
                            for (bi = blockcnt; bi < compptr->MCU_width; bi++) {
                                coef->MCU_buffer[blkn + bi][0][0] = coef->MCU_buffer[blkn + bi - 1][0][0];
                            }
                        }
                    } else {
                        jzero_far((void *)coef->MCU_buffer[blkn], compptr->MCU_width * sizeof(JBLOCK));
                        for (bi = 0; bi < compptr->MCU_width; bi++) {
                            coef->MCU_buffer[blkn + bi][0][0] = coef->MCU_buffer[blkn - 1][0][0];
                        }
                    }
                    blkn += compptr->MCU_width;
                    ypos += DCTSIZE;
                }
            }
            if (!(*cinfo->entropy->encode_mcu)(cinfo, coef->MCU_buffer)) {
                coef->MCU_vert_offset = yoffset;
                coef->mcu_ctr = MCU_col_num;
                return 0;
            }
        }
        coef->mcu_ctr = 0;
    }
    coef->iMCU_row_num++;
    start_iMCU_row(cinfo);
    return 1;
}

/* orig 0x4562D0: the controller (pool 1) and one MCU's blocks (pool 1, large) */
void jinit_c_coef_controller(j_compress_ptr cinfo, boolean need_full_buffer)
{
    my_c_coef_ptr coef;

    coef = (my_c_coef_ptr)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE, sizeof(my_c_coef_controller));
    cinfo->coef = (struct jpeg_c_coef_controller *)coef;
    coef->pub.start_pass = start_pass_coef;
    if (need_full_buffer) {
        ERREXIT(cinfo, JERR_BAD_BUFFER_MODE);
    } else {
        JBLOCKROW buffer;
        int i;

        buffer = (JBLOCKROW)(*cinfo->mem->alloc_large)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                        C_MAX_BLOCKS_IN_MCU * sizeof(JBLOCK));
        for (i = 0; i < C_MAX_BLOCKS_IN_MCU; i++) {
            coef->MCU_buffer[i] = buffer + i;
        }
        coef->whole_image[0] = NULL;
    }
}
