/* From libpng 0.96, Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc., and (c) 1996, 1997 Andreas Dilger.
 * Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled libpng 0.96's reading utilities (pngrutil.c; orig 0x444950-0x4476DD, the
 * messages at 0x484ED8-0x485812): big-endian integers, the CRC action and checks, the chunk handlers, the row
 * combination, interlace expansion and unfiltering, and the row bookkeeping. Visual C++ 5.0 Professional SP3 /Ox /J,
 * compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the
 * library's own (NOTICES.md); the structures are matching/png.h. */
#define PNG_INTERNAL
#include "png.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/png.h
 * declares. All 29 functions match with 387-391 or 393-397 more (png_combine_row and png_read_filter_row only near
 * there), so the file carries 395. Never defined or used. */
extern int pngrutil_decl_1, pngrutil_decl_2, pngrutil_decl_3, pngrutil_decl_4, pngrutil_decl_5, pngrutil_decl_6,
    pngrutil_decl_7, pngrutil_decl_8, pngrutil_decl_9, pngrutil_decl_10, pngrutil_decl_11, pngrutil_decl_12,
    pngrutil_decl_13, pngrutil_decl_14, pngrutil_decl_15, pngrutil_decl_16, pngrutil_decl_17, pngrutil_decl_18,
    pngrutil_decl_19, pngrutil_decl_20, pngrutil_decl_21, pngrutil_decl_22, pngrutil_decl_23, pngrutil_decl_24,
    pngrutil_decl_25, pngrutil_decl_26, pngrutil_decl_27, pngrutil_decl_28, pngrutil_decl_29, pngrutil_decl_30,
    pngrutil_decl_31, pngrutil_decl_32, pngrutil_decl_33, pngrutil_decl_34, pngrutil_decl_35, pngrutil_decl_36,
    pngrutil_decl_37, pngrutil_decl_38, pngrutil_decl_39, pngrutil_decl_40, pngrutil_decl_41, pngrutil_decl_42,
    pngrutil_decl_43, pngrutil_decl_44, pngrutil_decl_45, pngrutil_decl_46, pngrutil_decl_47, pngrutil_decl_48,
    pngrutil_decl_49, pngrutil_decl_50, pngrutil_decl_51, pngrutil_decl_52, pngrutil_decl_53, pngrutil_decl_54,
    pngrutil_decl_55, pngrutil_decl_56, pngrutil_decl_57, pngrutil_decl_58, pngrutil_decl_59, pngrutil_decl_60,
    pngrutil_decl_61, pngrutil_decl_62, pngrutil_decl_63, pngrutil_decl_64, pngrutil_decl_65, pngrutil_decl_66,
    pngrutil_decl_67, pngrutil_decl_68, pngrutil_decl_69, pngrutil_decl_70, pngrutil_decl_71, pngrutil_decl_72,
    pngrutil_decl_73, pngrutil_decl_74, pngrutil_decl_75, pngrutil_decl_76, pngrutil_decl_77, pngrutil_decl_78,
    pngrutil_decl_79, pngrutil_decl_80, pngrutil_decl_81, pngrutil_decl_82, pngrutil_decl_83, pngrutil_decl_84,
    pngrutil_decl_85, pngrutil_decl_86, pngrutil_decl_87, pngrutil_decl_88, pngrutil_decl_89, pngrutil_decl_90,
    pngrutil_decl_91, pngrutil_decl_92, pngrutil_decl_93, pngrutil_decl_94, pngrutil_decl_95, pngrutil_decl_96,
    pngrutil_decl_97, pngrutil_decl_98, pngrutil_decl_99, pngrutil_decl_100, pngrutil_decl_101, pngrutil_decl_102,
    pngrutil_decl_103, pngrutil_decl_104, pngrutil_decl_105, pngrutil_decl_106, pngrutil_decl_107, pngrutil_decl_108,
    pngrutil_decl_109, pngrutil_decl_110, pngrutil_decl_111, pngrutil_decl_112, pngrutil_decl_113, pngrutil_decl_114,
    pngrutil_decl_115, pngrutil_decl_116, pngrutil_decl_117, pngrutil_decl_118, pngrutil_decl_119, pngrutil_decl_120,
    pngrutil_decl_121, pngrutil_decl_122, pngrutil_decl_123, pngrutil_decl_124, pngrutil_decl_125, pngrutil_decl_126,
    pngrutil_decl_127, pngrutil_decl_128, pngrutil_decl_129, pngrutil_decl_130, pngrutil_decl_131, pngrutil_decl_132,
    pngrutil_decl_133, pngrutil_decl_134, pngrutil_decl_135, pngrutil_decl_136, pngrutil_decl_137, pngrutil_decl_138,
    pngrutil_decl_139, pngrutil_decl_140, pngrutil_decl_141, pngrutil_decl_142, pngrutil_decl_143, pngrutil_decl_144,
    pngrutil_decl_145, pngrutil_decl_146, pngrutil_decl_147, pngrutil_decl_148, pngrutil_decl_149, pngrutil_decl_150,
    pngrutil_decl_151, pngrutil_decl_152, pngrutil_decl_153, pngrutil_decl_154, pngrutil_decl_155, pngrutil_decl_156,
    pngrutil_decl_157, pngrutil_decl_158, pngrutil_decl_159, pngrutil_decl_160, pngrutil_decl_161, pngrutil_decl_162,
    pngrutil_decl_163, pngrutil_decl_164, pngrutil_decl_165, pngrutil_decl_166, pngrutil_decl_167, pngrutil_decl_168,
    pngrutil_decl_169, pngrutil_decl_170, pngrutil_decl_171, pngrutil_decl_172, pngrutil_decl_173, pngrutil_decl_174,
    pngrutil_decl_175, pngrutil_decl_176, pngrutil_decl_177, pngrutil_decl_178, pngrutil_decl_179, pngrutil_decl_180,
    pngrutil_decl_181, pngrutil_decl_182, pngrutil_decl_183, pngrutil_decl_184, pngrutil_decl_185, pngrutil_decl_186,
    pngrutil_decl_187, pngrutil_decl_188, pngrutil_decl_189, pngrutil_decl_190, pngrutil_decl_191, pngrutil_decl_192,
    pngrutil_decl_193, pngrutil_decl_194, pngrutil_decl_195, pngrutil_decl_196, pngrutil_decl_197, pngrutil_decl_198,
    pngrutil_decl_199, pngrutil_decl_200, pngrutil_decl_201, pngrutil_decl_202, pngrutil_decl_203, pngrutil_decl_204,
    pngrutil_decl_205, pngrutil_decl_206, pngrutil_decl_207, pngrutil_decl_208, pngrutil_decl_209, pngrutil_decl_210,
    pngrutil_decl_211, pngrutil_decl_212, pngrutil_decl_213, pngrutil_decl_214, pngrutil_decl_215, pngrutil_decl_216,
    pngrutil_decl_217, pngrutil_decl_218, pngrutil_decl_219, pngrutil_decl_220, pngrutil_decl_221, pngrutil_decl_222,
    pngrutil_decl_223, pngrutil_decl_224, pngrutil_decl_225, pngrutil_decl_226, pngrutil_decl_227, pngrutil_decl_228,
    pngrutil_decl_229, pngrutil_decl_230, pngrutil_decl_231, pngrutil_decl_232, pngrutil_decl_233, pngrutil_decl_234,
    pngrutil_decl_235, pngrutil_decl_236, pngrutil_decl_237, pngrutil_decl_238, pngrutil_decl_239, pngrutil_decl_240,
    pngrutil_decl_241, pngrutil_decl_242, pngrutil_decl_243, pngrutil_decl_244, pngrutil_decl_245, pngrutil_decl_246,
    pngrutil_decl_247, pngrutil_decl_248, pngrutil_decl_249, pngrutil_decl_250, pngrutil_decl_251, pngrutil_decl_252,
    pngrutil_decl_253, pngrutil_decl_254, pngrutil_decl_255, pngrutil_decl_256, pngrutil_decl_257, pngrutil_decl_258,
    pngrutil_decl_259, pngrutil_decl_260, pngrutil_decl_261, pngrutil_decl_262, pngrutil_decl_263, pngrutil_decl_264,
    pngrutil_decl_265, pngrutil_decl_266, pngrutil_decl_267, pngrutil_decl_268, pngrutil_decl_269, pngrutil_decl_270,
    pngrutil_decl_271, pngrutil_decl_272, pngrutil_decl_273, pngrutil_decl_274, pngrutil_decl_275, pngrutil_decl_276,
    pngrutil_decl_277, pngrutil_decl_278, pngrutil_decl_279, pngrutil_decl_280, pngrutil_decl_281, pngrutil_decl_282,
    pngrutil_decl_283, pngrutil_decl_284, pngrutil_decl_285, pngrutil_decl_286, pngrutil_decl_287, pngrutil_decl_288,
    pngrutil_decl_289, pngrutil_decl_290, pngrutil_decl_291, pngrutil_decl_292, pngrutil_decl_293, pngrutil_decl_294,
    pngrutil_decl_295, pngrutil_decl_296, pngrutil_decl_297, pngrutil_decl_298, pngrutil_decl_299, pngrutil_decl_300,
    pngrutil_decl_301, pngrutil_decl_302, pngrutil_decl_303, pngrutil_decl_304, pngrutil_decl_305, pngrutil_decl_306,
    pngrutil_decl_307, pngrutil_decl_308, pngrutil_decl_309, pngrutil_decl_310, pngrutil_decl_311, pngrutil_decl_312,
    pngrutil_decl_313, pngrutil_decl_314, pngrutil_decl_315, pngrutil_decl_316, pngrutil_decl_317, pngrutil_decl_318,
    pngrutil_decl_319, pngrutil_decl_320, pngrutil_decl_321, pngrutil_decl_322, pngrutil_decl_323, pngrutil_decl_324,
    pngrutil_decl_325, pngrutil_decl_326, pngrutil_decl_327, pngrutil_decl_328, pngrutil_decl_329, pngrutil_decl_330,
    pngrutil_decl_331, pngrutil_decl_332, pngrutil_decl_333, pngrutil_decl_334, pngrutil_decl_335, pngrutil_decl_336,
    pngrutil_decl_337, pngrutil_decl_338, pngrutil_decl_339, pngrutil_decl_340, pngrutil_decl_341, pngrutil_decl_342,
    pngrutil_decl_343, pngrutil_decl_344, pngrutil_decl_345, pngrutil_decl_346, pngrutil_decl_347, pngrutil_decl_348,
    pngrutil_decl_349, pngrutil_decl_350, pngrutil_decl_351, pngrutil_decl_352, pngrutil_decl_353, pngrutil_decl_354,
    pngrutil_decl_355, pngrutil_decl_356, pngrutil_decl_357, pngrutil_decl_358, pngrutil_decl_359, pngrutil_decl_360,
    pngrutil_decl_361, pngrutil_decl_362, pngrutil_decl_363, pngrutil_decl_364, pngrutil_decl_365, pngrutil_decl_366,
    pngrutil_decl_367, pngrutil_decl_368, pngrutil_decl_369, pngrutil_decl_370, pngrutil_decl_371, pngrutil_decl_372,
    pngrutil_decl_373, pngrutil_decl_374, pngrutil_decl_375, pngrutil_decl_376, pngrutil_decl_377, pngrutil_decl_378,
    pngrutil_decl_379, pngrutil_decl_380, pngrutil_decl_381, pngrutil_decl_382, pngrutil_decl_383, pngrutil_decl_384,
    pngrutil_decl_385, pngrutil_decl_386, pngrutil_decl_387, pngrutil_decl_388, pngrutil_decl_389, pngrutil_decl_390,
    pngrutil_decl_391, pngrutil_decl_392, pngrutil_decl_393, pngrutil_decl_394, pngrutil_decl_395;

