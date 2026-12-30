/* Matching decompilation: ALIBI's glue around the bundled IJG libjpeg 6a (orig 0x439B20-0x439FC0: the JPEG decoder's
 * results, the in-memory decoder and the writer). C++ (the decoder allocates with operator new) with C linkage
 * throughout, as the C library's header needs. Visual C++ 5.0 Professional (cl/c2 11.00, as all the game's C glue
 * and bundled C libraries: a separate `add esp` after every call), compared with ar.bin by tools/matching/cmpfn.py. */

#include <stdio.h>
#include <string.h>
#include <setjmp.h>

/* stand-ins for identifiers the original file declared and this one lacks: VC5 picks between equivalent operand
 * orders, address forms and registers by how many identifiers the file has declared, and the original included the
 * library's own headers, which declare far more than this file does. JpegDecodeMem matches with 143 to 398, so the
 * file carries 260. Never defined or used. */
extern int jpegglue_decl_1, jpegglue_decl_2, jpegglue_decl_3, jpegglue_decl_4, jpegglue_decl_5, jpegglue_decl_6,
    jpegglue_decl_7, jpegglue_decl_8, jpegglue_decl_9, jpegglue_decl_10, jpegglue_decl_11, jpegglue_decl_12,
    jpegglue_decl_13, jpegglue_decl_14, jpegglue_decl_15, jpegglue_decl_16, jpegglue_decl_17, jpegglue_decl_18,
    jpegglue_decl_19, jpegglue_decl_20, jpegglue_decl_21, jpegglue_decl_22, jpegglue_decl_23, jpegglue_decl_24,
    jpegglue_decl_25, jpegglue_decl_26, jpegglue_decl_27, jpegglue_decl_28, jpegglue_decl_29, jpegglue_decl_30,
    jpegglue_decl_31, jpegglue_decl_32, jpegglue_decl_33, jpegglue_decl_34, jpegglue_decl_35, jpegglue_decl_36,
    jpegglue_decl_37, jpegglue_decl_38, jpegglue_decl_39, jpegglue_decl_40, jpegglue_decl_41, jpegglue_decl_42,
    jpegglue_decl_43, jpegglue_decl_44, jpegglue_decl_45, jpegglue_decl_46, jpegglue_decl_47, jpegglue_decl_48,
    jpegglue_decl_49, jpegglue_decl_50, jpegglue_decl_51, jpegglue_decl_52, jpegglue_decl_53, jpegglue_decl_54,
    jpegglue_decl_55, jpegglue_decl_56, jpegglue_decl_57, jpegglue_decl_58, jpegglue_decl_59, jpegglue_decl_60,
    jpegglue_decl_61, jpegglue_decl_62, jpegglue_decl_63, jpegglue_decl_64, jpegglue_decl_65, jpegglue_decl_66,
    jpegglue_decl_67, jpegglue_decl_68, jpegglue_decl_69, jpegglue_decl_70, jpegglue_decl_71, jpegglue_decl_72,
    jpegglue_decl_73, jpegglue_decl_74, jpegglue_decl_75, jpegglue_decl_76, jpegglue_decl_77, jpegglue_decl_78,
    jpegglue_decl_79, jpegglue_decl_80, jpegglue_decl_81, jpegglue_decl_82, jpegglue_decl_83, jpegglue_decl_84,
    jpegglue_decl_85, jpegglue_decl_86, jpegglue_decl_87, jpegglue_decl_88, jpegglue_decl_89, jpegglue_decl_90,
    jpegglue_decl_91, jpegglue_decl_92, jpegglue_decl_93, jpegglue_decl_94, jpegglue_decl_95, jpegglue_decl_96,
    jpegglue_decl_97, jpegglue_decl_98, jpegglue_decl_99, jpegglue_decl_100, jpegglue_decl_101, jpegglue_decl_102,
    jpegglue_decl_103, jpegglue_decl_104, jpegglue_decl_105, jpegglue_decl_106, jpegglue_decl_107, jpegglue_decl_108,
    jpegglue_decl_109, jpegglue_decl_110, jpegglue_decl_111, jpegglue_decl_112, jpegglue_decl_113, jpegglue_decl_114,
    jpegglue_decl_115, jpegglue_decl_116, jpegglue_decl_117, jpegglue_decl_118, jpegglue_decl_119, jpegglue_decl_120,
    jpegglue_decl_121, jpegglue_decl_122, jpegglue_decl_123, jpegglue_decl_124, jpegglue_decl_125, jpegglue_decl_126,
    jpegglue_decl_127, jpegglue_decl_128, jpegglue_decl_129, jpegglue_decl_130, jpegglue_decl_131, jpegglue_decl_132,
    jpegglue_decl_133, jpegglue_decl_134, jpegglue_decl_135, jpegglue_decl_136, jpegglue_decl_137, jpegglue_decl_138,
    jpegglue_decl_139, jpegglue_decl_140, jpegglue_decl_141, jpegglue_decl_142, jpegglue_decl_143, jpegglue_decl_144,
    jpegglue_decl_145, jpegglue_decl_146, jpegglue_decl_147, jpegglue_decl_148, jpegglue_decl_149, jpegglue_decl_150,
    jpegglue_decl_151, jpegglue_decl_152, jpegglue_decl_153, jpegglue_decl_154, jpegglue_decl_155, jpegglue_decl_156,
    jpegglue_decl_157, jpegglue_decl_158, jpegglue_decl_159, jpegglue_decl_160, jpegglue_decl_161, jpegglue_decl_162,
    jpegglue_decl_163, jpegglue_decl_164, jpegglue_decl_165, jpegglue_decl_166, jpegglue_decl_167, jpegglue_decl_168,
    jpegglue_decl_169, jpegglue_decl_170, jpegglue_decl_171, jpegglue_decl_172, jpegglue_decl_173, jpegglue_decl_174,
    jpegglue_decl_175, jpegglue_decl_176, jpegglue_decl_177, jpegglue_decl_178, jpegglue_decl_179, jpegglue_decl_180,
    jpegglue_decl_181, jpegglue_decl_182, jpegglue_decl_183, jpegglue_decl_184, jpegglue_decl_185, jpegglue_decl_186,
    jpegglue_decl_187, jpegglue_decl_188, jpegglue_decl_189, jpegglue_decl_190, jpegglue_decl_191, jpegglue_decl_192,
    jpegglue_decl_193, jpegglue_decl_194, jpegglue_decl_195, jpegglue_decl_196, jpegglue_decl_197, jpegglue_decl_198,
    jpegglue_decl_199, jpegglue_decl_200, jpegglue_decl_201, jpegglue_decl_202, jpegglue_decl_203, jpegglue_decl_204,
    jpegglue_decl_205, jpegglue_decl_206, jpegglue_decl_207, jpegglue_decl_208, jpegglue_decl_209, jpegglue_decl_210,
    jpegglue_decl_211, jpegglue_decl_212, jpegglue_decl_213, jpegglue_decl_214, jpegglue_decl_215, jpegglue_decl_216,
    jpegglue_decl_217, jpegglue_decl_218, jpegglue_decl_219, jpegglue_decl_220, jpegglue_decl_221, jpegglue_decl_222,
    jpegglue_decl_223, jpegglue_decl_224, jpegglue_decl_225, jpegglue_decl_226, jpegglue_decl_227, jpegglue_decl_228,
    jpegglue_decl_229, jpegglue_decl_230, jpegglue_decl_231, jpegglue_decl_232, jpegglue_decl_233, jpegglue_decl_234,
    jpegglue_decl_235, jpegglue_decl_236, jpegglue_decl_237, jpegglue_decl_238, jpegglue_decl_239, jpegglue_decl_240,
    jpegglue_decl_241, jpegglue_decl_242, jpegglue_decl_243, jpegglue_decl_244, jpegglue_decl_245, jpegglue_decl_246,
    jpegglue_decl_247, jpegglue_decl_248, jpegglue_decl_249, jpegglue_decl_250, jpegglue_decl_251, jpegglue_decl_252,
    jpegglue_decl_253, jpegglue_decl_254, jpegglue_decl_255, jpegglue_decl_256, jpegglue_decl_257, jpegglue_decl_258,
    jpegglue_decl_259, jpegglue_decl_260;

