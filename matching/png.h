/* From libpng 0.96, Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc., and (c) 1996, 1997 Andreas Dilger.
 * Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled libpng 0.96's interface, as its sources saw it (the png.h and pngconf.h
 * equivalents in one header): the types, the read and info structures with the layouts, checked against ar.bin, the
 * constants, the library's prototypes and, for its own files (PNG_INTERNAL), the private flags and helpers. Unknown
 * stretches of png_struct stay padding. The library's own terms: NOTICES.md. The names, the structure and many of
 * the comments follow the library's own (NOTICES.md). libpng was compiled with Visual C++ 5.0 SP3 /Ox /J. */
#ifndef PNG_H
#define PNG_H

#include <stdio.h>
#include <setjmp.h>
#include <string.h>
#include <stdlib.h>
#include "zlib.h"

#define PNG_LIBPNG_VER_STRING "0.96"

/* ---- types (pngconf.h) */
typedef unsigned long png_uint_32;
typedef long png_int_32;
typedef unsigned short png_uint_16;
typedef short png_int_16;
typedef unsigned char png_byte;
typedef size_t png_size_t;

typedef void *png_voidp;
typedef png_byte *png_bytep;
typedef png_uint_32 *png_uint_32p;
typedef png_int_32 *png_int_32p;
typedef png_uint_16 *png_uint_16p;
typedef png_int_16 *png_int_16p;
typedef const char *png_const_charp;
typedef char *png_charp;
typedef double *png_doublep;
typedef png_byte **png_bytepp;
typedef png_uint_32 **png_uint_32pp;
typedef png_int_32 **png_int_32pp;
typedef png_uint_16 **png_uint_16pp;
typedef png_int_16 **png_int_16pp;
typedef const char **png_const_charpp;
typedef char **png_charpp;
typedef double **png_doublepp;
typedef char ***png_charppp;
typedef FILE *png_FILE_p;

#define png_memcmp memcmp
#define png_memcpy memcpy
#define png_memset memset
#define png_strcpy strcpy
#define png_strlen strlen
#define png_sprintf sprintf

/* ---- small records */
typedef struct png_color_struct {
    png_byte red;
    png_byte green;
    png_byte blue;
} png_color; /* 3 bytes */
typedef png_color *png_colorp;
typedef png_color **png_colorpp;

typedef struct png_color_16_struct {
    png_byte index; /* +0 palette index */
    png_uint_16 red; /* +2 */
    png_uint_16 green; /* +4 */
    png_uint_16 blue; /* +6 */
    png_uint_16 gray; /* +8 */
} png_color_16; /* 10 bytes */
typedef png_color_16 *png_color_16p;
typedef png_color_16 **png_color_16pp;

typedef struct png_color_8_struct {
    png_byte red;
    png_byte green;
    png_byte blue;
    png_byte gray;
    png_byte alpha;
} png_color_8; /* 5 bytes */
typedef png_color_8 *png_color_8p;
typedef png_color_8 **png_color_8pp;

typedef struct png_text_struct {
    int compression;      /* +0 -1: tEXt, 0: zTXt deflated */
    png_charp key;        /* +4 the keyword; the text follows in the same allocation */
    png_charp text;       /* +8 */
    png_size_t text_length; /* +C */
} png_text; /* 16 bytes */
typedef png_text *png_textp;
typedef png_text **png_textpp;

typedef struct png_time_struct {
    png_uint_16 year;
    png_byte month;
    png_byte day;
    png_byte hour;
    png_byte minute;
    png_byte second;
} png_time; /* 8 bytes */
typedef png_time *png_timep;
typedef png_time **png_timepp;

