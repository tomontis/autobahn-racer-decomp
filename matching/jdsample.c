/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's upsampling (jdsample; orig 0x44DC20-0x44E3BF): each
 * component's method by its sampling factors (full size, not needed, 2h1v and 2h2v by replication or triangle
 * interpolation, other integral factors by replication), then colour conversion of the upsampled rows. Visual C++
 * 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its
 * comments follow the library's own (NOTICES.md); the structures are matching/jpegint.h. */
#include "jpegint.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/jpegint.h
 * declares. h2v1_fancy_upsample matches in windows 16 counts wide every 32 (137-152, 169-184, ... 329-344), so the
 * file carries 336, the middle of the window nearest the IDCT files' counts. Never defined or used. */
extern int jdsample_decl_1, jdsample_decl_2, jdsample_decl_3, jdsample_decl_4, jdsample_decl_5, jdsample_decl_6,
    jdsample_decl_7, jdsample_decl_8, jdsample_decl_9, jdsample_decl_10, jdsample_decl_11, jdsample_decl_12,
    jdsample_decl_13, jdsample_decl_14, jdsample_decl_15, jdsample_decl_16, jdsample_decl_17, jdsample_decl_18,
    jdsample_decl_19, jdsample_decl_20, jdsample_decl_21, jdsample_decl_22, jdsample_decl_23, jdsample_decl_24,
    jdsample_decl_25, jdsample_decl_26, jdsample_decl_27, jdsample_decl_28, jdsample_decl_29, jdsample_decl_30,
    jdsample_decl_31, jdsample_decl_32, jdsample_decl_33, jdsample_decl_34, jdsample_decl_35, jdsample_decl_36,
    jdsample_decl_37, jdsample_decl_38, jdsample_decl_39, jdsample_decl_40, jdsample_decl_41, jdsample_decl_42,
    jdsample_decl_43, jdsample_decl_44, jdsample_decl_45, jdsample_decl_46, jdsample_decl_47, jdsample_decl_48,
    jdsample_decl_49, jdsample_decl_50, jdsample_decl_51, jdsample_decl_52, jdsample_decl_53, jdsample_decl_54,
    jdsample_decl_55, jdsample_decl_56, jdsample_decl_57, jdsample_decl_58, jdsample_decl_59, jdsample_decl_60,
    jdsample_decl_61, jdsample_decl_62, jdsample_decl_63, jdsample_decl_64, jdsample_decl_65, jdsample_decl_66,
    jdsample_decl_67, jdsample_decl_68, jdsample_decl_69, jdsample_decl_70, jdsample_decl_71, jdsample_decl_72,
    jdsample_decl_73, jdsample_decl_74, jdsample_decl_75, jdsample_decl_76, jdsample_decl_77, jdsample_decl_78,
    jdsample_decl_79, jdsample_decl_80, jdsample_decl_81, jdsample_decl_82, jdsample_decl_83, jdsample_decl_84,
    jdsample_decl_85, jdsample_decl_86, jdsample_decl_87, jdsample_decl_88, jdsample_decl_89, jdsample_decl_90,
    jdsample_decl_91, jdsample_decl_92, jdsample_decl_93, jdsample_decl_94, jdsample_decl_95, jdsample_decl_96,
    jdsample_decl_97, jdsample_decl_98, jdsample_decl_99, jdsample_decl_100, jdsample_decl_101, jdsample_decl_102,
    jdsample_decl_103, jdsample_decl_104, jdsample_decl_105, jdsample_decl_106, jdsample_decl_107, jdsample_decl_108,
    jdsample_decl_109, jdsample_decl_110, jdsample_decl_111, jdsample_decl_112, jdsample_decl_113, jdsample_decl_114,
    jdsample_decl_115, jdsample_decl_116, jdsample_decl_117, jdsample_decl_118, jdsample_decl_119, jdsample_decl_120,
    jdsample_decl_121, jdsample_decl_122, jdsample_decl_123, jdsample_decl_124, jdsample_decl_125, jdsample_decl_126,
    jdsample_decl_127, jdsample_decl_128, jdsample_decl_129, jdsample_decl_130, jdsample_decl_131, jdsample_decl_132,
    jdsample_decl_133, jdsample_decl_134, jdsample_decl_135, jdsample_decl_136, jdsample_decl_137, jdsample_decl_138,
    jdsample_decl_139, jdsample_decl_140, jdsample_decl_141, jdsample_decl_142, jdsample_decl_143, jdsample_decl_144,
    jdsample_decl_145, jdsample_decl_146, jdsample_decl_147, jdsample_decl_148, jdsample_decl_149, jdsample_decl_150,
    jdsample_decl_151, jdsample_decl_152, jdsample_decl_153, jdsample_decl_154, jdsample_decl_155, jdsample_decl_156,
    jdsample_decl_157, jdsample_decl_158, jdsample_decl_159, jdsample_decl_160, jdsample_decl_161, jdsample_decl_162,
    jdsample_decl_163, jdsample_decl_164, jdsample_decl_165, jdsample_decl_166, jdsample_decl_167, jdsample_decl_168,
    jdsample_decl_169, jdsample_decl_170, jdsample_decl_171, jdsample_decl_172, jdsample_decl_173, jdsample_decl_174,
    jdsample_decl_175, jdsample_decl_176, jdsample_decl_177, jdsample_decl_178, jdsample_decl_179, jdsample_decl_180,
    jdsample_decl_181, jdsample_decl_182, jdsample_decl_183, jdsample_decl_184, jdsample_decl_185, jdsample_decl_186,
    jdsample_decl_187, jdsample_decl_188, jdsample_decl_189, jdsample_decl_190, jdsample_decl_191, jdsample_decl_192,
    jdsample_decl_193, jdsample_decl_194, jdsample_decl_195, jdsample_decl_196, jdsample_decl_197, jdsample_decl_198,
    jdsample_decl_199, jdsample_decl_200, jdsample_decl_201, jdsample_decl_202, jdsample_decl_203, jdsample_decl_204,
    jdsample_decl_205, jdsample_decl_206, jdsample_decl_207, jdsample_decl_208, jdsample_decl_209, jdsample_decl_210,
    jdsample_decl_211, jdsample_decl_212, jdsample_decl_213, jdsample_decl_214, jdsample_decl_215, jdsample_decl_216,
    jdsample_decl_217, jdsample_decl_218, jdsample_decl_219, jdsample_decl_220, jdsample_decl_221, jdsample_decl_222,
    jdsample_decl_223, jdsample_decl_224, jdsample_decl_225, jdsample_decl_226, jdsample_decl_227, jdsample_decl_228,
    jdsample_decl_229, jdsample_decl_230, jdsample_decl_231, jdsample_decl_232, jdsample_decl_233, jdsample_decl_234,
    jdsample_decl_235, jdsample_decl_236, jdsample_decl_237, jdsample_decl_238, jdsample_decl_239, jdsample_decl_240,
    jdsample_decl_241, jdsample_decl_242, jdsample_decl_243, jdsample_decl_244, jdsample_decl_245, jdsample_decl_246,
    jdsample_decl_247, jdsample_decl_248, jdsample_decl_249, jdsample_decl_250, jdsample_decl_251, jdsample_decl_252,
    jdsample_decl_253, jdsample_decl_254, jdsample_decl_255, jdsample_decl_256, jdsample_decl_257, jdsample_decl_258,
    jdsample_decl_259, jdsample_decl_260, jdsample_decl_261, jdsample_decl_262, jdsample_decl_263, jdsample_decl_264,
    jdsample_decl_265, jdsample_decl_266, jdsample_decl_267, jdsample_decl_268, jdsample_decl_269, jdsample_decl_270,
    jdsample_decl_271, jdsample_decl_272, jdsample_decl_273, jdsample_decl_274, jdsample_decl_275, jdsample_decl_276,
    jdsample_decl_277, jdsample_decl_278, jdsample_decl_279, jdsample_decl_280, jdsample_decl_281, jdsample_decl_282,
    jdsample_decl_283, jdsample_decl_284, jdsample_decl_285, jdsample_decl_286, jdsample_decl_287, jdsample_decl_288,
    jdsample_decl_289, jdsample_decl_290, jdsample_decl_291, jdsample_decl_292, jdsample_decl_293, jdsample_decl_294,
    jdsample_decl_295, jdsample_decl_296, jdsample_decl_297, jdsample_decl_298, jdsample_decl_299, jdsample_decl_300,
    jdsample_decl_301, jdsample_decl_302, jdsample_decl_303, jdsample_decl_304, jdsample_decl_305, jdsample_decl_306,
    jdsample_decl_307, jdsample_decl_308, jdsample_decl_309, jdsample_decl_310, jdsample_decl_311, jdsample_decl_312,
    jdsample_decl_313, jdsample_decl_314, jdsample_decl_315, jdsample_decl_316, jdsample_decl_317, jdsample_decl_318,
    jdsample_decl_319, jdsample_decl_320, jdsample_decl_321, jdsample_decl_322, jdsample_decl_323, jdsample_decl_324,
    jdsample_decl_325, jdsample_decl_326, jdsample_decl_327, jdsample_decl_328, jdsample_decl_329, jdsample_decl_330,
    jdsample_decl_331, jdsample_decl_332, jdsample_decl_333, jdsample_decl_334, jdsample_decl_335, jdsample_decl_336;

