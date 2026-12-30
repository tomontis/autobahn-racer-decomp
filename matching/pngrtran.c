/* From libpng 0.96, Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc., and (c) 1996, 1997 Andreas Dilger.
 * Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled libpng 0.96's read transformations (pngrtran.c; orig 0x43B780-0x43F5DD, the
 * gamma shift table and the messages at 0x484BB8-0x484C33): the setters, the set-up of the background, gamma and
 * palette, the per-row transformations and their driver, and the gamma tables: all 23 functions, in the binary's
 * order. Visual C++ 5.0 Professional SP3 /Ox /J, compared with ar.bin by tools/matching/cmpfn.py. Its names,
 * structure and many of its comments follow the library's own (NOTICES.md); the structures are matching/png.h. */
#define PNG_INTERNAL
#include "png.h"
#include <math.h>

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/png.h
 * declares. With 350 more all of the file's 23 functions match (png_set_dither, png_init_read_transformations,
 * png_do_background, png_do_gamma, png_do_expand, png_do_dither and png_build_gamma_table only around there). Never
 * defined or used. */
extern int pngrtran_decl_1, pngrtran_decl_2, pngrtran_decl_3, pngrtran_decl_4, pngrtran_decl_5, pngrtran_decl_6,
    pngrtran_decl_7, pngrtran_decl_8, pngrtran_decl_9, pngrtran_decl_10, pngrtran_decl_11, pngrtran_decl_12,
    pngrtran_decl_13, pngrtran_decl_14, pngrtran_decl_15, pngrtran_decl_16, pngrtran_decl_17, pngrtran_decl_18,
    pngrtran_decl_19, pngrtran_decl_20, pngrtran_decl_21, pngrtran_decl_22, pngrtran_decl_23, pngrtran_decl_24,
    pngrtran_decl_25, pngrtran_decl_26, pngrtran_decl_27, pngrtran_decl_28, pngrtran_decl_29, pngrtran_decl_30,
    pngrtran_decl_31, pngrtran_decl_32, pngrtran_decl_33, pngrtran_decl_34, pngrtran_decl_35, pngrtran_decl_36,
    pngrtran_decl_37, pngrtran_decl_38, pngrtran_decl_39, pngrtran_decl_40, pngrtran_decl_41, pngrtran_decl_42,
    pngrtran_decl_43, pngrtran_decl_44, pngrtran_decl_45, pngrtran_decl_46, pngrtran_decl_47, pngrtran_decl_48,
    pngrtran_decl_49, pngrtran_decl_50, pngrtran_decl_51, pngrtran_decl_52, pngrtran_decl_53, pngrtran_decl_54,
    pngrtran_decl_55, pngrtran_decl_56, pngrtran_decl_57, pngrtran_decl_58, pngrtran_decl_59, pngrtran_decl_60,
    pngrtran_decl_61, pngrtran_decl_62, pngrtran_decl_63, pngrtran_decl_64, pngrtran_decl_65, pngrtran_decl_66,
    pngrtran_decl_67, pngrtran_decl_68, pngrtran_decl_69, pngrtran_decl_70, pngrtran_decl_71, pngrtran_decl_72,
    pngrtran_decl_73, pngrtran_decl_74, pngrtran_decl_75, pngrtran_decl_76, pngrtran_decl_77, pngrtran_decl_78,
    pngrtran_decl_79, pngrtran_decl_80, pngrtran_decl_81, pngrtran_decl_82, pngrtran_decl_83, pngrtran_decl_84,
    pngrtran_decl_85, pngrtran_decl_86, pngrtran_decl_87, pngrtran_decl_88, pngrtran_decl_89, pngrtran_decl_90,
    pngrtran_decl_91, pngrtran_decl_92, pngrtran_decl_93, pngrtran_decl_94, pngrtran_decl_95, pngrtran_decl_96,
    pngrtran_decl_97, pngrtran_decl_98, pngrtran_decl_99, pngrtran_decl_100, pngrtran_decl_101, pngrtran_decl_102,
    pngrtran_decl_103, pngrtran_decl_104, pngrtran_decl_105, pngrtran_decl_106, pngrtran_decl_107, pngrtran_decl_108,
    pngrtran_decl_109, pngrtran_decl_110, pngrtran_decl_111, pngrtran_decl_112, pngrtran_decl_113, pngrtran_decl_114,
    pngrtran_decl_115, pngrtran_decl_116, pngrtran_decl_117, pngrtran_decl_118, pngrtran_decl_119, pngrtran_decl_120,
    pngrtran_decl_121, pngrtran_decl_122, pngrtran_decl_123, pngrtran_decl_124, pngrtran_decl_125, pngrtran_decl_126,
    pngrtran_decl_127, pngrtran_decl_128, pngrtran_decl_129, pngrtran_decl_130, pngrtran_decl_131, pngrtran_decl_132,
    pngrtran_decl_133, pngrtran_decl_134, pngrtran_decl_135, pngrtran_decl_136, pngrtran_decl_137, pngrtran_decl_138,
    pngrtran_decl_139, pngrtran_decl_140, pngrtran_decl_141, pngrtran_decl_142, pngrtran_decl_143, pngrtran_decl_144,
    pngrtran_decl_145, pngrtran_decl_146, pngrtran_decl_147, pngrtran_decl_148, pngrtran_decl_149, pngrtran_decl_150,
    pngrtran_decl_151, pngrtran_decl_152, pngrtran_decl_153, pngrtran_decl_154, pngrtran_decl_155, pngrtran_decl_156,
    pngrtran_decl_157, pngrtran_decl_158, pngrtran_decl_159, pngrtran_decl_160, pngrtran_decl_161, pngrtran_decl_162,
    pngrtran_decl_163, pngrtran_decl_164, pngrtran_decl_165, pngrtran_decl_166, pngrtran_decl_167, pngrtran_decl_168,
    pngrtran_decl_169, pngrtran_decl_170, pngrtran_decl_171, pngrtran_decl_172, pngrtran_decl_173, pngrtran_decl_174,
    pngrtran_decl_175, pngrtran_decl_176, pngrtran_decl_177, pngrtran_decl_178, pngrtran_decl_179, pngrtran_decl_180,
    pngrtran_decl_181, pngrtran_decl_182, pngrtran_decl_183, pngrtran_decl_184, pngrtran_decl_185, pngrtran_decl_186,
    pngrtran_decl_187, pngrtran_decl_188, pngrtran_decl_189, pngrtran_decl_190, pngrtran_decl_191, pngrtran_decl_192,
    pngrtran_decl_193, pngrtran_decl_194, pngrtran_decl_195, pngrtran_decl_196, pngrtran_decl_197, pngrtran_decl_198,
    pngrtran_decl_199, pngrtran_decl_200, pngrtran_decl_201, pngrtran_decl_202, pngrtran_decl_203, pngrtran_decl_204,
    pngrtran_decl_205, pngrtran_decl_206, pngrtran_decl_207, pngrtran_decl_208, pngrtran_decl_209, pngrtran_decl_210,
    pngrtran_decl_211, pngrtran_decl_212, pngrtran_decl_213, pngrtran_decl_214, pngrtran_decl_215, pngrtran_decl_216,
    pngrtran_decl_217, pngrtran_decl_218, pngrtran_decl_219, pngrtran_decl_220, pngrtran_decl_221, pngrtran_decl_222,
    pngrtran_decl_223, pngrtran_decl_224, pngrtran_decl_225, pngrtran_decl_226, pngrtran_decl_227, pngrtran_decl_228,
    pngrtran_decl_229, pngrtran_decl_230, pngrtran_decl_231, pngrtran_decl_232, pngrtran_decl_233, pngrtran_decl_234,
    pngrtran_decl_235, pngrtran_decl_236, pngrtran_decl_237, pngrtran_decl_238, pngrtran_decl_239, pngrtran_decl_240,
    pngrtran_decl_241, pngrtran_decl_242, pngrtran_decl_243, pngrtran_decl_244, pngrtran_decl_245, pngrtran_decl_246,
    pngrtran_decl_247, pngrtran_decl_248, pngrtran_decl_249, pngrtran_decl_250, pngrtran_decl_251, pngrtran_decl_252,
    pngrtran_decl_253, pngrtran_decl_254, pngrtran_decl_255, pngrtran_decl_256, pngrtran_decl_257, pngrtran_decl_258,
    pngrtran_decl_259, pngrtran_decl_260, pngrtran_decl_261, pngrtran_decl_262, pngrtran_decl_263, pngrtran_decl_264,
    pngrtran_decl_265, pngrtran_decl_266, pngrtran_decl_267, pngrtran_decl_268, pngrtran_decl_269, pngrtran_decl_270,
    pngrtran_decl_271, pngrtran_decl_272, pngrtran_decl_273, pngrtran_decl_274, pngrtran_decl_275, pngrtran_decl_276,
    pngrtran_decl_277, pngrtran_decl_278, pngrtran_decl_279, pngrtran_decl_280, pngrtran_decl_281, pngrtran_decl_282,
    pngrtran_decl_283, pngrtran_decl_284, pngrtran_decl_285, pngrtran_decl_286, pngrtran_decl_287, pngrtran_decl_288,
    pngrtran_decl_289, pngrtran_decl_290, pngrtran_decl_291, pngrtran_decl_292, pngrtran_decl_293, pngrtran_decl_294,
    pngrtran_decl_295, pngrtran_decl_296, pngrtran_decl_297, pngrtran_decl_298, pngrtran_decl_299, pngrtran_decl_300,
    pngrtran_decl_301, pngrtran_decl_302, pngrtran_decl_303, pngrtran_decl_304, pngrtran_decl_305, pngrtran_decl_306,
    pngrtran_decl_307, pngrtran_decl_308, pngrtran_decl_309, pngrtran_decl_310, pngrtran_decl_311, pngrtran_decl_312,
    pngrtran_decl_313, pngrtran_decl_314, pngrtran_decl_315, pngrtran_decl_316, pngrtran_decl_317, pngrtran_decl_318,
    pngrtran_decl_319, pngrtran_decl_320, pngrtran_decl_321, pngrtran_decl_322, pngrtran_decl_323, pngrtran_decl_324,
    pngrtran_decl_325, pngrtran_decl_326, pngrtran_decl_327, pngrtran_decl_328, pngrtran_decl_329, pngrtran_decl_330,
    pngrtran_decl_331, pngrtran_decl_332, pngrtran_decl_333, pngrtran_decl_334, pngrtran_decl_335, pngrtran_decl_336,
    pngrtran_decl_337, pngrtran_decl_338, pngrtran_decl_339, pngrtran_decl_340, pngrtran_decl_341, pngrtran_decl_342,
    pngrtran_decl_343, pngrtran_decl_344, pngrtran_decl_345, pngrtran_decl_346, pngrtran_decl_347, pngrtran_decl_348,
    pngrtran_decl_349, pngrtran_decl_350;

#define PNG_GAMMA_THRESHOLD 0.05

/* orig 0x484BB8: the 16-bit gamma tables' index steps per shift */
static int png_gamma_shift[] = {0x10, 0x21, 0x42, 0x84, 0x110, 0x248, 0x550, 0xff0};

/* orig 0x43B780: composition over a background colour; an unknown gamma for it is refused with a warning */
void png_set_background(png_structp png_ptr, png_color_16p background_color, int background_gamma_code,
                        int need_expand, double background_gamma)
{
    if (background_gamma_code == PNG_BACKGROUND_GAMMA_UNKNOWN) {
        png_warning(png_ptr, "Application must supply a known background gamma");
        return;
    }

    png_ptr->transformations |= PNG_BACKGROUND;
    png_memcpy(&(png_ptr->background), background_color, sizeof(png_color_16));
    png_ptr->background_gamma = (float)background_gamma;
    png_ptr->background_gamma_type = (png_byte)(background_gamma_code);
    png_ptr->transformations |= (need_expand ? PNG_BACKGROUND_EXPAND : 0);
}

