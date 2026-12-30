/* Matching decompilation: ALIBI's libjpeg data source (orig 0x440F20-0x4410DF), in place of the library's stdio one:
 * the JPEG is one memory block (an ar.dat member) held in module globals and copied out through a 4 KB buffer as a
 * file source would read it. Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py.
 * Written from the disassembly; the structures are matching/jpegint.h. */
#include <string.h>
#include "jpegint.h"

#define INPUT_BUF_SIZE 4096


/* zero-initialised: VC5 C puts these in definition order, the original's; plain uninitialised statics came out
 * src_size, src_pos, src_data */
static const JOCTET *src_data = 0;  /* orig 0x5BC068 */
static uint32_t src_size = 0;       /* orig 0x5BC06C */
static uint32_t src_pos = 0;        /* orig 0x5BC070 */

/* orig 0x440FB0 */
static void init_source(j_decompress_ptr cinfo)
{
    ((my_source_mgr *)cinfo->src)->start_of_file = 1;
}

/* orig 0x440FC0: the next 4 KB; past the end, a fake EOI marker (with a warning), or error 41 (empty input) for
 * an empty block */
static boolean fill_input_buffer(j_decompress_ptr cinfo)
{
    my_source_mgr *src = (my_source_mgr *)cinfo->src;
    uint32_t nbytes = INPUT_BUF_SIZE;

    if (src_pos + INPUT_BUF_SIZE > src_size)
        nbytes = src_size - src_pos;
    memcpy(src->buffer, src_data + src_pos, nbytes);
    src_pos += nbytes;
    if ((int32_t)src_pos > (int32_t)src_size)
        src_pos = src_size;
    if (nbytes <= 0) {
        if (src->start_of_file)
            ERREXIT(cinfo, JERR_INPUT_EMPTY);
        WARNMS(cinfo, JWRN_JPEG_EOF);
        src->buffer[0] = 0xFF;
        src->buffer[1] = 0xD9;
        nbytes = 2;
    }
    src->pub.next_input_byte = src->buffer;
    src->pub.bytes_in_buffer = nbytes;
    src->start_of_file = 0;
    return 1;
}

/* orig 0x441090 */
static void skip_input_data(j_decompress_ptr cinfo, long num_bytes)
{
    my_source_mgr *src = (my_source_mgr *)cinfo->src;

    if (num_bytes > 0) {
        while (num_bytes > (long)src->pub.bytes_in_buffer) {
            num_bytes -= (long)src->pub.bytes_in_buffer;
            fill_input_buffer(cinfo);
        }
        src->pub.next_input_byte += (size_t)num_bytes;
        src->pub.bytes_in_buffer -= (size_t)num_bytes;
    }
}

/* orig 0x4410D0 */
static void term_source(j_decompress_ptr cinfo)
{
}

/* orig 0x440F20: the block to read; the source object (pool 0) and its buffer made on the first use */
void jpeg_alibi_mem_src(j_decompress_ptr cinfo, const JOCTET *data, uint32_t size)
{
    my_source_mgr *src;

    src_data = data;
    src_size = size;
    src_pos = 0;
    if (cinfo->src == NULL) {
        cinfo->src = (jpeg_source_mgr *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT,
                                                                    sizeof(my_source_mgr));
        src = (my_source_mgr *)cinfo->src;
        src->buffer = (JOCTET *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT,
                                                            INPUT_BUF_SIZE * sizeof(JOCTET));
    }
    src = (my_source_mgr *)cinfo->src;
    src->pub.init_source = init_source;
    src->pub.fill_input_buffer = fill_input_buffer;
    src->pub.skip_input_data = skip_input_data;
    src->pub.resync_to_restart = jpeg_resync_to_restart;
    src->pub.term_source = term_source;
    src->pub.bytes_in_buffer = 0;
    src->pub.next_input_byte = NULL;
}