#include "jpegglue.h"
extern "C" {

/* libjpeg's objects, only what the glue touches (the library's jpeglib.h layout for 6a) */
struct jpeg_error_mgr {
    char pad00[0x6C];
    int num_warnings;                   /* +0x6C */
    char pad70[0x84 - 0x70];
};
struct jpeg_compress_struct {
    struct jpeg_error_mgr *err;         /* +0x00 */
    char pad04[0x18 - 0x04];
    unsigned int image_width;           /* +0x18 */
    unsigned int image_height;          /* +0x1C */
    int input_components;               /* +0x20 */
    int in_color_space;                 /* +0x24 2: JCS_RGB */
    char pad28[0xD8 - 0x28];
    unsigned int next_scanline;         /* +0xD8 */
    char padDC[0x168 - 0xDC];
};
struct jpeg_error_mgr *jpeg_std_error(struct jpeg_error_mgr *err);              /* orig 0x4410F0 */
void jpeg_CreateCompress(struct jpeg_compress_struct *cinfo, int version, unsigned size);  /* orig 0x4411E0 */
void jpeg_stdio_dest(struct jpeg_compress_struct *cinfo, FILE *f);               /* orig 0x441DB0 */
void jpeg_set_defaults(struct jpeg_compress_struct *cinfo);                      /* orig 0x441870 */
void jpeg_set_quality(struct jpeg_compress_struct *cinfo, int quality, int baseline);  /* orig 0x441840 */
void jpeg_start_compress(struct jpeg_compress_struct *cinfo, int write_all);     /* orig 0x4414F0 */
unsigned jpeg_write_scanlines(struct jpeg_compress_struct *cinfo, unsigned char **rows, unsigned n);  /* orig 0x441570 */
void jpeg_finish_compress(struct jpeg_compress_struct *cinfo);                   /* orig 0x441310 */
void jpeg_destroy_compress(struct jpeg_compress_struct *cinfo);                  /* orig 0x4412A0 */
int *jpeg_alibi_jmpbuf(void);   /* orig 0x4410E0 ALIBI's error manager: where error_exit longjmps to */

struct jpeg_decompress_struct;
struct jpeg_memory_mgr {
    void *alloc_small;
    void *alloc_large;
    unsigned char **(*alloc_sarray)(struct jpeg_decompress_struct *cinfo, int pool_id, unsigned samplesperrow,
                                    unsigned numrows);
};
struct jpeg_decompress_struct {
    struct jpeg_error_mgr *err;         /* +0x00 */
    struct jpeg_memory_mgr *mem;        /* +0x04 */
    char pad08[0x28 - 0x08];
    int out_color_space;                /* +0x28 1: JCS_GRAYSCALE */
    unsigned int scale_num;             /* +0x2C */
    unsigned int scale_denom;           /* +0x30 */
    double output_gamma;                /* +0x38 */
    int buffered_image;                 /* +0x40 */
    int raw_data_out;                   /* +0x44 */
    int dct_method;                     /* +0x48 1: JDCT_IFAST */
    int do_fancy_upsampling;            /* +0x4C */
    char pad50[0x70 - 0x50];
    unsigned int output_width;          /* +0x70 */
    unsigned int output_height;         /* +0x74 */
    int out_color_components;           /* +0x78 */
    int output_components;              /* +0x7C */
    char pad80[0x8C - 0x80];
    unsigned int output_scanline;       /* +0x8C */
    char pad90[0x1D0 - 0x90];
};
void jpeg_CreateDecompress(struct jpeg_decompress_struct *cinfo, int version, unsigned size);   /* orig 0x43FE10 */
void jpeg_alibi_mem_src(struct jpeg_decompress_struct *cinfo, const unsigned char *data, unsigned size);  /* orig 0x440F20 */
int jpeg_read_header(struct jpeg_decompress_struct *cinfo, int require_image);  /* orig 0x43FF60 */
void jpeg_calc_output_dimensions(struct jpeg_decompress_struct *cinfo);         /* orig 0x440790 */
int jpeg_start_decompress(struct jpeg_decompress_struct *cinfo);                /* orig 0x4403B0 */
unsigned jpeg_read_scanlines(struct jpeg_decompress_struct *cinfo, unsigned char **rows, unsigned n);  /* orig 0x440510 */
int jpeg_finish_decompress(struct jpeg_decompress_struct *cinfo);               /* orig 0x4402E0 */
void jpeg_destroy_decompress(struct jpeg_decompress_struct *cinfo);             /* orig 0x43FEE0 */

/* the JPEG decoder's results */
/* zero-initialised: .bss in definition order */
int g_jpeg_height = 0;           /* 0x5BC04C */
int g_jpeg_width = 0;            /* 0x5BC050 */
int g_jpeg_warnings = 0;         /* 0x5BC054 */
int g_jpeg_scale = 0;            /* 0x5BC058 */
int g_jpeg_bits = 0;             /* 0x5BC05C */
int g_jpeg_bpp = 0;              /* 0x5BC060 */
unsigned char *g_jpeg_pixels = 0; /* 0x5BC064 */

}

