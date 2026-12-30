/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's compression main buffer controller (jcmainct; orig
 * 0x456140-0x4562CF): one iMCU row of downsampled data per component, handed to the coefficient controller when
 * full, with suspension tracked so a row is sent again. Built without the full-image buffer (error 4, bad buffer
 * mode). Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure
 * and many of its comments follow the library's own (NOTICES.md); the structures are matching/jpegint.h. */
#include "jpegint.h"

typedef struct {
    struct jpeg_c_main_controller pub; /* +0x00 */
    JDIMENSION cur_iMCU_row;           /* +0x08 */
    JDIMENSION rowgroup_ctr;           /* +0x0C */
    boolean suspended;                 /* +0x10 */
    int pass_mode;                     /* +0x14 */
    JSAMPARRAY buffer[MAX_COMPONENTS]; /* +0x18 */
} my_c_main_controller;                  /* 0x40 */

typedef my_c_main_controller *my_c_main_ptr;

static void process_data_simple_main(j_compress_ptr cinfo, JSAMPARRAY input_buf, JDIMENSION *in_row_ctr,
                                     JDIMENSION in_rows_avail);

/* orig 0x4561D0: nothing for raw data; else from the first iMCU row, pass-through only */
static void start_pass_main(j_compress_ptr cinfo, int pass_mode)
{
    my_c_main_ptr mainp = (my_c_main_ptr)cinfo->main;

    if (cinfo->raw_data_in)
        return;
    mainp->cur_iMCU_row = 0;
    mainp->rowgroup_ctr = 0;
    mainp->suspended = 0;
    mainp->pass_mode = pass_mode;
    switch (pass_mode) {
    case JBUF_PASS_THRU:
        mainp->pub.process_data = process_data_simple_main;
        break;
    default:
        ERREXIT(cinfo, JERR_BAD_BUFFER_MODE);
        break;
    }
}

/* orig 0x456220: rows from the preprocessor until an iMCU row is full, then to the coefficient controller; on its
 * suspension the last input row is counted back once, and forward again when it goes through */
static void process_data_simple_main(j_compress_ptr cinfo, JSAMPARRAY input_buf, JDIMENSION *in_row_ctr,
                                     JDIMENSION in_rows_avail)
{
    my_c_main_ptr mainp = (my_c_main_ptr)cinfo->main;

    while (mainp->cur_iMCU_row < cinfo->total_iMCU_rows) {
        if (mainp->rowgroup_ctr < DCTSIZE)
            (*cinfo->prep->pre_process_data)(cinfo, input_buf, in_row_ctr, in_rows_avail, mainp->buffer,
                                             &mainp->rowgroup_ctr, (JDIMENSION)DCTSIZE);
        if (mainp->rowgroup_ctr != DCTSIZE)
            return;
        if (!(*cinfo->coef->compress_data)(cinfo, mainp->buffer)) {
            if (!mainp->suspended) {
                (*in_row_ctr)--;
                mainp->suspended = 1;
            }
            return;
        }
        if (mainp->suspended) {
            (*in_row_ctr)++;
            mainp->suspended = 0;
        }
        mainp->rowgroup_ctr = 0;
        mainp->cur_iMCU_row++;
    }
}

/* orig 0x456140: the controller (pool 1) and, unless raw data is supplied, one iMCU row strip per component */
void jinit_c_main_controller(j_compress_ptr cinfo, boolean need_full_buffer)
{
    my_c_main_ptr mainp;
    int ci;
    jpeg_component_info *compptr;

    mainp = (my_c_main_ptr)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE, sizeof(my_c_main_controller));
    cinfo->main = (struct jpeg_c_main_controller *)mainp;
    mainp->pub.start_pass = start_pass_main;
    if (cinfo->raw_data_in)
        return;
    if (need_full_buffer) {
        ERREXIT(cinfo, JERR_BAD_BUFFER_MODE);
    } else {
        for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
            mainp->buffer[ci] = (*cinfo->mem->alloc_sarray)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                            compptr->width_in_blocks * DCTSIZE,
                                                            (JDIMENSION)(compptr->v_samp_factor * DCTSIZE));
        }
    }
}
