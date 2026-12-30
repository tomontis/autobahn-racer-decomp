/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's stdio destination (jdatadst; orig 0x441DB0-0x441ED5): the
 * compressed data written through a 4 KB buffer to a FILE (the game's static CRT). Visual C++ 5.0 Professional SP3
 * /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the
 * library's own (NOTICES.md); the structures are matching/jpegint.h. */
#include <stdio.h>
#include "jpegint.h"

#define OUTPUT_BUF_SIZE 4096

typedef struct {
    struct jpeg_destination_mgr pub;  /* +0x00 */
    FILE *outfile;                    /* +0x14 */
    JOCTET *buffer;                   /* +0x18 */
} my_destination_mgr;                 /* 0x1C */

/* orig 0x441DF0: the buffer (pool 1, the image's) */
static void init_destination(j_compress_ptr cinfo)
{
    my_destination_mgr *dest = (my_destination_mgr *)cinfo->dest;

    dest->buffer = (JOCTET *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                         OUTPUT_BUF_SIZE * sizeof(JOCTET));
    dest->pub.next_output_byte = dest->buffer;
    dest->pub.free_in_buffer = OUTPUT_BUF_SIZE;
}

/* orig 0x441E20: a full buffer written; error 36 (file write) on a short write */
static boolean empty_output_buffer(j_compress_ptr cinfo)
{
    my_destination_mgr *dest = (my_destination_mgr *)cinfo->dest;

    if (fwrite(dest->buffer, 1, OUTPUT_BUF_SIZE, dest->outfile) != (size_t)OUTPUT_BUF_SIZE)
        ERREXIT(cinfo, JERR_FILE_WRITE);
    dest->pub.next_output_byte = dest->buffer;
    dest->pub.free_in_buffer = OUTPUT_BUF_SIZE;
    return 1;
}

/* orig 0x441E70: the rest written and the file flushed; error 36 on a short write or a stream error */
static void term_destination(j_compress_ptr cinfo)
{
    my_destination_mgr *dest = (my_destination_mgr *)cinfo->dest;
    size_t datacount = OUTPUT_BUF_SIZE - dest->pub.free_in_buffer;

    if (datacount > 0) {
        if (fwrite(dest->buffer, 1, datacount, dest->outfile) != datacount)
            ERREXIT(cinfo, JERR_FILE_WRITE);
    }
    fflush(dest->outfile);
    if (ferror(dest->outfile))
        ERREXIT(cinfo, JERR_FILE_WRITE);
}

/* orig 0x441DB0: the destination object (pool 0) made on the first use */
void jpeg_stdio_dest(j_compress_ptr cinfo, FILE *outfile)
{
    my_destination_mgr *dest;

    if (cinfo->dest == NULL)
        cinfo->dest = (struct jpeg_destination_mgr *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT,
                                                                                  sizeof(my_destination_mgr));
    dest = (my_destination_mgr *)cinfo->dest;
    dest->pub.init_destination = init_destination;
    dest->pub.empty_output_buffer = empty_output_buffer;
    dest->pub.term_destination = term_destination;
    dest->outfile = outfile;
}