/* orig 0x43B7F0: 16-bit samples to 8 */
void png_set_strip_16(png_structp png_ptr)
{
    png_ptr->transformations |= PNG_16_TO_8;
}

/* orig 0x43B800 */
void png_set_strip_alpha(png_structp png_ptr)
{
    png_ptr->transformations |= PNG_STRIP_ALPHA;
}

/* png_set_dither's node (orig 0x43B810): two palette entries a distance apart, chained per distance */
typedef struct png_dsort_struct {
    struct png_dsort_struct *next;
    png_byte left;
    png_byte right;
} png_dsort;
typedef png_dsort *png_dsortp;
typedef png_dsort **png_dsortpp;

/* orig 0x43B810: the palette reduced to maximum_colors (with a histogram the most used ones should stay, but places
 * in the sorted list are used as palette indices, so others do: original bug, kept; otherwise the closest pairs
 * merged), and with full_dither a 5:5:5 lookup of the nearest remaining entry. The pair merge's distance can pass
 * 768 and read past the 769 buckets (kept) */
void png_set_dither(png_structp png_ptr, png_colorp palette, int num_palette, int maximum_colors,
                    png_uint_16p histogram, int full_dither)
{
    png_ptr->transformations |= PNG_DITHER;

    if (!full_dither) {
        int i;

        png_ptr->dither_index = (png_bytep)png_malloc(png_ptr, num_palette * sizeof(png_byte));
        for (i = 0; i < num_palette; i++)
            png_ptr->dither_index[i] = (png_byte)i;
    }

    if (num_palette > maximum_colors) {
        if (histogram != NULL) {
            /* the most used colours: the indices sorted by histogram, descending */
            int i;
            png_bytep sort;

            sort = (png_bytep)png_malloc(png_ptr, num_palette * sizeof(png_byte));
            for (i = 0; i < num_palette; i++)
                sort[i] = (png_byte)i;

            for (i = num_palette - 1; i >= maximum_colors; i--) {
                int done;
                int j;

                done = 1;
                for (j = 0; j < i; j++) {
                    if (histogram[sort[j]] < histogram[sort[j + 1]]) {
                        png_byte t;

                        t = sort[j];
                        sort[j] = sort[j + 1];
                        sort[j + 1] = t;
                        done = 0;
                    }
                }
                if (done)
                    break;
            }

            if (full_dither) {
                int j = num_palette;

                for (i = 0; i < maximum_colors; i++) {
                    if ((int)sort[i] >= maximum_colors) {
                        do
                            j--;
                        while ((int)sort[j] >= maximum_colors);
                        palette[i] = palette[j];
                    }
                }
            } else {
                int j = num_palette;

                for (i = 0; i < maximum_colors; i++) {
                    if ((int)sort[i] >= maximum_colors) {
                        png_color tmp_color;

                        do
                            j--;
                        while ((int)sort[j] >= maximum_colors);

                        tmp_color = palette[j];
                        palette[j] = palette[i];
                        palette[i] = tmp_color;
                        png_ptr->dither_index[j] = (png_byte)i;
                        png_ptr->dither_index[i] = (png_byte)j;
                    }
                }

                /* the dropped colours mapped to the closest kept one */
                for (i = 0; i < num_palette; i++) {
                    if ((int)png_ptr->dither_index[i] >= maximum_colors) {
                        int min_d, k, min_k, d_index;

                        d_index = png_ptr->dither_index[i];
                        min_d = abs((int)palette[d_index].red - (int)palette[0].red) +
                                abs((int)palette[d_index].green - (int)palette[0].green) +
                                abs((int)palette[d_index].blue - (int)palette[0].blue);
                        for (k = 1, min_k = 0; k < maximum_colors; k++) {
                            int d;

                            d = abs((int)palette[d_index].red - (int)palette[k].red) +
                                abs((int)palette[d_index].green - (int)palette[k].green) +
                                abs((int)palette[d_index].blue - (int)palette[k].blue);
                            if (d < min_d) {
                                min_d = d;
                                min_k = k;
                            }
                        }
                        png_ptr->dither_index[i] = (png_byte)min_k;
                    }
                }
            }
            png_free(png_ptr, sort);
        } else {
            /* no histogram: the closest pairs merged, the distance limit growing by 96 a round */
            int i;
            int max_d;
            int num_new_palette;
            png_bytep index_to_palette;
            png_bytep palette_to_index;
            png_dsortpp hash;
            png_dsortp t;

            index_to_palette = (png_bytep)png_malloc(png_ptr, num_palette * sizeof(png_byte));
            palette_to_index = (png_bytep)png_malloc(png_ptr, num_palette * sizeof(png_byte));

            for (i = 0; i < num_palette; i++) {
                index_to_palette[i] = (png_byte)i;
                palette_to_index[i] = (png_byte)i;
            }

            hash = (png_dsortpp)png_malloc(png_ptr, 769 * sizeof(png_dsortp));
            for (i = 0; i < 769; i++)
                hash[i] = NULL;

            num_new_palette = num_palette;
            max_d = 96;

            while (num_new_palette > maximum_colors) {
                for (i = 0; i < num_new_palette - 1; i++) {
                    int j;

                    for (j = i + 1; j < num_new_palette; j++) {
                        int d;

                        d = abs((int)palette[i].red - (int)palette[j].red) +
                            abs((int)palette[i].green - (int)palette[j].green) +
                            abs((int)palette[i].blue - (int)palette[j].blue);

                        if (d <= max_d) {
                            t = (png_dsortp)png_malloc(png_ptr, sizeof(png_dsort));
                            t->next = hash[d];
                            t->left = (png_byte)i;
                            t->right = (png_byte)j;
                            hash[d] = t;
                        }
                    }
                }

                for (i = 0; i <= max_d; i++) {
                    if (hash[i] != NULL) {
                        png_dsortp p;

                        for (p = hash[i]; p; p = p->next) {
                            if ((int)index_to_palette[p->left] < num_new_palette &&
                                (int)index_to_palette[p->right] < num_new_palette) {
                                int j, next_j;

                                if (num_new_palette & 1) {
                                    j = p->left;
                                    next_j = p->right;
                                } else {
                                    j = p->right;
                                    next_j = p->left;
                                }

                                num_new_palette--;
                                palette[index_to_palette[j]] = palette[num_new_palette];
                                if (!full_dither) {
                                    int k;

                                    for (k = 0; k < num_palette; k++) {
                                        if (png_ptr->dither_index[k] == index_to_palette[j])
                                            png_ptr->dither_index[k] = index_to_palette[next_j];
                                        if ((int)png_ptr->dither_index[k] == num_new_palette)
                                            png_ptr->dither_index[k] = index_to_palette[j];
                                    }
                                }

                                index_to_palette[palette_to_index[num_new_palette]] = index_to_palette[j];
                                palette_to_index[index_to_palette[j]] = palette_to_index[num_new_palette];

                                index_to_palette[j] = (png_byte)num_new_palette;
                                palette_to_index[num_new_palette] = (png_byte)j;
                            }
                            if (num_new_palette <= maximum_colors)
                                break;
                        }
                        if (num_new_palette <= maximum_colors)
                            break;
                    }
                }

                for (i = 0; i < 769; i++) {
                    if (hash[i] != NULL) {
                        png_dsortp p;

                        p = hash[i];
                        while (p) {
                            t = p->next;
                            png_free(png_ptr, p);
                            p = t;
                        }
                    }
                    hash[i] = 0;
                }
                max_d += 96;
            }
            png_free(png_ptr, hash);
            png_free(png_ptr, palette_to_index);
            png_free(png_ptr, index_to_palette);
        }
        num_palette = maximum_colors;
    }
    if (png_ptr->palette == NULL) {
        png_ptr->palette = palette;
    }
    png_ptr->num_palette = (png_uint_16)num_palette;

    if (full_dither) {
        /* the nearest palette entry for every 5:5:5 colour */
        int i;
        int num_red, num_green, num_blue;
        png_bytep distance;

        num_red = 1 << 5;
        num_green = 1 << 5;
        num_blue = 1 << 5;

        png_ptr->palette_lookup = (png_bytep)png_malloc(png_ptr, (png_uint_32)0x8000);
        png_memset(png_ptr->palette_lookup, 0, 0x8000);

        distance = (png_bytep)png_malloc(png_ptr, (png_uint_32)0x8000);
        png_memset(distance, 0xff, 0x8000);

        for (i = 0; i < num_palette; i++) {
            int r, g, b, ir, ig, ib;

            r = (palette[i].red >> 3);
            g = (palette[i].green >> 3);
            b = (palette[i].blue >> 3);

            for (ir = 0; ir < num_red; ir++) {
                int dr, index_r;

                dr = abs(ir - r);
                index_r = (ir << 10);
                for (ig = 0; ig < num_green; ig++) {
                    int dg, dt, dm, index_g;

                    dg = abs(ig - g);
                    dt = dr + dg;
                    dm = ((dr > dg) ? dr : dg);
                    index_g = index_r | (ig << 5);
                    for (ib = 0; ib < num_blue; ib++) {
                        int d_index, db, dmax, d;

                        d_index = index_g | ib;
                        db = abs(ib - b);
                        dmax = ((dm > db) ? dm : db);
                        d = dmax + dt + db;

                        if (d < (int)distance[d_index]) {
                            distance[d_index] = (png_byte)d;
                            png_ptr->palette_lookup[d_index] = (png_byte)i;
                        }
                    }
                }
            }
        }

        png_free(png_ptr, distance);
    }
}

/* orig 0x43BFD0: gamma correction only when screen and file gamma don't cancel out (within 0.05) */
void png_set_gamma(png_structp png_ptr, double scrn_gamma, double file_gamma)
{
    if (fabs(scrn_gamma * file_gamma - 1.0) > PNG_GAMMA_THRESHOLD)
        png_ptr->transformations |= PNG_GAMMA;
    png_ptr->gamma = (float)file_gamma;
    png_ptr->screen_gamma = (float)scrn_gamma;
}

/* orig 0x43C010: palette to RGB, low grey depths to 8 bits, tRNS to alpha */
void png_set_expand(png_structp png_ptr)
{
    png_ptr->transformations |= PNG_EXPAND;
}

/* orig 0x43C020 */
void png_set_gray_to_rgb(png_structp png_ptr)
{
    png_ptr->transformations |= PNG_GRAY_TO_RGB;
}

/* (fg * alpha + bg * (255 - alpha) + 127) / 255 in 16-bit terms, the division signed */
#define png_composite(composite, fg, alpha, bg)                                                                  \
    (composite) = (png_byte)(((png_uint_16)(fg) * (png_uint_16)(alpha) +                                         \
                              (png_uint_16)(bg) * (png_uint_16)(255 - (png_uint_16)(alpha)) + (png_uint_16)127) / \
                             255)

/* orig 0x43C030: the background in the image's terms, the gamma tables, and a palette image's background and gamma
 * applied to the palette itself */