/* ---- the image's information, 0xB4 bytes */
typedef struct png_info_struct {
    png_uint_32 width;        /* +0x00 */
    png_uint_32 height;       /* +0x04 */
    png_uint_32 valid;        /* +0x08 PNG_INFO_* */
    png_uint_32 rowbytes;     /* +0x0C */
    png_colorp palette;       /* +0x10 */
    png_uint_16 num_palette;  /* +0x14 */
    png_uint_16 num_trans;    /* +0x16 */
    png_byte bit_depth;       /* +0x18 */
    png_byte color_type;      /* +0x19 */
    png_byte compression_type; /* +0x1A */
    png_byte filter_type;     /* +0x1B */
    png_byte interlace_type;  /* +0x1C */
    png_byte channels;        /* +0x1D */
    png_byte pixel_depth;     /* +0x1E */
    png_byte spare_byte;      /* +0x1F */
    png_byte signature[8];    /* +0x20 */
    float gamma;              /* +0x28 */
    int num_text;             /* +0x2C */
    int max_text;             /* +0x30 */
    png_textp text;           /* +0x34 */
    png_time mod_time;        /* +0x38 */
    png_color_8 sig_bit;      /* +0x40 */
    png_bytep trans;          /* +0x48 */
    png_color_16 trans_values; /* +0x4C */
    png_color_16 background;  /* +0x56 */
    png_uint_32 x_offset;     /* +0x60 */
    png_uint_32 y_offset;     /* +0x64 */
    png_byte offset_unit_type; /* +0x68 */
    png_uint_32 x_pixels_per_unit; /* +0x6C */
    png_uint_32 y_pixels_per_unit; /* +0x70 */
    png_byte phys_unit_type;  /* +0x74 */
    png_uint_16p hist;        /* +0x78 */
    float x_white;            /* +0x7C */
    float y_white;
    float x_red;
    float y_red;
    float x_green;
    float y_green;
    float x_blue;
    float y_blue;             /* +0x98 */
    png_charp pcal_purpose;   /* +0x9C */
    png_int_32 pcal_X0;       /* +0xA0 */
    png_int_32 pcal_X1;       /* +0xA4 */
    png_charp pcal_units;     /* +0xA8 */
    png_charpp pcal_params;   /* +0xAC */
    png_byte pcal_type;       /* +0xB0 */
    png_byte pcal_nparams;    /* +0xB1 */
} png_info;
typedef png_info *png_infop;
typedef png_info **png_infopp;

/* ---- one row's description for the transformations, 12 bytes */
typedef struct png_row_info_struct {
    png_uint_32 width;    /* +0 pixels in the row */
    png_uint_32 rowbytes; /* +4 */
    png_byte color_type;  /* +8 */
    png_byte bit_depth;   /* +9 */
    png_byte channels;    /* +A */
    png_byte pixel_depth; /* +B bits per pixel */
} png_row_info;
typedef png_row_info *png_row_infop;
typedef png_row_info **png_row_infopp;

typedef struct png_struct_def png_struct;
typedef png_struct *png_structp;
typedef png_struct **png_structpp;

typedef void (*png_error_ptr)(png_structp, png_const_charp);
typedef void (*png_rw_ptr)(png_structp, png_bytep, png_size_t);
typedef void (*png_flush_ptr)(png_structp);
typedef void (*png_read_status_ptr)(png_structp, png_uint_32, int);
typedef void (*png_write_status_ptr)(png_structp, png_uint_32, int);

