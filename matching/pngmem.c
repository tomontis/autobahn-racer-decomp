/* From libpng 0.96, Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc., and (c) 1996, 1997 Andreas Dilger.
 * Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled libpng 0.96's memory handling (pngmem.c; orig 0x4447D0-0x444899, the message
 * at 0x484EC8): the read and info structures allocated zeroed, and png_malloc/png_free over the C runtime's malloc
 * and free. Visual C++ 5.0 Professional SP3 /Ox /J, compared with ar.bin by tools/matching/cmpfn.py. Its names,
 * structure and many of its comments follow the library's own (NOTICES.md); the structures are matching/png.h. */
#define PNG_INTERNAL
#include "png.h"

/* orig 0x4447D0: a zeroed png_info (PNG_STRUCT_INFO) or png_struct (PNG_STRUCT_PNG), NULL for another type */
png_voidp png_create_struct(int type)
{
    size_t size;
    png_voidp struct_ptr;

    if (type == PNG_STRUCT_INFO)
        size = sizeof(png_info);
    else if (type == PNG_STRUCT_PNG)
        size = sizeof(png_struct);
    else
        return ((png_voidp)NULL);

    if ((struct_ptr = (png_voidp)malloc(size)) != NULL) {
        png_memset(struct_ptr, 0, size);
    }

    return (struct_ptr);
}

/* orig 0x444820 */
void png_destroy_struct(png_voidp struct_ptr)
{
    if (struct_ptr != NULL) {
        free(struct_ptr);
    }
}

/* orig 0x444840: NULL for no structure or no size; running out of memory is an error */
png_voidp png_malloc(png_structp png_ptr, png_uint_32 size)
{
    png_voidp ret;
    if (png_ptr == NULL || size == 0)
        return ((png_voidp)NULL);

    ret = malloc((size_t)size);

    if (ret == NULL) {
        png_error(png_ptr, "Out of Memory");
    }

    return (ret);
}

/* orig 0x444880 */
void png_free(png_structp png_ptr, png_voidp ptr)
{
    if (png_ptr == NULL || ptr == NULL)
        return;

    free(ptr);
}
