/* Matching decompilation: ALIBI's glue around the bundled libpng 0.96 (orig 0x439560-0x439B16: the PNG decoder's
 * results, the in-memory decoder and its libpng callbacks; the zlib wrappers before it are zipglue.c). C++ (the
 * decoder allocates with operator new) with C linkage throughout, as the C library's header needs. Visual C++ 5.0
 * Professional (cl/c2 11.00), compared with ar.bin by tools/matching/cmpfn.py. */
#include <string.h>
#include <setjmp.h>

#include "pngglue.h"
extern "C" {
/* libpng 0.96's objects, only what the glue touches */
struct png_struct {
    jmp_buf jmpbuf;                     /* +0x00 where png_error longjmps to */
};
struct png_info;
struct png_color_16 {
    unsigned char index;
    unsigned short red;
    unsigned short green;
    unsigned short blue;
    unsigned short gray;
};
typedef void (*png_rw_ptr)(struct png_struct *png, unsigned char *data, unsigned int len);
typedef void (*png_error_ptr)(struct png_struct *png, const char *msg);
int png_check_sig(unsigned char *sig, int num);                                     /* orig 0x43FB90 */
struct png_struct *png_create_read_struct(const char *ver, void *error_ptr, png_error_ptr error_fn,
                                          png_error_ptr warn_fn);                  /* orig 0x43A1A0 */
struct png_info *png_create_info_struct(struct png_struct *png);                    /* orig 0x43FCC0 */
void png_destroy_read_struct(struct png_struct **png, struct png_info **info, struct png_info **end_info);  /* orig 0x43AF30 */
void png_set_read_fn(struct png_struct *png, void *io_ptr, png_rw_ptr read_fn);    /* orig 0x43FA80 */
void png_read_info(struct png_struct *png, struct png_info *info);                  /* orig 0x43A3E0 */
unsigned png_get_IHDR(struct png_struct *png, struct png_info *info, unsigned long *width, unsigned long *height,
                      int *bit_depth, int *color_type, int *interlace_type, int *compression_type,
                      int *filter_type);                                            /* orig 0x43F760 */
void png_set_strip_16(struct png_struct *png);                                      /* orig 0x43B7F0 */
void png_set_packing(struct png_struct *png);                                       /* orig 0x43B260 */
void png_set_expand(struct png_struct *png);                                        /* orig 0x43C010 */
unsigned png_get_valid(struct png_struct *png, struct png_info *info, unsigned flag);  /* orig 0x43F5E0 */
void png_set_background(struct png_struct *png, struct png_color_16 *bg, int gamma_code, int need_expand,
                        double gamma);                                              /* orig 0x43B780 */
unsigned png_get_gAMA(struct png_struct *png, struct png_info *info, double *file_gamma);  /* orig 0x43F700 */
void png_set_gamma(struct png_struct *png, double screen_gamma, double file_gamma);  /* orig 0x43BFD0 */
void png_set_bgr(struct png_struct *png);                                           /* orig 0x43B230 */
void png_set_swap_alpha(struct png_struct *png);                                    /* orig 0x43B350 */
void png_set_swap(struct png_struct *png);                                          /* orig 0x43B240 */
void png_set_filler(struct png_struct *png, unsigned filler, int flags);            /* orig 0x43B300 */
int png_set_interlace_handling(struct png_struct *png);                             /* orig 0x43B2D0 */
void png_read_update_info(struct png_struct *png, struct png_info *info);           /* orig 0x43A740 */
void png_read_rows(struct png_struct *png, unsigned char **rows, unsigned char **display_rows,
                   unsigned num_rows);                                              /* orig 0x43ABC0 */
void png_read_end(struct png_struct *png, struct png_info *info);                   /* orig 0x43AC80 */

/* the PNG decoder's results. g_png_width is declared before the definitions: VC5 orders a product's memory operands
 * by declaration, and the original's zero fill multiplies by height first (operand order and names in the source
 * change nothing; the definitions keep the .bss order) */
extern int g_png_width;          /* declared first: see above */
/* zero-initialised: .bss in definition order */
int g_png_height = 0;            /* 0x5BC030 */
int g_png_width = 0;             /* 0x5BC034 */
int g_png_bits = 0;              /* 0x5BC038 */
int g_png_warnings = 0;          /* 0x5BC03C */
int g_png_bpp = 0;               /* 0x5BC040 */
unsigned char *g_png_pixels = 0; /* 0x5BC044 */
unsigned char *g_png_readptr = 0; /* 0x5BC048 the PNG file in memory, as far as libpng has read it */

void Png_ReadMem(struct png_struct *png, unsigned char *data, unsigned int len);
void Png_Warning(struct png_struct *png, const char *msg);
}