/* ---- the reader's state, 500 bytes */
struct png_struct_def {
    jmp_buf jmpbuf;               /* +0x000 */
    png_error_ptr error_fn;       /* +0x040 */
    png_error_ptr warning_fn;     /* +0x044 */
    png_voidp error_ptr;          /* +0x048 */
    png_rw_ptr write_data_fn;     /* +0x04C */
    png_rw_ptr read_data_fn;      /* +0x050 */
    png_voidp io_ptr;             /* +0x054 */
    png_uint_32 mode;             /* +0x058 PNG_HAVE_*, PNG_AFTER_IDAT */
    png_uint_32 flags;            /* +0x05C PNG_FLAG_* */
    png_uint_32 transformations;  /* +0x060 */
    z_stream zstream;             /* +0x064 */
    png_bytep zbuf;               /* +0x09C */
    png_size_t zbuf_size;         /* +0x0A0 */
    int zlib_level;               /* +0x0A4 */
    int zlib_method;              /* +0x0A8 */
    int zlib_window_bits;         /* +0x0AC */
    int zlib_mem_level;           /* +0x0B0 */
    int zlib_strategy;            /* +0x0B4 */
    png_uint_32 width;            /* +0x0B8 */
    png_uint_32 height;           /* +0x0BC */
    png_uint_32 num_rows;         /* +0x0C0 */
    png_uint_32 usr_width;        /* +0x0C4 */
    png_uint_32 rowbytes;         /* +0x0C8 */
    png_uint_32 irowbytes;        /* +0x0CC */
    png_uint_32 iwidth;           /* +0x0D0 */
    png_uint_32 row_number;       /* +0x0D4 */
    png_bytep prev_row;           /* +0x0D8 */
    png_bytep row_buf;            /* +0x0DC */
    png_bytep sub_row;            /* +0x0E0 */
    png_bytep up_row;             /* +0x0E4 */
    png_bytep avg_row;            /* +0x0E8 */
    png_bytep paeth_row;          /* +0x0EC */
    png_row_info row_info;        /* +0x0F0 */
    png_uint_32 idat_size;        /* +0x0FC */
    png_uint_32 crc;              /* +0x100 */
    png_colorp palette;           /* +0x104 */
    png_uint_16 num_palette;      /* +0x108 */
    png_uint_16 num_trans;        /* +0x10A */
    png_byte chunk_name[5];       /* +0x10C */
    png_byte compression;         /* +0x111 */
    png_byte filter;              /* +0x112 */
    png_byte interlaced;          /* +0x113 */
    png_byte pass;                /* +0x114 */
    png_byte do_filter;           /* +0x115 */
    png_byte color_type;          /* +0x116 */
    png_byte bit_depth;           /* +0x117 */
    png_byte usr_bit_depth;       /* +0x118 */
    png_byte pixel_depth;         /* +0x119 */
    png_byte channels;            /* +0x11A */
    png_byte usr_channels;        /* +0x11B */
    png_byte sig_bytes;           /* +0x11C */
    png_byte filler;              /* +0x11D */
    png_byte background_gamma_type; /* +0x11E */
    float background_gamma;       /* +0x120 */
    png_color_16 background;      /* +0x124 */
    png_color_16 background_1;    /* +0x12E */
    png_flush_ptr output_flush_fn; /* +0x138 */
    png_uint_32 flush_dist;       /* +0x13C */
    png_uint_32 flush_rows;       /* +0x140 */
    int gamma_shift;              /* +0x144 */
    float gamma;                  /* +0x148 */
    float screen_gamma;           /* +0x14C */
    png_bytep gamma_table;        /* +0x150 */
    png_bytep gamma_from_1;       /* +0x154 */
    png_bytep gamma_to_1;         /* +0x158 */
    png_uint_16pp gamma_16_table; /* +0x15C */
    png_uint_16pp gamma_16_from_1; /* +0x160 */
    png_uint_16pp gamma_16_to_1;  /* +0x164 */
    png_color_8 sig_bit;          /* +0x168 */
    png_color_8 shift;            /* +0x16D */
    png_bytep trans;              /* +0x174 */
    png_color_16 trans_values;    /* +0x178 */
    png_read_status_ptr read_row_fn; /* +0x184 */
    png_write_status_ptr write_row_fn; /* +0x188 */
    png_byte pad18c[0x194 - 0x18C];
    png_charp time_buffer;        /* +0x194 */
    png_byte pad198[0x1D0 - 0x198];
    png_bytep palette_lookup;     /* +0x1D0 */
    png_bytep dither_index;       /* +0x1D4 */
    png_uint_16p hist;            /* +0x1D8 */
    png_byte pad1dc[500 - 0x1DC];
};