typedef my_upsampler *my_upsample_ptr;

/* orig 0x44DE40: the row buffer empty, all output rows to go */
static void start_pass_upsample(j_decompress_ptr cinfo)
{
    my_upsample_ptr upsample = (my_upsample_ptr)cinfo->upsample;

    upsample->next_row_out = cinfo->max_v_samp_factor;
    upsample->rows_to_go = cinfo->output_height;
}

/* orig 0x44DE60: one row group per component upsampled when the buffer is empty, then as many rows colour-converted
 * as fit */
static void sep_upsample(j_decompress_ptr cinfo, JSAMPIMAGE input_buf, JDIMENSION *in_row_group_ctr,
                         JDIMENSION in_row_groups_avail, JSAMPARRAY output_buf, JDIMENSION *out_row_ctr,
                         JDIMENSION out_rows_avail)
{
    my_upsample_ptr upsample = (my_upsample_ptr)cinfo->upsample;
    int ci;
    jpeg_component_info *compptr;
    JDIMENSION num_rows;

    if (upsample->next_row_out >= cinfo->max_v_samp_factor) {
        for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
            (*upsample->methods[ci])(cinfo, compptr,
                                     input_buf[ci] + (*in_row_group_ctr * upsample->rowgroup_height[ci]),
                                     upsample->color_buf + ci);
        }
        upsample->next_row_out = 0;
    }
    num_rows = (JDIMENSION)(cinfo->max_v_samp_factor - upsample->next_row_out);
    if (num_rows > upsample->rows_to_go)
        num_rows = upsample->rows_to_go;
    out_rows_avail -= *out_row_ctr;
    if (num_rows > out_rows_avail)
        num_rows = out_rows_avail;
    (*cinfo->cconvert->color_convert)(cinfo, upsample->color_buf, (JDIMENSION)upsample->next_row_out,
                                      output_buf + *out_row_ctr, (int)num_rows);
    *out_row_ctr += num_rows;
    upsample->rows_to_go -= num_rows;
    upsample->next_row_out += num_rows;
    if (upsample->next_row_out >= cinfo->max_v_samp_factor)
        (*in_row_group_ctr)++;
}

