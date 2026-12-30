/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's compression API, the minimum part (jcapimin; orig
 * 0x4411E0-0x4414EF): creating and destroying a compressor, table suppression, finishing, and writing markers or a
 * tables-only stream. Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its
 * names, structure and many of its comments follow the library's own (NOTICES.md); the structures are
 * matching/jpegint.h. */
#include <string.h>
#include "jpegint.h"

/* orig 0x4411E0: a compressor with the caller's error manager; version 61 and the struct's size checked */
void jpeg_CreateCompress(j_compress_ptr cinfo, int version, size_t structsize)
{
    int i;

    cinfo->mem = NULL;
    if (version != RE_JPEG_LIB_VERSION)
        ERREXIT2(cinfo, JERR_BAD_LIB_VERSION, RE_JPEG_LIB_VERSION, version);
    if (structsize != sizeof(struct jpeg_compress_struct))
        ERREXIT2(cinfo, JERR_BAD_STRUCT_SIZE, (int)sizeof(struct jpeg_compress_struct), (int)structsize);
    {
        struct jpeg_error_mgr *err = cinfo->err;
        memset(cinfo, 0, sizeof(struct jpeg_compress_struct));
        cinfo->err = err;
    }
    cinfo->is_decompressor = 0;
    jinit_memory_mgr((j_common_ptr)cinfo);
    cinfo->progress = NULL;
    cinfo->dest = NULL;
    cinfo->comp_info = NULL;
    for (i = 0; i < NUM_QUANT_TBLS; i++)
        cinfo->quant_tbl_ptrs[i] = NULL;
    for (i = 0; i < NUM_HUFF_TBLS; i++) {
        cinfo->dc_huff_tbl_ptrs[i] = NULL;
        cinfo->ac_huff_tbl_ptrs[i] = NULL;
    }
    cinfo->input_gamma = 1.0;
    cinfo->global_state = CSTATE_START;
}

/* orig 0x4412A0 */
void jpeg_destroy_compress(j_compress_ptr cinfo)
{
    jpeg_destroy((j_common_ptr)cinfo);
}

/* orig 0x4412B0 */
void jpeg_abort_compress(j_compress_ptr cinfo)
{
    jpeg_abort((j_common_ptr)cinfo);
}

/* orig 0x4412C0: every defined table marked as sent (or not) */
void jpeg_suppress_tables(j_compress_ptr cinfo, boolean suppress)
{
    int i;
    JQUANT_TBL *qtbl;
    JHUFF_TBL *htbl;

    for (i = 0; i < NUM_QUANT_TBLS; i++) {
        if ((qtbl = cinfo->quant_tbl_ptrs[i]) != NULL)
            qtbl->sent_table = suppress;
    }
    for (i = 0; i < NUM_HUFF_TBLS; i++) {
        if ((htbl = cinfo->dc_huff_tbl_ptrs[i]) != NULL)
            htbl->sent_table = suppress;
        if ((htbl = cinfo->ac_huff_tbl_ptrs[i]) != NULL)
            htbl->sent_table = suppress;
    }
}

/* orig 0x441310: the last pass finished (and any further passes the master asks for), the trailer written and the
 * image released; error 66 (too little data) when scanlines are left, 22 (can't suspend) from a further pass */
void jpeg_finish_compress(j_compress_ptr cinfo)
{
    JDIMENSION iMCU_row;

    if (cinfo->global_state == CSTATE_SCANNING || cinfo->global_state == CSTATE_RAW_OK) {
        if (cinfo->next_scanline < cinfo->image_height)
            ERREXIT(cinfo, JERR_TOO_LITTLE_DATA);
        (*cinfo->master->finish_pass)(cinfo);
    } else if (cinfo->global_state != CSTATE_WRCOEFS)
        ERREXIT1(cinfo, JERR_BAD_STATE, cinfo->global_state);
    while (!cinfo->master->is_last_pass) {
        (*cinfo->master->prepare_for_pass)(cinfo);
        for (iMCU_row = 0; iMCU_row < cinfo->total_iMCU_rows; iMCU_row++) {
            if (cinfo->progress != NULL) {
                cinfo->progress->pass_counter = (long)iMCU_row;
                cinfo->progress->pass_limit = (long)cinfo->total_iMCU_rows;
                (*cinfo->progress->progress_monitor)((j_common_ptr)cinfo);
            }
            if (!(*cinfo->coef->compress_data)(cinfo, (JSAMPIMAGE)NULL))
                ERREXIT(cinfo, JERR_CANT_SUSPEND);
        }
        (*cinfo->master->finish_pass)(cinfo);
    }
    (*cinfo->marker->write_file_trailer)(cinfo);
    (*cinfo->dest->term_destination)(cinfo);
    jpeg_abort((j_common_ptr)cinfo);
}

/* orig 0x441420: a marker after the file header (SOI, JFIF, Adobe) and before the frame and scan headers, which are
 * written with the first scanline */
void jpeg_write_marker(j_compress_ptr cinfo, int marker, const JOCTET *dataptr, unsigned int datalen)
{
    if (cinfo->next_scanline != 0 ||
        (cinfo->global_state != CSTATE_SCANNING && cinfo->global_state != CSTATE_RAW_OK &&
         cinfo->global_state != CSTATE_WRCOEFS))
        ERREXIT1(cinfo, JERR_BAD_STATE, cinfo->global_state);
    (*cinfo->marker->write_any_marker)(cinfo, marker, dataptr, datalen);
}

/* orig 0x441480: a tables-only (abbreviated table specification) stream */
void jpeg_write_tables(j_compress_ptr cinfo)
{
    if (cinfo->global_state != CSTATE_START)
        ERREXIT1(cinfo, JERR_BAD_STATE, cinfo->global_state);
    (*cinfo->err->reset_error_mgr)((j_common_ptr)cinfo);
    (*cinfo->dest->init_destination)(cinfo);
    jinit_marker_writer(cinfo);
    (*cinfo->marker->write_tables_only)(cinfo);
    (*cinfo->dest->term_destination)(cinfo);
    jpeg_abort((j_common_ptr)cinfo);
}