/* ---- constants */
#define PNG_COLOR_MASK_PALETTE 1
#define PNG_COLOR_MASK_COLOR 2
#define PNG_COLOR_MASK_ALPHA 4

#define PNG_COLOR_TYPE_GRAY 0
#define PNG_COLOR_TYPE_PALETTE (PNG_COLOR_MASK_COLOR | PNG_COLOR_MASK_PALETTE)
#define PNG_COLOR_TYPE_RGB (PNG_COLOR_MASK_COLOR)
#define PNG_COLOR_TYPE_RGB_ALPHA (PNG_COLOR_MASK_COLOR | PNG_COLOR_MASK_ALPHA)
#define PNG_COLOR_TYPE_GRAY_ALPHA (PNG_COLOR_MASK_ALPHA)

#define PNG_COMPRESSION_TYPE_BASE 0
#define PNG_COMPRESSION_TYPE_DEFAULT PNG_COMPRESSION_TYPE_BASE
#define PNG_FILTER_TYPE_BASE 0
#define PNG_FILTER_TYPE_DEFAULT PNG_FILTER_TYPE_BASE
#define PNG_INTERLACE_NONE 0
#define PNG_INTERLACE_ADAM7 1
#define PNG_INTERLACE_LAST 2

#define PNG_OFFSET_PIXEL 0
#define PNG_OFFSET_MICROMETER 1
#define PNG_OFFSET_LAST 2

#define PNG_EQUATION_LINEAR 0
#define PNG_EQUATION_BASE_E 1
#define PNG_EQUATION_ARBITRARY 2
#define PNG_EQUATION_HYPERBOLIC 3
#define PNG_EQUATION_LAST 4

#define PNG_RESOLUTION_UNKNOWN 0
#define PNG_RESOLUTION_METER 1
#define PNG_RESOLUTION_LAST 2

#define PNG_INFO_gAMA 0x0001
#define PNG_INFO_sBIT 0x0002
#define PNG_INFO_cHRM 0x0004
#define PNG_INFO_PLTE 0x0008
#define PNG_INFO_tRNS 0x0010
#define PNG_INFO_bKGD 0x0020
#define PNG_INFO_hIST 0x0040
#define PNG_INFO_pHYs 0x0080
#define PNG_INFO_oFFs 0x0100
#define PNG_INFO_tIME 0x0200
#define PNG_INFO_pCAL 0x0400

#define PNG_BACKGROUND_GAMMA_UNKNOWN 0
#define PNG_BACKGROUND_GAMMA_SCREEN 1
#define PNG_BACKGROUND_GAMMA_FILE 2
#define PNG_BACKGROUND_GAMMA_UNIQUE 3

#define PNG_FILLER_BEFORE 0
#define PNG_FILLER_AFTER 1

#define PNG_CRC_DEFAULT 0
#define PNG_CRC_ERROR_QUIT 1
#define PNG_CRC_WARN_DISCARD 2
#define PNG_CRC_WARN_USE 3
#define PNG_CRC_QUIET_USE 4
#define PNG_CRC_NO_CHANGE 5

/* ---- the library's entry points (png.c, pngerror.c, pngget.c, pngmem.c, pngread.c, pngrio.c, pngrtran.c,
 * pngrutil.c, pngset.c, pngtrans.c) */
extern char png_libpng_ver[];
extern int png_pass_start[];
extern int png_pass_inc[];
extern int png_pass_ystart[];
extern int png_pass_yinc[];
extern int png_pass_mask[];
extern int png_pass_dsp_mask[];

void png_set_sig_bytes(png_structp png_ptr, int num_bytes);
int png_sig_cmp(png_bytep sig, png_size_t start, png_size_t num_to_check);
int png_check_sig(png_bytep sig, int num);
png_structp png_create_read_struct(png_const_charp user_png_ver, png_voidp error_ptr, png_error_ptr error_fn,
                                   png_error_ptr warn_fn);