/* orig 0x44DF60: a full-size component: the input rows used as they are */
static void fullsize_upsample(j_decompress_ptr cinfo, jpeg_component_info *compptr, JSAMPARRAY input_data,
                              JSAMPARRAY *output_data_ptr)
{
    *output_data_ptr = input_data;
}

/* orig 0x44DF70: a component the colour converter doesn't need */
static void noop_upsample(j_decompress_ptr cinfo, jpeg_component_info *compptr, JSAMPARRAY input_data,
                          JSAMPARRAY *output_data_ptr)
{
    *output_data_ptr = NULL;
}

/* orig 0x44DF80: integral factors by replication: each sample h_expand times, each row v_expand times */
static void int_upsample(j_decompress_ptr cinfo, jpeg_component_info *compptr, JSAMPARRAY input_data,
                         JSAMPARRAY *output_data_ptr)
{
    my_upsample_ptr upsample = (my_upsample_ptr)cinfo->upsample;
    JSAMPARRAY output_data = *output_data_ptr;
    JSAMPROW inptr, outptr;
    JSAMPLE invalue;
    int h;
    JSAMPROW outend;
    int h_expand, v_expand;
    int inrow, outrow;

    h_expand = upsample->h_expand[compptr->component_index];
    v_expand = upsample->v_expand[compptr->component_index];
    inrow = outrow = 0;
    while (outrow < cinfo->max_v_samp_factor) {
        inptr = input_data[inrow];
        outptr = output_data[outrow];
        outend = outptr + cinfo->output_width;
        while (outptr < outend) {
            invalue = *inptr++;
            for (h = h_expand; h > 0; h--)
                *outptr++ = invalue;
        }
        if (v_expand > 1)
            jcopy_sample_rows(output_data, outrow, output_data, outrow + 1, v_expand - 1, cinfo->output_width);
        inrow++;
        outrow += v_expand;
    }
}

