/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's slow-but-accurate integer inverse DCT (jidctint; orig
 * 0x455040-0x45566F): dequantization and a separable 8-point IDCT in 13-bit fixed point, columns into a work array
 * scaled up by 2 bits, then rows into the output through the range limit table; all-zero AC columns and rows take a
 * shortcut. Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names,
 * structure and many of its comments follow the library's own (NOTICES.md); the structures are matching/jpegint.h
 * and matching/jdct.h. */
#include "jpegint.h"
#include "jdct.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/jpegint.h and
 * jdct.h declare. jpeg_idct_islow matches with 334 to 337, the same counts as the fast IDCT, so the file carries
 * 335. Never defined or used. */
extern int jidctint_decl_1, jidctint_decl_2, jidctint_decl_3, jidctint_decl_4, jidctint_decl_5, jidctint_decl_6,
    jidctint_decl_7, jidctint_decl_8, jidctint_decl_9, jidctint_decl_10, jidctint_decl_11, jidctint_decl_12,
    jidctint_decl_13, jidctint_decl_14, jidctint_decl_15, jidctint_decl_16, jidctint_decl_17, jidctint_decl_18,
    jidctint_decl_19, jidctint_decl_20, jidctint_decl_21, jidctint_decl_22, jidctint_decl_23, jidctint_decl_24,
    jidctint_decl_25, jidctint_decl_26, jidctint_decl_27, jidctint_decl_28, jidctint_decl_29, jidctint_decl_30,
    jidctint_decl_31, jidctint_decl_32, jidctint_decl_33, jidctint_decl_34, jidctint_decl_35, jidctint_decl_36,
    jidctint_decl_37, jidctint_decl_38, jidctint_decl_39, jidctint_decl_40, jidctint_decl_41, jidctint_decl_42,
    jidctint_decl_43, jidctint_decl_44, jidctint_decl_45, jidctint_decl_46, jidctint_decl_47, jidctint_decl_48,
    jidctint_decl_49, jidctint_decl_50, jidctint_decl_51, jidctint_decl_52, jidctint_decl_53, jidctint_decl_54,
    jidctint_decl_55, jidctint_decl_56, jidctint_decl_57, jidctint_decl_58, jidctint_decl_59, jidctint_decl_60,
    jidctint_decl_61, jidctint_decl_62, jidctint_decl_63, jidctint_decl_64, jidctint_decl_65, jidctint_decl_66,
    jidctint_decl_67, jidctint_decl_68, jidctint_decl_69, jidctint_decl_70, jidctint_decl_71, jidctint_decl_72,
    jidctint_decl_73, jidctint_decl_74, jidctint_decl_75, jidctint_decl_76, jidctint_decl_77, jidctint_decl_78,
    jidctint_decl_79, jidctint_decl_80, jidctint_decl_81, jidctint_decl_82, jidctint_decl_83, jidctint_decl_84,
    jidctint_decl_85, jidctint_decl_86, jidctint_decl_87, jidctint_decl_88, jidctint_decl_89, jidctint_decl_90,
    jidctint_decl_91, jidctint_decl_92, jidctint_decl_93, jidctint_decl_94, jidctint_decl_95, jidctint_decl_96,
    jidctint_decl_97, jidctint_decl_98, jidctint_decl_99, jidctint_decl_100, jidctint_decl_101, jidctint_decl_102,
    jidctint_decl_103, jidctint_decl_104, jidctint_decl_105, jidctint_decl_106, jidctint_decl_107, jidctint_decl_108,
    jidctint_decl_109, jidctint_decl_110, jidctint_decl_111, jidctint_decl_112, jidctint_decl_113, jidctint_decl_114,
    jidctint_decl_115, jidctint_decl_116, jidctint_decl_117, jidctint_decl_118, jidctint_decl_119, jidctint_decl_120,
    jidctint_decl_121, jidctint_decl_122, jidctint_decl_123, jidctint_decl_124, jidctint_decl_125, jidctint_decl_126,
    jidctint_decl_127, jidctint_decl_128, jidctint_decl_129, jidctint_decl_130, jidctint_decl_131, jidctint_decl_132,
    jidctint_decl_133, jidctint_decl_134, jidctint_decl_135, jidctint_decl_136, jidctint_decl_137, jidctint_decl_138,
    jidctint_decl_139, jidctint_decl_140, jidctint_decl_141, jidctint_decl_142, jidctint_decl_143, jidctint_decl_144,
    jidctint_decl_145, jidctint_decl_146, jidctint_decl_147, jidctint_decl_148, jidctint_decl_149, jidctint_decl_150,
    jidctint_decl_151, jidctint_decl_152, jidctint_decl_153, jidctint_decl_154, jidctint_decl_155, jidctint_decl_156,
    jidctint_decl_157, jidctint_decl_158, jidctint_decl_159, jidctint_decl_160, jidctint_decl_161, jidctint_decl_162,
    jidctint_decl_163, jidctint_decl_164, jidctint_decl_165, jidctint_decl_166, jidctint_decl_167, jidctint_decl_168,
    jidctint_decl_169, jidctint_decl_170, jidctint_decl_171, jidctint_decl_172, jidctint_decl_173, jidctint_decl_174,
    jidctint_decl_175, jidctint_decl_176, jidctint_decl_177, jidctint_decl_178, jidctint_decl_179, jidctint_decl_180,
    jidctint_decl_181, jidctint_decl_182, jidctint_decl_183, jidctint_decl_184, jidctint_decl_185, jidctint_decl_186,
    jidctint_decl_187, jidctint_decl_188, jidctint_decl_189, jidctint_decl_190, jidctint_decl_191, jidctint_decl_192,
    jidctint_decl_193, jidctint_decl_194, jidctint_decl_195, jidctint_decl_196, jidctint_decl_197, jidctint_decl_198,
    jidctint_decl_199, jidctint_decl_200, jidctint_decl_201, jidctint_decl_202, jidctint_decl_203, jidctint_decl_204,
    jidctint_decl_205, jidctint_decl_206, jidctint_decl_207, jidctint_decl_208, jidctint_decl_209, jidctint_decl_210,
    jidctint_decl_211, jidctint_decl_212, jidctint_decl_213, jidctint_decl_214, jidctint_decl_215, jidctint_decl_216,
    jidctint_decl_217, jidctint_decl_218, jidctint_decl_219, jidctint_decl_220, jidctint_decl_221, jidctint_decl_222,
    jidctint_decl_223, jidctint_decl_224, jidctint_decl_225, jidctint_decl_226, jidctint_decl_227, jidctint_decl_228,
    jidctint_decl_229, jidctint_decl_230, jidctint_decl_231, jidctint_decl_232, jidctint_decl_233, jidctint_decl_234,
    jidctint_decl_235, jidctint_decl_236, jidctint_decl_237, jidctint_decl_238, jidctint_decl_239, jidctint_decl_240,
    jidctint_decl_241, jidctint_decl_242, jidctint_decl_243, jidctint_decl_244, jidctint_decl_245, jidctint_decl_246,
    jidctint_decl_247, jidctint_decl_248, jidctint_decl_249, jidctint_decl_250, jidctint_decl_251, jidctint_decl_252,
    jidctint_decl_253, jidctint_decl_254, jidctint_decl_255, jidctint_decl_256, jidctint_decl_257, jidctint_decl_258,
    jidctint_decl_259, jidctint_decl_260, jidctint_decl_261, jidctint_decl_262, jidctint_decl_263, jidctint_decl_264,
    jidctint_decl_265, jidctint_decl_266, jidctint_decl_267, jidctint_decl_268, jidctint_decl_269, jidctint_decl_270,
    jidctint_decl_271, jidctint_decl_272, jidctint_decl_273, jidctint_decl_274, jidctint_decl_275, jidctint_decl_276,
    jidctint_decl_277, jidctint_decl_278, jidctint_decl_279, jidctint_decl_280, jidctint_decl_281, jidctint_decl_282,
    jidctint_decl_283, jidctint_decl_284, jidctint_decl_285, jidctint_decl_286, jidctint_decl_287, jidctint_decl_288,
    jidctint_decl_289, jidctint_decl_290, jidctint_decl_291, jidctint_decl_292, jidctint_decl_293, jidctint_decl_294,
    jidctint_decl_295, jidctint_decl_296, jidctint_decl_297, jidctint_decl_298, jidctint_decl_299, jidctint_decl_300,
    jidctint_decl_301, jidctint_decl_302, jidctint_decl_303, jidctint_decl_304, jidctint_decl_305, jidctint_decl_306,
    jidctint_decl_307, jidctint_decl_308, jidctint_decl_309, jidctint_decl_310, jidctint_decl_311, jidctint_decl_312,
    jidctint_decl_313, jidctint_decl_314, jidctint_decl_315, jidctint_decl_316, jidctint_decl_317, jidctint_decl_318,
    jidctint_decl_319, jidctint_decl_320, jidctint_decl_321, jidctint_decl_322, jidctint_decl_323, jidctint_decl_324,
    jidctint_decl_325, jidctint_decl_326, jidctint_decl_327, jidctint_decl_328, jidctint_decl_329, jidctint_decl_330,
    jidctint_decl_331, jidctint_decl_332, jidctint_decl_333, jidctint_decl_334, jidctint_decl_335;