png_infop png_create_info_struct(png_structp png_ptr);
void png_info_init(png_infop info_ptr);
void png_read_info(png_structp png_ptr, png_infop info_ptr);
void png_read_update_info(png_structp png_ptr, png_infop info_ptr);
void png_start_read_image(png_structp png_ptr);
void png_read_row(png_structp png_ptr, png_bytep row, png_bytep display_row);
void png_read_rows(png_structp png_ptr, png_bytepp row, png_bytepp display_row, png_uint_32 num_rows);
void png_read_image(png_structp png_ptr, png_bytepp image);
void png_read_end(png_structp png_ptr, png_infop info_ptr);
void png_destroy_info_struct(png_structp png_ptr, png_infopp info_ptr_ptr);
void png_destroy_read_struct(png_structpp png_ptr_ptr, png_infopp info_ptr_ptr, png_infopp end_info_ptr_ptr);
void png_read_destroy(png_structp png_ptr, png_infop info_ptr, png_infop end_info_ptr);
void png_read_init(png_structp png_ptr);

void png_set_bgr(png_structp png_ptr);
void png_set_gray_to_rgb(png_structp png_ptr);
void png_set_expand(png_structp png_ptr);
void png_set_swap_alpha(png_structp png_ptr);
void png_set_strip_alpha(png_structp png_ptr);
void png_set_filler(png_structp png_ptr, png_uint_32 filler, int flags);
void png_set_swap(png_structp png_ptr);
void png_set_packing(png_structp png_ptr);
void png_set_packswap(png_structp png_ptr);
void png_set_shift(png_structp png_ptr, png_color_8p true_bits);
int png_set_interlace_handling(png_structp png_ptr);
void png_set_invert_mono(png_structp png_ptr);
void png_set_background(png_structp png_ptr, png_color_16p background_color, int background_gamma_code,
                        int need_expand, double background_gamma);
void png_set_strip_16(png_structp png_ptr);
void png_set_dither(png_structp png_ptr, png_colorp palette, int num_palette, int maximum_colors,
                    png_uint_16p histogram, int full_dither);
void png_set_gamma(png_structp png_ptr, double screen_gamma, double default_file_gamma);
void png_set_crc_action(png_structp png_ptr, int crit_action, int ancil_action);

void png_set_error_fn(png_structp png_ptr, png_voidp error_ptr, png_error_ptr error_fn, png_error_ptr warning_fn);
png_voidp png_get_error_ptr(png_structp png_ptr);
void png_set_read_fn(png_structp png_ptr, png_voidp io_ptr, png_rw_ptr read_data_fn);
png_voidp png_get_io_ptr(png_structp png_ptr);
void png_init_io(png_structp png_ptr, png_FILE_p fp);

png_voidp png_malloc(png_structp png_ptr, png_uint_32 size);
void png_free(png_structp png_ptr, png_voidp ptr);
void png_error(png_structp png_ptr, png_const_charp error);
void png_warning(png_structp png_ptr, png_const_charp message);

png_uint_32 png_get_valid(png_structp png_ptr, png_infop info_ptr, png_uint_32 flag);
png_uint_32 png_get_rowbytes(png_structp png_ptr, png_infop info_ptr);
png_byte png_get_channels(png_structp png_ptr, png_infop info_ptr);
png_bytep png_get_signature(png_structp png_ptr, png_infop info_ptr);
png_uint_32 png_get_bKGD(png_structp png_ptr, png_infop info_ptr, png_color_16p *background);
png_uint_32 png_get_cHRM(png_structp png_ptr, png_infop info_ptr, double *white_x, double *white_y, double *red_x,
                         double *red_y, double *green_x, double *green_y, double *blue_x, double *blue_y);
png_uint_32 png_get_gAMA(png_structp png_ptr, png_infop info_ptr, double *file_gamma);
png_uint_32 png_get_hIST(png_structp png_ptr, png_infop info_ptr, png_uint_16p *hist);
png_uint_32 png_get_IHDR(png_structp png_ptr, png_infop info_ptr, png_uint_32 *width, png_uint_32 *height,
                         int *bit_depth, int *color_type, int *interlace_type, int *compression_type,
                         int *filter_type);
