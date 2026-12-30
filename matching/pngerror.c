/* From libpng 0.96, Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc., and (c) 1996, 1997 Andreas Dilger.
 * Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled libpng 0.96's error handling (pngerror.c; orig 0x4448A0-0x444947): errors and
 * warnings through the application's handlers, by default a longjmp back to the setjmp in the reader's caller and
 * silence (ALIBI's build prints nothing). Visual C++ 5.0 Professional SP3 /Ox /J, compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * structures are matching/png.h. */
#define PNG_INTERNAL
#include "png.h"

static void png_default_error(png_structp png_ptr, png_const_charp message);
static void png_default_warning(png_structp png_ptr, png_const_charp message);

/* orig 0x4448A0: the application's error handler, then the default one, which does not return */
void png_error(png_structp png_ptr, png_const_charp message)
{
    if (png_ptr->error_fn != NULL)
        (*(png_ptr->error_fn))(png_ptr, message);

    /* if the handler returns or there is none, the default function, which will not return */
    png_default_error(png_ptr, message);
}

/* orig 0x4448D0 */
void png_warning(png_structp png_ptr, png_const_charp message)
{
    if (png_ptr->warning_fn != NULL)
        (*(png_ptr->warning_fn))(png_ptr, message);
    else
        png_default_warning(png_ptr, message);
}

/* orig 0x444900: back to the setjmp in png_ptr->jmpbuf */
static void png_default_error(png_structp png_ptr, png_const_charp message)
{
    longjmp(png_ptr->jmpbuf, 1);
}

/* orig 0x444910: nothing */
static void png_default_warning(png_structp png_ptr, png_const_charp message)
{
}

/* orig 0x444920 */
void png_set_error_fn(png_structp png_ptr, png_voidp error_ptr, png_error_ptr error_fn, png_error_ptr warning_fn)
{
    png_ptr->error_ptr = error_ptr;
    png_ptr->error_fn = error_fn;
    png_ptr->warning_fn = warning_fn;
}

/* orig 0x444940 */
png_voidp png_get_error_ptr(png_structp png_ptr)
{
    return ((png_voidp)png_ptr->error_ptr);
}