/* orig 0x439B20 */
unsigned char *JpegGetPixels(void)
{
    return g_jpeg_pixels;
}

/* orig 0x439B30 */
int JpegGetWidth(void)
{
    return g_jpeg_width;
}

/* orig 0x439B40 */
int JpegGetHeight(void)
{
    return g_jpeg_height;
}

/* orig 0x439B50 */
int JpegGetBpp(void)
{
    return g_jpeg_bpp;
}

/* orig 0x439B60 */
int JpegGetBits(void)
{
    return g_jpeg_bits;
}

/* orig 0x439B70 */
int JpegGetScale(void)
{
    return g_jpeg_scale;
}

/* orig 0x439B80 */
int JpegGetWarnings(void)
{
    return g_jpeg_warnings;
}

/* orig 0x439B90: a JPEG held in memory decoded into a new buffer of 24-bit pixels, blue first (the results above); a
 * greyscale image expanded to them, other colour spaces refused. `name` unused. Mode 1 scales down by 1 << (24-bit
 * size / memlimit KB), at most 8 (more than is needed to fit: at 2.5 times the limit it takes 4), mode 2 a fast 1/8
 * preview (IFAST DCT, no fancy upsampling). 0 on a libjpeg error (its error_exit longjmps back here). Original bugs,
 * kept: that error leaks the pixel buffer, a file that stores RGB instead of YCbCr comes out red first, and mode 1's
 * shift isn't limited (from 31 on the scale goes wrong; nothing uses mode 1). */
