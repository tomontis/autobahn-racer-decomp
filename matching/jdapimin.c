/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's decompression API, the minimum part (jdapimin; orig
 * 0x43FE10-0x4403AF): creating and destroying a decompressor, the marker processors, reading the header and
 * consuming input, the decoding defaults, and finishing. Visual C++ 5.0 Professional SP3 /Ox (these functions differ
 * with VC6), compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its comments follow
 * the library's own (NOTICES.md); the structures are matching/jpegint.h. */
#include <string.h>
#include "jpegint.h"

/* orig 0x43FE10: a decompressor with the caller's error manager; version 61 and the struct's size checked */
void jpeg_CreateDecompress(j_decompress_ptr cinfo, int version, size_t structsize)
{
    int i;

    cinfo->mem = NULL;
    if (version != RE_JPEG_LIB_VERSION)
        ERREXIT2(cinfo, JERR_BAD_LIB_VERSION, RE_JPEG_LIB_VERSION, version);
    if (structsize != sizeof(struct jpeg_decompress_struct))
        ERREXIT2(cinfo, JERR_BAD_STRUCT_SIZE, (int)sizeof(struct jpeg_decompress_struct), (int)structsize);
    {
        struct jpeg_error_mgr *err = cinfo->err;
        memset(cinfo, 0, sizeof(struct jpeg_decompress_struct));
        cinfo->err = err;
    }
    cinfo->is_decompressor = 1;
    jinit_memory_mgr((j_common_ptr)cinfo);
    cinfo->progress = NULL;
    cinfo->src = NULL;
    for (i = 0; i < NUM_QUANT_TBLS; i++)
        cinfo->quant_tbl_ptrs[i] = NULL;
    for (i = 0; i < NUM_HUFF_TBLS; i++) {
        cinfo->dc_huff_tbl_ptrs[i] = NULL;
        cinfo->ac_huff_tbl_ptrs[i] = NULL;
    }
    jinit_marker_reader(cinfo);
    jinit_input_controller(cinfo);
    cinfo->global_state = DSTATE_START;
}

/* orig 0x43FEE0 */
void jpeg_destroy_decompress(j_decompress_ptr cinfo)
{
    jpeg_destroy((j_common_ptr)cinfo);
}

/* orig 0x43FEF0 */
void jpeg_abort_decompress(j_decompress_ptr cinfo)
{
    jpeg_abort((j_common_ptr)cinfo);
}

/* orig 0x43FF00: a COM or APPn handler; error 67 (unknown marker) for any other */
void jpeg_set_marker_processor(j_decompress_ptr cinfo, int marker_code, boolean (*routine)(j_decompress_ptr))
{
    if (marker_code == 0xFE)
        cinfo->marker->process_COM = routine;
    else if (marker_code >= 0xE0 && marker_code <= 0xEF)
        cinfo->marker->process_APPn[marker_code - 0xE0] = routine;
    else
        ERREXIT1(cinfo, JERR_UNKNOWN_MARKER, marker_code);
}

/* orig 0x4400B0: the decoding defaults once the header is read; the JPEG colour space guessed from the JFIF and
 * Adobe markers or the component IDs */
static void default_decompress_parms(j_decompress_ptr cinfo)
{
    switch (cinfo->num_components) {
    case 1:
        cinfo->jpeg_color_space = JCS_GRAYSCALE;
        cinfo->out_color_space = JCS_GRAYSCALE;
        break;
    case 3:
        if (cinfo->saw_JFIF_marker) {
            cinfo->jpeg_color_space = JCS_YCbCr;
        } else if (cinfo->saw_Adobe_marker) {
            switch (cinfo->Adobe_transform) {
            case 0:
                cinfo->jpeg_color_space = JCS_RGB;
                break;
            case 1:
                cinfo->jpeg_color_space = JCS_YCbCr;
                break;
            default:
                WARNMS1(cinfo, JWRN_ADOBE_XFORM, cinfo->Adobe_transform);
                cinfo->jpeg_color_space = JCS_YCbCr;
                break;
            }
        } else {
            int cid0 = cinfo->comp_info[0].component_id;
            int cid1 = cinfo->comp_info[1].component_id;
            int cid2 = cinfo->comp_info[2].component_id;
            if (cid0 == 1 && cid1 == 2 && cid2 == 3)
                cinfo->jpeg_color_space = JCS_YCbCr;
            else if (cid0 == 82 && cid1 == 71 && cid2 == 66)
                cinfo->jpeg_color_space = JCS_RGB;
            else {
                TRACEMS3(cinfo, 1, 0x6B, cid0, cid1, cid2);
                cinfo->jpeg_color_space = JCS_YCbCr;
            }
        }
        cinfo->out_color_space = JCS_RGB;
        break;
    case 4:
        if (cinfo->saw_Adobe_marker) {
            switch (cinfo->Adobe_transform) {
            case 0:
                cinfo->jpeg_color_space = JCS_CMYK;
                break;
            case 2:
                cinfo->jpeg_color_space = JCS_YCCK;
                break;
            default:
                WARNMS1(cinfo, JWRN_ADOBE_XFORM, cinfo->Adobe_transform);
                cinfo->jpeg_color_space = JCS_YCCK;
                break;
            }
        } else {
            cinfo->jpeg_color_space = JCS_CMYK;
        }
        cinfo->out_color_space = JCS_CMYK;
        break;
    default:
        cinfo->jpeg_color_space = JCS_UNKNOWN;
        cinfo->out_color_space = JCS_UNKNOWN;
        break;
    }
    cinfo->scale_num = 1;
    cinfo->scale_denom = 1;
    cinfo->output_gamma = 1.0;
    cinfo->buffered_image = 0;
    cinfo->raw_data_out = 0;
    cinfo->dct_method = JDCT_ISLOW;
    cinfo->do_fancy_upsampling = 1;
    cinfo->do_block_smoothing = 1;
    cinfo->quantize_colors = 0;
    cinfo->dither_mode = 2;
    cinfo->two_pass_quantize = 0;
    cinfo->desired_number_of_colors = 256;
    cinfo->colormap = NULL;
    cinfo->enable_1pass_quant = 0;
    cinfo->enable_external_quant = 0;
    cinfo->enable_2pass_quant = 0;
}

