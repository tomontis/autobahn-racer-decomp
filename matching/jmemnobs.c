/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's memory system without backing store (jmemnobs; orig
 * 0x454FB0-0x45503F): malloc and free for all objects, unlimited memory reported, and a temporary file refused.
 * Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and
 * many of its comments follow the library's own (NOTICES.md); the structures are matching/jpegint.h and
 * matching/jmemsys.h. */
#include "jpegint.h"
#include "jmemsys.h"

/* orig 0x454FB0 */
void *jpeg_get_small(j_common_ptr cinfo, size_t sizeofobject)
{
    return (void *)malloc(sizeofobject);
}

/* orig 0x454FC0 */
void jpeg_free_small(j_common_ptr cinfo, void *object, size_t sizeofobject)
{
    free(object);
}

/* orig 0x454FD0 */
void *jpeg_get_large(j_common_ptr cinfo, size_t sizeofobject)
{
    return (void *)malloc(sizeofobject);
}

/* orig 0x454FE0 */
void jpeg_free_large(j_common_ptr cinfo, void *object, size_t sizeofobject)
{
    free(object);
}

/* orig 0x454FF0: all that is asked for */
long jpeg_mem_available(j_common_ptr cinfo, long min_bytes_needed, long max_bytes_needed, long already_allocated)
{
    return max_bytes_needed;
}

/* orig 0x455000: error 48 (no backing store) */
void jpeg_open_backing_store(j_common_ptr cinfo, backing_store_ptr info, long total_bytes_needed)
{
    ERREXIT(cinfo, JERR_NO_BACKING_STORE);
}

/* orig 0x455020: no default memory limit */
long jpeg_mem_init(j_common_ptr cinfo)
{
    return 0;
}

/* orig 0x455030 */
void jpeg_mem_term(j_common_ptr cinfo)
{
}