int JpegDecodeMem(const char *name, struct JpegOptions *opts, const unsigned char *data, unsigned size)
{
    struct jpeg_error_mgr err;
    struct jpeg_decompress_struct cinfo;
    unsigned char **rows;
    unsigned char *dst;
    int stride, limit, i;
    unsigned shift;
    if (!data || !size)
        return 0;
    if (setjmp(jpeg_alibi_jmpbuf()) != 0)
        return 0;
    cinfo.err = jpeg_std_error(&err);
    jpeg_CreateDecompress(&cinfo, 61, sizeof cinfo);
    jpeg_alibi_mem_src(&cinfo, data, size);
    jpeg_read_header(&cinfo, 1);
    jpeg_calc_output_dimensions(&cinfo);
    if (cinfo.output_components != 3 && cinfo.out_color_space != 1)
        goto fail;
    g_jpeg_bpp = cinfo.output_components;
    g_jpeg_bits = cinfo.output_components * 8;
    if (opts->mode == 1) {
        limit = opts->memlimit;
        if (limit < 0x18)
            limit = 0x18;
        shift = (cinfo.output_width * cinfo.output_height * 3) / ((unsigned)limit << 10);
        g_jpeg_scale = 1 << shift;
        if (g_jpeg_scale > 8)
            g_jpeg_scale = 8;
        cinfo.scale_denom = g_jpeg_scale;
        cinfo.scale_num = 1;
        jpeg_calc_output_dimensions(&cinfo);
    } else if (opts->mode == 2) {
        g_jpeg_scale = 8;
        cinfo.scale_num = 1;
        cinfo.scale_denom = 8;
        cinfo.dct_method = 1;
        cinfo.do_fancy_upsampling = 0;
        jpeg_calc_output_dimensions(&cinfo);
    } else {
        g_jpeg_scale = 1;
    }
    stride = cinfo.output_width * cinfo.output_components;
    g_jpeg_width = cinfo.output_width;
    g_jpeg_height = cinfo.output_height;
    if (cinfo.out_color_space == 1) {
        g_jpeg_bpp *= 3;
        g_jpeg_bits *= 3;
    }
    dst = new unsigned char[cinfo.output_height * cinfo.output_width * g_jpeg_bpp];
    g_jpeg_pixels = dst;
    if (!dst) {
fail:
        jpeg_destroy_decompress(&cinfo);
        return 0;
    }
    rows = cinfo.mem->alloc_sarray(&cinfo, 1, stride, 1);
    jpeg_start_decompress(&cinfo);
    while (cinfo.output_scanline < cinfo.output_height) {
        jpeg_read_scanlines(&cinfo, rows, 1);
        if (cinfo.out_color_space == 1) {
            for (i = 0; i < stride; i++) {
                *dst++ = rows[0][i];
                *dst++ = rows[0][i];
                *dst++ = rows[0][i];
            }
        } else {
            memcpy(dst, rows[0], stride);
            dst += stride;
        }
    }
    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    g_jpeg_warnings = err.num_warnings;
    return 1;
}