png_uint_32 png_get_oFFs(png_structp png_ptr, png_infop info_ptr, png_uint_32 *offset_x, png_uint_32 *offset_y,
                         int *unit_type);
png_uint_32 png_get_pCAL(png_structp png_ptr, png_infop info_ptr, png_charp *purpose, png_int_32 *X0,
                         png_int_32 *X1, int *type, int *nparams, png_charp *units, png_charpp *params);
png_uint_32 png_get_pHYs(png_structp png_ptr, png_infop info_ptr, png_uint_32 *res_x, png_uint_32 *res_y,
                         int *unit_type);
png_uint_32 png_get_PLTE(png_structp png_ptr, png_infop info_ptr, png_colorp *palette, int *num_palette);
png_uint_32 png_get_sBIT(png_structp png_ptr, png_infop info_ptr, png_color_8p *sig_bit);
png_uint_32 png_get_text(png_structp png_ptr, png_infop info_ptr, png_textp *text_ptr, int *num_text);
png_uint_32 png_get_tIME(png_structp png_ptr, png_infop info_ptr, png_timep *mod_time);
png_uint_32 png_get_tRNS(png_structp png_ptr, png_infop info_ptr, png_bytep *trans, int *num_trans,
                         png_color_16p *trans_values);

void png_set_bKGD(png_structp png_ptr, png_infop info_ptr, png_color_16p background);
void png_set_cHRM(png_structp png_ptr, png_infop info_ptr, double white_x, double white_y, double red_x,
                  double red_y, double green_x, double green_y, double blue_x, double blue_y);
void png_set_gAMA(png_structp png_ptr, png_infop info_ptr, double file_gamma);
void png_set_hIST(png_structp png_ptr, png_infop info_ptr, png_uint_16p hist);
void png_set_IHDR(png_structp png_ptr, png_infop info_ptr, png_uint_32 width, png_uint_32 height, int bit_depth,
                  int color_type, int interlace_type, int compression_type, int filter_type);
void png_set_oFFs(png_structp png_ptr, png_infop info_ptr, png_uint_32 offset_x, png_uint_32 offset_y,
                  int unit_type);
void png_set_pCAL(png_structp png_ptr, png_infop info_ptr, png_charp purpose, png_int_32 X0, png_int_32 X1,
                  int type, int nparams, png_charp units, png_charpp params);
void png_set_pHYs(png_structp png_ptr, png_infop info_ptr, png_uint_32 res_x, png_uint_32 res_y, int unit_type);
void png_set_PLTE(png_structp png_ptr, png_infop info_ptr, png_colorp palette, int num_palette);
void png_set_sBIT(png_structp png_ptr, png_infop info_ptr, png_color_8p sig_bit);
void png_set_text(png_structp png_ptr, png_infop info_ptr, png_textp text_ptr, int num_text);
void png_set_tIME(png_structp png_ptr, png_infop info_ptr, png_timep mod_time);
void png_set_tRNS(png_structp png_ptr, png_infop info_ptr, png_bytep trans, int num_trans,
                  png_color_16p trans_values);

#ifdef PNG_INTERNAL
/* ---- the library's private part */
#define PNG_HAVE_IHDR 0x01
#define PNG_HAVE_PLTE 0x02
#define PNG_HAVE_IDAT 0x04
#define PNG_AFTER_IDAT 0x08
#define PNG_HAVE_IEND 0x10

