/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's memory-system interface (the jmemmgr / jmemnobs boundary):
 * the system-dependent allocation and backing-store calls. Shared by matching/jmemmgr.c and matching/jmemnobs.c
 * only, as the library's own private header is. The names, the structure and many of the comments follow the
 * library's own (NOTICES.md). */
#ifndef JMEMSYS_H
#define JMEMSYS_H

#define TEMP_NAME_LENGTH 64

typedef struct backing_store_struct *backing_store_ptr;

typedef struct backing_store_struct {
    void (*read_backing_store)(j_common_ptr cinfo, backing_store_ptr info, void *buffer_address, long file_offset,
                               long byte_count);                                           /* +0x00 */
    void (*write_backing_store)(j_common_ptr cinfo, backing_store_ptr info, void *buffer_address, long file_offset,
                                long byte_count);                                          /* +0x04 */
    void (*close_backing_store)(j_common_ptr cinfo, backing_store_ptr info);               /* +0x08 */
    FILE *temp_file;                                                                       /* +0x0C */
    char temp_name[TEMP_NAME_LENGTH];                                                      /* +0x10 */
} backing_store_info;                                                                      /* 0x50 */

void *jpeg_get_small(j_common_ptr cinfo, size_t sizeofobject);
void jpeg_free_small(j_common_ptr cinfo, void *object, size_t sizeofobject);
void *jpeg_get_large(j_common_ptr cinfo, size_t sizeofobject);
void jpeg_free_large(j_common_ptr cinfo, void *object, size_t sizeofobject);
long jpeg_mem_available(j_common_ptr cinfo, long min_bytes_needed, long max_bytes_needed, long already_allocated);
void jpeg_open_backing_store(j_common_ptr cinfo, backing_store_ptr info, long total_bytes_needed);
long jpeg_mem_init(j_common_ptr cinfo);
void jpeg_mem_term(j_common_ptr cinfo);

#endif
