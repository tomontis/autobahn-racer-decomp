/* From libpng 0.96, Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc., and (c) 1996, 1997 Andreas Dilger.
 * Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled libpng 0.96's input (pngrio.c; orig 0x43FA50-0x43FAF2, the messages at
 * 0x484C34-0x484C5B): reading through the application's read function, or from a stdio file by default. Visual C++
 * 5.0 Professional SP3 /Ox /J, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its
 * comments follow the library's own (NOTICES.md); the structures are matching/png.h. */
#define PNG_INTERNAL
#include "png.h"

/* orig 0x43FA50 */
void png_read_data(png_structp png_ptr, png_bytep data, png_size_t length)
{
    if (png_ptr->read_data_fn != NULL)
        (*(png_ptr->read_data_fn))(png_ptr, data, length);
    else
        png_error(png_ptr, "Call to NULL read function");
}

/* orig 0x43FAC0: from the stdio file in io_ptr (static: it comes out after png_set_read_fn, its only user) */
static void png_default_read_data(png_structp png_ptr, png_bytep data, png_size_t length)
{
    png_size_t check;

    /* fread() returns 0 on error, so it is OK to store this in a png_size_t */
    check = (png_size_t)fread(data, (png_size_t)1, length, (FILE *)png_ptr->io_ptr);

    if (check != length) {
        png_error(png_ptr, "Read Error");
    }
}

/* orig 0x43FA80: a NULL read function selects the stdio one */
void png_set_read_fn(png_structp png_ptr, png_voidp io_ptr, png_rw_ptr read_data_fn)
{
    png_ptr->io_ptr = io_ptr;

    if (read_data_fn != NULL)
        png_ptr->read_data_fn = read_data_fn;
    else
        png_ptr->read_data_fn = png_default_read_data;

    /* it is an error to write to a read device */
    png_ptr->write_data_fn = NULL;

    png_ptr->output_flush_fn = NULL;
}
