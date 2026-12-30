/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's decompression postprocessing controller (jdpostct; orig
 * 0x44DAA0-0x44DC1F): upsampling straight to the caller, or through a strip buffer into one-pass colour
 * quantization. Built without two-pass quantization. Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * structures are matching/jpegint.h. */
#include "jpegint.h"

typedef my_post_controller *my_post_ptr;

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders and registers by
 * how many identifiers the file has declared, and jinit_d_post_controller's buffer-width product comes out as in the
 * original with 2 to 9 more (scanned with dummy declarations). Never defined or used. */
extern int jdpostct_decl_1, jdpostct_decl_2, jdpostct_decl_3;

static void post_process_1pass(j_decompress_ptr cinfo, JSAMPIMAGE input_buf, JDIMENSION *in_row_group_ctr,
                               JDIMENSION in_row_groups_avail, JSAMPARRAY output_buf, JDIMENSION *out_row_ctr,
                               JDIMENSION out_rows_avail);

/* orig 0x44DB10: pass-through only (error 4 otherwise): the upsampler writes to the caller directly, or through
 * the strip buffer when colours are quantized */
static void start_pass_dpost(j_decompress_ptr cinfo, int pass_mode)
{
    my_post_ptr post = (my_post_ptr)cinfo->post;

    switch (pass_mode) {
    case JBUF_PASS_THRU:
        if (cinfo->quantize_colors) {
            post->pub.post_process_data = post_process_1pass;
            if (post->buffer == NULL) {
                post->buffer = (*cinfo->mem->access_virt_sarray)((j_common_ptr)cinfo, post->whole_image,
                                                                 (JDIMENSION)0, post->strip_height, 1);
            }
        } else {
            post->pub.post_process_data = cinfo->upsample->upsample;
        }
        break;
    default:
        ERREXIT(cinfo, JERR_BAD_BUFFER_MODE);
        break;
    }
    post->starting_row = post->next_row = 0;
}

/* orig 0x44DBA0: a strip upsampled, then quantized into the caller's rows */
static void post_process_1pass(j_decompress_ptr cinfo, JSAMPIMAGE input_buf, JDIMENSION *in_row_group_ctr,
                               JDIMENSION in_row_groups_avail, JSAMPARRAY output_buf, JDIMENSION *out_row_ctr,
                               JDIMENSION out_rows_avail)
{
    my_post_ptr post = (my_post_ptr)cinfo->post;
    JDIMENSION num_rows, max_rows;

    max_rows = out_rows_avail - *out_row_ctr;
    if (max_rows > post->strip_height)
        max_rows = post->strip_height;
    num_rows = 0;
    (*cinfo->upsample->upsample)(cinfo, input_buf, in_row_group_ctr, in_row_groups_avail, post->buffer, &num_rows,
                                 max_rows);
    (*cinfo->cquantize->color_quantize)(cinfo, post->buffer, output_buf + *out_row_ctr, (int)num_rows);
    *out_row_ctr += num_rows;
}

/* orig 0x44DAA0: the controller (pool 1) and, for quantized output, a strip buffer of max_v_samp_factor rows;
 * error 4 for a full-image buffer */
void jinit_d_post_controller(j_decompress_ptr cinfo, boolean need_full_buffer)
{
    my_post_ptr post;

    post = (my_post_ptr)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE, sizeof(my_post_controller));
    cinfo->post = (struct jpeg_d_post_controller *)post;
    post->pub.start_pass = start_pass_dpost;
    post->whole_image = NULL;
    post->buffer = NULL;
    if (cinfo->quantize_colors) {
        post->strip_height = (JDIMENSION)cinfo->max_v_samp_factor;
        if (need_full_buffer) {
            ERREXIT(cinfo, JERR_BAD_BUFFER_MODE);
        } else {
            post->buffer = (*cinfo->mem->alloc_sarray)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                       cinfo->output_width * cinfo->out_color_components,
                                                       post->strip_height);
        }
    }
}
