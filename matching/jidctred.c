/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's reduced-size inverse DCTs (jidctred; orig 0x455B20-0x45613F):
 * 4x4, 2x2 and 1x1 output from an 8x8 block in 13-bit fixed point, using only the coefficients the smaller output
 * needs; columns into a work array, then rows into the output, with the all-zero AC shortcuts. Visual C++ 5.0
 * Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its
 * comments follow the library's own (NOTICES.md); the structures are matching/jpegint.h and matching/jdct.h. */
#include "jpegint.h"
#include "jdct.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/jpegint.h and
 * jdct.h declare. With 335 to 338 its functions match, as with the other two IDCT files (jidctfst 334-337), so the
 * file carries 336. Never defined or used. */
extern int jidctred_decl_1, jidctred_decl_2, jidctred_decl_3, jidctred_decl_4, jidctred_decl_5, jidctred_decl_6,
    jidctred_decl_7, jidctred_decl_8, jidctred_decl_9, jidctred_decl_10, jidctred_decl_11, jidctred_decl_12,
    jidctred_decl_13, jidctred_decl_14, jidctred_decl_15, jidctred_decl_16, jidctred_decl_17, jidctred_decl_18,
    jidctred_decl_19, jidctred_decl_20, jidctred_decl_21, jidctred_decl_22, jidctred_decl_23, jidctred_decl_24,
    jidctred_decl_25, jidctred_decl_26, jidctred_decl_27, jidctred_decl_28, jidctred_decl_29, jidctred_decl_30,
    jidctred_decl_31, jidctred_decl_32, jidctred_decl_33, jidctred_decl_34, jidctred_decl_35, jidctred_decl_36,
    jidctred_decl_37, jidctred_decl_38, jidctred_decl_39, jidctred_decl_40, jidctred_decl_41, jidctred_decl_42,
    jidctred_decl_43, jidctred_decl_44, jidctred_decl_45, jidctred_decl_46, jidctred_decl_47, jidctred_decl_48,
    jidctred_decl_49, jidctred_decl_50, jidctred_decl_51, jidctred_decl_52, jidctred_decl_53, jidctred_decl_54,
    jidctred_decl_55, jidctred_decl_56, jidctred_decl_57, jidctred_decl_58, jidctred_decl_59, jidctred_decl_60,
    jidctred_decl_61, jidctred_decl_62, jidctred_decl_63, jidctred_decl_64, jidctred_decl_65, jidctred_decl_66,
    jidctred_decl_67, jidctred_decl_68, jidctred_decl_69, jidctred_decl_70, jidctred_decl_71, jidctred_decl_72,
    jidctred_decl_73, jidctred_decl_74, jidctred_decl_75, jidctred_decl_76, jidctred_decl_77, jidctred_decl_78,
    jidctred_decl_79, jidctred_decl_80, jidctred_decl_81, jidctred_decl_82, jidctred_decl_83, jidctred_decl_84,
    jidctred_decl_85, jidctred_decl_86, jidctred_decl_87, jidctred_decl_88, jidctred_decl_89, jidctred_decl_90,
    jidctred_decl_91, jidctred_decl_92, jidctred_decl_93, jidctred_decl_94, jidctred_decl_95, jidctred_decl_96,
    jidctred_decl_97, jidctred_decl_98, jidctred_decl_99, jidctred_decl_100, jidctred_decl_101, jidctred_decl_102,
    jidctred_decl_103, jidctred_decl_104, jidctred_decl_105, jidctred_decl_106, jidctred_decl_107, jidctred_decl_108,
    jidctred_decl_109, jidctred_decl_110, jidctred_decl_111, jidctred_decl_112, jidctred_decl_113, jidctred_decl_114,
    jidctred_decl_115, jidctred_decl_116, jidctred_decl_117, jidctred_decl_118, jidctred_decl_119, jidctred_decl_120,
    jidctred_decl_121, jidctred_decl_122, jidctred_decl_123, jidctred_decl_124, jidctred_decl_125, jidctred_decl_126,
    jidctred_decl_127, jidctred_decl_128, jidctred_decl_129, jidctred_decl_130, jidctred_decl_131, jidctred_decl_132,
    jidctred_decl_133, jidctred_decl_134, jidctred_decl_135, jidctred_decl_136, jidctred_decl_137, jidctred_decl_138,
    jidctred_decl_139, jidctred_decl_140, jidctred_decl_141, jidctred_decl_142, jidctred_decl_143, jidctred_decl_144,
    jidctred_decl_145, jidctred_decl_146, jidctred_decl_147, jidctred_decl_148, jidctred_decl_149, jidctred_decl_150,
    jidctred_decl_151, jidctred_decl_152, jidctred_decl_153, jidctred_decl_154, jidctred_decl_155, jidctred_decl_156,
    jidctred_decl_157, jidctred_decl_158, jidctred_decl_159, jidctred_decl_160, jidctred_decl_161, jidctred_decl_162,
    jidctred_decl_163, jidctred_decl_164, jidctred_decl_165, jidctred_decl_166, jidctred_decl_167, jidctred_decl_168,
    jidctred_decl_169, jidctred_decl_170, jidctred_decl_171, jidctred_decl_172, jidctred_decl_173, jidctred_decl_174,
    jidctred_decl_175, jidctred_decl_176, jidctred_decl_177, jidctred_decl_178, jidctred_decl_179, jidctred_decl_180,
    jidctred_decl_181, jidctred_decl_182, jidctred_decl_183, jidctred_decl_184, jidctred_decl_185, jidctred_decl_186,
    jidctred_decl_187, jidctred_decl_188, jidctred_decl_189, jidctred_decl_190, jidctred_decl_191, jidctred_decl_192,
    jidctred_decl_193, jidctred_decl_194, jidctred_decl_195, jidctred_decl_196, jidctred_decl_197, jidctred_decl_198,
    jidctred_decl_199, jidctred_decl_200, jidctred_decl_201, jidctred_decl_202, jidctred_decl_203, jidctred_decl_204,
    jidctred_decl_205, jidctred_decl_206, jidctred_decl_207, jidctred_decl_208, jidctred_decl_209, jidctred_decl_210,
    jidctred_decl_211, jidctred_decl_212, jidctred_decl_213, jidctred_decl_214, jidctred_decl_215, jidctred_decl_216,
    jidctred_decl_217, jidctred_decl_218, jidctred_decl_219, jidctred_decl_220, jidctred_decl_221, jidctred_decl_222,
    jidctred_decl_223, jidctred_decl_224, jidctred_decl_225, jidctred_decl_226, jidctred_decl_227, jidctred_decl_228,
    jidctred_decl_229, jidctred_decl_230, jidctred_decl_231, jidctred_decl_232, jidctred_decl_233, jidctred_decl_234,
    jidctred_decl_235, jidctred_decl_236, jidctred_decl_237, jidctred_decl_238, jidctred_decl_239, jidctred_decl_240,
    jidctred_decl_241, jidctred_decl_242, jidctred_decl_243, jidctred_decl_244, jidctred_decl_245, jidctred_decl_246,
    jidctred_decl_247, jidctred_decl_248, jidctred_decl_249, jidctred_decl_250, jidctred_decl_251, jidctred_decl_252,
    jidctred_decl_253, jidctred_decl_254, jidctred_decl_255, jidctred_decl_256, jidctred_decl_257, jidctred_decl_258,
    jidctred_decl_259, jidctred_decl_260, jidctred_decl_261, jidctred_decl_262, jidctred_decl_263, jidctred_decl_264,
    jidctred_decl_265, jidctred_decl_266, jidctred_decl_267, jidctred_decl_268, jidctred_decl_269, jidctred_decl_270,
    jidctred_decl_271, jidctred_decl_272, jidctred_decl_273, jidctred_decl_274, jidctred_decl_275, jidctred_decl_276,
    jidctred_decl_277, jidctred_decl_278, jidctred_decl_279, jidctred_decl_280, jidctred_decl_281, jidctred_decl_282,
    jidctred_decl_283, jidctred_decl_284, jidctred_decl_285, jidctred_decl_286, jidctred_decl_287, jidctred_decl_288,
    jidctred_decl_289, jidctred_decl_290, jidctred_decl_291, jidctred_decl_292, jidctred_decl_293, jidctred_decl_294,
    jidctred_decl_295, jidctred_decl_296, jidctred_decl_297, jidctred_decl_298, jidctred_decl_299, jidctred_decl_300,
    jidctred_decl_301, jidctred_decl_302, jidctred_decl_303, jidctred_decl_304, jidctred_decl_305, jidctred_decl_306,
    jidctred_decl_307, jidctred_decl_308, jidctred_decl_309, jidctred_decl_310, jidctred_decl_311, jidctred_decl_312,
    jidctred_decl_313, jidctred_decl_314, jidctred_decl_315, jidctred_decl_316, jidctred_decl_317, jidctred_decl_318,
    jidctred_decl_319, jidctred_decl_320, jidctred_decl_321, jidctred_decl_322, jidctred_decl_323, jidctred_decl_324,
    jidctred_decl_325, jidctred_decl_326, jidctred_decl_327, jidctred_decl_328, jidctred_decl_329, jidctred_decl_330,
    jidctred_decl_331, jidctred_decl_332, jidctred_decl_333, jidctred_decl_334, jidctred_decl_335, jidctred_decl_336;