/* orig 0x444950: a big-endian 32-bit value */
png_uint_32 png_get_uint_32(png_bytep buf)
{
    png_uint_32 i;

    i = ((png_uint_32)(*buf) << 24) + ((png_uint_32)(*(buf + 1)) << 16) + ((png_uint_32)(*(buf + 2)) << 8) +
        (png_uint_32)(*(buf + 3));

    return (i);
}

/* orig 0x444980: the same, signed */
png_int_32 png_get_int_32(png_bytep buf)
{
    png_int_32 i;

    i = ((png_int_32)(*buf) << 24) + ((png_int_32)(*(buf + 1)) << 16) + ((png_int_32)(*(buf + 2)) << 8) +
        (png_int_32)(*(buf + 3));

    return (i);
}

/* orig 0x4449B0: a big-endian 16-bit value */
png_uint_16 png_get_uint_16(png_bytep buf)
{
    png_uint_16 i;

    i = (png_uint_16)(((png_uint_16)(*buf) << 8) + (png_uint_16)(*(buf + 1)));

    return (i);
}

/* orig 0x4449D0: how CRC errors in critical and in ancillary chunks are handled */
void png_set_crc_action(png_structp png_ptr, int crit_action, int ancil_action)
{
    /* critical chunks */
    switch (crit_action) {
    case PNG_CRC_NO_CHANGE: /* leave setting as is */
        break;
    case PNG_CRC_WARN_USE: /* warn/use data */
        png_ptr->flags &= ~PNG_FLAG_CRC_CRITICAL_MASK;
        png_ptr->flags |= PNG_FLAG_CRC_CRITICAL_USE;
        break;
    case PNG_CRC_QUIET_USE: /* quiet/use data */
        png_ptr->flags |= PNG_FLAG_CRC_CRITICAL_USE | PNG_FLAG_CRC_CRITICAL_IGNORE;
        break;
    case PNG_CRC_WARN_DISCARD: /* not a valid action for critical data */
        png_warning(png_ptr, "Can't discard critical data on CRC error.");
    case PNG_CRC_ERROR_QUIT: /* error/quit */
    case PNG_CRC_DEFAULT:
    default:
        png_ptr->flags &= ~PNG_FLAG_CRC_CRITICAL_MASK;
        break;
    }

    /* ancillary chunks */
    switch (ancil_action) {
    case PNG_CRC_NO_CHANGE: /* leave setting as is */
        break;
    case PNG_CRC_WARN_USE: /* warn/use data */
        png_ptr->flags &= ~PNG_FLAG_CRC_ANCILLARY_MASK;
        png_ptr->flags |= PNG_FLAG_CRC_ANCILLARY_USE;
        break;
    case PNG_CRC_QUIET_USE: /* quiet/use data */
        png_ptr->flags |= PNG_FLAG_CRC_ANCILLARY_USE | PNG_FLAG_CRC_ANCILLARY_NOWARN;
        break;
    case PNG_CRC_ERROR_QUIT: /* error/quit */
        png_ptr->flags &= ~PNG_FLAG_CRC_ANCILLARY_MASK;
        png_ptr->flags |= PNG_FLAG_CRC_ANCILLARY_NOWARN;
        break;
    case PNG_CRC_WARN_DISCARD: /* warn/discard data */
    case PNG_CRC_DEFAULT:
    default:
        png_ptr->flags &= ~PNG_FLAG_CRC_ANCILLARY_MASK;
        break;
    }
}

/* orig 0x444A80: chunk data read and added to the CRC */
void png_crc_read(png_structp png_ptr, png_bytep buf, png_size_t length)
{
    png_read_data(png_ptr, buf, length);
    png_calculate_crc(png_ptr, buf, length);
}

/* orig 0x444AB0: the rest of the chunk skipped through zbuf and its CRC checked; an error, or only a warning for an
 * ancillary chunk without CRC_ANCILLARY_NOWARN or a critical one with CRC_CRITICAL_USE. 1 on a CRC error. */
int png_crc_finish(png_structp png_ptr, png_uint_32 skip)
{
    png_uint_32 i;

    for (i = skip; i > png_ptr->zbuf_size; i -= png_ptr->zbuf_size) {
        png_crc_read(png_ptr, png_ptr->zbuf, png_ptr->zbuf_size);
    }
    if (i) {
        png_crc_read(png_ptr, png_ptr->zbuf, i);
    }

    if (png_crc_error(png_ptr)) {
        char msg[80];

        sprintf(msg, "CRC error in %s", png_ptr->chunk_name);

        if ((png_ptr->chunk_name[0] & 0x20 && /* ancillary */
             !(png_ptr->flags & PNG_FLAG_CRC_ANCILLARY_NOWARN)) ||
            (!(png_ptr->chunk_name[0] & 0x20) && /* critical */
             png_ptr->flags & PNG_FLAG_CRC_CRITICAL_USE)) {
            png_warning(png_ptr, msg);
        } else {
            png_error(png_ptr, msg);
        }
        return (1);
    }

    return (0);
}