/* orig 0x439E70: a 24-bit image (blue first) to a baseline JPEG file; 0 if the file can't be created or libjpeg
 * fails (original bugs, kept: the first leaks the compressor, the second leaves the file open). Matches with Visual
 * C++ 5.0, which pops the stack after every call as all of the bundled C libraries do (libjpeg: 217 calls followed
 * by add esp); every VC6 code generator merges those pops. The success path is nested in at least one
 * of the two tests (with a return 0 of its own for both, the code differs) */
int JpegWriteFile(const char *name, int quality, const unsigned char *rgb, int width, int height)
{
    struct jpeg_error_mgr err;
    struct jpeg_compress_struct cinfo;
    const unsigned char *pixels = rgb;
    unsigned char *row;
    FILE *f;
    int stride;
    if (!setjmp(jpeg_alibi_jmpbuf())) {
        cinfo.err = jpeg_std_error(&err);
        jpeg_CreateCompress(&cinfo, 61, sizeof(cinfo));
        f = fopen(name, "wb");
        if (f) {
            jpeg_stdio_dest(&cinfo, f);
            cinfo.image_width = width;
            cinfo.image_height = height;
            cinfo.input_components = 3;
            cinfo.in_color_space = 2;
            jpeg_set_defaults(&cinfo);
            jpeg_set_quality(&cinfo, quality, 1);
            jpeg_start_compress(&cinfo, 1);
            stride = width * 3;
            while (cinfo.next_scanline < cinfo.image_height) {
                row = (unsigned char *)pixels + stride * cinfo.next_scanline;
                jpeg_write_scanlines(&cinfo, &row, 1);
            }
            jpeg_finish_compress(&cinfo);
            fclose(f);
            jpeg_destroy_compress(&cinfo);
            return 1;
        }
    }
    return 0;
}