#define CONST_BITS 13
#define PASS1_BITS 2

/* the constants scaled by 2^13 */
#define FIX_0_211164243 ((long)1730)
#define FIX_0_509795579 ((long)4176)
#define FIX_0_601344887 ((long)4926)
#define FIX_0_720959822 ((long)5906)
#define FIX_0_765366865 ((long)6270)
#define FIX_0_850430095 ((long)6967)
#define FIX_0_899976223 ((long)7373)
#define FIX_1_061594337 ((long)8697)
#define FIX_1_272758580 ((long)10426)
#define FIX_1_451774981 ((long)11893)
#define FIX_1_847759065 ((long)15137)
#define FIX_2_172734803 ((long)17799)
#define FIX_2_562915447 ((long)20995)
#define FIX_3_624509785 ((long)29692)

#define MULTIPLY(var, const) ((var) * (const))
#define DEQUANTIZE(coef, quantval) (((ISLOW_MULT_TYPE)(coef)) * (quantval))

/* orig 0x455B20: 4x4 output; column 4 and row term 4 are not needed. Pass 2 reads each output row through a volatile
 * pointer, a stand-in: the original loads output_col into edi before output_buf[ctr] into eax, which VC5 here does
 * the other way round for every ordinary spelling; only the volatile read keeps that order. */