/* orig 0x44E0A0: 2h1v by replication (one byte past an odd width, as in the original) */
static void h2v1_upsample(j_decompress_ptr cinfo, jpeg_component_info *compptr, JSAMPARRAY input_data,
                          JSAMPARRAY *output_data_ptr)
{
    JSAMPARRAY output_data = *output_data_ptr;
    JSAMPROW inptr, outptr;
    JSAMPLE invalue;
    JSAMPROW outend;
    int inrow;

    for (inrow = 0; inrow < cinfo->max_v_samp_factor; inrow++) {
        inptr = input_data[inrow];
        outptr = output_data[inrow];
        outend = outptr + cinfo->output_width;
        while (outptr < outend) {
            invalue = *inptr++;
            *outptr++ = invalue;
            *outptr++ = invalue;
        }
    }
}

/* orig 0x44E100: 2h2v by replication */
static void h2v2_upsample(j_decompress_ptr cinfo, jpeg_component_info *compptr, JSAMPARRAY input_data,
                          JSAMPARRAY *output_data_ptr)
{
    JSAMPARRAY output_data = *output_data_ptr;
    JSAMPROW inptr, outptr;
    JSAMPLE invalue;
    JSAMPROW outend;
    int inrow, outrow;

    inrow = outrow = 0;
    while (outrow < cinfo->max_v_samp_factor) {
        inptr = input_data[inrow];
        outptr = output_data[outrow];
        outend = outptr + cinfo->output_width;
        while (outptr < outend) {
            invalue = *inptr++;
            *outptr++ = invalue;
            *outptr++ = invalue;
        }
        jcopy_sample_rows(output_data, outrow, output_data, outrow + 1, 1, cinfo->output_width);
        inrow++;
        outrow += 2;
    }
}

/* orig 0x44E190: 2h1v triangle interpolation (3/4 of the nearer sample, 1/4 of the further, the rounding
 * alternating); downsampled_width over 2 */
static void h2v1_fancy_upsample(j_decompress_ptr cinfo, jpeg_component_info *compptr, JSAMPARRAY input_data,
                                JSAMPARRAY *output_data_ptr)
{
    JSAMPARRAY output_data = *output_data_ptr;
    JSAMPROW inptr, outptr;
    int invalue;
    JDIMENSION colctr;
    int inrow;

    for (inrow = 0; inrow < cinfo->max_v_samp_factor; inrow++) {
        inptr = input_data[inrow];
        outptr = output_data[inrow];
        invalue = *inptr++;
        *outptr++ = (JSAMPLE)invalue;
        *outptr++ = (JSAMPLE)((invalue * 3 + inptr[0] + 2) >> 2);
        for (colctr = compptr->downsampled_width - 2; colctr > 0; colctr--) {
            invalue = (*inptr++) * 3;
            *outptr++ = (JSAMPLE)((invalue + inptr[-2] + 1) >> 2);
            *outptr++ = (JSAMPLE)((invalue + inptr[0] + 2) >> 2);
        }
        invalue = *inptr;
        *outptr++ = (JSAMPLE)((invalue * 3 + inptr[-1] + 1) >> 2);
        *outptr++ = (JSAMPLE)invalue;
    }
}