#define PNG_BGR 0x0001
#define PNG_INTERLACE 0x0002
#define PNG_PACK 0x0004
#define PNG_SHIFT 0x0008
#define PNG_SWAP_BYTES 0x0010
#define PNG_INVERT_MONO 0x0020
#define PNG_DITHER 0x0040
#define PNG_BACKGROUND 0x0080
#define PNG_BACKGROUND_EXPAND 0x0100
#define PNG_XRGB 0x0200
#define PNG_16_TO_8 0x0400
#define PNG_RGBA 0x0800
#define PNG_EXPAND 0x1000
#define PNG_GAMMA 0x2000
#define PNG_GRAY_TO_RGB 0x4000
#define PNG_FILLER 0x8000
#define PNG_PACKSWAP 0x10000L
#define PNG_SWAP_ALPHA 0x20000L
#define PNG_STRIP_ALPHA 0x40000L

#define PNG_STRUCT_PNG 0x0001
#define PNG_STRUCT_INFO 0x0002

#define PNG_FLAG_ZLIB_CUSTOM_STRATEGY 0x0001
#define PNG_FLAG_ZLIB_CUSTOM_LEVEL 0x0002
#define PNG_FLAG_ZLIB_CUSTOM_MEM_LEVEL 0x0004
#define PNG_FLAG_ZLIB_CUSTOM_WINDOW_BITS 0x0008
#define PNG_FLAG_ZLIB_CUSTOM_METHOD 0x0010
#define PNG_FLAG_ZLIB_FINISHED 0x0020
#define PNG_FLAG_ROW_INIT 0x0040
#define PNG_FLAG_FILLER_AFTER 0x0080
#define PNG_FLAG_CRC_ANCILLARY_USE 0x0100
#define PNG_FLAG_CRC_ANCILLARY_NOWARN 0x0200
#define PNG_FLAG_CRC_CRITICAL_USE 0x0400
#define PNG_FLAG_CRC_CRITICAL_IGNORE 0x0800
#define PNG_FLAG_FREE_PALETTE 0x1000
#define PNG_FLAG_FREE_TRANS 0x2000
#define PNG_FLAG_FREE_HIST 0x4000
#define PNG_FLAG_HAVE_CHUNK_HEADER 0x8000L
#define PNG_FLAG_WROTE_tIME 0x10000L

#define PNG_FLAG_CRC_ANCILLARY_MASK (PNG_FLAG_CRC_ANCILLARY_USE | PNG_FLAG_CRC_ANCILLARY_NOWARN)
#define PNG_FLAG_CRC_CRITICAL_MASK (PNG_FLAG_CRC_CRITICAL_IGNORE | PNG_FLAG_CRC_CRITICAL_USE)
#define PNG_FLAG_CRC_MASK (PNG_FLAG_CRC_ANCILLARY_MASK | PNG_FLAG_CRC_CRITICAL_MASK)

/* a chunk name's byte 0 bit 5: ancillary; byte 2: reserved; byte 3: safe to copy */
#define PNG_CHUNK_ANCILLIARY(c) (1 & ((c) >> 29))
#define PNG_CHUNK_CRITICAL(c) (!PNG_CHUNK_ANCILLIARY(c))
#define PNG_CHUNK_PRIVATE(c) (1 & ((c) >> 21))
#define PNG_CHUNK_RESERVED(c) (1 & ((c) >> 13))
#define PNG_CHUNK_SAFE_TO_COPY(c) (1 & ((c) >> 5))

/* the largest integer a PNG file may hold */
#define PNG_MAX_UINT ((png_uint_32)0x7fffffffL)

extern png_byte png_sig[8];
extern png_byte png_IHDR[5];
extern png_byte png_IDAT[5];
extern png_byte png_IEND[5];
extern png_byte png_PLTE[5];
extern png_byte png_bKGD[5];
extern png_byte png_cHRM[5];
extern png_byte png_gAMA[5];
extern png_byte png_hIST[5];
extern png_byte png_oFFs[5];
extern png_byte png_pCAL[5];
extern png_byte png_pHYs[5];
extern png_byte png_sBIT[5];
extern png_byte png_tEXt[5];
extern png_byte png_tIME[5];
extern png_byte png_tRNS[5];
extern png_byte png_zTXt[5];

