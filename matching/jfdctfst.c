/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's fast integer forward DCT (jfdctfst; orig 0x45A8A0-0x45AAEF):
 * the AA&N scaled DCT in 8-bit fixed point, products descaled by plain shifts (no rounding), rows then columns; the
 * scale factors are folded into the quantizer's divisors. Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin
 * by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md);
 * the structures are matching/jpegint.h and matching/jdct.h. */
#include "jpegint.h"
#include "jdct.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/jpegint.h
 * declares. jpeg_fdct_ifast matches with 220 to 400 or more, so the file carries 310. Never defined or used. */
extern int jfdctfst_decl_1, jfdctfst_decl_2, jfdctfst_decl_3, jfdctfst_decl_4, jfdctfst_decl_5, jfdctfst_decl_6,
    jfdctfst_decl_7, jfdctfst_decl_8, jfdctfst_decl_9, jfdctfst_decl_10, jfdctfst_decl_11, jfdctfst_decl_12,
    jfdctfst_decl_13, jfdctfst_decl_14, jfdctfst_decl_15, jfdctfst_decl_16, jfdctfst_decl_17, jfdctfst_decl_18,
    jfdctfst_decl_19, jfdctfst_decl_20, jfdctfst_decl_21, jfdctfst_decl_22, jfdctfst_decl_23, jfdctfst_decl_24,
    jfdctfst_decl_25, jfdctfst_decl_26, jfdctfst_decl_27, jfdctfst_decl_28, jfdctfst_decl_29, jfdctfst_decl_30,
    jfdctfst_decl_31, jfdctfst_decl_32, jfdctfst_decl_33, jfdctfst_decl_34, jfdctfst_decl_35, jfdctfst_decl_36,
    jfdctfst_decl_37, jfdctfst_decl_38, jfdctfst_decl_39, jfdctfst_decl_40, jfdctfst_decl_41, jfdctfst_decl_42,
    jfdctfst_decl_43, jfdctfst_decl_44, jfdctfst_decl_45, jfdctfst_decl_46, jfdctfst_decl_47, jfdctfst_decl_48,
    jfdctfst_decl_49, jfdctfst_decl_50, jfdctfst_decl_51, jfdctfst_decl_52, jfdctfst_decl_53, jfdctfst_decl_54,
    jfdctfst_decl_55, jfdctfst_decl_56, jfdctfst_decl_57, jfdctfst_decl_58, jfdctfst_decl_59, jfdctfst_decl_60,
    jfdctfst_decl_61, jfdctfst_decl_62, jfdctfst_decl_63, jfdctfst_decl_64, jfdctfst_decl_65, jfdctfst_decl_66,
    jfdctfst_decl_67, jfdctfst_decl_68, jfdctfst_decl_69, jfdctfst_decl_70, jfdctfst_decl_71, jfdctfst_decl_72,
    jfdctfst_decl_73, jfdctfst_decl_74, jfdctfst_decl_75, jfdctfst_decl_76, jfdctfst_decl_77, jfdctfst_decl_78,
    jfdctfst_decl_79, jfdctfst_decl_80, jfdctfst_decl_81, jfdctfst_decl_82, jfdctfst_decl_83, jfdctfst_decl_84,
    jfdctfst_decl_85, jfdctfst_decl_86, jfdctfst_decl_87, jfdctfst_decl_88, jfdctfst_decl_89, jfdctfst_decl_90,
    jfdctfst_decl_91, jfdctfst_decl_92, jfdctfst_decl_93, jfdctfst_decl_94, jfdctfst_decl_95, jfdctfst_decl_96,
    jfdctfst_decl_97, jfdctfst_decl_98, jfdctfst_decl_99, jfdctfst_decl_100, jfdctfst_decl_101, jfdctfst_decl_102,
    jfdctfst_decl_103, jfdctfst_decl_104, jfdctfst_decl_105, jfdctfst_decl_106, jfdctfst_decl_107, jfdctfst_decl_108,
    jfdctfst_decl_109, jfdctfst_decl_110, jfdctfst_decl_111, jfdctfst_decl_112, jfdctfst_decl_113, jfdctfst_decl_114,
    jfdctfst_decl_115, jfdctfst_decl_116, jfdctfst_decl_117, jfdctfst_decl_118, jfdctfst_decl_119, jfdctfst_decl_120,
    jfdctfst_decl_121, jfdctfst_decl_122, jfdctfst_decl_123, jfdctfst_decl_124, jfdctfst_decl_125, jfdctfst_decl_126,
    jfdctfst_decl_127, jfdctfst_decl_128, jfdctfst_decl_129, jfdctfst_decl_130, jfdctfst_decl_131, jfdctfst_decl_132,
    jfdctfst_decl_133, jfdctfst_decl_134, jfdctfst_decl_135, jfdctfst_decl_136, jfdctfst_decl_137, jfdctfst_decl_138,
    jfdctfst_decl_139, jfdctfst_decl_140, jfdctfst_decl_141, jfdctfst_decl_142, jfdctfst_decl_143, jfdctfst_decl_144,
    jfdctfst_decl_145, jfdctfst_decl_146, jfdctfst_decl_147, jfdctfst_decl_148, jfdctfst_decl_149, jfdctfst_decl_150,
    jfdctfst_decl_151, jfdctfst_decl_152, jfdctfst_decl_153, jfdctfst_decl_154, jfdctfst_decl_155, jfdctfst_decl_156,
    jfdctfst_decl_157, jfdctfst_decl_158, jfdctfst_decl_159, jfdctfst_decl_160, jfdctfst_decl_161, jfdctfst_decl_162,
    jfdctfst_decl_163, jfdctfst_decl_164, jfdctfst_decl_165, jfdctfst_decl_166, jfdctfst_decl_167, jfdctfst_decl_168,
    jfdctfst_decl_169, jfdctfst_decl_170, jfdctfst_decl_171, jfdctfst_decl_172, jfdctfst_decl_173, jfdctfst_decl_174,
    jfdctfst_decl_175, jfdctfst_decl_176, jfdctfst_decl_177, jfdctfst_decl_178, jfdctfst_decl_179, jfdctfst_decl_180,
    jfdctfst_decl_181, jfdctfst_decl_182, jfdctfst_decl_183, jfdctfst_decl_184, jfdctfst_decl_185, jfdctfst_decl_186,
    jfdctfst_decl_187, jfdctfst_decl_188, jfdctfst_decl_189, jfdctfst_decl_190, jfdctfst_decl_191, jfdctfst_decl_192,
    jfdctfst_decl_193, jfdctfst_decl_194, jfdctfst_decl_195, jfdctfst_decl_196, jfdctfst_decl_197, jfdctfst_decl_198,
    jfdctfst_decl_199, jfdctfst_decl_200, jfdctfst_decl_201, jfdctfst_decl_202, jfdctfst_decl_203, jfdctfst_decl_204,
    jfdctfst_decl_205, jfdctfst_decl_206, jfdctfst_decl_207, jfdctfst_decl_208, jfdctfst_decl_209, jfdctfst_decl_210,
    jfdctfst_decl_211, jfdctfst_decl_212, jfdctfst_decl_213, jfdctfst_decl_214, jfdctfst_decl_215, jfdctfst_decl_216,
    jfdctfst_decl_217, jfdctfst_decl_218, jfdctfst_decl_219, jfdctfst_decl_220, jfdctfst_decl_221, jfdctfst_decl_222,
    jfdctfst_decl_223, jfdctfst_decl_224, jfdctfst_decl_225, jfdctfst_decl_226, jfdctfst_decl_227, jfdctfst_decl_228,
    jfdctfst_decl_229, jfdctfst_decl_230, jfdctfst_decl_231, jfdctfst_decl_232, jfdctfst_decl_233, jfdctfst_decl_234,
    jfdctfst_decl_235, jfdctfst_decl_236, jfdctfst_decl_237, jfdctfst_decl_238, jfdctfst_decl_239, jfdctfst_decl_240,
    jfdctfst_decl_241, jfdctfst_decl_242, jfdctfst_decl_243, jfdctfst_decl_244, jfdctfst_decl_245, jfdctfst_decl_246,
    jfdctfst_decl_247, jfdctfst_decl_248, jfdctfst_decl_249, jfdctfst_decl_250, jfdctfst_decl_251, jfdctfst_decl_252,
    jfdctfst_decl_253, jfdctfst_decl_254, jfdctfst_decl_255, jfdctfst_decl_256, jfdctfst_decl_257, jfdctfst_decl_258,
    jfdctfst_decl_259, jfdctfst_decl_260, jfdctfst_decl_261, jfdctfst_decl_262, jfdctfst_decl_263, jfdctfst_decl_264,
    jfdctfst_decl_265, jfdctfst_decl_266, jfdctfst_decl_267, jfdctfst_decl_268, jfdctfst_decl_269, jfdctfst_decl_270,
    jfdctfst_decl_271, jfdctfst_decl_272, jfdctfst_decl_273, jfdctfst_decl_274, jfdctfst_decl_275, jfdctfst_decl_276,
    jfdctfst_decl_277, jfdctfst_decl_278, jfdctfst_decl_279, jfdctfst_decl_280, jfdctfst_decl_281, jfdctfst_decl_282,
    jfdctfst_decl_283, jfdctfst_decl_284, jfdctfst_decl_285, jfdctfst_decl_286, jfdctfst_decl_287, jfdctfst_decl_288,
    jfdctfst_decl_289, jfdctfst_decl_290, jfdctfst_decl_291, jfdctfst_decl_292, jfdctfst_decl_293, jfdctfst_decl_294,
    jfdctfst_decl_295, jfdctfst_decl_296, jfdctfst_decl_297, jfdctfst_decl_298, jfdctfst_decl_299, jfdctfst_decl_300,
    jfdctfst_decl_301, jfdctfst_decl_302, jfdctfst_decl_303, jfdctfst_decl_304, jfdctfst_decl_305, jfdctfst_decl_306,
    jfdctfst_decl_307, jfdctfst_decl_308, jfdctfst_decl_309, jfdctfst_decl_310;