void jpeg_idct_4x4(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                   JDIMENSION output_col)
{
    long tmp0, tmp2, tmp10, tmp12;
    long z1, z2, z3, z4;
    JCOEFPTR inptr;
    ISLOW_MULT_TYPE *quantptr;
    int *wsptr;
    JSAMPROW outptr;
    JSAMPLE *range_limit = IDCT_range_limit(cinfo);
    int ctr;
    int workspace[DCTSIZE * 4];

    /* pass 1: columns from the input into the work array */
    inptr = coef_block;
    quantptr = (ISLOW_MULT_TYPE *)compptr->dct_table;
    wsptr = workspace;
    for (ctr = DCTSIZE; ctr > 0; inptr++, quantptr++, wsptr++, ctr--) {
        if (ctr == DCTSIZE - 4)
            continue;
        if ((inptr[DCTSIZE * 1] | inptr[DCTSIZE * 2] | inptr[DCTSIZE * 3] | inptr[DCTSIZE * 5] | inptr[DCTSIZE * 6] |
             inptr[DCTSIZE * 7]) == 0) {
            int dcval = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr[DCTSIZE * 0]) << PASS1_BITS;

            wsptr[DCTSIZE * 0] = dcval;
            wsptr[DCTSIZE * 1] = dcval;
            wsptr[DCTSIZE * 2] = dcval;
            wsptr[DCTSIZE * 3] = dcval;
            continue;
        }

        /* even part */
        tmp0 = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr[DCTSIZE * 0]);
        tmp0 <<= (CONST_BITS + 1);
        z2 = DEQUANTIZE(inptr[DCTSIZE * 2], quantptr[DCTSIZE * 2]);
        z3 = DEQUANTIZE(inptr[DCTSIZE * 6], quantptr[DCTSIZE * 6]);
        tmp2 = MULTIPLY(z2, FIX_1_847759065) + MULTIPLY(z3, -FIX_0_765366865);
        tmp10 = tmp0 + tmp2;
        tmp12 = tmp0 - tmp2;

        /* odd part */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 7], quantptr[DCTSIZE * 7]);
        z2 = DEQUANTIZE(inptr[DCTSIZE * 5], quantptr[DCTSIZE * 5]);
        z3 = DEQUANTIZE(inptr[DCTSIZE * 3], quantptr[DCTSIZE * 3]);
        z4 = DEQUANTIZE(inptr[DCTSIZE * 1], quantptr[DCTSIZE * 1]);
        tmp0 = MULTIPLY(z1, -FIX_0_211164243) + MULTIPLY(z2, FIX_1_451774981) + MULTIPLY(z3, -FIX_2_172734803) +
               MULTIPLY(z4, FIX_1_061594337);
        tmp2 = MULTIPLY(z1, -FIX_0_509795579) + MULTIPLY(z2, -FIX_0_601344887) + MULTIPLY(z3, FIX_0_899976223) +
               MULTIPLY(z4, FIX_2_562915447);

        wsptr[DCTSIZE * 0] = (int)DESCALE(tmp10 + tmp2, CONST_BITS - PASS1_BITS + 1);
        wsptr[DCTSIZE * 3] = (int)DESCALE(tmp10 - tmp2, CONST_BITS - PASS1_BITS + 1);
        wsptr[DCTSIZE * 1] = (int)DESCALE(tmp12 + tmp0, CONST_BITS - PASS1_BITS + 1);
        wsptr[DCTSIZE * 2] = (int)DESCALE(tmp12 - tmp0, CONST_BITS - PASS1_BITS + 1);
    }

    /* pass 2: four rows from the work array into the output */
    wsptr = workspace;
    for (ctr = 0; ctr < 4; ctr++) {
        outptr = *(JSAMPROW volatile *)&output_buf[ctr] + output_col;
        if ((wsptr[1] | wsptr[2] | wsptr[3] | wsptr[5] | wsptr[6] | wsptr[7]) == 0) {
            JSAMPLE dcval = range_limit[(int)DESCALE((long)wsptr[0], PASS1_BITS + 3) & RANGE_MASK];

            outptr[0] = dcval;
            outptr[1] = dcval;
            outptr[2] = dcval;
            outptr[3] = dcval;
            wsptr += DCTSIZE;
            continue;
        }

        /* even part */
        tmp0 = ((long)wsptr[0]) << (CONST_BITS + 1);
        tmp2 = MULTIPLY((long)wsptr[2], FIX_1_847759065) + MULTIPLY((long)wsptr[6], -FIX_0_765366865);
        tmp10 = tmp0 + tmp2;
        tmp12 = tmp0 - tmp2;

        /* odd part */
        z1 = (long)wsptr[7];
        z2 = (long)wsptr[5];
        z3 = (long)wsptr[3];
        z4 = (long)wsptr[1];
        tmp0 = MULTIPLY(z1, -FIX_0_211164243) + MULTIPLY(z2, FIX_1_451774981) + MULTIPLY(z3, -FIX_2_172734803) +
               MULTIPLY(z4, FIX_1_061594337);
        tmp2 = MULTIPLY(z1, -FIX_0_509795579) + MULTIPLY(z2, -FIX_0_601344887) + MULTIPLY(z3, FIX_0_899976223) +
               MULTIPLY(z4, FIX_2_562915447);

        outptr[0] = range_limit[(int)DESCALE(tmp10 + tmp2, CONST_BITS + PASS1_BITS + 3 + 1) & RANGE_MASK];
        outptr[3] = range_limit[(int)DESCALE(tmp10 - tmp2, CONST_BITS + PASS1_BITS + 3 + 1) & RANGE_MASK];
        outptr[1] = range_limit[(int)DESCALE(tmp12 + tmp0, CONST_BITS + PASS1_BITS + 3 + 1) & RANGE_MASK];
        outptr[2] = range_limit[(int)DESCALE(tmp12 - tmp0, CONST_BITS + PASS1_BITS + 3 + 1) & RANGE_MASK];
        wsptr += DCTSIZE;
    }
}

