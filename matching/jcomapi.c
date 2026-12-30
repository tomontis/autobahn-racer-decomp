/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's API shared by compressor and decompressor (jcomapi; orig
 * 0x44A7A0-0x44A83F): aborting and destroying an object, and the quantization and Huffman table allocators. Visual
 * C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of
 * its comments follow the library's own (NOTICES.md); the structures are matching/jpegint.h. */
#include "jpegint.h"

/* orig 0x44A7A0: every pool but the permanent one freed, the object back in its start state */
void jpeg_abort(j_common_ptr cinfo)
{
    int pool;

    for (pool = JPOOL_NUMPOOLS - 1; pool > JPOOL_PERMANENT; pool--)
        (*cinfo->mem->free_pool)(cinfo, pool);
    cinfo->global_state = cinfo->is_decompressor ? DSTATE_START : CSTATE_START;
}

/* orig 0x44A7D0: the memory manager's self-destruct (everything freed), the object unusable */
void jpeg_destroy(j_common_ptr cinfo)
{
    if (cinfo->mem != NULL)
        (*cinfo->mem->self_destruct)(cinfo);
    cinfo->mem = NULL;
    cinfo->global_state = 0;
}

/* orig 0x44A800: a quantization table (pool 0), not yet sent */
JQUANT_TBL *jpeg_alloc_quant_table(j_common_ptr cinfo)
{
    JQUANT_TBL *tbl;

    tbl = (JQUANT_TBL *)(*cinfo->mem->alloc_small)(cinfo, JPOOL_PERMANENT, sizeof(JQUANT_TBL));
    tbl->sent_table = 0;
    return tbl;
}

/* orig 0x44A820: a Huffman table (pool 0), not yet sent */
JHUFF_TBL *jpeg_alloc_huff_table(j_common_ptr cinfo)
{
    JHUFF_TBL *tbl;

    tbl = (JHUFF_TBL *)(*cinfo->mem->alloc_small)(cinfo, JPOOL_PERMANENT, sizeof(JHUFF_TBL));
    tbl->sent_table = 0;
    return tbl;
}