/* orig 0x439560 */
unsigned char *PngGetPixels(void)
{
    return g_png_pixels;
}

/* orig 0x439570 */
int PngGetWidth(void)
{
    return g_png_width;
}

/* orig 0x439580 */
int PngGetHeight(void)
{
    return g_png_height;
}

/* orig 0x439590 */
int PngGetBpp(void)
{
    return g_png_bpp;
}

/* orig 0x4395A0 */
int PngGetBits(void)
{
    return g_png_bits;
}

/* orig 0x4395B0 */
int PngGetWarnings(void)
{
    return g_png_warnings;
}

/* orig 0x4395C0: a PNG held in memory decoded into a new buffer (the results above): 16-bit channels stripped, packed
 * pixels unpacked, palette, low-bit grey and tRNS expanded, the background (if opts gives one) composited, gamma (the
 * screen 1.7 unless opts->gamma, the file's gAMA or 0.45), BGR order with the filler 0xFF after: 32 bits per pixel, or
 * 1 byte with "9 bits" for grey (but see the bugs). `name` unused. Original quirks kept: the background clamped in
 * place; rows read uninitialised in the error handler (a libpng error before the row array exists); the row array not
 * checked; the pixel buffer leaked on a libpng error; without a background colour a grey file with tRNS comes out of
 * libpng with 2 bytes per pixel, which overlaps the rows and writes a row's width past the buffer; a grey file with
 * alpha comes out with 2 bytes too, not the 4 announced; a background colour is given in 16 bits, of which libpng uses,
 * in 8-bit files, the low 8 for a fully transparent pixel but all of them for a partly transparent one, which comes out
 * wrong, and its grey value isn't set. The screen and file gamma are two doubles, and the screen gamma's address is
 * taken (sgp, no code: a stand-in for whatever took it in the original). VC5 packs a double whose address is never
 * taken into the slot of a local not live at the time (here rows, whose only early read is the setjmp handler's),
 * giving a frame 4 bytes short; the original keeps all apart, the file gamma (address passed to png_get_gAMA) and then
 * the screen gamma nearest the 4-byte locals and the background colour below them. As one double[2] the pair came below
 * the colour (VC5's small frame orders by size).
 */