/* orig 0x455EF0: 2x2 output; only columns and row terms 0, 1, 3, 5, 7 are needed */
void jpeg_idct_2x2(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                   JDIMENSION output_col)
{
    long tmp0, tmp10, z1;
    JCOEFPTR inptr;
    ISLOW_MULT_TYPE *quantptr;
    int *wsptr;
    JSAMPROW outptr;
    JSAMPLE *range_limit = IDCT_range_limit(cinfo);
    int ctr;
    int workspace[DCTSIZE * 2];

    /* pass 1: columns from the input into the work array */
    inptr = coef_block;
    quantptr = (ISLOW_MULT_TYPE *)compptr->dct_table;
    wsptr = workspace;
    for (ctr = DCTSIZE; ctr > 0; inptr++, quantptr++, wsptr++, ctr--) {
        if (ctr == DCTSIZE - 2 || ctr == DCTSIZE - 4 || ctr == DCTSIZE - 6)
            continue;
        if ((inptr[DCTSIZE * 1] | inptr[DCTSIZE * 3] | inptr[DCTSIZE * 5] | inptr[DCTSIZE * 7]) == 0) {
            int dcval = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr[DCTSIZE * 0]) << PASS1_BITS;

            wsptr[DCTSIZE * 0] = dcval;
            wsptr[DCTSIZE * 1] = dcval;
            continue;
        }

        /* even part */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr[DCTSIZE * 0]);
        tmp10 = z1 << (CONST_BITS + 2);

        /* odd part */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 7], quantptr[DCTSIZE * 7]);
        tmp0 = MULTIPLY(z1, -FIX_0_720959822);
        z1 = DEQUANTIZE(inptr[DCTSIZE * 5], quantptr[DCTSIZE * 5]);
        tmp0 += MULTIPLY(z1, FIX_0_850430095);
        z1 = DEQUANTIZE(inptr[DCTSIZE * 3], quantptr[DCTSIZE * 3]);
        tmp0 += MULTIPLY(z1, -FIX_1_272758580);
        z1 = DEQUANTIZE(inptr[DCTSIZE * 1], quantptr[DCTSIZE * 1]);
        tmp0 += MULTIPLY(z1, FIX_3_624509785);

        wsptr[DCTSIZE * 0] = (int)DESCALE(tmp10 + tmp0, CONST_BITS - PASS1_BITS + 2);
        wsptr[DCTSIZE * 1] = (int)DESCALE(tmp10 - tmp0, CONST_BITS - PASS1_BITS + 2);
    }

    /* pass 2: two rows from the work array into the output */
    wsptr = workspace;
    for (ctr = 0; ctr < 2; ctr++) {
        outptr = output_buf[ctr] + output_col;
        if ((wsptr[1] | wsptr[3] | wsptr[5] | wsptr[7]) == 0) {
            JSAMPLE dcval = range_limit[(int)DESCALE((long)wsptr[0], PASS1_BITS + 3) & RANGE_MASK];

            outptr[0] = dcval;
            outptr[1] = dcval;
            wsptr += DCTSIZE;
            continue;
        }

        /* even part */
        tmp10 = ((long)wsptr[0]) << (CONST_BITS + 2);

        /* odd part */
        tmp0 = MULTIPLY((long)wsptr[7], -FIX_0_720959822) + MULTIPLY((long)wsptr[5], FIX_0_850430095) +
               MULTIPLY((long)wsptr[3], -FIX_1_272758580) + MULTIPLY((long)wsptr[1], FIX_3_624509785);

        outptr[0] = range_limit[(int)DESCALE(tmp10 + tmp0, CONST_BITS + PASS1_BITS + 3 + 2) & RANGE_MASK];
        outptr[1] = range_limit[(int)DESCALE(tmp10 - tmp0, CONST_BITS + PASS1_BITS + 3 + 2) & RANGE_MASK];
        wsptr += DCTSIZE;
    }
}

/* orig 0x456100: 1x1 output: the DC term alone */
void jpeg_idct_1x1(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                   JDIMENSION output_col)
{
    int dcval;
    ISLOW_MULT_TYPE *quantptr;
    JSAMPLE *range_limit = IDCT_range_limit(cinfo);

    quantptr = (ISLOW_MULT_TYPE *)compptr->dct_table;
    dcval = DEQUANTIZE(coef_block[0], quantptr[0]);
    dcval = (int)DESCALE((long)dcval, 3);
    output_buf[0][output_col] = range_limit[dcval & RANGE_MASK];
}