png_voidp png_create_struct(int type);
void png_destroy_struct(png_voidp struct_ptr);
void png_info_destroy(png_structp png_ptr, png_infop info_ptr);
voidpf png_zalloc(voidpf png_ptr, uInt items, uInt size);
void png_zfree(voidpf png_ptr, voidpf ptr);
void png_reset_crc(png_structp png_ptr);
void png_calculate_crc(png_structp png_ptr, png_bytep ptr, png_size_t length);
void png_read_data(png_structp png_ptr, png_bytep data, png_size_t length);
void png_crc_read(png_structp png_ptr, png_bytep buf, png_size_t length);
int png_crc_finish(png_structp png_ptr, png_uint_32 skip);
int png_crc_error(png_structp png_ptr);
png_uint_32 png_get_uint_32(png_bytep buf);
png_int_32 png_get_int_32(png_bytep buf);
png_uint_16 png_get_uint_16(png_bytep buf);

void png_handle_IHDR(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_PLTE(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_IEND(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_bKGD(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_cHRM(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_gAMA(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_hIST(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_oFFs(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_pCAL(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_pHYs(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_sBIT(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_tEXt(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_tIME(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_tRNS(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_zTXt(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_handle_unknown(png_structp png_ptr, png_infop info_ptr, png_uint_32 length);
void png_check_chunk_name(png_structp png_ptr, png_bytep chunk_name);

void png_combine_row(png_structp png_ptr, png_bytep row, int mask);
void png_do_read_interlace(png_row_infop row_info, png_bytep row, int pass, png_uint_32 transformations);
void png_read_filter_row(png_structp png_ptr, png_row_infop row_info, png_bytep row, png_bytep prev_row,
                         int filter);
void png_read_finish_row(png_structp png_ptr);
void png_read_start_row(png_structp png_ptr);
void png_read_transform_info(png_structp png_ptr, png_infop info_ptr);
void png_init_read_transformations(png_structp png_ptr);
void png_do_read_transformations(png_structp png_ptr);

void png_do_invert(png_row_infop row_info, png_bytep row);
void png_do_swap(png_row_infop row_info, png_bytep row);
void png_do_packswap(png_row_infop row_info, png_bytep row);
void png_do_strip_filler(png_row_infop row_info, png_bytep row, png_uint_32 flags);
void png_do_bgr(png_row_infop row_info, png_bytep row);
void png_do_unpack(png_row_infop row_info, png_bytep row);
void png_do_unshift(png_row_infop row_info, png_bytep row, png_color_8p sig_bits);
void png_do_chop(png_row_infop row_info, png_bytep row);
void png_do_read_swap_alpha(png_row_infop row_info, png_bytep row);
void png_do_read_filler(png_row_infop row_info, png_bytep row, png_uint_32 filler, png_uint_32 flags);
void png_do_gray_to_rgb(png_row_infop row_info, png_bytep row);
void png_build_grayscale_palette(int bit_depth, png_colorp palette);
void png_do_background(png_row_infop row_info, png_bytep row, png_color_16p trans_values,
                       png_color_16p background, png_color_16p background_1, png_bytep gamma_table,
                       png_bytep gamma_from_1, png_bytep gamma_to_1, png_uint_16pp gamma_16,
                       png_uint_16pp gamma_16_from_1, png_uint_16pp gamma_16_to_1, int gamma_shift);
void png_do_gamma(png_row_infop row_info, png_bytep row, png_bytep gamma_table, png_uint_16pp gamma_16_table,
                  int gamma_shift);
void png_do_expand_palette(png_row_infop row_info, png_bytep row, png_colorp palette, png_bytep trans,
                           int num_trans);
void png_do_expand(png_row_infop row_info, png_bytep row, png_color_16p trans_value);
void png_do_dither(png_row_infop row_info, png_bytep row, png_bytep palette_lookup, png_bytep dither_lookup);
void png_build_gamma_table(png_structp png_ptr);
#endif

#endif