void png_init_read_transformations(png_structp png_ptr)
{
    int color_type;

    color_type = png_ptr->color_type;

    if (png_ptr->transformations & PNG_BACKGROUND_EXPAND) {
        if (color_type == PNG_COLOR_TYPE_GRAY) {
            /* expand background chunk */
            switch (png_ptr->bit_depth) {
            case 1:
                png_ptr->background.gray *= (png_uint_16)0xff;
                png_ptr->background.red = png_ptr->background.green = png_ptr->background.blue =
                    png_ptr->background.gray;
                break;
            case 2:
                png_ptr->background.gray *= (png_uint_16)0x55;
                png_ptr->background.red = png_ptr->background.green = png_ptr->background.blue =
                    png_ptr->background.gray;
                break;
            case 4:
                png_ptr->background.gray *= (png_uint_16)0x11;
                png_ptr->background.red = png_ptr->background.green = png_ptr->background.blue =
                    png_ptr->background.gray;
                break;
            case 8:
            case 16:
                png_ptr->background.red = png_ptr->background.green = png_ptr->background.blue =
                    png_ptr->background.gray;
                break;
            }
        } else if (color_type == PNG_COLOR_TYPE_PALETTE) {
            png_ptr->background.red = png_ptr->palette[png_ptr->background.index].red;
            png_ptr->background.green = png_ptr->palette[png_ptr->background.index].green;
            png_ptr->background.blue = png_ptr->palette[png_ptr->background.index].blue;
        }
    }

    png_ptr->background_1 = png_ptr->background;
    if (png_ptr->transformations & PNG_GAMMA) {
        png_build_gamma_table(png_ptr);
        if (png_ptr->transformations & PNG_BACKGROUND) {
            if (color_type == PNG_COLOR_TYPE_PALETTE) {
                png_color back, back_1;
                png_colorp palette;
                int num_palette;
                int i;

                palette = png_ptr->palette;
                num_palette = png_ptr->num_palette;

                if (png_ptr->background_gamma_type == PNG_BACKGROUND_GAMMA_FILE) {
                    back.red = png_ptr->gamma_table[png_ptr->background.red];
                    back.green = png_ptr->gamma_table[png_ptr->background.green];
                    back.blue = png_ptr->gamma_table[png_ptr->background.blue];

                    back_1.red = png_ptr->gamma_to_1[png_ptr->background.red];
                    back_1.green = png_ptr->gamma_to_1[png_ptr->background.green];
                    back_1.blue = png_ptr->gamma_to_1[png_ptr->background.blue];
                } else {
                    double g;

                    g = 1.0 / (png_ptr->screen_gamma * png_ptr->background_gamma);

                    if (png_ptr->background_gamma_type == PNG_BACKGROUND_GAMMA_SCREEN ||
                        fabs(g - 1.0) < PNG_GAMMA_THRESHOLD) {
                        back.red = (png_byte)png_ptr->background.red;
                        back.green = (png_byte)png_ptr->background.green;
                        back.blue = (png_byte)png_ptr->background.blue;
                    } else {
                        back.red = (png_byte)(pow((double)png_ptr->background.red / 255, g) * 255.0 + .5);
                        back.green = (png_byte)(pow((double)png_ptr->background.green / 255, g) * 255.0 + .5);
                        back.blue = (png_byte)(pow((double)png_ptr->background.blue / 255, g) * 255.0 + .5);
                    }

                    g = 1.0 / (png_ptr->background_gamma);

                    back_1.red = (png_byte)(pow((double)png_ptr->background.red / 255, g) * 255.0 + .5);
                    back_1.green = (png_byte)(pow((double)png_ptr->background.green / 255, g) * 255.0 + .5);
                    back_1.blue = (png_byte)(pow((double)png_ptr->background.blue / 255, g) * 255.0 + .5);
                }

                for (i = 0; i < num_palette; i++) {
                    if (i < (int)png_ptr->num_trans && png_ptr->trans[i] != 0xff) {
                        if (png_ptr->trans[i] == 0) {
                            palette[i] = back;
                        } else {
                            png_byte v, w;

                            v = png_ptr->gamma_to_1[palette[i].red];
                            png_composite(w, v, png_ptr->trans[i], back_1.red);
                            palette[i].red = png_ptr->gamma_from_1[w];

                            v = png_ptr->gamma_to_1[palette[i].green];
                            png_composite(w, v, png_ptr->trans[i], back_1.green);
                            palette[i].green = png_ptr->gamma_from_1[w];

                            v = png_ptr->gamma_to_1[palette[i].blue];
                            png_composite(w, v, png_ptr->trans[i], back_1.blue);
                            palette[i].blue = png_ptr->gamma_from_1[w];
                        }
                    } else {
                        palette[i].red = png_ptr->gamma_table[palette[i].red];
                        palette[i].green = png_ptr->gamma_table[palette[i].green];
                        palette[i].blue = png_ptr->gamma_table[palette[i].blue];
                    }
                }
            } else {
                double m;
                double g;
                double gs;

                m = (double)(((png_uint_32)1 << png_ptr->bit_depth) - 1);
                g = 1.0;
                gs = 1.0;

                switch (png_ptr->background_gamma_type) {
                case PNG_BACKGROUND_GAMMA_SCREEN:
                    g = (png_ptr->screen_gamma);
                    gs = 1.0;
                    break;
                case PNG_BACKGROUND_GAMMA_FILE:
                    g = 1.0 / (png_ptr->gamma);
                    gs = 1.0 / (png_ptr->gamma * png_ptr->screen_gamma);
                    break;
                case PNG_BACKGROUND_GAMMA_UNIQUE:
                    g = 1.0 / (png_ptr->background_gamma);
                    gs = 1.0 / (png_ptr->background_gamma * png_ptr->screen_gamma);
                    break;
                }

                if (color_type & PNG_COLOR_MASK_COLOR) {
                    png_ptr->background_1.red = (png_uint_16)(pow((double)png_ptr->background.red / m, g) * m + .5);
                    png_ptr->background_1.green =
                        (png_uint_16)(pow((double)png_ptr->background.green / m, g) * m + .5);
                    png_ptr->background_1.blue =
                        (png_uint_16)(pow((double)png_ptr->background.blue / m, g) * m + .5);
                    png_ptr->background.red = (png_uint_16)(pow((double)png_ptr->background.red / m, gs) * m + .5);
                    png_ptr->background.green =
                        (png_uint_16)(pow((double)png_ptr->background.green / m, gs) * m + .5);
                    png_ptr->background.blue =
                        (png_uint_16)(pow((double)png_ptr->background.blue / m, gs) * m + .5);
                } else {
                    png_ptr->background_1.gray =
                        (png_uint_16)(pow((double)png_ptr->background.gray / m, g) * m + .5);
                    png_ptr->background.gray = (png_uint_16)(pow((double)png_ptr->background.gray / m, gs) * m + .5);
                }
            }
        } else if (color_type == PNG_COLOR_TYPE_PALETTE) {
            png_colorp palette;
            int num_palette;
            int i;

            palette = png_ptr->palette;
            num_palette = png_ptr->num_palette;

            for (i = 0; i < num_palette; i++) {
                palette[i].red = png_ptr->gamma_table[palette[i].red];
                palette[i].green = png_ptr->gamma_table[palette[i].green];
                palette[i].blue = png_ptr->gamma_table[palette[i].blue];
            }
        }
    } else if ((png_ptr->transformations & PNG_BACKGROUND) && color_type == PNG_COLOR_TYPE_PALETTE) {
        int i;
        png_color back;
        png_colorp palette;

        palette = png_ptr->palette;

        back.red = (png_byte)png_ptr->background.red;
        back.green = (png_byte)png_ptr->background.green;
        back.blue = (png_byte)png_ptr->background.blue;

        for (i = 0; i < (int)png_ptr->num_trans; i++) {
            if (png_ptr->trans[i] == 0) {
                palette[i] = back;
            } else if (png_ptr->trans[i] != 0xff) {
                png_composite(palette[i].red, palette[i].red, png_ptr->trans[i], back.red);
                png_composite(palette[i].green, palette[i].green, png_ptr->trans[i], back.green);
                png_composite(palette[i].blue, palette[i].blue, png_ptr->trans[i], back.blue);
            }
        }
    }

    if ((png_ptr->transformations & PNG_SHIFT) && color_type == PNG_COLOR_TYPE_PALETTE) {
        png_uint_16 i;
        int sr, sg, sb;

        sr = 8 - png_ptr->sig_bit.red;
        if (sr < 0 || sr > 8)
            sr = 0;
        sg = 8 - png_ptr->sig_bit.green;
        if (sg < 0 || sg > 8)
            sg = 0;
        sb = 8 - png_ptr->sig_bit.blue;
        if (sb < 0 || sb > 8)
            sb = 0;
        for (i = 0; i < png_ptr->num_palette; i++) {
            png_ptr->palette[i].red >>= sr;
            png_ptr->palette[i].green >>= sg;
            png_ptr->palette[i].blue >>= sb;
        }
    }
}

/* orig 0x43CA70: the image's description after the transformations */
void png_read_transform_info(png_structp png_ptr, png_infop info_ptr)
{
    if (png_ptr->transformations & PNG_EXPAND) {
        if (info_ptr->color_type == PNG_COLOR_TYPE_PALETTE) {
            if (png_ptr->num_trans)
                info_ptr->color_type = PNG_COLOR_TYPE_RGB_ALPHA;
            else
                info_ptr->color_type = PNG_COLOR_TYPE_RGB;
            info_ptr->bit_depth = 8;
            info_ptr->num_trans = 0;
        } else {
            if (png_ptr->num_trans)
                info_ptr->color_type |= PNG_COLOR_MASK_ALPHA;
            if (info_ptr->bit_depth < 8)
                info_ptr->bit_depth = 8;
            info_ptr->num_trans = 0;
        }
    }

    if (png_ptr->transformations & PNG_BACKGROUND) {
        info_ptr->color_type &= ~PNG_COLOR_MASK_ALPHA;
        info_ptr->num_trans = 0;
        info_ptr->background = png_ptr->background;
    }

    if ((png_ptr->transformations & PNG_16_TO_8) && info_ptr->bit_depth == 16)
        info_ptr->bit_depth = 8;

    if (png_ptr->transformations & PNG_DITHER) {
        if (((info_ptr->color_type == PNG_COLOR_TYPE_RGB) || (info_ptr->color_type == PNG_COLOR_TYPE_RGB_ALPHA)) &&
            png_ptr->palette_lookup && info_ptr->bit_depth == 8) {
            info_ptr->color_type = PNG_COLOR_TYPE_PALETTE;
        }
    }

    if ((png_ptr->transformations & PNG_PACK) && info_ptr->bit_depth < 8)
        info_ptr->bit_depth = 8;

    if (png_ptr->transformations & PNG_GRAY_TO_RGB) {
        if (!(info_ptr->color_type & PNG_COLOR_MASK_COLOR))
            info_ptr->color_type |= PNG_COLOR_MASK_COLOR;
    }

    if (info_ptr->color_type == PNG_COLOR_TYPE_PALETTE)
        info_ptr->channels = 1;
    else if (info_ptr->color_type & PNG_COLOR_MASK_COLOR)
        info_ptr->channels = 3;
    else
        info_ptr->channels = 1;

    if ((png_ptr->transformations & PNG_FILLER) && info_ptr->color_type & PNG_COLOR_MASK_COLOR &&
        info_ptr->channels == 3)
        info_ptr->channels = 4;

    /* original bug, kept: with a filler this makes 5 channels of RGBA, whose rows have 4 */
    if (info_ptr->color_type & PNG_COLOR_MASK_ALPHA)
        info_ptr->channels++;

    info_ptr->pixel_depth = (png_byte)(info_ptr->channels * info_ptr->bit_depth);
    info_ptr->rowbytes = ((info_ptr->width * info_ptr->pixel_depth + 7) >> 3);
}