/* orig 0x444B80: the chunk's CRC read and compared, unless the flags say not to use it */
int png_crc_error(png_structp png_ptr)
{
    png_byte crc_bytes[4];
    png_uint_32 crc;
    int need_crc = 1;

    if (png_ptr->chunk_name[0] & 0x20) /* ancillary */
    {
        if ((png_ptr->flags & PNG_FLAG_CRC_ANCILLARY_MASK) ==
            (PNG_FLAG_CRC_ANCILLARY_USE | PNG_FLAG_CRC_ANCILLARY_NOWARN))
            need_crc = 0;
    } else /* critical */
    {
        if (png_ptr->flags & PNG_FLAG_CRC_CRITICAL_IGNORE)
            need_crc = 0;
    }

    png_read_data(png_ptr, crc_bytes, 4);

    if (need_crc) {
        crc = png_get_uint_32(crc_bytes);
        return ((int)(crc != png_ptr->crc));
    } else
        return (0);
}

/* orig 0x444BF0 */
void png_handle_IHDR(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_byte buf[13];
    png_uint_32 width, height;
    int bit_depth, color_type, compression_type, filter_type;
    int interlace_type;

    if (png_ptr->mode != 0)
        png_error(png_ptr, "Out of place IHDR");

    /* check the length */
    if (length != 13)
        png_error(png_ptr, "Invalid IHDR chunk");

    png_ptr->mode |= PNG_HAVE_IHDR;

    png_crc_read(png_ptr, buf, 13);
    png_crc_finish(png_ptr, 0);

    width = png_get_uint_32(buf);
    height = png_get_uint_32(buf + 4);
    bit_depth = buf[8];
    color_type = buf[9];
    compression_type = buf[10];
    filter_type = buf[11];
    interlace_type = buf[12];

    /* check for width and height valid values */
    if (width == 0 || width > (png_uint_32)2147483647L || height == 0 || height > (png_uint_32)2147483647L)
        png_error(png_ptr, "Invalid image size in IHDR");

    /* check other values */
    if (bit_depth != 1 && bit_depth != 2 && bit_depth != 4 && bit_depth != 8 && bit_depth != 16)
        png_error(png_ptr, "Invalid bit depth in IHDR");

    if (color_type < 0 || color_type == 1 || color_type == 5 || color_type > 6)
        png_error(png_ptr, "Invalid color type in IHDR");

    if ((color_type == PNG_COLOR_TYPE_RGB || color_type == PNG_COLOR_TYPE_GRAY_ALPHA ||
         color_type == PNG_COLOR_TYPE_RGB_ALPHA) &&
        bit_depth < 8)
        png_error(png_ptr, "Invalid color type/bit depth combination in IHDR");

    if (interlace_type > 1)
        png_error(png_ptr, "Unknown interlace method in IHDR");

    if (compression_type != 0)
        png_error(png_ptr, "Unknown compression method in IHDR");

    if (filter_type != 0)
        png_error(png_ptr, "Unknown filter method in IHDR");

    /* set internal variables */
    png_ptr->width = width;
    png_ptr->height = height;
    png_ptr->bit_depth = (png_byte)bit_depth;
    png_ptr->interlaced = (png_byte)interlace_type;
    png_ptr->color_type = (png_byte)color_type;

    /* find number of channels */
    switch (png_ptr->color_type) {
    case PNG_COLOR_TYPE_GRAY:
    case PNG_COLOR_TYPE_PALETTE:
        png_ptr->channels = 1;
        break;
    case PNG_COLOR_TYPE_RGB:
        png_ptr->channels = 3;
        break;
    case PNG_COLOR_TYPE_GRAY_ALPHA:
        png_ptr->channels = 2;
        break;
    case PNG_COLOR_TYPE_RGB_ALPHA:
        png_ptr->channels = 4;
        break;
    }

    /* set up other useful info */
    png_ptr->pixel_depth = (png_byte)(png_ptr->bit_depth * png_ptr->channels);
    png_ptr->rowbytes = ((png_ptr->width * (png_uint_32)png_ptr->pixel_depth + 7) >> 3);
    png_set_IHDR(png_ptr, info_ptr, width, height, bit_depth, color_type, interlace_type, compression_type,
                 filter_type);
}

/* orig 0x444E60: for a palette image the CRC is png_crc_finish's; for another (where PLTE is only a suggestion) a CRC
 * error may drop the palette, as for an ancillary chunk */
void png_handle_PLTE(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_colorp palette;
    int num, i;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before PLTE");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid PLTE after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (png_ptr->mode & PNG_HAVE_PLTE)
        png_error(png_ptr, "Duplicate PLTE chunk");

    png_ptr->mode |= PNG_HAVE_PLTE;

    if (length % 3) {
        if (png_ptr->color_type != PNG_COLOR_TYPE_PALETTE) {
            png_warning(png_ptr, "Invalid palette chunk");
            png_crc_finish(png_ptr, length);
            return;
        } else {
            png_error(png_ptr, "Invalid palette chunk");
        }
    }

    num = (int)length / 3;
    palette = (png_colorp)png_malloc(png_ptr, num * sizeof(png_color));
    png_ptr->flags |= PNG_FLAG_FREE_PALETTE;
    for (i = 0; i < num; i++) {
        png_byte buf[3];

        png_crc_read(png_ptr, buf, 3);
        /* don't depend upon png_color being any order */
        palette[i].red = buf[0];
        palette[i].green = buf[1];
        palette[i].blue = buf[2];
    }

    /* a palette image needs the chunk: the normal CRC handling; for an RGB image it is treated as ancillary */
    if (png_ptr->color_type == PNG_COLOR_TYPE_PALETTE) {
        png_crc_finish(png_ptr, 0);
    } else if (png_crc_error(png_ptr)) /* only if we have a CRC error */
    {
        char msg[80];

        sprintf(msg, "CRC error in %s", png_ptr->chunk_name);
        /* not using the data: an error, or a warning and the chunk ignored */
        if (!(png_ptr->flags & PNG_FLAG_CRC_ANCILLARY_USE)) {
            if (png_ptr->flags & PNG_FLAG_CRC_ANCILLARY_NOWARN) {
                png_error(png_ptr, msg);
            } else {
                png_warning(png_ptr, msg);
                png_ptr->flags &= ~PNG_FLAG_FREE_PALETTE;
                png_free(png_ptr, palette);
                return;
            }
        }
        /* otherwise (optionally) a warning, and the chunk used */
        else if (!(png_ptr->flags & PNG_FLAG_CRC_ANCILLARY_NOWARN)) {
            png_warning(png_ptr, msg);
        }
    }

    png_ptr->palette = palette;
    png_ptr->num_palette = (png_uint_16)num;
    png_set_PLTE(png_ptr, info_ptr, palette, num);
}

/* orig 0x445030 */
void png_handle_IEND(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    if (!(png_ptr->mode & PNG_HAVE_IHDR) || !(png_ptr->mode & PNG_HAVE_IDAT)) {
        png_error(png_ptr, "No image in file");
    }

    png_ptr->mode |= (PNG_AFTER_IDAT | PNG_HAVE_IEND);

    if (length != 0) {
        png_warning(png_ptr, "Incorrect IEND chunk length");
    }
    png_crc_finish(png_ptr, length);
}

/* orig 0x445080 */
void png_handle_gAMA(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_uint_32 igamma;
    float file_gamma;
    png_byte buf[4];

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before gAMA");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid gAMA after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (png_ptr->mode & PNG_HAVE_PLTE)
        /* should be an error, but we can cope with it */
        png_warning(png_ptr, "Out of place gAMA chunk");

    else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_gAMA) {
        png_warning(png_ptr, "Duplicate gAMA chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (length != 4) {
        png_warning(png_ptr, "Incorrect gAMA chunk length");
        png_crc_finish(png_ptr, length);
        return;
    }

    png_crc_read(png_ptr, buf, 4);
    if (png_crc_finish(png_ptr, 0))
        return;

    igamma = png_get_uint_32(buf);
    /* check for zero gamma */
    if (igamma == 0)
        return;

    file_gamma = (float)igamma / (float)100000.0;
    png_ptr->gamma = file_gamma;
    png_set_gAMA(png_ptr, info_ptr, file_gamma);
}