int PngDecodeMem(const char *name, struct PngOptions *opts, const unsigned char *data, unsigned size)
{
    struct png_struct *png;
    struct png_info *info;
    struct png_color_16 bg;
    double screen_gamma, file_gamma;
    unsigned long width, height;
    int depth, ctype, interlace;
    unsigned char **rows;
    unsigned char *pixels;
    int passes, pass, i;
    unsigned y, nrows;
    if (!opts || !data || !size || opts->size != 0x18)
        return 0;
    g_png_readptr = (unsigned char *)data;
    g_png_warnings = 0;
    if (!png_check_sig((unsigned char *)data, 8))
        return 0;
    file_gamma = 0.45;
    if (opts->bg[0] == 0.0 && opts->bg[1] == 0.0 && opts->bg[2] == 0.0) {
        bg.red = bg.green = bg.blue = 0;
    } else {
        if (opts->bg[0] > 1.0)
            opts->bg[0] = 1.0f;
        if (opts->bg[1] > 1.0)
            opts->bg[1] = 1.0f;
        if (opts->bg[2] > 1.0)
            opts->bg[2] = 1.0f;
        if (opts->bg[0] < 0.0)
            opts->bg[0] = 0;
        if (opts->bg[1] < 0.0)
            opts->bg[1] = 0;
        if (opts->bg[2] < 0.0)
            opts->bg[2] = 0;
        bg.red = (unsigned short)(opts->bg[0] * 65535.0);
        bg.green = (unsigned short)(opts->bg[1] * 65535.0);
        bg.blue = (unsigned short)(opts->bg[2] * 65535.0);
    }
    g_png_pixels = 0;
    png = png_create_read_struct("0.96", 0, 0, Png_Warning);
    if (!png)
        return 0;
    info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, 0, 0);
        return 0;
    }
    if (setjmp(png->jmpbuf)) {
        png_destroy_read_struct(&png, &info, 0);
        if (rows)
            delete rows;
        return 0;
    }
    png_set_read_fn(png, 0, Png_ReadMem);
    png_read_info(png, info);
    png_get_IHDR(png, info, &width, &height, &depth, &ctype, &interlace, 0, 0);
    png_set_strip_16(png);
    png_set_packing(png);
    if (ctype == 3)
        png_set_expand(png);
    if (ctype == 0 && depth < 8)
        png_set_expand(png);
    if (png_get_valid(png, info, 0x10))
        png_set_expand(png);
    if (opts->bg[0] != 0 || opts->bg[1] != 0 || opts->bg[2] != 0)
        png_set_background(png, &bg, 1, 0, 1.0);
    double *sgp = &screen_gamma;    /* address taken (no code): see above */
    if (opts->gamma != 0.0)
        screen_gamma = opts->gamma;
    else
        screen_gamma = 1.7;
    file_gamma = 0;
    if (png_get_gAMA(png, info, &file_gamma))
        png_set_gamma(png, screen_gamma, file_gamma);
    else
        png_set_gamma(png, screen_gamma, 0.45);
    png_set_bgr(png);
    png_set_swap_alpha(png);        /* original bug, kept: with png_set_bgr a file with alpha comes out A,B,G,R */
    png_set_swap(png);
    png_set_filler(png, 0xFF, 1);
    passes = png_set_interlace_handling(png);
    png_read_update_info(png, info);
    rows = new unsigned char *[height];
    g_png_width = width;
    g_png_height = height;
    if (ctype == 0) {
        g_png_bits = 9;
        g_png_bpp = 1;
    } else {
        g_png_bits = 32;
        g_png_bpp = 4;
    }
    pixels = new unsigned char[height * width * g_png_bpp];
    if (!pixels) {
        png_destroy_read_struct(&png, &info, 0);
        delete rows;
        return 0;
    }
    g_png_pixels = pixels;
    for (i = 0; i < g_png_bpp * g_png_height * g_png_width; i++)
        pixels[i] = 0;
    for (y = 0; y < height; y++)
        rows[y] = pixels + y * g_png_bpp * g_png_width;
    nrows = height;
    for (pass = 0; pass < passes; pass++)
        for (y = 0; y < height; y += nrows)
            png_read_rows(png, rows, 0, nrows);
    png_read_end(png, info);
    png_destroy_read_struct(&png, &info, 0);
    delete rows;
    return 1;
}

/* orig 0x439AD0: libpng's read callback over the file in memory. Original bug, kept: the file's end isn't checked */
void Png_ReadMem(struct png_struct *png, unsigned char *data, unsigned int len)
{
    memcpy(data, g_png_readptr, len);
    g_png_readptr += len;
}

/* orig 0x439B10: libpng's warning callback, counts only */
void Png_Warning(struct png_struct *png, const char *msg)
{
    g_png_warnings++;
}
