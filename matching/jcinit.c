/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's compressor start-up (jcinit; orig 0x44F930-0x44FA01): every
 * compression module initialised, the virtual arrays realised and the file header written. This build has no
 * arithmetic coder and no progressive Huffman encoder. Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * structures are matching/jpegint.h. */
#include "jpegint.h"

/* orig 0x44F930: master control for full compression, the input-side modules unless raw data is supplied, the
 * forward DCT, the Huffman encoder (error 1 for arithmetic coding, 47 for progressive mode: not compiled), the
 * coefficient controller (buffered for multiple scans or optimised tables), the main controller and the marker
 * writer */
void jinit_compress_master(j_compress_ptr cinfo)
{
    jinit_c_master_control(cinfo, 0);
    if (!cinfo->raw_data_in) {
        jinit_color_converter(cinfo);
        jinit_downsampler(cinfo);
        jinit_c_prep_controller(cinfo, 0);
    }
    jinit_forward_dct(cinfo);
    if (cinfo->arith_code) {
        ERREXIT(cinfo, JERR_ARITH_NOTIMPL);
    } else {
        if (cinfo->progressive_mode) {
            ERREXIT(cinfo, JERR_NOT_COMPILED);
        } else
            jinit_huff_encoder(cinfo);
    }
    jinit_c_coef_controller(cinfo, (boolean)(cinfo->num_scans > 1 || cinfo->optimize_coding));
    jinit_c_main_controller(cinfo, 0);
    jinit_marker_writer(cinfo);
    (*cinfo->mem->realize_virt_arrays)((j_common_ptr)cinfo);
    (*cinfo->marker->write_file_header)(cinfo);
}