/* orig 0x4451B0 */
void png_handle_sBIT(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_size_t truelen;
    png_byte buf[4];

    buf[0] = buf[1] = buf[2] = buf[3] = 0;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before sBIT");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid sBIT after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (png_ptr->mode & PNG_HAVE_PLTE) {
        /* should be an error, but we can cope with it */
        png_warning(png_ptr, "Out of place sBIT chunk");
    } else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_sBIT) {
        png_warning(png_ptr, "Duplicate sBIT chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (png_ptr->color_type == PNG_COLOR_TYPE_PALETTE)
        truelen = 3;
    else
        truelen = (png_size_t)png_ptr->channels;

    if (length != truelen) {
        png_warning(png_ptr, "Incorrect sBIT chunk length");
        png_crc_finish(png_ptr, length);
        return;
    }

    png_crc_read(png_ptr, buf, truelen);
    if (png_crc_finish(png_ptr, 0))
        return;

    if (png_ptr->color_type & PNG_COLOR_MASK_COLOR) {
        png_ptr->sig_bit.red = buf[0];
        png_ptr->sig_bit.green = buf[1];
        png_ptr->sig_bit.blue = buf[2];
        png_ptr->sig_bit.alpha = buf[3];
    } else {
        png_ptr->sig_bit.gray = buf[0];
        png_ptr->sig_bit.alpha = buf[1];
    }
    png_set_sBIT(png_ptr, info_ptr, &(png_ptr->sig_bit));
}

/* orig 0x445320: the message for a missing IHDR says sBIT */
void png_handle_cHRM(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_byte buf[4];
    png_uint_32 val;
    float white_x, white_y, red_x, red_y, green_x, green_y, blue_x, blue_y;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before sBIT");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid cHRM after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (png_ptr->mode & PNG_HAVE_PLTE)
        /* should be an error, but we can cope with it */
        png_warning(png_ptr, "Missing PLTE before cHRM");

    else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_cHRM) {
        png_warning(png_ptr, "Duplicate cHRM chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (length != 32) {
        png_warning(png_ptr, "Incorrect cHRM chunk length");
        png_crc_finish(png_ptr, length);
        return;
    }

    png_crc_read(png_ptr, buf, 4);
    val = png_get_uint_32(buf);
    white_x = (float)val / (float)100000.0;

    png_crc_read(png_ptr, buf, 4);
    val = png_get_uint_32(buf);
    white_y = (float)val / (float)100000.0;

    if (white_x < 0 || white_x > 0.8 || white_y < 0 || white_y > 0.8 || white_x + white_y > 1.0) {
        png_warning(png_ptr, "Invalid cHRM white point");
        png_crc_finish(png_ptr, 24);
        return;
    }

    png_crc_read(png_ptr, buf, 4);
    val = png_get_uint_32(buf);
    red_x = (float)val / (float)100000.0;

    png_crc_read(png_ptr, buf, 4);
    val = png_get_uint_32(buf);
    red_y = (float)val / (float)100000.0;

    if (red_x < 0 || red_x > 0.8 || red_y < 0 || red_y > 0.8 || red_x + red_y > 1.0) {
        png_warning(png_ptr, "Invalid cHRM red point");
        png_crc_finish(png_ptr, 16);
        return;
    }

    png_crc_read(png_ptr, buf, 4);
    val = png_get_uint_32(buf);
    green_x = (float)val / (float)100000.0;

    png_crc_read(png_ptr, buf, 4);
    val = png_get_uint_32(buf);
    green_y = (float)val / (float)100000.0;

    if (green_x < 0 || green_x > 0.8 || green_y < 0 || green_y > 0.8 || green_x + green_y > 1.0) {
        png_warning(png_ptr, "Invalid cHRM green point");
        png_crc_finish(png_ptr, 8);
        return;
    }

    png_crc_read(png_ptr, buf, 4);
    val = png_get_uint_32(buf);
    blue_x = (float)val / (float)100000.0;

    png_crc_read(png_ptr, buf, 4);
    val = png_get_uint_32(buf);
    blue_y = (float)val / (float)100000.0;

    if (blue_x < (float)0 || blue_x > 0.8 || blue_y < (float)0 || blue_y > 0.8 || blue_x + blue_y > 1.0) {
        png_warning(png_ptr, "Invalid cHRM blue point");
        png_crc_finish(png_ptr, 0);
        return;
    }

    if (png_crc_finish(png_ptr, 0))
        return;

    png_set_cHRM(png_ptr, info_ptr, white_x, white_y, red_x, red_y, green_x, green_y, blue_x, blue_y);
}

/* orig 0x445850: "Duplcate" as in the binary; a palette image's missing PLTE only warns */
void png_handle_tRNS(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before tRNS");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid tRNS after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_tRNS) {
        png_warning(png_ptr, "Duplcate tRNS chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (png_ptr->color_type == PNG_COLOR_TYPE_PALETTE) {
        if (!(png_ptr->mode & PNG_HAVE_PLTE)) {
            /* should be an error, but we can cope with it */
            png_warning(png_ptr, "Missing PLTE before tRNS");
        } else if (length > png_ptr->num_palette) {
            png_warning(png_ptr, "Incorrect tRNS chunk length");
            png_crc_finish(png_ptr, length);
            return;
        }

        png_ptr->trans = (png_bytep)png_malloc(png_ptr, length);
        png_ptr->flags |= PNG_FLAG_FREE_TRANS;
        png_crc_read(png_ptr, png_ptr->trans, (png_size_t)length);
        png_ptr->num_trans = (png_uint_16)length;
    } else if (png_ptr->color_type == PNG_COLOR_TYPE_RGB) {
        png_byte buf[6];

        if (length != 6) {
            png_warning(png_ptr, "Incorrect tRNS chunk length");
            png_crc_finish(png_ptr, length);
            return;
        }

        png_crc_read(png_ptr, buf, (png_size_t)length);
        png_ptr->num_trans = 3;
        png_ptr->trans_values.red = png_get_uint_16(buf);
        png_ptr->trans_values.green = png_get_uint_16(buf + 2);
        png_ptr->trans_values.blue = png_get_uint_16(buf + 4);
    } else if (png_ptr->color_type == PNG_COLOR_TYPE_GRAY) {
        png_byte buf[6];

        if (length != 2) {
            png_warning(png_ptr, "Incorrect tRNS chunk length");
            png_crc_finish(png_ptr, length);
            return;
        }

        png_crc_read(png_ptr, buf, 2);
        png_ptr->num_trans = 1;
        png_ptr->trans_values.gray = png_get_uint_16(buf);
    } else {
        png_warning(png_ptr, "tRNS chunk not allowed with alpha channel");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (png_crc_finish(png_ptr, 0))
        return;

    png_set_tRNS(png_ptr, info_ptr, png_ptr->trans, png_ptr->num_trans, &(png_ptr->trans_values));
}

/* orig 0x445A80: a palette index is turned into its RGB colour too (not range-checked) */
void png_handle_bKGD(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_size_t truelen;
    png_byte buf[6];

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before bKGD");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid bKGD after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (png_ptr->color_type == PNG_COLOR_TYPE_PALETTE && !(png_ptr->mode & PNG_HAVE_PLTE)) {
        png_warning(png_ptr, "Missing PLTE before bKGD");
        png_crc_finish(png_ptr, length);
        return;
    } else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_bKGD) {
        png_warning(png_ptr, "Duplicate bKGD chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (png_ptr->color_type == PNG_COLOR_TYPE_PALETTE)
        truelen = 1;
    else if (png_ptr->color_type & PNG_COLOR_MASK_COLOR)
        truelen = 6;
    else
        truelen = 2;

    if (length != truelen) {
        png_warning(png_ptr, "Incorrect bKGD chunk length");
        png_crc_finish(png_ptr, length);
        return;
    }

    png_crc_read(png_ptr, buf, truelen);
    if (png_crc_finish(png_ptr, 0))
        return;

    /* the index value is converted into RGB components */
    if (png_ptr->color_type == PNG_COLOR_TYPE_PALETTE) {
        png_ptr->background.index = buf[0];
        png_ptr->background.red = (png_uint_16)png_ptr->palette[buf[0]].red;
        png_ptr->background.green = (png_uint_16)png_ptr->palette[buf[0]].green;
        png_ptr->background.blue = (png_uint_16)png_ptr->palette[buf[0]].blue;
    } else if (!(png_ptr->color_type & PNG_COLOR_MASK_COLOR)) /* GRAY */
    {
        png_ptr->background.red = png_ptr->background.green = png_ptr->background.blue =
            png_ptr->background.gray = png_get_uint_16(buf);
    } else {
        png_ptr->background.red = png_get_uint_16(buf);
        png_ptr->background.green = png_get_uint_16(buf + 2);
        png_ptr->background.blue = png_get_uint_16(buf + 4);
    }

    png_set_bKGD(png_ptr, info_ptr, &(png_ptr->background));
}

/* orig 0x445C60 */
void png_handle_hIST(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    int num, i;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before hIST");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid hIST after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (!(png_ptr->mode & PNG_HAVE_PLTE)) {
        png_warning(png_ptr, "Missing PLTE before hIST");
        png_crc_finish(png_ptr, length);
        return;
    } else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_hIST) {
        png_warning(png_ptr, "Duplicate hIST chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (length != (png_uint_32)(2 * png_ptr->num_palette)) {
        png_warning(png_ptr, "Incorrect hIST chunk length");
        png_crc_finish(png_ptr, length);
        return;
    }

    num = (int)length / 2;
    png_ptr->hist = (png_uint_16p)png_malloc(png_ptr, (png_uint_32)(num * sizeof(png_uint_16)));
    png_ptr->flags |= PNG_FLAG_FREE_HIST;
    for (i = 0; i < num; i++) {
        png_byte buf[2];

        png_crc_read(png_ptr, buf, 2);
        png_ptr->hist[i] = png_get_uint_16(buf);
    }

    if (png_crc_finish(png_ptr, 0))
        return;

    png_set_hIST(png_ptr, info_ptr, png_ptr->hist);
}

/* orig 0x445DB0 */
void png_handle_pHYs(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_byte buf[9];
    png_uint_32 res_x, res_y;
    int unit_type;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before pHYS");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid pHYS after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_pHYs) {
        png_warning(png_ptr, "Duplicate pHYS chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (length != 9) {
        png_warning(png_ptr, "Incorrect pHYs chunk length");
        png_crc_finish(png_ptr, length);
        return;
    }

    png_crc_read(png_ptr, buf, 9);
    if (png_crc_finish(png_ptr, 0))
        return;

    res_x = png_get_uint_32(buf);
    res_y = png_get_uint_32(buf + 4);
    unit_type = buf[8];
    png_set_pHYs(png_ptr, info_ptr, res_x, res_y, unit_type);
}

/* orig 0x445EC0 */
void png_handle_oFFs(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_byte buf[9];
    png_uint_32 offset_x, offset_y;
    int unit_type;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before oFFs");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid oFFs after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_oFFs) {
        png_warning(png_ptr, "Duplicate oFFs chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (length != 9) {
        png_warning(png_ptr, "Incorrect oFFs chunk length");
        png_crc_finish(png_ptr, length);
        return;
    }

    png_crc_read(png_ptr, buf, 9);
    if (png_crc_finish(png_ptr, 0))
        return;

    offset_x = png_get_uint_32(buf);
    offset_y = png_get_uint_32(buf + 4);
    unit_type = buf[8];
    png_set_oFFs(png_ptr, info_ptr, offset_x, offset_y, unit_type);
}

/* orig 0x445FD0: the purpose, the two limits, the equation type, the units and the parameters */
void png_handle_pCAL(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_charp purpose;
    png_int_32 X0, X1;
    png_byte type, nparams;
    png_charp buf, units, endptr;
    png_charpp params;
    int i;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before pCAL");
    else if (png_ptr->mode & PNG_HAVE_IDAT) {
        png_warning(png_ptr, "Invalid pCAL after IDAT");
        png_crc_finish(png_ptr, length);
        return;
    } else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_pCAL) {
        png_warning(png_ptr, "Duplicate pCAL chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    purpose = (png_charp)png_malloc(png_ptr, length + 1);
    png_crc_read(png_ptr, (png_bytep)purpose, (png_size_t)length);

    if (png_crc_finish(png_ptr, 0)) {
        png_free(png_ptr, purpose);
        return;
    }

    purpose[length] = '\0';
    endptr = purpose + length;

    /* the end of the purpose string */
    for (buf = purpose; *buf != '\0'; buf++)
        /* empty loop */;

    /* at least 12 bytes after the purpose string for the parameter information */
    if (endptr <= buf + 12) {
        png_warning(png_ptr, "Invalid pCAL data");
        png_free(png_ptr, purpose);
        return;
    }

    X0 = png_get_int_32((png_bytep)buf + 1);
    X1 = png_get_int_32((png_bytep)buf + 5);
    type = buf[9];
    nparams = buf[10];
    units = buf + 11;

    /* the right number of parameters for the known equation types */
    if ((type == PNG_EQUATION_LINEAR && nparams != 2) || (type == PNG_EQUATION_BASE_E && nparams != 3) ||
        (type == PNG_EQUATION_ARBITRARY && nparams != 3) || (type == PNG_EQUATION_HYPERBOLIC && nparams != 4)) {
        png_warning(png_ptr, "Invalid pCAL parameters for equation type");
        png_free(png_ptr, purpose);
        return;
    } else if (type >= PNG_EQUATION_LAST) {
        png_warning(png_ptr, "Unrecognized equation type for pCAL chunk");
    }

    for (buf = units; *buf; buf++)
        /* empty loop to move past the units string */;

    params = (png_charpp)png_malloc(png_ptr, (png_uint_32)(nparams * sizeof(png_charp)));

    /* the start of each parameter string */
    for (i = 0; i < (int)nparams; i++) {
        buf++; /* skip the null string terminator from previous parameter */

        for (params[i] = buf; *buf != '\0' && buf <= endptr; buf++)
            /* empty loop to move past each parameter string */;

        /* not run out of data yet */
        if (buf > endptr) {
            png_warning(png_ptr, "Invalid pCAL data");
            png_free(png_ptr, purpose);
            png_free(png_ptr, params);
            return;
        }
    }

    png_set_pCAL(png_ptr, info_ptr, purpose, X0, X1, type, nparams, units, params);

    png_free(png_ptr, purpose);
    png_free(png_ptr, params);
}

/* orig 0x446220 */
void png_handle_tIME(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_byte buf[7];
    png_time mod_time;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Out of place tIME chunk");
    else if (info_ptr != NULL && info_ptr->valid & PNG_INFO_tIME) {
        png_warning(png_ptr, "Duplicate tIME chunk");
        png_crc_finish(png_ptr, length);
        return;
    }

    if (png_ptr->mode & PNG_HAVE_IDAT)
        png_ptr->mode |= PNG_AFTER_IDAT;

    if (length != 7) {
        png_warning(png_ptr, "Incorrect tIME chunk length");
        png_crc_finish(png_ptr, length);
        return;
    }

    png_crc_read(png_ptr, buf, 7);
    if (png_crc_finish(png_ptr, 0))
        return;

    mod_time.second = buf[6];
    mod_time.minute = buf[5];
    mod_time.hour = buf[4];
    mod_time.day = buf[3];
    mod_time.month = buf[2];
    mod_time.year = png_get_uint_16(buf);

    png_set_tIME(png_ptr, info_ptr, &mod_time);
}

/* orig 0x446320: the key and the text share one allocation, the info structure's afterwards */
void png_handle_tEXt(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_textp text_ptr;
    png_charp key;
    png_charp text;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before tEXt");

    if (png_ptr->mode & PNG_HAVE_IDAT)
        png_ptr->mode |= PNG_AFTER_IDAT;

    key = (png_charp)png_malloc(png_ptr, length + 1);
    png_crc_read(png_ptr, (png_bytep)key, length);

    if (png_crc_finish(png_ptr, 0)) {
        png_free(png_ptr, key);
        return;
    }

    key[length] = '\0';

    for (text = key; *text; text++)
        /* empty loop to find end of key */;

    if (text != key + length)
        text++;

    text_ptr = (png_textp)png_malloc(png_ptr, (png_uint_32)sizeof(png_text));
    text_ptr->compression = -1;
    text_ptr->key = key;
    text_ptr->text = text;

    png_set_text(png_ptr, info_ptr, text_ptr, 1);

    png_free(png_ptr, text_ptr);
}

/* orig 0x4463E0: the compressed text inflated through png_ptr->zstream in zbuf-sized steps; on a decoding error, or
 * an unknown compression type, what fits of the message replaces the text (on a decoding error the length it may
 * take comes from two unrelated pointers: the original's). Original bug, kept: data that ends before its zlib stream
 * leaves text NULL, which is then used; for a chunk of only a keyword and its zero, avail_in wraps round and inflate reads
 * past the buffer */
void png_handle_zTXt(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    static char msg[] = "Error decoding zTXt chunk"; /* orig 0x484ED8 */
    png_textp text_ptr;
    png_charp chunkdata;
    png_charp text;
    int comp_type = -1;

    if (!(png_ptr->mode & PNG_HAVE_IHDR))
        png_error(png_ptr, "Missing IHDR before zTXt");

    if (png_ptr->mode & PNG_HAVE_IDAT)
        png_ptr->mode |= PNG_AFTER_IDAT;

    chunkdata = (png_charp)png_malloc(png_ptr, length + 1);
    png_crc_read(png_ptr, (png_bytep)chunkdata, length);
    if (png_crc_finish(png_ptr, 0)) {
        png_free(png_ptr, chunkdata);
        return;
    }

    chunkdata[length] = '\0';

    for (text = chunkdata; *text; text++)
        /* empty loop */;

    /* zTXt must have some text after the keyword */
    if (text == chunkdata + length) {
        png_warning(png_ptr, "Zero length zTXt chunk");
    } else if ((comp_type = *(++text)) == 0) {
        png_size_t text_size, key_size;
        text++;

        png_ptr->zstream.next_in = (png_bytep)text;
        png_ptr->zstream.avail_in = (uInt)(length - (text - chunkdata));
        png_ptr->zstream.next_out = png_ptr->zbuf;
        png_ptr->zstream.avail_out = (uInt)png_ptr->zbuf_size;

        key_size = text - chunkdata;
        text_size = 0;
        text = NULL;

        while (png_ptr->zstream.avail_in) {
            int ret;

            ret = inflate(&png_ptr->zstream, Z_PARTIAL_FLUSH);
            if (ret != Z_OK && ret != Z_STREAM_END) {
                if (png_ptr->zstream.msg != NULL)
                    png_warning(png_ptr, png_ptr->zstream.msg);
                else
                    png_warning(png_ptr, msg);
                inflateReset(&png_ptr->zstream);
                png_ptr->zstream.avail_in = 0;

                if (text == NULL) {
                    text_size = key_size + sizeof(msg) + 1;
                    text = (png_charp)png_malloc(png_ptr, text_size);
                    png_memcpy(text, chunkdata, key_size);
                }

                text[text_size - 1] = 0x00;

                /* what we can of the error message into the text chunk (original bug, kept: a byte too many when it all fits) */
                text_size = (png_size_t)(chunkdata + length - text - 1);
                text_size = sizeof(msg) > text_size ? text_size : sizeof(msg);
                png_memcpy(text + key_size, msg, text_size + 1);
                break;
            }
            if (!png_ptr->zstream.avail_out || ret == Z_STREAM_END) {
                if (text == NULL) {
                    text = (png_charp)png_malloc(png_ptr, png_ptr->zbuf_size - png_ptr->zstream.avail_out +
                                                              key_size + 1);
                    png_memcpy(text + key_size, png_ptr->zbuf, png_ptr->zbuf_size - png_ptr->zstream.avail_out);
                    png_memcpy(text, chunkdata, key_size);
                    text_size = key_size + png_ptr->zbuf_size - png_ptr->zstream.avail_out;
                    *(text + text_size) = 0x00;
                } else {
                    png_charp tmp;

                    tmp = text;
                    text = (png_charp)png_malloc(png_ptr, text_size + png_ptr->zbuf_size -
                                                              png_ptr->zstream.avail_out + 1);
                    png_memcpy(text, tmp, text_size);
                    png_free(png_ptr, tmp);
                    png_memcpy(text + text_size, png_ptr->zbuf, (png_ptr->zbuf_size - png_ptr->zstream.avail_out));
                    text_size += png_ptr->zbuf_size - png_ptr->zstream.avail_out;
                    *(text + text_size) = 0x00;
                }
                if (ret != Z_STREAM_END) {
                    png_ptr->zstream.next_out = png_ptr->zbuf;
                    png_ptr->zstream.avail_out = (uInt)png_ptr->zbuf_size;
                } else {
                    break;
                }
            }
        }

        inflateReset(&png_ptr->zstream);
        png_ptr->zstream.avail_in = 0;

        png_free(png_ptr, chunkdata);
        chunkdata = text;
        text += key_size;
    } else /* unknown compression type */
    {
        char umsg[50];
        png_size_t text_size;

        sprintf(umsg, "Unknown zTXt compression type %d", comp_type);
        png_warning(png_ptr, umsg);

        /* what we can of the error message into the text chunk (original bug, kept: a byte too many when it all fits) */
        text_size = (png_size_t)(chunkdata + length - text - 1);
        text_size = sizeof(msg) > text_size ? text_size : sizeof(msg);
        png_memcpy(text, msg, text_size + 1);
    }

    text_ptr = (png_textp)png_malloc(png_ptr, (png_uint_32)sizeof(png_text));
    text_ptr->compression = comp_type;
    text_ptr->key = chunkdata;
    text_ptr->text = text;

    png_set_text(png_ptr, info_ptr, text_ptr, 1);

    png_free(png_ptr, text_ptr);
}

/* orig 0x446760: an unknown critical chunk is an error, an ancillary one skipped */
void png_handle_unknown(png_structp png_ptr, png_infop info_ptr, png_uint_32 length)
{
    png_check_chunk_name(png_ptr, png_ptr->chunk_name);

    if (!(png_ptr->chunk_name[0] & 0x20)) {
        char msg[40];

        sprintf(msg, "Unknown critical chunk %s", png_ptr->chunk_name);
        png_error(png_ptr, msg);
    }

    if (png_ptr->mode & PNG_HAVE_IDAT)
        png_ptr->mode |= PNG_AFTER_IDAT;

    png_crc_finish(png_ptr, length);
}

/* a chunk name byte outside A-Z and a-z (the lower bound is ')' in the binary) */
#define isnonalpha(c) ((c) < 41 || (c) > 122 || ((c) > 90 && (c) < 97))

/* orig 0x4467C0 */
void png_check_chunk_name(png_structp png_ptr, png_bytep chunk_name)
{
    if (isnonalpha(chunk_name[0]) || isnonalpha(chunk_name[1]) || isnonalpha(chunk_name[2]) ||
        isnonalpha(chunk_name[3])) {
        char msg[45];

        sprintf(msg, "Invalid chunk type 0x%02X 0x%02X 0x%02X 0x%02X", chunk_name[0], chunk_name[1], chunk_name[2],
                chunk_name[3]);
        png_error(png_ptr, msg);
    }
}

/* orig 0x446860: the decoded row into row; mask 0xff copies all of it, otherwise bits 7..0 of the mask select the
 * pixels of each group of 8 */
void png_combine_row(png_structp png_ptr, png_bytep row, int mask)
{
    if (mask == 0xff) {
        png_memcpy(row, png_ptr->row_buf + 1, (png_size_t)((png_ptr->row_info.pixel_depth * png_ptr->width + 7) >> 3));
    } else {
        switch (png_ptr->row_info.pixel_depth) {
        case 1: {
            png_bytep sp;
            png_bytep dp;
            int s_inc, s_start, s_end;
            int m;
            int shift;
            png_uint_32 i;

            sp = png_ptr->row_buf + 1;
            dp = row;
            m = 0x80;
            if (png_ptr->transformations & PNG_PACKSWAP) {
                s_start = 0;
                s_end = 7;
                s_inc = 1;
            } else {
                s_start = 7;
                s_end = 0;
                s_inc = -1;
            }

            shift = s_start;

            for (i = 0; i < png_ptr->width; i++) {
                if (m & mask) {
                    int value;

                    value = (*sp >> shift) & 0x1;
                    *dp &= (png_byte)((0x7f7f >> (7 - shift)) & 0xff);
                    *dp |= (png_byte)(value << shift);
                }

                if (shift == s_end) {
                    shift = s_start;
                    sp++;
                    dp++;
                } else
                    shift += s_inc;

                if (m == 1)
                    m = 0x80;
                else
                    m >>= 1;
            }
            break;
        }
        case 2: {
            png_bytep sp;
            png_bytep dp;
            int s_start, s_end, s_inc;
            int m;
            int shift;
            png_uint_32 i;
            int value;

            sp = png_ptr->row_buf + 1;
            dp = row;
            m = 0x80;
            if (png_ptr->transformations & PNG_PACKSWAP) {
                s_start = 0;
                s_end = 6;
                s_inc = 2;
            } else {
                s_start = 6;
                s_end = 0;
                s_inc = -2;
            }

            shift = s_start;

            for (i = 0; i < png_ptr->width; i++) {
                if (m & mask) {
                    value = (*sp >> shift) & 0x3;
                    *dp &= (png_byte)((0x3f3f >> (6 - shift)) & 0xff);
                    *dp |= (png_byte)(value << shift);
                }

                if (shift == s_end) {
                    shift = s_start;
                    sp++;
                    dp++;
                } else
                    shift += s_inc;
                if (m == 1)
                    m = 0x80;
                else
                    m >>= 1;
            }
            break;
        }
        case 4: {
            png_bytep sp;
            png_bytep dp;
            int s_start, s_end, s_inc;
            int m;
            int shift;
            png_uint_32 i;
            int value;

            sp = png_ptr->row_buf + 1;
            dp = row;
            m = 0x80;
            if (png_ptr->transformations & PNG_PACKSWAP) {
                s_start = 0;
                s_end = 4;
                s_inc = 4;
            } else {
                s_start = 4;
                s_end = 0;
                s_inc = -4;
            }
            shift = s_start;

            for (i = 0; i < png_ptr->width; i++) {
                if (m & mask) {
                    value = (*sp >> shift) & 0xf;
                    *dp &= (png_byte)((0xf0f >> (4 - shift)) & 0xff);
                    *dp |= (png_byte)(value << shift);
                }

                if (shift == s_end) {
                    shift = s_start;
                    sp++;
                    dp++;
                } else
                    shift += s_inc;
                if (m == 1)
                    m = 0x80;
                else
                    m >>= 1;
            }
            break;
        }
        default: {
            png_bytep sp;
            png_bytep dp;
            png_size_t pixel_bytes;
            png_uint_32 i;
            png_byte m;

            pixel_bytes = (png_ptr->row_info.pixel_depth >> 3);

            sp = png_ptr->row_buf + 1;
            dp = row;
            m = 0x80;
            for (i = 0; i < png_ptr->width; i++) {
                if (m & mask) {
                    png_memcpy(dp, sp, pixel_bytes);
                }

                sp += pixel_bytes;
                dp += pixel_bytes;

                if (m == 1)
                    m = 0x80;
                else
                    m >>= 1;
            }
            break;
        }
        }
    }
}

/* orig 0x446BA0: the pixels of an interlace pass's row spread to their final places, backwards in place */
void png_do_read_interlace(png_row_infop row_info, png_bytep row, int pass, png_uint_32 transformations)
{
    if (row != NULL && row_info != NULL) {
        png_uint_32 final_width;

        final_width = row_info->width * png_pass_inc[pass];

        switch (row_info->pixel_depth) {
        case 1: {
            png_bytep sp, dp;
            int sshift, dshift;
            int s_start, s_end, s_inc;
            png_byte v;
            png_uint_32 i;
            int j;

            sp = row + (png_size_t)((row_info->width - 1) >> 3);
            dp = row + (png_size_t)((final_width - 1) >> 3);
            if (transformations & PNG_PACKSWAP) {
                sshift = (int)((row_info->width + 7) & 7);
                dshift = (int)((final_width + 7) & 7);
                s_start = 7;
                s_end = 0;
                s_inc = -1;
            } else {
                sshift = 7 - (int)((row_info->width + 7) & 7);
                dshift = 7 - (int)((final_width + 7) & 7);
                s_start = 0;
                s_end = 7;
                s_inc = 1;
            }

            for (i = row_info->width; i; i--) {
                v = (png_byte)((*sp >> sshift) & 0x1);
                for (j = 0; j < png_pass_inc[pass]; j++) {
                    *dp &= (png_byte)((0x7f7f >> (7 - dshift)) & 0xff);
                    *dp |= (png_byte)(v << dshift);
                    if (dshift == s_end) {
                        dshift = s_start;
                        dp--;
                    } else
                        dshift += s_inc;
                }
                if (sshift == s_end) {
                    sshift = s_start;
                    sp--;
                } else
                    sshift += s_inc;
            }
            break;
        }
        case 2: {
            png_bytep sp, dp;
            int sshift, dshift;
            int s_start, s_end, s_inc;
            png_uint_32 i;

            sp = row + (png_uint_32)((row_info->width - 1) >> 2);
            dp = row + (png_uint_32)((final_width - 1) >> 2);
            if (transformations & PNG_PACKSWAP) {
                sshift = (png_size_t)(((row_info->width + 3) & 3) << 1);
                dshift = (png_size_t)(((final_width + 3) & 3) << 1);
                s_start = 6;
                s_end = 0;
                s_inc = -2;
            } else {
                sshift = (png_size_t)((3 - ((row_info->width + 3) & 3)) << 1);
                dshift = (png_size_t)((3 - ((final_width + 3) & 3)) << 1);
                s_start = 0;
                s_end = 6;
                s_inc = 2;
            }

            for (i = row_info->width; i; i--) {
                png_byte v;
                int j;

                v = (png_byte)((*sp >> sshift) & 0x3);
                for (j = 0; j < png_pass_inc[pass]; j++) {
                    *dp &= (png_byte)((0x3f3f >> (6 - dshift)) & 0xff);
                    *dp |= (png_byte)(v << dshift);
                    if (dshift == s_end) {
                        dshift = s_start;
                        dp--;
                    } else
                        dshift += s_inc;
                }
                if (sshift == s_end) {
                    sshift = s_start;
                    sp--;
                } else
                    sshift += s_inc;
            }
            break;
        }
        case 4: {
            png_bytep sp, dp;
            int sshift, dshift;
            int s_start, s_end, s_inc;
            png_uint_32 i;

            sp = row + (png_size_t)((row_info->width - 1) >> 1);
            dp = row + (png_size_t)((final_width - 1) >> 1);
            if (transformations & PNG_PACKSWAP) {
                sshift = (png_size_t)(((row_info->width + 1) & 1) << 2);
                dshift = (png_size_t)(((final_width + 1) & 1) << 2);
                s_start = 4;
                s_end = 0;
                s_inc = -4;
            } else {
                sshift = (png_size_t)((1 - ((row_info->width + 1) & 1)) << 2);
                dshift = (png_size_t)((1 - ((final_width + 1) & 1)) << 2);
                s_start = 0;
                s_end = 4;
                s_inc = 4;
            }

            for (i = row_info->width; i; i--) {
                png_byte v;
                int j;

                v = (png_byte)((*sp >> sshift) & 0xf);
                for (j = 0; j < png_pass_inc[pass]; j++) {
                    *dp &= (png_byte)((0xf0f >> (4 - dshift)) & 0xff);
                    *dp |= (png_byte)(v << dshift);
                    if (dshift == s_end) {
                        dshift = s_start;
                        dp--;
                    } else
                        dshift += s_inc;
                }
                if (sshift == s_end) {
                    sshift = s_start;
                    sp--;
                } else
                    sshift += s_inc;
            }
            break;
        }
        default: {
            png_bytep sp, dp;
            png_byte v[8];
            png_size_t pixel_bytes;
            png_uint_32 i;
            int j;

            pixel_bytes = (row_info->pixel_depth >> 3);

            sp = row + (png_size_t)((row_info->width - 1) * pixel_bytes);
            dp = row + (png_size_t)((final_width - 1) * pixel_bytes);
            for (i = row_info->width; i; i--) {
                png_memcpy(v, sp, pixel_bytes);
                for (j = 0; j < png_pass_inc[pass]; j++) {
                    png_memcpy(dp, v, pixel_bytes);
                    dp -= pixel_bytes;
                }
                sp -= pixel_bytes;
            }
            break;
        }
        }
        row_info->width = final_width;
        row_info->rowbytes = ((final_width * (png_uint_32)row_info->pixel_depth + 7) >> 3);
    }
}

/* orig 0x446FF0: a row's filter undone (0 none, 1 sub, 2 up, 3 average, 4 Paeth) */
void png_read_filter_row(png_structp png_ptr, png_row_infop row_info, png_bytep row, png_bytep prev_row, int filter)
{
    switch (filter) {
    case 0:
        break;
    case 1: {
        png_uint_32 i;
        int bpp;
        png_bytep rp;
        png_bytep lp;

        bpp = (row_info->pixel_depth + 7) / 8;
        for (i = (png_uint_32)bpp, rp = row + bpp, lp = row; i < row_info->rowbytes; i++, rp++, lp++) {
            *rp = (png_byte)(((int)(*rp) + (int)(*lp)) & 0xff);
        }
        break;
    }
    case 2: {
        png_uint_32 i;
        png_bytep rp;
        png_bytep pp;

        for (i = 0, rp = row, pp = prev_row; i < row_info->rowbytes; i++, rp++, pp++) {
            *rp = (png_byte)(((int)(*rp) + (int)(*pp)) & 0xff);
        }
        break;
    }
    case 3: {
        png_uint_32 i;
        int bpp;
        png_bytep rp;
        png_bytep pp;
        png_bytep lp;

        bpp = (row_info->pixel_depth + 7) / 8;
        for (i = 0, rp = row, pp = prev_row; i < (png_uint_32)bpp; i++, rp++, pp++) {
            *rp = (png_byte)(((int)(*rp) + ((int)(*pp) / 2)) & 0xff);
        }
        for (lp = row; i < row_info->rowbytes; i++, rp++, lp++, pp++) {
            *rp = (png_byte)(((int)(*rp) + (int)(*pp + *lp) / 2) & 0xff);
        }
        break;
    }
    case 4: {
        int bpp;
        png_uint_32 i;
        png_bytep rp;
        png_bytep pp;
        png_bytep lp;
        png_bytep cp;

        bpp = (row_info->pixel_depth + 7) / 8;
        for (i = 0, rp = row, pp = prev_row, lp = row - bpp, cp = prev_row - bpp; i < row_info->rowbytes;
             i++, rp++, pp++, lp++, cp++) {
            int a, b, c, pa, pb, pc, p;

            b = *pp;
            if (i >= (png_uint_32)bpp) {
                c = *cp;
                a = *lp;
            } else {
                a = c = 0;
            }
            p = a + b - c;
            pa = abs(p - a);
            pb = abs(p - b);
            pc = abs(p - c);

            if (pa <= pb && pa <= pc)
                p = a;
            else if (pb <= pc)
                p = b;
            else
                p = c;

            *rp = (png_byte)(((int)(*rp) + p) & 0xff);
        }
        break;
    }
    default:
        png_error(png_ptr, "Bad adaptive filter type");
        break;
    }
}

/* orig 0x447210: the next row, or the next pass with pixels; after the last row the rest of the zlib stream is
 * drained, and trailing data is an error */
void png_read_finish_row(png_structp png_ptr)
{
    png_ptr->row_number++;
    if (png_ptr->row_number < png_ptr->num_rows)
        return;

    if (png_ptr->interlaced) {
        png_ptr->row_number = 0;
        png_memset(png_ptr->prev_row, 0, (png_size_t)png_ptr->rowbytes + 1);
        do {
            png_ptr->pass++;
            if (png_ptr->pass >= 7)
                break;
            png_ptr->iwidth = (png_ptr->width - png_pass_start[png_ptr->pass] + png_pass_inc[png_ptr->pass] - 1) /
                              png_pass_inc[png_ptr->pass];
            png_ptr->irowbytes = ((png_ptr->iwidth * png_ptr->pixel_depth + 7) >> 3) + 1;
            if (!(png_ptr->transformations & PNG_INTERLACE)) {
                png_ptr->num_rows = (png_ptr->height - png_pass_ystart[png_ptr->pass] + png_pass_yinc[png_ptr->pass] -
                                     1) /
                                    png_pass_yinc[png_ptr->pass];
                if (!(png_ptr->num_rows))
                    continue;       /* original bug, kept: tests only iwidth, so this pass isn't skipped */
            }
            if (png_ptr->transformations & PNG_INTERLACE)
                break;
        } while (png_ptr->iwidth == 0);

        if (png_ptr->pass < 7)
            return;
    }

    if (!(png_ptr->flags & PNG_FLAG_ZLIB_FINISHED)) {
        char extra;
        int ret;

        png_ptr->zstream.next_out = (Byte *)&extra;
        png_ptr->zstream.avail_out = (uInt)1;
        for (;;) {
            if (!(png_ptr->zstream.avail_in)) {
                while (!png_ptr->idat_size) {
                    png_byte chunk_length[4];

                    png_crc_finish(png_ptr, 0);

                    png_read_data(png_ptr, chunk_length, 4);
                    png_ptr->idat_size = png_get_uint_32(chunk_length);

                    png_reset_crc(png_ptr);
                    png_crc_read(png_ptr, png_ptr->chunk_name, 4);
                    if (png_memcmp(png_ptr->chunk_name, png_IDAT, 4))
                        png_error(png_ptr, "Not enough image data");
                }
                png_ptr->zstream.avail_in = (uInt)png_ptr->zbuf_size;
                png_ptr->zstream.next_in = png_ptr->zbuf;
                if (png_ptr->zbuf_size > png_ptr->idat_size)
                    png_ptr->zstream.avail_in = (uInt)png_ptr->idat_size;
                png_crc_read(png_ptr, png_ptr->zbuf, png_ptr->zstream.avail_in);
                png_ptr->idat_size -= png_ptr->zstream.avail_in;
            }
            ret = inflate(&png_ptr->zstream, Z_PARTIAL_FLUSH);
            if (ret == Z_STREAM_END) {
                if (!(png_ptr->zstream.avail_out) || png_ptr->zstream.avail_in || png_ptr->idat_size)
                    png_error(png_ptr, "Extra compressed data");
                png_ptr->mode |= PNG_AFTER_IDAT;
                png_ptr->flags |= PNG_FLAG_ZLIB_FINISHED;
                break;
            }
            if (ret != Z_OK)
                png_error(png_ptr, png_ptr->zstream.msg ? png_ptr->zstream.msg : "Decompression Error");

            if (!(png_ptr->zstream.avail_out))
                png_error(png_ptr, "Extra compressed data");
        }
        png_ptr->zstream.avail_out = 0;
    }

    if (png_ptr->idat_size || png_ptr->zstream.avail_in)
        png_error(png_ptr, "Extra compression data");

    inflateReset(&png_ptr->zstream);

    png_ptr->mode |= PNG_AFTER_IDAT;
}

/* orig 0x4474D0: the row sizes of the first pass and row_buf and prev_row, row_buf big enough for the transformed row
 */
void png_read_start_row(png_structp png_ptr)
{
    int max_pixel_depth;
    png_uint_32 row_bytes;

    png_ptr->zstream.avail_in = 0;
    png_init_read_transformations(png_ptr);
    if (png_ptr->interlaced) {
        if (!(png_ptr->transformations & PNG_INTERLACE))
            png_ptr->num_rows = (png_ptr->height - png_pass_ystart[0] + png_pass_yinc[0] - 1) / png_pass_yinc[0];
        else
            png_ptr->num_rows = png_ptr->height;

        png_ptr->iwidth = (png_ptr->width - png_pass_start[png_ptr->pass] + png_pass_inc[png_ptr->pass] - 1) /
                          png_pass_inc[png_ptr->pass];
        png_ptr->irowbytes = ((png_ptr->iwidth * png_ptr->pixel_depth + 7) >> 3) + 1;
    } else {
        png_ptr->num_rows = png_ptr->height;
        png_ptr->iwidth = png_ptr->width;
        png_ptr->irowbytes = png_ptr->rowbytes + 1;
    }

    max_pixel_depth = png_ptr->pixel_depth;

    if ((png_ptr->transformations & PNG_PACK) && png_ptr->bit_depth < 8)
        max_pixel_depth = 8;

    if (png_ptr->transformations & PNG_EXPAND) {
        if (png_ptr->color_type == PNG_COLOR_TYPE_PALETTE) {
            if (png_ptr->num_trans)
                max_pixel_depth = 32;
            else
                max_pixel_depth = 24;
        } else if (png_ptr->color_type == PNG_COLOR_TYPE_GRAY) {
            if (max_pixel_depth < 8)
                max_pixel_depth = 8;
            if (png_ptr->num_trans)
                max_pixel_depth *= 2;
        } else if (png_ptr->color_type == PNG_COLOR_TYPE_RGB) {
            if (png_ptr->num_trans) {
                max_pixel_depth *= 4;
                max_pixel_depth /= 3;
            }
        }
    }

    if (png_ptr->transformations & (PNG_FILLER)) {
        if (max_pixel_depth < 32)
            max_pixel_depth = 32;
    }

    if (png_ptr->transformations & PNG_GRAY_TO_RGB) {
        if ((png_ptr->num_trans && (png_ptr->transformations & PNG_EXPAND)) ||
            png_ptr->color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
            if (max_pixel_depth <= 16)
                max_pixel_depth = 32;
            else if (max_pixel_depth <= 32)
                max_pixel_depth = 64;
        } else {
            if (max_pixel_depth <= 8)
                max_pixel_depth = 24;
            else if (max_pixel_depth <= 16)
                max_pixel_depth = 48;
        }
    }

    /* the width aligned on the next larger 8 pixels (mainly for interlacing) */
    row_bytes = ((png_ptr->width + 7) & ~((png_uint_32)7));
    /* the maximum bytes needed, with a byte and a pixel for safety's sake */
    row_bytes = ((row_bytes * (png_uint_32)max_pixel_depth + 7) >> 3) + 1 + ((max_pixel_depth + 7) >> 3);
    png_ptr->row_buf = (png_bytep)png_malloc(png_ptr, row_bytes);

    png_ptr->prev_row = (png_bytep)png_malloc(png_ptr, (png_uint_32)(png_ptr->rowbytes + 1));

    png_memset(png_ptr->prev_row, 0, (png_size_t)png_ptr->rowbytes + 1);

    png_ptr->flags |= PNG_FLAG_ROW_INIT;
}
