/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's fast integer inverse DCT (jidctfst; orig 0x455670-0x455B1F):
 * the AA&N scaled IDCT in 8-bit fixed point on multipliers prescaled by the DCT manager, products descaled by plain
 * shifts (no rounding), columns into a work array, then rows into the output; all-zero AC columns and rows take a
 * shortcut. Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names,
 * structure and many of its comments follow the library's own (NOTICES.md); the structures are matching/jpegint.h
 * and matching/jdct.h. */
#include "jpegint.h"
#include "jdct.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/jpegint.h and
 * jdct.h declare. jpeg_idct_ifast matches with 334 to 337, so the file carries 335. Never defined or used. */
extern int jidctfst_decl_1, jidctfst_decl_2, jidctfst_decl_3, jidctfst_decl_4, jidctfst_decl_5, jidctfst_decl_6,
    jidctfst_decl_7, jidctfst_decl_8, jidctfst_decl_9, jidctfst_decl_10, jidctfst_decl_11, jidctfst_decl_12,
    jidctfst_decl_13, jidctfst_decl_14, jidctfst_decl_15, jidctfst_decl_16, jidctfst_decl_17, jidctfst_decl_18,
    jidctfst_decl_19, jidctfst_decl_20, jidctfst_decl_21, jidctfst_decl_22, jidctfst_decl_23, jidctfst_decl_24,
    jidctfst_decl_25, jidctfst_decl_26, jidctfst_decl_27, jidctfst_decl_28, jidctfst_decl_29, jidctfst_decl_30,
    jidctfst_decl_31, jidctfst_decl_32, jidctfst_decl_33, jidctfst_decl_34, jidctfst_decl_35, jidctfst_decl_36,
    jidctfst_decl_37, jidctfst_decl_38, jidctfst_decl_39, jidctfst_decl_40, jidctfst_decl_41, jidctfst_decl_42,
    jidctfst_decl_43, jidctfst_decl_44, jidctfst_decl_45, jidctfst_decl_46, jidctfst_decl_47, jidctfst_decl_48,
    jidctfst_decl_49, jidctfst_decl_50, jidctfst_decl_51, jidctfst_decl_52, jidctfst_decl_53, jidctfst_decl_54,
    jidctfst_decl_55, jidctfst_decl_56, jidctfst_decl_57, jidctfst_decl_58, jidctfst_decl_59, jidctfst_decl_60,
    jidctfst_decl_61, jidctfst_decl_62, jidctfst_decl_63, jidctfst_decl_64, jidctfst_decl_65, jidctfst_decl_66,
    jidctfst_decl_67, jidctfst_decl_68, jidctfst_decl_69, jidctfst_decl_70, jidctfst_decl_71, jidctfst_decl_72,
    jidctfst_decl_73, jidctfst_decl_74, jidctfst_decl_75, jidctfst_decl_76, jidctfst_decl_77, jidctfst_decl_78,
    jidctfst_decl_79, jidctfst_decl_80, jidctfst_decl_81, jidctfst_decl_82, jidctfst_decl_83, jidctfst_decl_84,
    jidctfst_decl_85, jidctfst_decl_86, jidctfst_decl_87, jidctfst_decl_88, jidctfst_decl_89, jidctfst_decl_90,
    jidctfst_decl_91, jidctfst_decl_92, jidctfst_decl_93, jidctfst_decl_94, jidctfst_decl_95, jidctfst_decl_96,
    jidctfst_decl_97, jidctfst_decl_98, jidctfst_decl_99, jidctfst_decl_100, jidctfst_decl_101, jidctfst_decl_102,
    jidctfst_decl_103, jidctfst_decl_104, jidctfst_decl_105, jidctfst_decl_106, jidctfst_decl_107, jidctfst_decl_108,
    jidctfst_decl_109, jidctfst_decl_110, jidctfst_decl_111, jidctfst_decl_112, jidctfst_decl_113, jidctfst_decl_114,
    jidctfst_decl_115, jidctfst_decl_116, jidctfst_decl_117, jidctfst_decl_118, jidctfst_decl_119, jidctfst_decl_120,
    jidctfst_decl_121, jidctfst_decl_122, jidctfst_decl_123, jidctfst_decl_124, jidctfst_decl_125, jidctfst_decl_126,
    jidctfst_decl_127, jidctfst_decl_128, jidctfst_decl_129, jidctfst_decl_130, jidctfst_decl_131, jidctfst_decl_132,
    jidctfst_decl_133, jidctfst_decl_134, jidctfst_decl_135, jidctfst_decl_136, jidctfst_decl_137, jidctfst_decl_138,
    jidctfst_decl_139, jidctfst_decl_140, jidctfst_decl_141, jidctfst_decl_142, jidctfst_decl_143, jidctfst_decl_144,
    jidctfst_decl_145, jidctfst_decl_146, jidctfst_decl_147, jidctfst_decl_148, jidctfst_decl_149, jidctfst_decl_150,
    jidctfst_decl_151, jidctfst_decl_152, jidctfst_decl_153, jidctfst_decl_154, jidctfst_decl_155, jidctfst_decl_156,
    jidctfst_decl_157, jidctfst_decl_158, jidctfst_decl_159, jidctfst_decl_160, jidctfst_decl_161, jidctfst_decl_162,
    jidctfst_decl_163, jidctfst_decl_164, jidctfst_decl_165, jidctfst_decl_166, jidctfst_decl_167, jidctfst_decl_168,
    jidctfst_decl_169, jidctfst_decl_170, jidctfst_decl_171, jidctfst_decl_172, jidctfst_decl_173, jidctfst_decl_174,
    jidctfst_decl_175, jidctfst_decl_176, jidctfst_decl_177, jidctfst_decl_178, jidctfst_decl_179, jidctfst_decl_180,
    jidctfst_decl_181, jidctfst_decl_182, jidctfst_decl_183, jidctfst_decl_184, jidctfst_decl_185, jidctfst_decl_186,
    jidctfst_decl_187, jidctfst_decl_188, jidctfst_decl_189, jidctfst_decl_190, jidctfst_decl_191, jidctfst_decl_192,
    jidctfst_decl_193, jidctfst_decl_194, jidctfst_decl_195, jidctfst_decl_196, jidctfst_decl_197, jidctfst_decl_198,
    jidctfst_decl_199, jidctfst_decl_200, jidctfst_decl_201, jidctfst_decl_202, jidctfst_decl_203, jidctfst_decl_204,
    jidctfst_decl_205, jidctfst_decl_206, jidctfst_decl_207, jidctfst_decl_208, jidctfst_decl_209, jidctfst_decl_210,
    jidctfst_decl_211, jidctfst_decl_212, jidctfst_decl_213, jidctfst_decl_214, jidctfst_decl_215, jidctfst_decl_216,
    jidctfst_decl_217, jidctfst_decl_218, jidctfst_decl_219, jidctfst_decl_220, jidctfst_decl_221, jidctfst_decl_222,
    jidctfst_decl_223, jidctfst_decl_224, jidctfst_decl_225, jidctfst_decl_226, jidctfst_decl_227, jidctfst_decl_228,
    jidctfst_decl_229, jidctfst_decl_230, jidctfst_decl_231, jidctfst_decl_232, jidctfst_decl_233, jidctfst_decl_234,
    jidctfst_decl_235, jidctfst_decl_236, jidctfst_decl_237, jidctfst_decl_238, jidctfst_decl_239, jidctfst_decl_240,
    jidctfst_decl_241, jidctfst_decl_242, jidctfst_decl_243, jidctfst_decl_244, jidctfst_decl_245, jidctfst_decl_246,
    jidctfst_decl_247, jidctfst_decl_248, jidctfst_decl_249, jidctfst_decl_250, jidctfst_decl_251, jidctfst_decl_252,
    jidctfst_decl_253, jidctfst_decl_254, jidctfst_decl_255, jidctfst_decl_256, jidctfst_decl_257, jidctfst_decl_258,
    jidctfst_decl_259, jidctfst_decl_260, jidctfst_decl_261, jidctfst_decl_262, jidctfst_decl_263, jidctfst_decl_264,
    jidctfst_decl_265, jidctfst_decl_266, jidctfst_decl_267, jidctfst_decl_268, jidctfst_decl_269, jidctfst_decl_270,
    jidctfst_decl_271, jidctfst_decl_272, jidctfst_decl_273, jidctfst_decl_274, jidctfst_decl_275, jidctfst_decl_276,
    jidctfst_decl_277, jidctfst_decl_278, jidctfst_decl_279, jidctfst_decl_280, jidctfst_decl_281, jidctfst_decl_282,
    jidctfst_decl_283, jidctfst_decl_284, jidctfst_decl_285, jidctfst_decl_286, jidctfst_decl_287, jidctfst_decl_288,
    jidctfst_decl_289, jidctfst_decl_290, jidctfst_decl_291, jidctfst_decl_292, jidctfst_decl_293, jidctfst_decl_294,
    jidctfst_decl_295, jidctfst_decl_296, jidctfst_decl_297, jidctfst_decl_298, jidctfst_decl_299, jidctfst_decl_300,
    jidctfst_decl_301, jidctfst_decl_302, jidctfst_decl_303, jidctfst_decl_304, jidctfst_decl_305, jidctfst_decl_306,
    jidctfst_decl_307, jidctfst_decl_308, jidctfst_decl_309, jidctfst_decl_310, jidctfst_decl_311, jidctfst_decl_312,
    jidctfst_decl_313, jidctfst_decl_314, jidctfst_decl_315, jidctfst_decl_316, jidctfst_decl_317, jidctfst_decl_318,
    jidctfst_decl_319, jidctfst_decl_320, jidctfst_decl_321, jidctfst_decl_322, jidctfst_decl_323, jidctfst_decl_324,
    jidctfst_decl_325, jidctfst_decl_326, jidctfst_decl_327, jidctfst_decl_328, jidctfst_decl_329, jidctfst_decl_330,
    jidctfst_decl_331, jidctfst_decl_332, jidctfst_decl_333, jidctfst_decl_334, jidctfst_decl_335;