#define CONST_BITS 13
#define PASS1_BITS 2

/* the constants scaled by 2^13 */
#define FIX_0_298631336 ((long)2446)
#define FIX_0_390180644 ((long)3196)
#define FIX_0_541196100 ((long)4433)
#define FIX_0_765366865 ((long)6270)
#define FIX_0_899976223 ((long)7373)
#define FIX_1_175875602 ((long)9633)
#define FIX_1_501321110 ((long)12299)
#define FIX_1_847759065 ((long)15137)
#define FIX_1_961570560 ((long)16069)
#define FIX_2_053119869 ((long)16819)
#define FIX_2_562915447 ((long)20995)
#define FIX_3_072711026 ((long)25172)

#define MULTIPLY(var, const) ((var) * (const))
#define DEQUANTIZE(coef, quantval) (((ISLOW_MULT_TYPE)(coef)) * (quantval))

/* orig 0x455040 */
void jpeg_idct_islow(j_decompress_ptr cinfo, jpeg_component_info *compptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                     JDIMENSION output_col)
{
    long tmp0, tmp1, tmp2, tmp3;
    long tmp10, tmp11, tmp12, tmp13;
    long z1, z2, z3, z4, z5;
    JCOEFPTR inptr;
    ISLOW_MULT_TYPE *quantptr;
    int *wsptr;
    JSAMPROW outptr;
    JSAMPLE *range_limit = IDCT_range_limit(cinfo);
    int ctr;
    int workspace[DCTSIZE2];

    /* pass 1: columns from the input into the work array */
    inptr = coef_block;
    quantptr = (ISLOW_MULT_TYPE *)compptr->dct_table;
    wsptr = workspace;
    for (ctr = DCTSIZE; ctr > 0; ctr--) {
        if ((inptr[DCTSIZE * 1] | inptr[DCTSIZE * 2] | inptr[DCTSIZE * 3] | inptr[DCTSIZE * 4] | inptr[DCTSIZE * 5] |
             inptr[DCTSIZE * 6] | inptr[DCTSIZE * 7]) == 0) {
            int dcval = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr[DCTSIZE * 0]) << PASS1_BITS;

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
        z2 = DEQUANTIZE(inptr[DCTSIZE * 2], quantptr[DCTSIZE * 2]);
        z3 = DEQUANTIZE(inptr[DCTSIZE * 6], quantptr[DCTSIZE * 6]);
        z1 = MULTIPLY(z2 + z3, FIX_0_541196100);
        tmp2 = z1 + MULTIPLY(z3, -FIX_1_847759065);
        tmp3 = z1 + MULTIPLY(z2, FIX_0_765366865);
        z2 = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr[DCTSIZE * 0]);
        z3 = DEQUANTIZE(inptr[DCTSIZE * 4], quantptr[DCTSIZE * 4]);
        tmp0 = (z2 + z3) << CONST_BITS;
        tmp1 = (z2 - z3) << CONST_BITS;
        tmp10 = tmp0 + tmp3;
        tmp13 = tmp0 - tmp3;
        tmp11 = tmp1 + tmp2;
        tmp12 = tmp1 - tmp2;

        /* odd part */
        tmp0 = DEQUANTIZE(inptr[DCTSIZE * 7], quantptr[DCTSIZE * 7]);
        tmp1 = DEQUANTIZE(inptr[DCTSIZE * 5], quantptr[DCTSIZE * 5]);
        tmp2 = DEQUANTIZE(inptr[DCTSIZE * 3], quantptr[DCTSIZE * 3]);
        tmp3 = DEQUANTIZE(inptr[DCTSIZE * 1], quantptr[DCTSIZE * 1]);
        z1 = tmp0 + tmp3;
        z2 = tmp1 + tmp2;
        z3 = tmp0 + tmp2;
        z4 = tmp1 + tmp3;
        z5 = MULTIPLY(z3 + z4, FIX_1_175875602);
        tmp0 = MULTIPLY(tmp0, FIX_0_298631336);
        tmp1 = MULTIPLY(tmp1, FIX_2_053119869);
        tmp2 = MULTIPLY(tmp2, FIX_3_072711026);
        tmp3 = MULTIPLY(tmp3, FIX_1_501321110);
        z1 = MULTIPLY(z1, -FIX_0_899976223);
        z2 = MULTIPLY(z2, -FIX_2_562915447);
        z3 = MULTIPLY(z3, -FIX_1_961570560);
        z4 = MULTIPLY(z4, -FIX_0_390180644);
        z3 += z5;
        z4 += z5;
        tmp0 += z1 + z3;
        tmp1 += z2 + z4;
        tmp2 += z2 + z3;
        tmp3 += z1 + z4;

        wsptr[DCTSIZE * 0] = (int)DESCALE(tmp10 + tmp3, CONST_BITS - PASS1_BITS);
        wsptr[DCTSIZE * 7] = (int)DESCALE(tmp10 - tmp3, CONST_BITS - PASS1_BITS);
        wsptr[DCTSIZE * 1] = (int)DESCALE(tmp11 + tmp2, CONST_BITS - PASS1_BITS);
        wsptr[DCTSIZE * 6] = (int)DESCALE(tmp11 - tmp2, CONST_BITS - PASS1_BITS);
        wsptr[DCTSIZE * 2] = (int)DESCALE(tmp12 + tmp1, CONST_BITS - PASS1_BITS);
        wsptr[DCTSIZE * 5] = (int)DESCALE(tmp12 - tmp1, CONST_BITS - PASS1_BITS);
        wsptr[DCTSIZE * 3] = (int)DESCALE(tmp13 + tmp0, CONST_BITS - PASS1_BITS);
        wsptr[DCTSIZE * 4] = (int)DESCALE(tmp13 - tmp0, CONST_BITS - PASS1_BITS);
        inptr++;
        quantptr++;
        wsptr++;
    }

    /* pass 2: rows from the work array into the output, descaled by the 2 bits and the IDCT's factor of 8 */
    wsptr = workspace;
    for (ctr = 0; ctr < DCTSIZE; ctr++) {
        outptr = output_buf[ctr] + output_col;
        if ((wsptr[1] | wsptr[2] | wsptr[3] | wsptr[4] | wsptr[5] | wsptr[6] | wsptr[7]) == 0) {
            JSAMPLE dcval = range_limit[(int)DESCALE((long)wsptr[0], PASS1_BITS + 3) & RANGE_MASK];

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
        z2 = (long)wsptr[2];
        z3 = (long)wsptr[6];
        z1 = MULTIPLY(z2 + z3, FIX_0_541196100);
        tmp2 = z1 + MULTIPLY(z3, -FIX_1_847759065);
        tmp3 = z1 + MULTIPLY(z2, FIX_0_765366865);
        tmp0 = ((long)wsptr[0] + (long)wsptr[4]) << CONST_BITS;
        tmp1 = ((long)wsptr[0] - (long)wsptr[4]) << CONST_BITS;
        tmp10 = tmp0 + tmp3;
        tmp13 = tmp0 - tmp3;
        tmp11 = tmp1 + tmp2;
        tmp12 = tmp1 - tmp2;

        /* odd part */
        tmp0 = (long)wsptr[7];
        tmp1 = (long)wsptr[5];
        tmp2 = (long)wsptr[3];
        tmp3 = (long)wsptr[1];
        z1 = tmp0 + tmp3;
        z2 = tmp1 + tmp2;
        z3 = tmp0 + tmp2;
        z4 = tmp1 + tmp3;
        z5 = MULTIPLY(z3 + z4, FIX_1_175875602);
        tmp0 = MULTIPLY(tmp0, FIX_0_298631336);
        tmp1 = MULTIPLY(tmp1, FIX_2_053119869);
        tmp2 = MULTIPLY(tmp2, FIX_3_072711026);
        tmp3 = MULTIPLY(tmp3, FIX_1_501321110);
        z1 = MULTIPLY(z1, -FIX_0_899976223);
        z2 = MULTIPLY(z2, -FIX_2_562915447);
        z3 = MULTIPLY(z3, -FIX_1_961570560);
        z4 = MULTIPLY(z4, -FIX_0_390180644);
        z3 += z5;
        z4 += z5;
        tmp0 += z1 + z3;
        tmp1 += z2 + z4;
        tmp2 += z2 + z3;
        tmp3 += z1 + z4;

        outptr[0] = range_limit[(int)DESCALE(tmp10 + tmp3, CONST_BITS + PASS1_BITS + 3) & RANGE_MASK];
        outptr[7] = range_limit[(int)DESCALE(tmp10 - tmp3, CONST_BITS + PASS1_BITS + 3) & RANGE_MASK];
        outptr[1] = range_limit[(int)DESCALE(tmp11 + tmp2, CONST_BITS + PASS1_BITS + 3) & RANGE_MASK];
        outptr[6] = range_limit[(int)DESCALE(tmp11 - tmp2, CONST_BITS + PASS1_BITS + 3) & RANGE_MASK];
        outptr[2] = range_limit[(int)DESCALE(tmp12 + tmp1, CONST_BITS + PASS1_BITS + 3) & RANGE_MASK];
        outptr[5] = range_limit[(int)DESCALE(tmp12 - tmp1, CONST_BITS + PASS1_BITS + 3) & RANGE_MASK];
        outptr[3] = range_limit[(int)DESCALE(tmp13 + tmp0, CONST_BITS + PASS1_BITS + 3) & RANGE_MASK];
        outptr[4] = range_limit[(int)DESCALE(tmp13 - tmp0, CONST_BITS + PASS1_BITS + 3) & RANGE_MASK];
        wsptr += DCTSIZE;
    }
}