#define CONST_BITS 8

/* the constants scaled by 2^8 */
#define FIX_0_382683433 ((long)98)
#define FIX_0_541196100 ((long)139)
#define FIX_0_707106781 ((long)181)
#define FIX_1_306562965 ((long)334)

/* descaling without rounding */
#undef DESCALE
#define DESCALE(x, n) ((x) >> (n))

#define MULTIPLY(var, const) ((DCTELEM)DESCALE((var) * (const), CONST_BITS))

/* orig 0x45A8A0 */
void jpeg_fdct_ifast(DCTELEM *data)
{
    DCTELEM tmp0, tmp1, tmp2, tmp3, tmp4, tmp5, tmp6, tmp7;
    DCTELEM tmp10, tmp11, tmp12, tmp13;
    DCTELEM z1, z2, z3, z4, z5, z11, z13;
    DCTELEM *dataptr;
    int ctr;

    /* pass 1: rows */
    dataptr = data;
    for (ctr = DCTSIZE - 1; ctr >= 0; ctr--) {
        tmp0 = dataptr[0] + dataptr[7];
        tmp7 = dataptr[0] - dataptr[7];
        tmp1 = dataptr[1] + dataptr[6];
        tmp6 = dataptr[1] - dataptr[6];
        tmp2 = dataptr[2] + dataptr[5];
        tmp5 = dataptr[2] - dataptr[5];
        tmp3 = dataptr[3] + dataptr[4];
        tmp4 = dataptr[3] - dataptr[4];

        /* even part */
        tmp10 = tmp0 + tmp3;
        tmp13 = tmp0 - tmp3;
        tmp11 = tmp1 + tmp2;
        tmp12 = tmp1 - tmp2;
        dataptr[0] = tmp10 + tmp11;
        dataptr[4] = tmp10 - tmp11;
        z1 = MULTIPLY(tmp12 + tmp13, FIX_0_707106781);
        dataptr[2] = tmp13 + z1;
        dataptr[6] = tmp13 - z1;

        /* odd part */
        tmp10 = tmp4 + tmp5;
        tmp11 = tmp5 + tmp6;
        tmp12 = tmp6 + tmp7;
        z5 = MULTIPLY(tmp10 - tmp12, FIX_0_382683433);
        z2 = MULTIPLY(tmp10, FIX_0_541196100) + z5;
        z4 = MULTIPLY(tmp12, FIX_1_306562965) + z5;
        z3 = MULTIPLY(tmp11, FIX_0_707106781);
        z11 = tmp7 + z3;
        z13 = tmp7 - z3;
        dataptr[5] = z13 + z2;
        dataptr[3] = z13 - z2;
        dataptr[1] = z11 + z4;
        dataptr[7] = z11 - z4;
        dataptr += DCTSIZE;
    }

    /* pass 2: columns */
    dataptr = data;
    for (ctr = DCTSIZE - 1; ctr >= 0; ctr--) {
        tmp0 = dataptr[DCTSIZE * 0] + dataptr[DCTSIZE * 7];
        tmp7 = dataptr[DCTSIZE * 0] - dataptr[DCTSIZE * 7];
        tmp1 = dataptr[DCTSIZE * 1] + dataptr[DCTSIZE * 6];
        tmp6 = dataptr[DCTSIZE * 1] - dataptr[DCTSIZE * 6];
        tmp2 = dataptr[DCTSIZE * 2] + dataptr[DCTSIZE * 5];
        tmp5 = dataptr[DCTSIZE * 2] - dataptr[DCTSIZE * 5];
        tmp3 = dataptr[DCTSIZE * 3] + dataptr[DCTSIZE * 4];
        tmp4 = dataptr[DCTSIZE * 3] - dataptr[DCTSIZE * 4];

        /* even part */
        tmp10 = tmp0 + tmp3;
        tmp13 = tmp0 - tmp3;
        tmp11 = tmp1 + tmp2;
        tmp12 = tmp1 - tmp2;
        dataptr[DCTSIZE * 0] = tmp10 + tmp11;
        dataptr[DCTSIZE * 4] = tmp10 - tmp11;
        z1 = MULTIPLY(tmp12 + tmp13, FIX_0_707106781);
        dataptr[DCTSIZE * 2] = tmp13 + z1;
        dataptr[DCTSIZE * 6] = tmp13 - z1;

        /* odd part */
        tmp10 = tmp4 + tmp5;
        tmp11 = tmp5 + tmp6;
        tmp12 = tmp6 + tmp7;
        z5 = MULTIPLY(tmp10 - tmp12, FIX_0_382683433);
        z2 = MULTIPLY(tmp10, FIX_0_541196100) + z5;
        z4 = MULTIPLY(tmp12, FIX_1_306562965) + z5;
        z3 = MULTIPLY(tmp11, FIX_0_707106781);
        z11 = tmp7 + z3;
        z13 = tmp7 - z3;
        dataptr[DCTSIZE * 5] = z13 + z2;
        dataptr[DCTSIZE * 3] = z13 - z2;
        dataptr[DCTSIZE * 1] = z11 + z4;
        dataptr[DCTSIZE * 7] = z11 - z4;
        dataptr++;
    }
}