#define CONST_BITS 8
#define PASS1_BITS 2

/* the constants scaled by 2^8 */
#define FIX_1_082392200 ((long)277)
#define FIX_1_414213562 ((long)362)
#define FIX_1_847759065 ((long)473)
#define FIX_2_613125930 ((long)669)

/* descaling without rounding */
#undef DESCALE
#define DESCALE(x, n) ((x) >> (n))

#define MULTIPLY(var, const) ((DCTELEM)DESCALE((var) * (const), CONST_BITS))
#define DEQUANTIZE(coef, quantval) (((IFAST_MULT_TYPE)(coef)) * (quantval))
#define IDESCALE(x, n) ((int)((x) >> (n)))

/* orig 0x455670 */
void jpeg_idct_ifast(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                     JDIMENSION output_col)
{
    DCTELEM tmp0, tmp1, tmp2, tmp3, tmp4, tmp5, tmp6, tmp7;
    DCTELEM tmp10, tmp11, tmp12, tmp13;
    DCTELEM z5, z10, z11, z12, z13;
    JCOEFPTR inptr;
    IFAST_MULT_TYPE *quantptr;
    int *wsptr;
    JSAMPROW outptr;
    JSAMPLE *range_limit = IDCT_range_limit(cinfo);
    int ctr;
    int workspace[DCTSIZE2];

    /* pass 1: columns from the input into the work array */
    inptr = coef_block;
    quantptr = (IFAST_MULT_TYPE *)compptr->dct_table;
    wsptr = workspace;
    for (ctr = DCTSIZE; ctr > 0; ctr--) {
        if ((inptr[DCTSIZE * 1] | inptr[DCTSIZE * 2] | inptr[DCTSIZE * 3] | inptr[DCTSIZE * 4] | inptr[DCTSIZE * 5] |
             inptr[DCTSIZE * 6] | inptr[DCTSIZE * 7]) == 0) {
            int dcval = (int)DEQUANTIZE(inptr[DCTSIZE * 0], quantptr[DCTSIZE * 0]);

            wsptr[DCTSIZE * 0] = dcval;
            wsptr[DCTSIZE * 1] = dcval;
            wsptr[DCTSIZE * 2] = dcval;
            wsptr[DCTSIZE * 3] = dcval;
            wsptr[DCTSIZE * 4] = dcval;
            wsptr[DCTSIZE * 5] = dcval;
            wsptr[DCTSIZE * 6] = dcval;
            wsptr[DCTSIZE * 7] = dcval;
            inptr++;
            quantptr++;
            wsptr++;
            continue;
        }

        /* even part */
        tmp0 = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr[DCTSIZE * 0]);
        tmp1 = DEQUANTIZE(inptr[DCTSIZE * 2], quantptr[DCTSIZE * 2]);
        tmp2 = DEQUANTIZE(inptr[DCTSIZE * 4], quantptr[DCTSIZE * 4]);
        tmp3 = DEQUANTIZE(inptr[DCTSIZE * 6], quantptr[DCTSIZE * 6]);
        tmp10 = tmp0 + tmp2;
        tmp11 = tmp0 - tmp2;
        tmp13 = tmp1 + tmp3;
        tmp12 = MULTIPLY(tmp1 - tmp3, FIX_1_414213562) - tmp13;
        tmp0 = tmp10 + tmp13;
        tmp3 = tmp10 - tmp13;
        tmp1 = tmp11 + tmp12;
        tmp2 = tmp11 - tmp12;

        /* odd part */
        tmp4 = DEQUANTIZE(inptr[DCTSIZE * 1], quantptr[DCTSIZE * 1]);
        tmp5 = DEQUANTIZE(inptr[DCTSIZE * 3], quantptr[DCTSIZE * 3]);
        tmp6 = DEQUANTIZE(inptr[DCTSIZE * 5], quantptr[DCTSIZE * 5]);
        tmp7 = DEQUANTIZE(inptr[DCTSIZE * 7], quantptr[DCTSIZE * 7]);
        z13 = tmp6 + tmp5;
        z10 = tmp6 - tmp5;
        z11 = tmp4 + tmp7;
        z12 = tmp4 - tmp7;
        tmp7 = z11 + z13;
        tmp11 = MULTIPLY(z11 - z13, FIX_1_414213562);
        z5 = MULTIPLY(z10 + z12, FIX_1_847759065);
        tmp10 = MULTIPLY(z12, FIX_1_082392200) - z5;
        tmp12 = MULTIPLY(z10, -FIX_2_613125930) + z5;
        tmp6 = tmp12 - tmp7;
        tmp5 = tmp11 - tmp6;
        tmp4 = tmp10 + tmp5;

        wsptr[DCTSIZE * 0] = (int)(tmp0 + tmp7);
        wsptr[DCTSIZE * 7] = (int)(tmp0 - tmp7);
        wsptr[DCTSIZE * 1] = (int)(tmp1 + tmp6);
        wsptr[DCTSIZE * 6] = (int)(tmp1 - tmp6);
        wsptr[DCTSIZE * 2] = (int)(tmp2 + tmp5);
        wsptr[DCTSIZE * 5] = (int)(tmp2 - tmp5);
        wsptr[DCTSIZE * 4] = (int)(tmp3 + tmp4);
        wsptr[DCTSIZE * 3] = (int)(tmp3 - tmp4);
        inptr++;
        quantptr++;
        wsptr++;
    }

    /* pass 2: rows from the work array into the output, descaled by the 2 bits and the IDCT's factor of 8 */
    wsptr = workspace;
    for (ctr = 0; ctr < DCTSIZE; ctr++) {
        outptr = output_buf[ctr] + output_col;
        if ((wsptr[1] | wsptr[2] | wsptr[3] | wsptr[4] | wsptr[5] | wsptr[6] | wsptr[7]) == 0) {
            JSAMPLE dcval = range_limit[IDESCALE(wsptr[0], PASS1_BITS + 3) & RANGE_MASK];

            outptr[0] = dcval;
            outptr[1] = dcval;
            outptr[2] = dcval;
            outptr[3] = dcval;
            outptr[4] = dcval;
            outptr[5] = dcval;
            outptr[6] = dcval;
            outptr[7] = dcval;
            wsptr += DCTSIZE;
            continue;
        }

        /* even part */
        tmp10 = ((DCTELEM)wsptr[0] + (DCTELEM)wsptr[4]);
        tmp11 = ((DCTELEM)wsptr[0] - (DCTELEM)wsptr[4]);
        tmp13 = ((DCTELEM)wsptr[2] + (DCTELEM)wsptr[6]);
        tmp12 = MULTIPLY((DCTELEM)wsptr[2] - (DCTELEM)wsptr[6], FIX_1_414213562) - tmp13;
        tmp0 = tmp10 + tmp13;
        tmp3 = tmp10 - tmp13;
        tmp1 = tmp11 + tmp12;
        tmp2 = tmp11 - tmp12;

        /* odd part */
        z13 = (DCTELEM)wsptr[5] + (DCTELEM)wsptr[3];
        z10 = (DCTELEM)wsptr[5] - (DCTELEM)wsptr[3];
        z11 = (DCTELEM)wsptr[1] + (DCTELEM)wsptr[7];
        z12 = (DCTELEM)wsptr[1] - (DCTELEM)wsptr[7];
        tmp7 = z11 + z13;
        tmp11 = MULTIPLY(z11 - z13, FIX_1_414213562);
        z5 = MULTIPLY(z10 + z12, FIX_1_847759065);
        tmp10 = MULTIPLY(z12, FIX_1_082392200) - z5;
        tmp12 = MULTIPLY(z10, -FIX_2_613125930) + z5;
        tmp6 = tmp12 - tmp7;
        tmp5 = tmp11 - tmp6;
        tmp4 = tmp10 + tmp5;

        outptr[0] = range_limit[IDESCALE(tmp0 + tmp7, PASS1_BITS + 3) & RANGE_MASK];
        outptr[7] = range_limit[IDESCALE(tmp0 - tmp7, PASS1_BITS + 3) & RANGE_MASK];
        outptr[1] = range_limit[IDESCALE(tmp1 + tmp6, PASS1_BITS + 3) & RANGE_MASK];
        outptr[6] = range_limit[IDESCALE(tmp1 - tmp6, PASS1_BITS + 3) & RANGE_MASK];
        outptr[2] = range_limit[IDESCALE(tmp2 + tmp5, PASS1_BITS + 3) & RANGE_MASK];
        outptr[5] = range_limit[IDESCALE(tmp2 - tmp5, PASS1_BITS + 3) & RANGE_MASK];
        outptr[4] = range_limit[IDESCALE(tmp3 + tmp4, PASS1_BITS + 3) & RANGE_MASK];
        outptr[3] = range_limit[IDESCALE(tmp3 - tmp4, PASS1_BITS + 3) & RANGE_MASK];
        wsptr += DCTSIZE;
    }
}