/* orig 0x43CBA0: the row's transformations, in their fixed order */
void png_do_read_transformations(png_structp png_ptr)
{
    if (png_ptr->row_buf == NULL) {
        char msg[50];

        sprintf(msg, "NULL row buffer for row %ld, pass %d", png_ptr->row_number, png_ptr->pass);
        png_error(png_ptr, msg);
    }

    if (png_ptr->transformations & PNG_EXPAND) {
        if (png_ptr->row_info.color_type == PNG_COLOR_TYPE_PALETTE) {
            png_do_expand_palette(&(png_ptr->row_info), png_ptr->row_buf + 1, png_ptr->palette, png_ptr->trans,
                                  png_ptr->num_trans);
        } else {
            if (png_ptr->num_trans)
                png_do_expand(&(png_ptr->row_info), png_ptr->row_buf + 1, &(png_ptr->trans_values));
            else
                png_do_expand(&(png_ptr->row_info), png_ptr->row_buf + 1, NULL);
        }
    }

    if (png_ptr->transformations & PNG_STRIP_ALPHA)
        png_do_strip_filler(&(png_ptr->row_info), png_ptr->row_buf + 1, PNG_FLAG_FILLER_AFTER);

    /* original bug, kept: trans_values is never NULL here, so without a tRNS chunk (all 0) black pixels become the
     * background */
    if (png_ptr->transformations & PNG_BACKGROUND)
        png_do_background(&(png_ptr->row_info), png_ptr->row_buf + 1, &(png_ptr->trans_values),
                          &(png_ptr->background), &(png_ptr->background_1), png_ptr->gamma_table,
                          png_ptr->gamma_from_1, png_ptr->gamma_to_1, png_ptr->gamma_16_table,
                          png_ptr->gamma_16_from_1, png_ptr->gamma_16_to_1, png_ptr->gamma_shift);

    if ((png_ptr->transformations & PNG_GAMMA) && !(png_ptr->transformations & PNG_BACKGROUND) &&
        (png_ptr->color_type != PNG_COLOR_TYPE_PALETTE))
        png_do_gamma(&(png_ptr->row_info), png_ptr->row_buf + 1, png_ptr->gamma_table, png_ptr->gamma_16_table,
                     png_ptr->gamma_shift);

    if (png_ptr->transformations & PNG_16_TO_8)
        png_do_chop(&(png_ptr->row_info), png_ptr->row_buf + 1);

    if (png_ptr->transformations & PNG_DITHER)
        png_do_dither((png_row_infop) & (png_ptr->row_info), png_ptr->row_buf + 1, png_ptr->palette_lookup,
                      png_ptr->dither_index);

    if (png_ptr->transformations & PNG_INVERT_MONO)
        png_do_invert(&(png_ptr->row_info), png_ptr->row_buf + 1);

    if (png_ptr->transformations & PNG_SHIFT)
        png_do_unshift(&(png_ptr->row_info), png_ptr->row_buf + 1, &(png_ptr->shift));

    if (png_ptr->transformations & PNG_PACK)
        png_do_unpack(&(png_ptr->row_info), png_ptr->row_buf + 1);

    if (png_ptr->transformations & PNG_BGR)
        png_do_bgr(&(png_ptr->row_info), png_ptr->row_buf + 1);

    if (png_ptr->transformations & PNG_PACKSWAP)
        png_do_packswap(&(png_ptr->row_info), png_ptr->row_buf + 1);

    if (png_ptr->transformations & PNG_GRAY_TO_RGB)
        png_do_gray_to_rgb(&(png_ptr->row_info), png_ptr->row_buf + 1);

    if (png_ptr->transformations & PNG_FILLER)
        png_do_read_filler(&(png_ptr->row_info), png_ptr->row_buf + 1, (png_uint_32)png_ptr->filler, png_ptr->flags);

    if (png_ptr->transformations & PNG_SWAP_ALPHA)
        png_do_read_swap_alpha(&(png_ptr->row_info), png_ptr->row_buf + 1);

    if (png_ptr->transformations & PNG_SWAP_BYTES)
        png_do_swap(&(png_ptr->row_info), png_ptr->row_buf + 1);
}

/* orig 0x43CEA0: 1, 2 or 4-bit pixels unpacked to a byte each, backwards in place. The 2-bit
   case's first shift in two statements, (w + 3) & 3 then 6 - (shift << 1) (one expression of either form gives
   other code: VC5 keeps (3 - x) << 1, or folds the
   shift into the mask) */
void png_do_unpack(png_row_infop row_info, png_bytep row)
{
    if (row_info->bit_depth < 8) {
        switch (row_info->bit_depth) {
        case 1: {
            png_bytep sp;
            png_bytep dp;
            int shift;
            png_uint_32 i;

            sp = row + (png_size_t)((row_info->width - 1) >> 3);
            dp = row + (png_size_t)row_info->width - 1;
            shift = 7 - (int)((row_info->width + 7) & 7);
            for (i = 0; i < row_info->width; i++) {
                *dp = (png_byte)((*sp >> shift) & 0x1);
                if (shift == 7) {
                    shift = 0;
                    sp--;
                } else
                    shift++;

                dp--;
            }
            break;
        }
        case 2: {
            png_bytep sp;
            png_bytep dp;
            int shift;
            png_uint_32 i;

            sp = row + (png_size_t)((row_info->width - 1) >> 2);
            dp = row + (png_size_t)row_info->width - 1;
            shift = (int)((row_info->width + 3) & 3);
            shift = 6 - (shift << 1);
            for (i = 0; i < row_info->width; i++) {
                *dp = (png_byte)((*sp >> shift) & 0x3);
                if (shift == 6) {
                    shift = 0;
                    sp--;
                } else
                    shift += 2;

                dp--;
            }
            break;
        }
        case 4: {
            png_bytep sp;
            png_bytep dp;
            int shift;
            png_uint_32 i;

            sp = row + (png_size_t)((row_info->width - 1) >> 1);
            dp = row + (png_size_t)row_info->width - 1;
            shift = (int)((1 - ((row_info->width + 1) & 1)) << 2);
            for (i = 0; i < row_info->width; i++) {
                *dp = (png_byte)((*sp >> shift) & 0xf);
                if (shift == 4) {
                    shift = 0;
                    sp--;
                } else
                    shift = 4;

                dp--;
            }
            break;
        }
        }
        row_info->bit_depth = 8;
        row_info->pixel_depth = (png_byte)(8 * row_info->channels);
        row_info->rowbytes = row_info->width * row_info->channels;
    }
}

/* orig 0x43CFD0: the samples shifted back down to their significant bits (sBIT); palette rows are left alone */
void png_do_unshift(png_row_infop row_info, png_bytep row, png_color_8p sig_bits)
{
    if (row_info->color_type != PNG_COLOR_TYPE_PALETTE) {
        int shift[4];
        int channels;
        int c;
        png_uint_16 value;

        channels = 0;
        if (row_info->color_type & PNG_COLOR_MASK_COLOR) {
            shift[channels++] = row_info->bit_depth - sig_bits->red;
            shift[channels++] = row_info->bit_depth - sig_bits->green;
            shift[channels++] = row_info->bit_depth - sig_bits->blue;
        } else {
            shift[channels++] = row_info->bit_depth - sig_bits->gray;
        }
        if (row_info->color_type & PNG_COLOR_MASK_ALPHA) {
            shift[channels++] = row_info->bit_depth - sig_bits->alpha;
        }

        value = 0;

        for (c = 0; c < channels; c++) {
            if (shift[c] <= 0)
                shift[c] = 0;
            else
                value = 1;
        }

        if (!value)
            return;

        switch (row_info->bit_depth) {
        case 2: {
            png_bytep bp;
            png_uint_32 i;

            for (bp = row, i = 0; i < row_info->rowbytes; i++, bp++) {
                *bp >>= 1;
                *bp &= 0x55;
            }
            break;
        }
        case 4: {
            png_bytep bp;
            png_byte mask;
            png_uint_32 i;

            mask = (png_byte)(((int)0xf0 >> shift[0]) & (int)0xf0) | (png_byte)((int)0xf >> shift[0]);
            for (bp = row, i = 0; i < row_info->rowbytes; i++, bp++) {
                *bp >>= shift[0];
                *bp &= mask;
            }
            break;
        }
        case 8: {
            png_bytep bp;
            png_uint_32 i;

            for (bp = row, i = 0; i < row_info->width; i++) {
                for (c = 0; c < (int)row_info->channels; c++, bp++) {
                    *bp >>= shift[c];
                }
            }
            break;
        }
        case 16: {
            png_bytep bp;
            png_uint_32 i;

            for (bp = row, i = 0; i < row_info->width; i++) {
                for (c = 0; c < (int)row_info->channels; c++, bp += 2) {
                    value = (png_uint_16)((*bp << 8) + *(bp + 1));
                    value >>= shift[c];
                    *bp = (png_byte)(value >> 8);
                    *(bp + 1) = (png_byte)(value & 0xff);
                }
            }
            break;
        }
        }
    }
}

/* orig 0x43D1E0: 16-bit samples to 8 by dropping the low byte */
void png_do_chop(png_row_infop row_info, png_bytep row)
{
    if (row_info->bit_depth == 16) {
        png_bytep sp, dp;
        png_uint_32 i;

        sp = row;
        dp = row;
        for (i = 0; i < row_info->width * row_info->channels; i++, sp += 2, dp++) {
            *dp = *sp;
        }
        row_info->bit_depth = 8;
        row_info->pixel_depth = (png_byte)(8 * row_info->channels);
        row_info->rowbytes = row_info->width * row_info->channels;
    }
}

/* orig 0x43D240: RGBA to ARGB and GA to AG, backwards over the row */
void png_do_read_swap_alpha(png_row_infop row_info, png_bytep row)
{
    if (row_info->color_type == PNG_COLOR_TYPE_RGB_ALPHA) {
        /* RGBA to ARGB */
        if (row_info->bit_depth == 8) {
            png_bytep sp, dp;
            png_byte save;
            png_uint_32 i;

            for (i = 0, sp = dp = row + row_info->rowbytes; i < row_info->width; i++) {
                save = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = save;
            }
        }
        /* RRGGBBAA to AARRGGBB */
        else {
            png_bytep sp, dp;
            png_byte save[2];
            png_uint_32 i;

            for (i = 0, sp = dp = row + row_info->rowbytes; i < row_info->width; i++) {
                save[0] = *(--sp);
                save[1] = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = save[0];
                *(--dp) = save[1];
            }
        }
    } else if (row_info->color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
        /* GA to AG */
        if (row_info->bit_depth == 8) {
            png_bytep sp, dp;
            png_byte save;
            png_uint_32 i;

            for (i = 0, sp = dp = row + row_info->rowbytes; i < row_info->width; i++) {
                save = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = save;
            }
        }
        /* GGAA to AAGG */
        else {
            png_bytep sp, dp;
            png_byte save[2];
            png_uint_32 i;

            for (i = 0, sp = dp = row + row_info->rowbytes; i < row_info->width; i++) {
                save[0] = *(--sp);
                save[1] = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = save[0];
                *(--dp) = save[1];
            }
        }
    }
}

/* orig 0x43D370: 8-bit RGB to RGBX, or XRGB without PNG_FLAG_FILLER_AFTER */
void png_do_read_filler(png_row_infop row_info, png_bytep row, png_uint_32 filler, png_uint_32 flags)
{
    png_bytep sp, dp;
    png_uint_32 i;

    if (row_info->color_type == PNG_COLOR_TYPE_RGB && row_info->bit_depth == 8) {
        /* RGB to RGBX */
        if (flags & PNG_FLAG_FILLER_AFTER) {
            for (i = 1, sp = row + (png_size_t)row_info->width * 3, dp = row + (png_size_t)row_info->width * 4;
                 i < row_info->width; i++) {
                *(--dp) = (png_byte)filler;
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
            }
            *(--dp) = (png_byte)filler;
            row_info->channels = 4;
            row_info->pixel_depth = 32;
            row_info->rowbytes = row_info->width * 4;
        }
        /* RGB to XRGB */
        else {
            for (i = 0, sp = row + (png_size_t)row_info->width * 3, dp = row + (png_size_t)row_info->width * 4;
                 i < row_info->width; i++) {
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = *(--sp);
                *(--dp) = (png_byte)filler;
            }
            row_info->channels = 4;
            row_info->pixel_depth = 32;
            row_info->rowbytes = row_info->width * 4;
        }
    }
}