/* orig 0x44E260: 2h2v triangle interpolation over the rows above and below (context rows) */
static void h2v2_fancy_upsample(j_decompress_ptr cinfo, jpeg_component_info *compptr, JSAMPARRAY input_data,
                                JSAMPARRAY *output_data_ptr)
{
    JSAMPARRAY output_data = *output_data_ptr;
    JSAMPROW inptr0, inptr1, outptr;
    long thiscolsum, lastcolsum, nextcolsum;
    JDIMENSION colctr;
    int inrow, outrow, v;

    inrow = outrow = 0;
    while (outrow < cinfo->max_v_samp_factor) {
        for (v = 0; v < 2; v++) {
            inptr0 = input_data[inrow];
            if (v == 0)
                inptr1 = input_data[inrow - 1];
            else
                inptr1 = input_data[inrow + 1];
            outptr = output_data[outrow++];
            thiscolsum = (*inptr0++) * 3 + (*inptr1++);
            nextcolsum = (*inptr0++) * 3 + (*inptr1++);
            *outptr++ = (JSAMPLE)((thiscolsum * 4 + 8) >> 4);
            *outptr++ = (JSAMPLE)((thiscolsum * 3 + nextcolsum + 7) >> 4);
            lastcolsum = thiscolsum;
            thiscolsum = nextcolsum;
            for (colctr = compptr->downsampled_width - 2; colctr > 0; colctr--) {
                nextcolsum = (*inptr0++) * 3 + (*inptr1++);
                *outptr++ = (JSAMPLE)((thiscolsum * 3 + lastcolsum + 8) >> 4);
                *outptr++ = (JSAMPLE)((thiscolsum * 3 + nextcolsum + 7) >> 4);
                lastcolsum = thiscolsum;
                thiscolsum = nextcolsum;
            }
            *outptr++ = (JSAMPLE)((thiscolsum * 3 + lastcolsum + 8) >> 4);
            *outptr++ = (JSAMPLE)((thiscolsum * 4 + 7) >> 4);
        }
        inrow++;
    }
}

/* orig 0x44DC20: the upsampler (pool 1) and each component's method and row buffer; error 23 (CCIR601 sampling)
 * and 37 (fractional sampling) for what isn't implemented */
void jinit_upsampler(j_decompress_ptr cinfo)
{
    my_upsample_ptr upsample;
    int ci;
    jpeg_component_info *compptr;
    boolean need_buffer, do_fancy;
    int h_in_group, v_in_group, h_out_group, v_out_group;

    upsample = (my_upsample_ptr)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE, sizeof(my_upsampler));
    cinfo->upsample = (struct jpeg_upsampler *)upsample;
    upsample->pub.start_pass = start_pass_upsample;
    upsample->pub.upsample = sep_upsample;
    upsample->pub.need_context_rows = 0;
    if (cinfo->CCIR601_sampling)
        ERREXIT(cinfo, JERR_CCIR601_NOTIMPL);
    do_fancy = cinfo->do_fancy_upsampling && cinfo->min_DCT_scaled_size > 1;
    for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
        h_in_group = (compptr->h_samp_factor * compptr->DCT_scaled_size) / cinfo->min_DCT_scaled_size;
        v_in_group = (compptr->v_samp_factor * compptr->DCT_scaled_size) / cinfo->min_DCT_scaled_size;
        h_out_group = cinfo->max_h_samp_factor;
        v_out_group = cinfo->max_v_samp_factor;
        upsample->rowgroup_height[ci] = v_in_group;
        need_buffer = 1;
        if (!compptr->component_needed) {
            upsample->methods[ci] = noop_upsample;
            need_buffer = 0;
        } else if (h_in_group == h_out_group && v_in_group == v_out_group) {
            upsample->methods[ci] = fullsize_upsample;
            need_buffer = 0;
        } else if (h_in_group * 2 == h_out_group && v_in_group == v_out_group) {
            if (do_fancy && compptr->downsampled_width > 2)
                upsample->methods[ci] = h2v1_fancy_upsample;
            else
                upsample->methods[ci] = h2v1_upsample;
        } else if (h_in_group * 2 == h_out_group && v_in_group * 2 == v_out_group) {
            if (do_fancy && compptr->downsampled_width > 2) {
                upsample->methods[ci] = h2v2_fancy_upsample;
                upsample->pub.need_context_rows = 1;
            } else
                upsample->methods[ci] = h2v2_upsample;
        } else if ((h_out_group % h_in_group) == 0 && (v_out_group % v_in_group) == 0) {
            upsample->methods[ci] = int_upsample;
            upsample->h_expand[ci] = (uint8_t)(h_out_group / h_in_group);
            upsample->v_expand[ci] = (uint8_t)(v_out_group / v_in_group);
        } else
            ERREXIT(cinfo, JERR_FRACT_SAMPLE_NOTIMPL);
        if (need_buffer) {
            upsample->color_buf[ci] = (*cinfo->mem->alloc_sarray)(
                (j_common_ptr)cinfo, JPOOL_IMAGE,
                (JDIMENSION)jround_up((long)cinfo->output_width, (long)cinfo->max_h_samp_factor),
                (JDIMENSION)cinfo->max_v_samp_factor);
        }
    }
}