/* orig 0x43FF60: 1 header read (an image follows), 2 tables only, 0 suspended; error 50 (no image) for tables only
 * when an image is required */
int jpeg_read_header(j_decompress_ptr cinfo, boolean require_image)
{
    int retcode;

    if (cinfo->global_state != DSTATE_START && cinfo->global_state != DSTATE_INHEADER)
        ERREXIT1(cinfo, JERR_BAD_STATE, cinfo->global_state);
    retcode = jpeg_consume_input(cinfo);
    switch (retcode) {
    case JPEG_REACHED_SOS:
        retcode = JPEG_HEADER_OK;
        break;
    case JPEG_REACHED_EOI:
        if (require_image)
            ERREXIT(cinfo, JERR_NO_IMAGE);
        jpeg_abort((j_common_ptr)cinfo);
        retcode = JPEG_HEADER_TABLES_ONLY;
        break;
    case JPEG_SUSPENDED:
        break;
    }
    return retcode;
}

/* orig 0x43FFE0: the input controller's step; the header's defaults set when the first scan starts */
int jpeg_consume_input(j_decompress_ptr cinfo)
{
    int retcode = JPEG_SUSPENDED;

    switch (cinfo->global_state) {
    case DSTATE_START:
        (*cinfo->inputctl->reset_input_controller)(cinfo);
        (*cinfo->src->init_source)(cinfo);
        cinfo->global_state = DSTATE_INHEADER;
        /* fall through */
    case DSTATE_INHEADER:
        retcode = (*cinfo->inputctl->consume_input)(cinfo);
        if (retcode == JPEG_REACHED_SOS) {
            default_decompress_parms(cinfo);
            cinfo->global_state = DSTATE_READY;
        }
        break;
    case DSTATE_READY:
        retcode = JPEG_REACHED_SOS;
        break;
    case DSTATE_PRELOAD:
    case DSTATE_PRESCAN:
    case DSTATE_SCANNING:
    case DSTATE_RAW_OK:
    case DSTATE_BUFIMAGE:
    case DSTATE_BUFPOST:
    case DSTATE_STOPPING:
        retcode = (*cinfo->inputctl->consume_input)(cinfo);
        break;
    default:
        ERREXIT1(cinfo, JERR_BAD_STATE, cinfo->global_state);
    }
    return retcode;
}

/* orig 0x440260: whether the input reached the end of the image; error 18 (bad state) outside the decoding
 * states 200-210 */
boolean jpeg_input_complete(j_decompress_ptr cinfo)
{
    if (cinfo->global_state < DSTATE_START || cinfo->global_state > DSTATE_STOPPING)
        ERREXIT1(cinfo, JERR_BAD_STATE, cinfo->global_state);
    return cinfo->inputctl->eoi_reached;
}

/* orig 0x4402A0: once the header is read */
boolean jpeg_has_multiple_scans(j_decompress_ptr cinfo)
{
    if (cinfo->global_state < DSTATE_READY || cinfo->global_state > DSTATE_STOPPING)
        ERREXIT1(cinfo, JERR_BAD_STATE, cinfo->global_state);
    return cinfo->inputctl->has_multiple_scans;
}

/* orig 0x4402E0: the rest of the input read to the end of the image, the source closed and the decompressor reset;
 * 0 when suspended; error 66 (too little data) when scanlines are left */
boolean jpeg_finish_decompress(j_decompress_ptr cinfo)
{
    if ((cinfo->global_state == DSTATE_SCANNING || cinfo->global_state == DSTATE_RAW_OK) && !cinfo->buffered_image) {
        if (cinfo->output_scanline < cinfo->output_height)
            ERREXIT(cinfo, JERR_TOO_LITTLE_DATA);
        (*cinfo->master->finish_output_pass)(cinfo);
        cinfo->global_state = DSTATE_STOPPING;
    } else if (cinfo->global_state == DSTATE_BUFIMAGE) {
        cinfo->global_state = DSTATE_STOPPING;
    } else if (cinfo->global_state != DSTATE_STOPPING) {
        ERREXIT1(cinfo, JERR_BAD_STATE, cinfo->global_state);
    }
    while (!cinfo->inputctl->eoi_reached) {
        if ((*cinfo->inputctl->consume_input)(cinfo) == JPEG_SUSPENDED)
            return 0;
    }
    (*cinfo->src->term_source)(cinfo);
    jpeg_abort((j_common_ptr)cinfo);
    return 1;
}