/* orig 0x43D430: grey (with alpha) to RGB (with alpha), backwards in place */
void png_do_gray_to_rgb(png_row_infop row_info, png_bytep row)
{
    if (row_info->bit_depth >= 8 && !(row_info->color_type & PNG_COLOR_MASK_COLOR)) {
        if (row_info->color_type == PNG_COLOR_TYPE_GRAY) {
            if (row_info->bit_depth == 8) {
                png_bytep sp, dp;
                png_uint_32 i;

                for (i = 0, sp = row + (png_size_t)row_info->width - 1,
                    dp = row + (png_size_t)row_info->width * 3 - 1;
                     i < row_info->width; i++) {
                    *(dp--) = *sp;
                    *(dp--) = *sp;
                    *(dp--) = *sp;
                    sp--;
                }
            } else {
                png_bytep sp, dp;
                png_uint_32 i;

                for (i = 0, sp = row + (png_size_t)row_info->width * 2 - 1,
                    dp = row + (png_size_t)row_info->width * 6 - 1;
                     i < row_info->width; i++) {
                    *(dp--) = *sp;
                    *(dp--) = *(sp - 1);
                    *(dp--) = *sp;
                    *(dp--) = *(sp - 1);
                    *(dp--) = *sp;
                    *(dp--) = *(sp - 1);
                    sp--;
                    sp--;
                }
            }
        } else if (row_info->color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
            if (row_info->bit_depth == 8) {
                png_bytep sp, dp;
                png_uint_32 i;

                for (i = 0, sp = row + (png_size_t)row_info->width * 2 - 1,
                    dp = row + (png_size_t)row_info->width * 4 - 1;
                     i < row_info->width; i++) {
                    *(dp--) = *(sp--);
                    *(dp--) = *sp;
                    *(dp--) = *sp;
                    *(dp--) = *(sp--);
                }
            } else {
                png_bytep sp, dp;
                png_uint_32 i;

                for (i = 0, sp = row + (png_size_t)row_info->width * 4 - 1,
                    dp = row + (png_size_t)row_info->width * 8 - 1;
                     i < row_info->width; i++) {
                    *(dp--) = *(sp--);
                    *(dp--) = *(sp--);
                    *(dp--) = *sp;
                    *(dp--) = *(sp - 1);
                    *(dp--) = *sp;
                    *(dp--) = *(sp - 1);
                    *(dp--) = *sp;
                    /* the step there and back: a stand-in without code; it keeps VC5 from moving the
                       merged step of -2 up to the third copy  */
                    sp++;
                    sp--;
                    *(dp--) = *(sp - 1);
                    sp--;
                    sp--;
                }
            }
        }
        row_info->channels += (png_byte)2;
        row_info->color_type |= PNG_COLOR_MASK_COLOR;
        row_info->pixel_depth = (png_byte)(row_info->channels * row_info->bit_depth);
        row_info->rowbytes = ((row_info->width * row_info->pixel_depth + 7) >> 3);
    }
}

/* orig 0x43D5A0: an evenly spaced grey palette for a bit depth */
void png_build_grayscale_palette(int bit_depth, png_colorp palette)
{
    int num_palette;
    int color_inc;
    int i;
    int v;

    if (palette == NULL)
        return;

    switch (bit_depth) {
    case 1:
        num_palette = 2;
        color_inc = 0xff;
        break;
    case 2:
        num_palette = 4;
        color_inc = 0x55;
        break;
    case 4:
        num_palette = 16;
        color_inc = 0x11;
        break;
    case 8:
        num_palette = 256;
        color_inc = 1;
        break;
    default:
        num_palette = 0;
        color_inc = 0;
        break;
    }

    for (i = 0, v = 0; i < num_palette; i++, v += color_inc) {
        palette[i].red = (png_byte)v;
        palette[i].green = (png_byte)v;
        palette[i].blue = (png_byte)v;
    }
}

/* (fg * alpha + bg * (65535 - alpha) + 32767) / 65535 in 32-bit unsigned terms */
#define png_composite_16(composite, fg, alpha, bg)                                                               \
    (composite) = (png_uint_16)(((png_uint_32)(fg) * (png_uint_32)(alpha) +                                      \
                                 (png_uint_32)(bg) * (png_uint_32)(65535L - (png_uint_32)(alpha)) +              \
                                 (png_uint_32)32767) /                                                           \
                                (png_uint_32)65535L)

/* orig 0x43D630: transparent pixels (tRNS) replaced by the background, alpha composited over it and dropped; with
 * gamma tables the composition is done in linear terms. Kept as the original has them: 8-bit RGBA without gamma
 * composes over background (not background_1), 16-bit RGBA with gamma too, 16-bit RGBA without gamma gives the blue
 * channel green's result, and a palette image that is expanded, whose palette has the gamma and the background
 * already, gets both again here */
void png_do_background(png_row_infop row_info, png_bytep row, png_color_16p trans_values, png_color_16p background,
                       png_color_16p background_1, png_bytep gamma_table, png_bytep gamma_from_1, png_bytep gamma_to_1,
                       png_uint_16pp gamma_16, png_uint_16pp gamma_16_from_1, png_uint_16pp gamma_16_to_1,
                       int gamma_shift)
{
    png_bytep sp, dp;
    png_uint_32 i;
    int shift;

    if (background &&
        (!(row_info->color_type & PNG_COLOR_MASK_ALPHA) ||
         (row_info->color_type != PNG_COLOR_TYPE_PALETTE && trans_values))) {
        switch (row_info->color_type) {
        case PNG_COLOR_TYPE_GRAY: {
            switch (row_info->bit_depth) {
            case 1: {
                sp = row;
                shift = 7;
                for (i = 0; i < row_info->width; i++) {
                    if ((png_uint_16)((*sp >> shift) & 0x1) == trans_values->gray) {
                        *sp &= (png_byte)((0x7f7f >> (7 - shift)) & 0xff);
                        *sp |= (png_byte)(background->gray << shift);
                    }
                    if (!shift) {
                        shift = 7;
                        sp++;
                    } else
                        shift--;
                }
                break;
            }
            case 2: {
                sp = row;
                shift = 6;
                for (i = 0; i < row_info->width; i++) {
                    if ((png_uint_16)((*sp >> shift) & 0x3) == trans_values->gray) {
                        *sp &= (png_byte)((0x3f3f >> (6 - shift)) & 0xff);
                        *sp |= (png_byte)(background->gray << shift);
                    }
                    if (!shift) {
                        shift = 6;
                        sp++;
                    } else
                        shift -= 2;
                }
                break;
            }
            case 4: {
                sp = row;
                shift = 4;
                for (i = 0; i < row_info->width; i++) {
                    if ((png_uint_16)((*sp >> shift) & 0xf) == trans_values->gray) {
                        *sp &= (png_byte)((0xf0f >> (4 - shift)) & 0xff);
                        *sp |= (png_byte)(background->gray << shift);
                    }
                    if (!shift) {
                        shift = 4;
                        sp++;
                    } else
                        shift -= 4;
                }
                break;
            }
            case 8: {
                if (gamma_table != NULL) {
                    for (i = 0, sp = row; i < row_info->width; i++, sp++) {
                        if (*sp == trans_values->gray) {
                            *sp = (png_byte)background->gray;
                        } else {
                            *sp = gamma_table[*sp];
                        }
                    }
                } else {
                    for (i = 0, sp = row; i < row_info->width; i++, sp++) {
                        if (*sp == trans_values->gray) {
                            *sp = (png_byte)background->gray;
                        }
                    }
                }
                break;
            }
            case 16: {
                if (gamma_16 != NULL) {
                    for (i = 0, sp = row; i < row_info->width; i++, sp += 2) {
                        png_uint_16 v;

                        v = (png_uint_16)(((png_uint_16)(*sp) << 8) + (png_uint_16)(*(sp + 1)));
                        if (v == trans_values->gray) {
                            *sp = (png_byte)((background->gray >> 8) & 0xff);
                            *(sp + 1) = (png_byte)(background->gray & 0xff);
                        } else {
                            v = gamma_16[*(sp + 1) >> gamma_shift][*sp];
                            *sp = (png_byte)((v >> 8) & 0xff);
                            *(sp + 1) = (png_byte)(v & 0xff);
                        }
                    }
                } else {
                    for (i = 0, sp = row; i < row_info->width; i++, sp += 2) {
                        png_uint_16 v;

                        v = (png_uint_16)(((png_uint_16)(*sp) << 8) + (png_uint_16)(*(sp + 1)));
                        if (v == trans_values->gray) {
                            *sp = (png_byte)((background->gray >> 8) & 0xff);
                            *(sp + 1) = (png_byte)(background->gray & 0xff);
                        }
                    }
                }
                break;
            }
            }
            break;
        }
        case PNG_COLOR_TYPE_RGB: {
            if (row_info->bit_depth == 8) {
                if (gamma_table != NULL) {
                    for (i = 0, sp = row; i < row_info->width; i++, sp += 3) {
                        if (*sp == trans_values->red && *(sp + 1) == trans_values->green &&
                            *(sp + 2) == trans_values->blue) {
                            *sp = (png_byte)background->red;
                            *(sp + 1) = (png_byte)background->green;
                            *(sp + 2) = (png_byte)background->blue;
                        } else {
                            *sp = gamma_table[*sp];
                            *(sp + 1) = gamma_table[*(sp + 1)];
                            *(sp + 2) = gamma_table[*(sp + 2)];
                        }
                    }
                } else {
                    for (i = 0, sp = row; i < row_info->width; i++, sp += 3) {
                        if (*sp == trans_values->red && *(sp + 1) == trans_values->green &&
                            *(sp + 2) == trans_values->blue) {
                            *sp = (png_byte)background->red;
                            *(sp + 1) = (png_byte)background->green;
                            *(sp + 2) = (png_byte)background->blue;
                        }
                    }
                }
            } else {
                if (gamma_16 != NULL) {
                    for (i = 0, sp = row; i < row_info->width; i++, sp += 6) {
                        png_uint_16 r, g, b;

                        r = (png_uint_16)(((png_uint_16)(*sp) << 8) + (png_uint_16)(*(sp + 1)));
                        g = (png_uint_16)(((png_uint_16)(*(sp + 2)) << 8) + (png_uint_16)(*(sp + 3)));
                        b = (png_uint_16)(((png_uint_16)(*(sp + 4)) << 8) + (png_uint_16)(*(sp + 5)));
                        if (r == trans_values->red && g == trans_values->green && b == trans_values->blue) {
                            *sp = (png_byte)((background->red >> 8) & 0xff);
                            *(sp + 1) = (png_byte)(background->red & 0xff);
                            *(sp + 2) = (png_byte)((background->green >> 8) & 0xff);
                            *(sp + 3) = (png_byte)(background->green & 0xff);
                            *(sp + 4) = (png_byte)((background->blue >> 8) & 0xff);
                            *(sp + 5) = (png_byte)(background->blue & 0xff);
                        } else {
                            png_uint_16 v;

                            v = gamma_16[*(sp + 1) >> gamma_shift][*sp];
                            *sp = (png_byte)((v >> 8) & 0xff);
                            *(sp + 1) = (png_byte)(v & 0xff);
                            v = gamma_16[*(sp + 3) >> gamma_shift][*(sp + 2)];
                            *(sp + 2) = (png_byte)((v >> 8) & 0xff);
                            *(sp + 3) = (png_byte)(v & 0xff);
                            v = gamma_16[*(sp + 5) >> gamma_shift][*(sp + 4)];
                            *(sp + 4) = (png_byte)((v >> 8) & 0xff);
                            *(sp + 5) = (png_byte)(v & 0xff);
                        }
                    }
                } else {
                    for (i = 0, sp = row; i < row_info->width; i++, sp += 6) {
                        png_uint_16 r, g, b;

                        r = (png_uint_16)(((png_uint_16)(*sp) << 8) + (png_uint_16)(*(sp + 1)));
                        g = (png_uint_16)(((png_uint_16)(*(sp + 2)) << 8) + (png_uint_16)(*(sp + 3)));
                        b = (png_uint_16)(((png_uint_16)(*(sp + 4)) << 8) + (png_uint_16)(*(sp + 5)));
                        if (r == trans_values->red && g == trans_values->green && b == trans_values->blue) {
                            *sp = (png_byte)((background->red >> 8) & 0xff);
                            *(sp + 1) = (png_byte)(background->red & 0xff);
                            *(sp + 2) = (png_byte)((background->green >> 8) & 0xff);
                            *(sp + 3) = (png_byte)(background->green & 0xff);
                            *(sp + 4) = (png_byte)((background->blue >> 8) & 0xff);
                            *(sp + 5) = (png_byte)(background->blue & 0xff);
                        }
                    }
                }
            }
            break;
        }
        case PNG_COLOR_TYPE_GRAY_ALPHA: {
            if (row_info->bit_depth == 8) {
                if (gamma_to_1 != NULL && gamma_from_1 != NULL && gamma_table != NULL) {
                    for (i = 0, sp = row, dp = row; i < row_info->width; i++, sp += 2, dp++) {
                        png_uint_16 a;

                        a = *(sp + 1);
                        if (a == 0xff) {
                            *dp = gamma_table[*sp];
                        } else if (a == 0) {
                            *dp = (png_byte)background->gray;
                        } else {
                            png_byte v, w;

                            v = gamma_to_1[*sp];
                            png_composite(w, v, a, background_1->gray);
                            *dp = gamma_from_1[w];
                        }
                    }
                } else {
                    for (i = 0, sp = row, dp = row; i < row_info->width; i++, sp += 2, dp++) {
                        png_byte a;

                        a = *(sp + 1);
                        if (a == 0xff) {
                            *dp = *sp;
                        } else if (a == 0) {
                            *dp = (png_byte)background->gray;
                        } else {
                            png_composite(*dp, *sp, a, background_1->gray);
                        }
                    }
                }
            } else {
                if (gamma_16 != NULL && gamma_16_from_1 != NULL && gamma_16_to_1 != NULL) {
                    for (i = 0, sp = row, dp = row; i < row_info->width; i++, sp += 4, dp += 2) {
                        png_uint_16 a;

                        a = (png_uint_16)(((png_uint_16)(*(sp + 2)) << 8) + (png_uint_16)(*(sp + 3)));
                        if (a == (png_uint_16)0xffff) {
                            png_uint_16 v;

                            v = gamma_16[*(sp + 1) >> gamma_shift][*sp];
                            *dp = (png_byte)((v >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(v & 0xff);
                        } else if (a == 0) {
                            *dp = (png_byte)((background->gray >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(background->gray & 0xff);
                        } else {
                            png_uint_16 g, v, w;

                            g = gamma_16_to_1[*(sp + 1) >> gamma_shift][*sp];
                            png_composite_16(v, g, a, background_1->gray);
                            w = gamma_16_from_1[(v & 0xff) >> gamma_shift][v >> 8];
                            *dp = (png_byte)((w >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(w & 0xff);
                        }
                    }
                } else {
                    for (i = 0, sp = row, dp = row; i < row_info->width; i++, sp += 4, dp += 2) {
                        png_uint_16 a;

                        a = (png_uint_16)(((png_uint_16)(*(sp + 2)) << 8) + (png_uint_16)(*(sp + 3)));
                        if (a == (png_uint_16)0xffff) {
                            png_memcpy(dp, sp, 2);
                        } else if (a == 0) {
                            *dp = (png_byte)((background->gray >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(background->gray & 0xff);
                        } else {
                            png_uint_16 g, v;

                            g = (png_uint_16)(((png_uint_16)(*sp) << 8) + (png_uint_16)(*(sp + 1)));
                            png_composite_16(v, g, a, background_1->gray);
                            *dp = (png_byte)((v >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(v & 0xff);
                        }
                    }
                }
            }
            break;
        }
        case PNG_COLOR_TYPE_RGB_ALPHA: {
            if (row_info->bit_depth == 8) {
                if (gamma_to_1 != NULL && gamma_from_1 != NULL && gamma_table != NULL) {
                    for (i = 0, sp = row, dp = row; i < row_info->width; i++, sp += 4, dp += 3) {
                        png_byte a;

                        a = *(sp + 3);
                        if (a == 0xff) {
                            *dp = gamma_table[*sp];
                            *(dp + 1) = gamma_table[*(sp + 1)];
                            *(dp + 2) = gamma_table[*(sp + 2)];
                        } else if (a == 0) {
                            *dp = (png_byte)background->red;
                            *(dp + 1) = (png_byte)background->green;
                            *(dp + 2) = (png_byte)background->blue;
                        } else {
                            png_byte v, w;

                            v = gamma_to_1[*sp];
                            png_composite(w, v, a, background_1->red);
                            *dp = gamma_from_1[w];
                            v = gamma_to_1[*(sp + 1)];
                            png_composite(w, v, a, background_1->green);
                            *(dp + 1) = gamma_from_1[w];
                            v = gamma_to_1[*(sp + 2)];
                            png_composite(w, v, a, background_1->blue);
                            *(dp + 2) = gamma_from_1[w];
                        }
                    }
                } else {
                    for (i = 0, sp = row, dp = row; i < row_info->width; i++, sp += 4, dp += 3) {
                        png_byte a;

                        a = *(sp + 3);
                        if (a == 0xff) {
                            *dp = *sp;
                            *(dp + 1) = *(sp + 1);
                            *(dp + 2) = *(sp + 2);
                        } else if (a == 0) {
                            *dp = (png_byte)background->red;
                            *(dp + 1) = (png_byte)background->green;
                            *(dp + 2) = (png_byte)background->blue;
                        } else {
                            png_composite(*dp, *sp, a, background->red);
                            png_composite(*(dp + 1), *(sp + 1), a, background->green);
                            png_composite(*(dp + 2), *(sp + 2), a, background->blue);
                        }
                    }
                }
            } else {
                if (gamma_16 != NULL && gamma_16_from_1 != NULL && gamma_16_to_1 != NULL) {
                    for (i = 0, sp = row, dp = row; i < row_info->width; i++, sp += 8, dp += 6) {
                        png_uint_16 a;

                        a = (png_uint_16)(((png_uint_16)(*(sp + 6)) << 8) + (png_uint_16)(*(sp + 7)));
                        if (a == (png_uint_16)0xffff) {
                            png_uint_16 v;

                            v = gamma_16[*(sp + 1) >> gamma_shift][*sp];
                            *dp = (png_byte)((v >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(v & 0xff);
                            v = gamma_16[*(sp + 3) >> gamma_shift][*(sp + 2)];
                            *(dp + 2) = (png_byte)((v >> 8) & 0xff);
                            *(dp + 3) = (png_byte)(v & 0xff);
                            v = gamma_16[*(sp + 5) >> gamma_shift][*(sp + 4)];
                            *(dp + 4) = (png_byte)((v >> 8) & 0xff);
                            *(dp + 5) = (png_byte)(v & 0xff);
                        } else if (a == 0) {
                            *dp = (png_byte)((background->red >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(background->red & 0xff);
                            *(dp + 2) = (png_byte)((background->green >> 8) & 0xff);
                            *(dp + 3) = (png_byte)(background->green & 0xff);
                            *(dp + 4) = (png_byte)((background->blue >> 8) & 0xff);
                            *(dp + 5) = (png_byte)(background->blue & 0xff);
                        } else {
                            png_uint_16 v, w, x;

                            v = gamma_16_to_1[*(sp + 1) >> gamma_shift][*sp];
                            png_composite_16(w, v, a, background->red);
                            x = gamma_16_from_1[(w & 0xff) >> gamma_shift][w >> 8];
                            *dp = (png_byte)((x >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(x & 0xff);
                            v = gamma_16_to_1[*(sp + 3) >> gamma_shift][*(sp + 2)];
                            png_composite_16(w, v, a, background->green);
                            x = gamma_16_from_1[(w & 0xff) >> gamma_shift][w >> 8];
                            *(dp + 2) = (png_byte)((x >> 8) & 0xff);
                            *(dp + 3) = (png_byte)(x & 0xff);
                            v = gamma_16_to_1[*(sp + 5) >> gamma_shift][*(sp + 4)];
                            png_composite_16(w, v, a, background->blue);
                            x = gamma_16_from_1[(w & 0xff) >> gamma_shift][w >> 8];
                            *(dp + 4) = (png_byte)((x >> 8) & 0xff);
                            *(dp + 5) = (png_byte)(x & 0xff);
                        }
                    }
                } else {
                    for (i = 0, sp = row, dp = row; i < row_info->width; i++, sp += 8, dp += 6) {
                        png_uint_16 a;

                        a = (png_uint_16)(((png_uint_16)(*(sp + 6)) << 8) + (png_uint_16)(*(sp + 7)));
                        if (a == (png_uint_16)0xffff) {
                            png_memcpy(dp, sp, 6);
                        } else if (a == 0) {
                            *dp = (png_byte)((background->red >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(background->red & 0xff);
                            *(dp + 2) = (png_byte)((background->green >> 8) & 0xff);
                            *(dp + 3) = (png_byte)(background->green & 0xff);
                            *(dp + 4) = (png_byte)((background->blue >> 8) & 0xff);
                            *(dp + 5) = (png_byte)(background->blue & 0xff);
                        } else {
                            png_uint_16 r, g, v;

                            r = (png_uint_16)(((png_uint_16)(*sp) << 8) + (png_uint_16)(*(sp + 1)));
                            g = (png_uint_16)(((png_uint_16)(*(sp + 2)) << 8) + (png_uint_16)(*(sp + 3)));
                            png_composite_16(v, r, a, background->red);
                            *dp = (png_byte)((v >> 8) & 0xff);
                            *(dp + 1) = (png_byte)(v & 0xff);
                            png_composite_16(v, g, a, background->green);
                            *(dp + 2) = (png_byte)((v >> 8) & 0xff);
                            *(dp + 3) = (png_byte)(v & 0xff);
                            png_composite_16(v, g, a, background->green);
                            *(dp + 4) = (png_byte)((v >> 8) & 0xff);
                            *(dp + 5) = (png_byte)(v & 0xff);
                        }
                    }
                }
            }
            break;
        }
        }

        if (row_info->color_type & PNG_COLOR_MASK_ALPHA) {
            row_info->color_type &= ~PNG_COLOR_MASK_ALPHA;
            row_info->channels--;
            row_info->pixel_depth = (png_byte)(row_info->channels * row_info->bit_depth);
            row_info->rowbytes = ((row_info->width * row_info->pixel_depth + 7) >> 3);
        }
    }
}

/* orig 0x43E620: the gamma table applied to every colour sample (not to alpha, nor to 1- and 2-bit grey); 4-bit grey
 * rounds both nibbles, the low one unmasked as the original has it; a value of 248 or more overflows when rounded,
 * so white turns black, and in the low one it also sets the high one's lowest bit (original bug, kept) */
void png_do_gamma(png_row_infop row_info, png_bytep row, png_bytep gamma_table, png_uint_16pp gamma_16_table,
                  int gamma_shift)
{
    png_bytep sp;
    png_uint_32 i;

    if (((row_info->bit_depth <= 8 && gamma_table != NULL) ||
         (row_info->bit_depth == 16 && gamma_16_table != NULL))) {
        switch (row_info->color_type) {
        case PNG_COLOR_TYPE_RGB: {
            if (row_info->bit_depth == 8) {
                for (i = 0, sp = row; i < row_info->width; i++) {
                    *sp = gamma_table[*sp];
                    sp++;
                    *sp = gamma_table[*sp];
                    sp++;
                    *sp = gamma_table[*sp];
                    sp++;
                }
            } else {
                for (i = 0, sp = row; i < row_info->width; i++) {
                    png_uint_16 v;

                    v = gamma_16_table[*(sp + 1) >> gamma_shift][*sp];
                    *sp = (png_byte)((v >> 8) & 0xff);
                    *(sp + 1) = (png_byte)(v & 0xff);
                    sp += 2;
                    v = gamma_16_table[*(sp + 1) >> gamma_shift][*sp];
                    *sp = (png_byte)((v >> 8) & 0xff);
                    *(sp + 1) = (png_byte)(v & 0xff);
                    sp += 2;
                    v = gamma_16_table[*(sp + 1) >> gamma_shift][*sp];
                    *sp = (png_byte)((v >> 8) & 0xff);
                    *(sp + 1) = (png_byte)(v & 0xff);
                    sp += 2;
                }
            }
            break;
        }
        case PNG_COLOR_TYPE_RGB_ALPHA: {
            if (row_info->bit_depth == 8) {
                for (i = 0, sp = row; i < row_info->width; i++) {
                    *sp = gamma_table[*sp];
                    sp++;
                    *sp = gamma_table[*sp];
                    sp++;
                    *sp = gamma_table[*sp];
                    sp++;
                    sp++;
                }
            } else {
                for (i = 0, sp = row; i < row_info->width; i++) {
                    png_uint_16 v;

                    v = gamma_16_table[*(sp + 1) >> gamma_shift][*sp];
                    *sp = (png_byte)((v >> 8) & 0xff);
                    *(sp + 1) = (png_byte)(v & 0xff);
                    sp += 2;
                    v = gamma_16_table[*(sp + 1) >> gamma_shift][*sp];
                    *sp = (png_byte)((v >> 8) & 0xff);
                    *(sp + 1) = (png_byte)(v & 0xff);
                    sp += 2;
                    v = gamma_16_table[*(sp + 1) >> gamma_shift][*sp];
                    *sp = (png_byte)((v >> 8) & 0xff);
                    *(sp + 1) = (png_byte)(v & 0xff);
                    sp += 4;
                }
            }
            break;
        }
        case PNG_COLOR_TYPE_GRAY_ALPHA: {
            if (row_info->bit_depth == 8) {
                for (i = 0, sp = row; i < row_info->width; i++) {
                    *sp = gamma_table[*sp];
                    sp += 2;
                }
            } else {
                for (i = 0, sp = row; i < row_info->width; i++) {
                    png_uint_16 v;

                    v = gamma_16_table[*(sp + 1) >> gamma_shift][*sp];
                    *sp = (png_byte)((v >> 8) & 0xff);
                    *(sp + 1) = (png_byte)(v & 0xff);
                    sp += 4;
                }
            }
            break;
        }
        case PNG_COLOR_TYPE_GRAY: {
            if (row_info->bit_depth == 4) {
                for (i = 0, sp = row; i < row_info->width; i += 2) {
                    int msb, lsb;

                    msb = *sp & 0xf0;
                    lsb = *sp & 0x0f;

                    *sp = (png_byte)((((int)gamma_table[(lsb << 4) | lsb] + 8) >> 4) |
                                     (((int)gamma_table[(msb >> 4) | msb] + 8) & 0xf0));
                    sp++;
                }
            } else if (row_info->bit_depth == 8) {
                for (i = 0, sp = row; i < row_info->width; i++) {
                    *sp = gamma_table[*sp];
                    sp++;
                }
            } else if (row_info->bit_depth == 16) {
                for (i = 0, sp = row; i < row_info->width; i++) {
                    png_uint_16 v;

                    v = gamma_16_table[*(sp + 1) >> gamma_shift][*sp];
                    *sp = (png_byte)((v >> 8) & 0xff);
                    *(sp + 1) = (png_byte)(v & 0xff);
                    sp += 2;
                }
            }
            break;
        }
        }
    }
}

/* orig 0x43E950: palette indices to RGB, or RGBA with tRNS (index beyond num_trans opaque); low bit depths unpacked
 * to a byte per index first. The library's bug, kept: an index isn't compared with num_palette, so a damaged file reads
 * behind the palette, which has only as many entries as its PLTE chunk */
void png_do_expand_palette(png_row_infop row_info, png_bytep row, png_colorp palette, png_bytep trans, int num_trans)
{
    int shift, value;
    png_bytep sp, dp;
    png_uint_32 i;

    if (row_info->color_type == PNG_COLOR_TYPE_PALETTE) {
        if (row_info->bit_depth < 8) {
            switch (row_info->bit_depth) {
            case 1: {
                sp = row + (png_size_t)((row_info->width - 1) >> 3);
                dp = row + (png_size_t)row_info->width - 1;
                shift = 7 - (int)((row_info->width + 7) & 7);
                for (i = 0; i < row_info->width; i++) {
                    if ((*sp >> shift) & 0x1)
                        *dp = 1;
                    else
                        *dp = 0;
                    if (shift == 7) {
                        shift = 0;
                        sp--;
                    } else
                        shift++;

                    dp--;
                }
                break;
            }
            case 2: {
                sp = row + (png_size_t)((row_info->width - 1) >> 2);
                dp = row + (png_size_t)row_info->width - 1;
                shift = (int)((3 - ((row_info->width + 3) & 3)) << 1);
                for (i = 0; i < row_info->width; i++) {
                    value = (*sp >> shift) & 0x3;
                    *dp = (png_byte)value;
                    if (shift == 6) {
                        shift = 0;
                        sp--;
                    } else
                        shift += 2;

                    dp--;
                }
                break;
            }
            case 4: {
                sp = row + (png_size_t)((row_info->width - 1) >> 1);
                dp = row + (png_size_t)row_info->width - 1;
                shift = (int)((row_info->width & 1) << 2);
                for (i = 0; i < row_info->width; i++) {
                    value = (*sp >> shift) & 0xf;
                    *dp = (png_byte)value;
                    if (shift == 4) {
                        shift = 0;
                        sp--;
                    } else
                        shift += 4;

                    dp--;
                }
                break;
            }
            }
            row_info->bit_depth = 8;
            row_info->pixel_depth = 8;
            row_info->rowbytes = row_info->width;
        }
        if (row_info->bit_depth == 8) {
            if (trans != NULL) {
                sp = row + (png_size_t)row_info->width - 1;
                dp = row + (png_size_t)(row_info->width << 2) - 1;

                for (i = 0; i < row_info->width; i++) {
                    if ((int)(*sp) >= num_trans)
                        *dp-- = 0xff;
                    else
                        *dp-- = trans[*sp];
                    *dp-- = palette[*sp].blue;
                    *dp-- = palette[*sp].green;
                    *dp-- = palette[*sp].red;
                    sp--;
                }
                row_info->bit_depth = 8;
                row_info->pixel_depth = 32;
                row_info->rowbytes = row_info->width * 4;
                row_info->color_type = 6;
                row_info->channels = 4;
            } else {
                sp = row + (png_size_t)row_info->width - 1;
                dp = row + (png_size_t)(row_info->width * 3) - 1;

                for (i = 0; i < row_info->width; i++) {
                    *dp-- = palette[*sp].blue;
                    *dp-- = palette[*sp].green;
                    *dp-- = palette[*sp].red;
                    sp--;
                }
                row_info->bit_depth = 8;
                row_info->pixel_depth = 24;
                row_info->color_type = 2;
                row_info->channels = 3;
                row_info->rowbytes = row_info->width * 3;
            }
        }
    }
}

/* orig 0x43EB90: grey to 8 bits (the tRNS grey scaled along), and with a tRNS colour an alpha channel added, opaque
 * except where the pixel equals it */
void png_do_expand(png_row_infop row_info, png_bytep row, png_color_16p trans_value)
{
    int shift, value;
    png_bytep sp, dp;
    png_uint_32 i;

    if (row_info->color_type == PNG_COLOR_TYPE_GRAY) {
        png_uint_16 gray = trans_value ? trans_value->gray : 0;

        if (row_info->bit_depth < 8) {
            switch (row_info->bit_depth) {
            case 1: {
                gray *= 0xff;
                sp = row + (png_size_t)((row_info->width - 1) >> 3);
                dp = row + (png_size_t)row_info->width - 1;
                shift = 7 - (int)((row_info->width + 7) & 7);
                for (i = 0; i < row_info->width; i++) {
                    if ((*sp >> shift) & 0x1)
                        *dp = 0xff;
                    else
                        *dp = 0;
                    if (shift == 7) {
                        shift = 0;
                        sp--;
                    } else
                        shift++;

                    dp--;
                }
                break;
            }
            case 2: {
                gray *= 0x55;
                sp = row + (png_size_t)((row_info->width - 1) >> 2);
                dp = row + (png_size_t)row_info->width - 1;
                shift = (int)((3 - ((row_info->width + 3) & 3)) << 1);
                for (i = 0; i < row_info->width; i++) {
                    value = (*sp >> shift) & 0x3;
                    *dp = (png_byte)(value | (value << 2) | (value << 4) | (value << 6));
                    if (shift == 6) {
                        shift = 0;
                        sp--;
                    } else
                        shift += 2;

                    dp--;
                }
                break;
            }
            case 4: {
                gray *= 0x11;
                sp = row + (png_size_t)((row_info->width - 1) >> 1);
                dp = row + (png_size_t)row_info->width - 1;
                shift = (int)((1 - ((row_info->width + 1) & 1)) << 2);
                for (i = 0; i < row_info->width; i++) {
                    value = (*sp >> shift) & 0xf;
                    *dp = (png_byte)(value | (value << 4));
                    if (shift == 4) {
                        shift = 0;
                        sp--;
                    } else
                        shift = 4;

                    dp--;
                }
                break;
            }
            }
            row_info->bit_depth = 8;
            row_info->rowbytes = row_info->width;
            row_info->pixel_depth = 8;
        }

        if (trans_value != NULL) {
            if (row_info->bit_depth == 8) {
                sp = row + (png_size_t)row_info->width - 1;
                dp = row + (png_size_t)(row_info->width << 1) - 1;
                for (i = 0; i < row_info->width; i++) {
                    if (*sp == gray)
                        *dp-- = 0;
                    else
                        *dp-- = 0xff;
                    *dp-- = *sp--;
                }
            } else if (row_info->bit_depth == 16) {
                sp = row + row_info->rowbytes - 1;
                dp = row + (row_info->rowbytes << 1) - 1;
                for (i = 0; i < row_info->width; i++) {
                    if ((((png_uint_16)*(sp - 1) << 8) | (png_uint_16)*sp) == gray) {
                        *dp-- = 0;
                        *dp-- = 0;
                    } else {
                        *dp-- = 0xff;
                        *dp-- = 0xff;
                    }
                    *dp-- = *sp--;
                    *dp-- = *sp--;
                }
            }
            row_info->color_type = PNG_COLOR_TYPE_GRAY_ALPHA;
            row_info->channels = 2;
            row_info->pixel_depth = (png_byte)(row_info->bit_depth << 1);
            row_info->rowbytes = ((row_info->width * row_info->pixel_depth) >> 3);
        }
    } else if (row_info->color_type == PNG_COLOR_TYPE_RGB && trans_value) {
        if (row_info->bit_depth == 8) {
            sp = row + (png_size_t)row_info->rowbytes - 1;
            dp = row + (png_size_t)(row_info->width << 2) - 1;
            for (i = 0; i < row_info->width; i++) {
                if (*(sp - 2) == trans_value->red && *(sp - 1) == trans_value->green && *(sp) == trans_value->blue)
                    *dp-- = 0;
                else
                    *dp-- = 0xff;
                *dp-- = *sp--;
                *dp-- = *sp--;
                *dp-- = *sp--;
            }
        } else if (row_info->bit_depth == 16) {
            sp = row + row_info->rowbytes - 1;
            dp = row + (png_size_t)(row_info->width << 3) - 1;
            for (i = 0; i < row_info->width; i++) {
                if (((((png_uint_16)*(sp - 5) << 8) | (png_uint_16)*(sp - 4)) == trans_value->red) &&
                    ((((png_uint_16)*(sp - 3) << 8) | (png_uint_16)*(sp - 2)) == trans_value->green) &&
                    ((((png_uint_16)*(sp - 1) << 8) | (png_uint_16)*sp) == trans_value->blue)) {
                    *dp-- = 0;
                    *dp-- = 0;
                } else {
                    *dp-- = 0xff;
                    *dp-- = 0xff;
                }
                *dp-- = *sp--;
                *dp-- = *sp--;
                *dp-- = *sp--;
                *dp-- = *sp--;
                *dp-- = *sp--;
                *dp-- = *sp--;
            }
        }
        row_info->color_type = PNG_COLOR_TYPE_RGB_ALPHA;
        row_info->channels = 4;
        row_info->pixel_depth = (png_byte)(row_info->bit_depth << 2);
        row_info->rowbytes = ((row_info->width * row_info->pixel_depth) >> 3);
    }
}

/* the 5:5:5 index into palette_lookup (orig 0x43EF20) */
#define PNG_DITHER_RED_BITS 5
#define PNG_DITHER_GREEN_BITS 5
#define PNG_DITHER_BLUE_BITS 5

/* orig 0x43EF20: RGB or RGBA to the nearest palette index through palette_lookup, or a palette remapped through
 * dither_lookup */
void png_do_dither(png_row_infop row_info, png_bytep row, png_bytep palette_lookup, png_bytep dither_lookup)
{
    png_bytep sp, dp;
    png_uint_32 i;

    if (row_info->color_type == PNG_COLOR_TYPE_RGB && palette_lookup && row_info->bit_depth == 8) {
        int r, g, b, p;

        sp = row;
        dp = row;
        for (i = 0; i < row_info->width; i++) {
            r = *sp++;
            g = *sp++;
            b = *sp++;

            p = (((r >> (8 - PNG_DITHER_RED_BITS)) & ((1 << PNG_DITHER_RED_BITS) - 1))
                 << (PNG_DITHER_GREEN_BITS + PNG_DITHER_BLUE_BITS)) |
                (((g >> (8 - PNG_DITHER_GREEN_BITS)) & ((1 << PNG_DITHER_GREEN_BITS) - 1))
                 << (PNG_DITHER_BLUE_BITS)) |
                ((b >> (8 - PNG_DITHER_BLUE_BITS)) & ((1 << PNG_DITHER_BLUE_BITS) - 1));

            *dp++ = palette_lookup[p];
        }
        row_info->pixel_depth = row_info->bit_depth;
        row_info->color_type = PNG_COLOR_TYPE_PALETTE;
        row_info->channels = 1;
        row_info->rowbytes = ((row_info->width * row_info->pixel_depth + 7) >> 3);
    } else if (row_info->color_type == PNG_COLOR_TYPE_RGB_ALPHA && palette_lookup != NULL &&
               row_info->bit_depth == 8) {
        int r, g, b, p;

        sp = row;
        dp = row;
        for (i = 0; i < row_info->width; i++) {
            r = *sp++;
            g = *sp++;
            b = *sp++;
            sp++;

            p = (((r >> (8 - PNG_DITHER_RED_BITS)) & ((1 << PNG_DITHER_RED_BITS) - 1))
                 << (PNG_DITHER_GREEN_BITS + PNG_DITHER_BLUE_BITS)) |
                (((g >> (8 - PNG_DITHER_GREEN_BITS)) & ((1 << PNG_DITHER_GREEN_BITS) - 1))
                 << (PNG_DITHER_BLUE_BITS)) |
                ((b >> (8 - PNG_DITHER_BLUE_BITS)) & ((1 << PNG_DITHER_BLUE_BITS) - 1));

            *dp++ = palette_lookup[p];
        }
        row_info->pixel_depth = row_info->bit_depth;
        row_info->color_type = PNG_COLOR_TYPE_PALETTE;
        row_info->channels = 1;
        row_info->rowbytes = ((row_info->width * row_info->pixel_depth + 7) >> 3);
    } else if (row_info->color_type == PNG_COLOR_TYPE_PALETTE && dither_lookup && row_info->bit_depth == 8) {
        sp = row;
        for (i = 0; i < row_info->width; i++, sp++) {
            *sp = dither_lookup[*sp];
        }
    }
}

/* the 16-bit tables keep at most this many significant bits when stripping to 8 (orig 0x43F050) */
#define PNG_MAX_GAMMA_8 11

/* orig 0x43F050: the gamma tables: 8-bit ones of 256 entries, or for 16-bit samples num = 2^(8 - gamma_shift) tables
 * of 256 indexed by the low byte's top bits and the high byte; when stripping to 8 bits without a background, an
 * inverse table filled so the 8-bit results round right */
void png_build_gamma_table(png_structp png_ptr)
{
    if (png_ptr->bit_depth <= 8) {
        int i;
        double g;

        g = 1.0 / (png_ptr->gamma * png_ptr->screen_gamma);

        png_ptr->gamma_table = (png_bytep)png_malloc(png_ptr, (png_uint_32)256);

        for (i = 0; i < 256; i++) {
            png_ptr->gamma_table[i] = (png_byte)(pow((double)i / 255.0, g) * 255.0 + .5);
        }

        if (png_ptr->transformations & PNG_BACKGROUND) {
            g = 1.0 / (png_ptr->gamma);

            png_ptr->gamma_to_1 = (png_bytep)png_malloc(png_ptr, (png_uint_32)256);

            for (i = 0; i < 256; i++) {
                png_ptr->gamma_to_1[i] = (png_byte)(pow((double)i / 255.0, g) * 255.0 + .5);
            }

            g = 1.0 / (png_ptr->screen_gamma);

            png_ptr->gamma_from_1 = (png_bytep)png_malloc(png_ptr, (png_uint_32)256);

            for (i = 0; i < 256; i++) {
                png_ptr->gamma_from_1[i] = (png_byte)(pow((double)i / 255.0, g) * 255.0 + .5);
            }
        }
    } else {
        double g;
        int i, j, shift, num;
        int sig_bit;
        png_uint_32 ig;

        if (png_ptr->color_type & PNG_COLOR_MASK_COLOR) {
            sig_bit = (int)png_ptr->sig_bit.red;
            if ((int)png_ptr->sig_bit.green > sig_bit)
                sig_bit = png_ptr->sig_bit.green;
            if ((int)png_ptr->sig_bit.blue > sig_bit)
                sig_bit = png_ptr->sig_bit.blue;
        } else {
            sig_bit = (int)png_ptr->sig_bit.gray;
        }

        if (sig_bit > 0)
            shift = 16 - sig_bit;
        else
            shift = 0;

        if (png_ptr->transformations & PNG_16_TO_8) {
            if (shift < (16 - PNG_MAX_GAMMA_8))
                shift = (16 - PNG_MAX_GAMMA_8);
        }

        if (shift > 8)
            shift = 8;
        if (shift < 0)
            shift = 0;

        png_ptr->gamma_shift = (png_byte)shift;

        num = (1 << (8 - shift));

        g = 1.0 / (png_ptr->gamma * png_ptr->screen_gamma);

        png_ptr->gamma_16_table = (png_uint_16pp)png_malloc(png_ptr, num * sizeof(png_uint_16p));

        if ((png_ptr->transformations & PNG_16_TO_8) && !(png_ptr->transformations & PNG_BACKGROUND)) {
            double fin, fout;
            png_uint_32 last, max;

            for (i = 0; i < num; i++) {
                png_ptr->gamma_16_table[i] = (png_uint_16p)png_malloc(png_ptr, 256 * sizeof(png_uint_16));
            }

            g = 1.0 / g;
            last = 0;
            for (i = 0; i < 256; i++) {
                fout = ((double)i + 0.5) / 256.0;
                fin = pow(fout, g);
                max = (png_uint_32)(fin * (double)((png_uint_32)num << 8));
                while (last <= max) {
                    png_ptr->gamma_16_table[(int)(last & (0xff >> shift))][(int)(last >> (8 - shift))] =
                        (png_uint_16)((png_uint_16)i | ((png_uint_16)i << 8));
                    last++;
                }
            }
            while (last < ((png_uint_32)num << 8)) {
                png_ptr->gamma_16_table[(int)(last & (0xff >> shift))][(int)(last >> (8 - shift))] =
                    (png_uint_16)65535L;
                last++;
            }
        } else {
            for (i = 0; i < num; i++) {
                png_ptr->gamma_16_table[i] = (png_uint_16p)png_malloc(png_ptr, 256 * sizeof(png_uint_16));

                ig = (((png_uint_32)i * (png_uint_32)png_gamma_shift[shift]) >> 4);
                for (j = 0; j < 256; j++) {
                    png_ptr->gamma_16_table[i][j] =
                        (png_uint_16)(pow((double)(ig + ((png_uint_32)j << 8)) / 65535.0, g) * 65535.0 + .5);
                }
            }
        }

        if (png_ptr->transformations & PNG_BACKGROUND) {
            g = 1.0 / (png_ptr->gamma);

            png_ptr->gamma_16_to_1 = (png_uint_16pp)png_malloc(png_ptr, num * sizeof(png_uint_16p));

            for (i = 0; i < num; i++) {
                png_ptr->gamma_16_to_1[i] = (png_uint_16p)png_malloc(png_ptr, 256 * sizeof(png_uint_16));

                ig = (((png_uint_32)i * (png_uint_32)png_gamma_shift[shift]) >> 4);
                for (j = 0; j < 256; j++) {
                    png_ptr->gamma_16_to_1[i][j] =
                        (png_uint_16)(pow((double)(ig + ((png_uint_32)j << 8)) / 65535.0, g) * 65535.0 + .5);
                }
            }
            g = 1.0 / (png_ptr->screen_gamma);

            png_ptr->gamma_16_from_1 = (png_uint_16pp)png_malloc(png_ptr, num * sizeof(png_uint_16p));

            for (i = 0; i < num; i++) {
                png_ptr->gamma_16_from_1[i] = (png_uint_16p)png_malloc(png_ptr, 256 * sizeof(png_uint_16));

                ig = (((png_uint_32)i * (png_uint_32)png_gamma_shift[shift]) >> 4);
                for (j = 0; j < 256; j++) {
                    png_ptr->gamma_16_from_1[i][j] =
                        (png_uint_16)(pow((double)(ig + ((png_uint_32)j << 8)) / 65535.0, g) * 65535.0 + .5);
                }
            }
        }
    }
}
