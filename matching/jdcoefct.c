/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's coefficient buffer controller for decompression (jdcoefct;
 * orig 0x44B000-0x44BFBF): single-scan decoding straight to the inverse DCT, or whole-image coefficient arrays for
 * multi-scan files, with block smoothing for progressive ones. Visual C++ 5.0 Professional SP3 /Ox, compared with
 * ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own
 * (NOTICES.md); the structures are matching/jpegint.h. */
#include "jpegint.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/jpegint.h
 * declares. decompress_smooth_data matches in windows that repeat every 64 counts (115-126, 131-134, 139-142,
 * 179-190, ... 243-254, 259-262, 267-270), so the file carries 248, inside the widest window. Never defined or
 * used. */
extern int jdcoefct_decl_1, jdcoefct_decl_2, jdcoefct_decl_3, jdcoefct_decl_4, jdcoefct_decl_5, jdcoefct_decl_6,
    jdcoefct_decl_7, jdcoefct_decl_8, jdcoefct_decl_9, jdcoefct_decl_10, jdcoefct_decl_11, jdcoefct_decl_12,
    jdcoefct_decl_13, jdcoefct_decl_14, jdcoefct_decl_15, jdcoefct_decl_16, jdcoefct_decl_17, jdcoefct_decl_18,
    jdcoefct_decl_19, jdcoefct_decl_20, jdcoefct_decl_21, jdcoefct_decl_22, jdcoefct_decl_23, jdcoefct_decl_24,
    jdcoefct_decl_25, jdcoefct_decl_26, jdcoefct_decl_27, jdcoefct_decl_28, jdcoefct_decl_29, jdcoefct_decl_30,
    jdcoefct_decl_31, jdcoefct_decl_32, jdcoefct_decl_33, jdcoefct_decl_34, jdcoefct_decl_35, jdcoefct_decl_36,
    jdcoefct_decl_37, jdcoefct_decl_38, jdcoefct_decl_39, jdcoefct_decl_40, jdcoefct_decl_41, jdcoefct_decl_42,
    jdcoefct_decl_43, jdcoefct_decl_44, jdcoefct_decl_45, jdcoefct_decl_46, jdcoefct_decl_47, jdcoefct_decl_48,
    jdcoefct_decl_49, jdcoefct_decl_50, jdcoefct_decl_51, jdcoefct_decl_52, jdcoefct_decl_53, jdcoefct_decl_54,
    jdcoefct_decl_55, jdcoefct_decl_56, jdcoefct_decl_57, jdcoefct_decl_58, jdcoefct_decl_59, jdcoefct_decl_60,
    jdcoefct_decl_61, jdcoefct_decl_62, jdcoefct_decl_63, jdcoefct_decl_64, jdcoefct_decl_65, jdcoefct_decl_66,
    jdcoefct_decl_67, jdcoefct_decl_68, jdcoefct_decl_69, jdcoefct_decl_70, jdcoefct_decl_71, jdcoefct_decl_72,
    jdcoefct_decl_73, jdcoefct_decl_74, jdcoefct_decl_75, jdcoefct_decl_76, jdcoefct_decl_77, jdcoefct_decl_78,
    jdcoefct_decl_79, jdcoefct_decl_80, jdcoefct_decl_81, jdcoefct_decl_82, jdcoefct_decl_83, jdcoefct_decl_84,
    jdcoefct_decl_85, jdcoefct_decl_86, jdcoefct_decl_87, jdcoefct_decl_88, jdcoefct_decl_89, jdcoefct_decl_90,
    jdcoefct_decl_91, jdcoefct_decl_92, jdcoefct_decl_93, jdcoefct_decl_94, jdcoefct_decl_95, jdcoefct_decl_96,
    jdcoefct_decl_97, jdcoefct_decl_98, jdcoefct_decl_99, jdcoefct_decl_100, jdcoefct_decl_101, jdcoefct_decl_102,
    jdcoefct_decl_103, jdcoefct_decl_104, jdcoefct_decl_105, jdcoefct_decl_106, jdcoefct_decl_107, jdcoefct_decl_108,
    jdcoefct_decl_109, jdcoefct_decl_110, jdcoefct_decl_111, jdcoefct_decl_112, jdcoefct_decl_113, jdcoefct_decl_114,
    jdcoefct_decl_115, jdcoefct_decl_116, jdcoefct_decl_117, jdcoefct_decl_118, jdcoefct_decl_119, jdcoefct_decl_120,
    jdcoefct_decl_121, jdcoefct_decl_122, jdcoefct_decl_123, jdcoefct_decl_124, jdcoefct_decl_125, jdcoefct_decl_126,
    jdcoefct_decl_127, jdcoefct_decl_128, jdcoefct_decl_129, jdcoefct_decl_130, jdcoefct_decl_131, jdcoefct_decl_132,
    jdcoefct_decl_133, jdcoefct_decl_134, jdcoefct_decl_135, jdcoefct_decl_136, jdcoefct_decl_137, jdcoefct_decl_138,
    jdcoefct_decl_139, jdcoefct_decl_140, jdcoefct_decl_141, jdcoefct_decl_142, jdcoefct_decl_143, jdcoefct_decl_144,
    jdcoefct_decl_145, jdcoefct_decl_146, jdcoefct_decl_147, jdcoefct_decl_148, jdcoefct_decl_149, jdcoefct_decl_150,
    jdcoefct_decl_151, jdcoefct_decl_152, jdcoefct_decl_153, jdcoefct_decl_154, jdcoefct_decl_155, jdcoefct_decl_156,
    jdcoefct_decl_157, jdcoefct_decl_158, jdcoefct_decl_159, jdcoefct_decl_160, jdcoefct_decl_161, jdcoefct_decl_162,
    jdcoefct_decl_163, jdcoefct_decl_164, jdcoefct_decl_165, jdcoefct_decl_166, jdcoefct_decl_167, jdcoefct_decl_168,
    jdcoefct_decl_169, jdcoefct_decl_170, jdcoefct_decl_171, jdcoefct_decl_172, jdcoefct_decl_173, jdcoefct_decl_174,
    jdcoefct_decl_175, jdcoefct_decl_176, jdcoefct_decl_177, jdcoefct_decl_178, jdcoefct_decl_179, jdcoefct_decl_180,
    jdcoefct_decl_181, jdcoefct_decl_182, jdcoefct_decl_183, jdcoefct_decl_184, jdcoefct_decl_185, jdcoefct_decl_186,
    jdcoefct_decl_187, jdcoefct_decl_188, jdcoefct_decl_189, jdcoefct_decl_190, jdcoefct_decl_191, jdcoefct_decl_192,
    jdcoefct_decl_193, jdcoefct_decl_194, jdcoefct_decl_195, jdcoefct_decl_196, jdcoefct_decl_197, jdcoefct_decl_198,
    jdcoefct_decl_199, jdcoefct_decl_200, jdcoefct_decl_201, jdcoefct_decl_202, jdcoefct_decl_203, jdcoefct_decl_204,
    jdcoefct_decl_205, jdcoefct_decl_206, jdcoefct_decl_207, jdcoefct_decl_208, jdcoefct_decl_209, jdcoefct_decl_210,
    jdcoefct_decl_211, jdcoefct_decl_212, jdcoefct_decl_213, jdcoefct_decl_214, jdcoefct_decl_215, jdcoefct_decl_216,
    jdcoefct_decl_217, jdcoefct_decl_218, jdcoefct_decl_219, jdcoefct_decl_220, jdcoefct_decl_221, jdcoefct_decl_222,
    jdcoefct_decl_223, jdcoefct_decl_224, jdcoefct_decl_225, jdcoefct_decl_226, jdcoefct_decl_227, jdcoefct_decl_228,
    jdcoefct_decl_229, jdcoefct_decl_230, jdcoefct_decl_231, jdcoefct_decl_232, jdcoefct_decl_233, jdcoefct_decl_234,
    jdcoefct_decl_235, jdcoefct_decl_236, jdcoefct_decl_237, jdcoefct_decl_238, jdcoefct_decl_239, jdcoefct_decl_240,
    jdcoefct_decl_241, jdcoefct_decl_242, jdcoefct_decl_243, jdcoefct_decl_244, jdcoefct_decl_245, jdcoefct_decl_246,
    jdcoefct_decl_247, jdcoefct_decl_248;

#define SAVED_COEFS 6

typedef my_coef_controller *my_coef_ptr;

static int decompress_onepass(j_decompress_ptr cinfo, JSAMPIMAGE output_buf);
static int decompress_data(j_decompress_ptr cinfo, JSAMPIMAGE output_buf);
static boolean smoothing_ok(j_decompress_ptr cinfo);
static int decompress_smooth_data(j_decompress_ptr cinfo, JSAMPIMAGE output_buf);

/* orig 0x44B130: the MCU rows of this iMCU row (one for an interleaved scan) */
static void start_iMCU_row(j_decompress_ptr cinfo)
{
    my_coef_ptr coef = (my_coef_ptr)cinfo->coef;

    if (cinfo->comps_in_scan > 1) {
        coef->MCU_rows_per_iMCU_row = 1;
    } else {
        if (cinfo->input_iMCU_row < (cinfo->total_iMCU_rows - 1))
            coef->MCU_rows_per_iMCU_row = cinfo->cur_comp_info[0]->v_samp_factor;
        else
            coef->MCU_rows_per_iMCU_row = cinfo->cur_comp_info[0]->last_row_height;
    }
    coef->MCU_ctr = 0;
    coef->MCU_vert_offset = 0;
}

/* orig 0x44B110 */
static void start_input_pass(j_decompress_ptr cinfo)
{
    cinfo->input_iMCU_row = 0;
    start_iMCU_row(cinfo);
}

/* orig 0x44B190: for a multi-scan file, block smoothing when it is wanted and useful */
static void start_output_pass(j_decompress_ptr cinfo)
{
    my_coef_ptr coef = (my_coef_ptr)cinfo->coef;

    if (coef->pub.coef_arrays != NULL) {
        if (cinfo->do_block_smoothing && smoothing_ok(cinfo))
            coef->pub.decompress_data = decompress_smooth_data;
        else
            coef->pub.decompress_data = decompress_data;
    }
    cinfo->output_iMCU_row = 0;
}

/* orig 0x44B1E0: a single-scan file: one iMCU row decoded and inverse-transformed straight through (the output
 * indexed by scan position); 0 when suspended, 3 (row completed) or 4 (scan completed) */
static int decompress_onepass(j_decompress_ptr cinfo, JSAMPIMAGE output_buf)
{
    my_coef_ptr coef = (my_coef_ptr)cinfo->coef;
    JDIMENSION MCU_col_num;
    JDIMENSION last_MCU_col = cinfo->MCUs_per_row - 1;
    JDIMENSION last_iMCU_row = cinfo->total_iMCU_rows - 1;
    int blkn, ci, xindex, yindex, yoffset, useful_width;
    JSAMPARRAY output_ptr;
    JDIMENSION start_col, output_col;
    jpeg_component_info *compptr;
    inverse_DCT_method_ptr inverse_DCT;

    for (yoffset = coef->MCU_vert_offset; yoffset < coef->MCU_rows_per_iMCU_row; yoffset++) {
        for (MCU_col_num = coef->MCU_ctr; MCU_col_num <= last_MCU_col; MCU_col_num++) {
            jzero_far((void *)coef->MCU_buffer[0], (size_t)(cinfo->blocks_in_MCU * sizeof(JBLOCK)));
            if (!(*cinfo->entropy->decode_mcu)(cinfo, coef->MCU_buffer)) {
                coef->MCU_vert_offset = yoffset;
                coef->MCU_ctr = MCU_col_num;
                return JPEG_SUSPENDED;
            }
            blkn = 0;
            for (ci = 0; ci < cinfo->comps_in_scan; ci++) {
                compptr = cinfo->cur_comp_info[ci];
                if (!compptr->component_needed) {
                    blkn += compptr->MCU_blocks;
                    continue;
                }
                inverse_DCT = cinfo->idct->inverse_DCT[compptr->component_index];
                useful_width = (MCU_col_num < last_MCU_col) ? compptr->MCU_width : compptr->last_col_width;
                output_ptr = output_buf[ci] + yoffset * compptr->DCT_scaled_size;
                start_col = MCU_col_num * compptr->MCU_sample_width;
                for (yindex = 0; yindex < compptr->MCU_height; yindex++) {
                    if (cinfo->input_iMCU_row < last_iMCU_row || yoffset + yindex < compptr->last_row_height) {
                        output_col = start_col;
                        for (xindex = 0; xindex < useful_width; xindex++) {
                            (*inverse_DCT)(cinfo, compptr, (JCOEFPTR)coef->MCU_buffer[blkn + xindex], output_ptr,
                                           output_col);
                            output_col += compptr->DCT_scaled_size;
                        }
                    }
                    blkn += compptr->MCU_width;
                    output_ptr += compptr->DCT_scaled_size;
                }
            }
        }
        coef->MCU_ctr = 0;
    }
    cinfo->output_iMCU_row++;
    if (++(cinfo->input_iMCU_row) < cinfo->total_iMCU_rows) {
        start_iMCU_row(cinfo);
        return JPEG_ROW_COMPLETED;
    }
    (*cinfo->inputctl->finish_input_pass)(cinfo);
    return JPEG_SCAN_COMPLETED;
}

/* orig 0x44B450: single-pass mode never consumes input separately */
static int dummy_consume_data(j_decompress_ptr cinfo)
{
    return JPEG_SUSPENDED;
}

/* orig 0x44B460: a multi-scan file: one iMCU row of the scan decoded into the coefficient arrays */
static int consume_data(j_decompress_ptr cinfo)
{
    my_coef_ptr coef = (my_coef_ptr)cinfo->coef;
    JDIMENSION MCU_col_num;
    int blkn, ci, xindex, yindex, yoffset;
    JDIMENSION start_col;
    JBLOCKARRAY buffer[MAX_COMPS_IN_SCAN];
    JBLOCKROW buffer_ptr;
    jpeg_component_info *compptr;

    for (ci = 0; ci < cinfo->comps_in_scan; ci++) {
        compptr = cinfo->cur_comp_info[ci];
        buffer[ci] = (*cinfo->mem->access_virt_barray)((j_common_ptr)cinfo, coef->whole_image[compptr->component_index],
                                                       cinfo->input_iMCU_row * compptr->v_samp_factor,
                                                       (JDIMENSION)compptr->v_samp_factor, 1);
    }
    for (yoffset = coef->MCU_vert_offset; yoffset < coef->MCU_rows_per_iMCU_row; yoffset++) {
        for (MCU_col_num = coef->MCU_ctr; MCU_col_num < cinfo->MCUs_per_row; MCU_col_num++) {
            blkn = 0;
            for (ci = 0; ci < cinfo->comps_in_scan; ci++) {
                compptr = cinfo->cur_comp_info[ci];
                start_col = MCU_col_num * compptr->MCU_width;
                for (yindex = 0; yindex < compptr->MCU_height; yindex++) {
                    buffer_ptr = buffer[ci][yindex + yoffset] + start_col;
                    for (xindex = 0; xindex < compptr->MCU_width; xindex++)
                        coef->MCU_buffer[blkn++] = buffer_ptr++;
                }
            }
            if (!(*cinfo->entropy->decode_mcu)(cinfo, coef->MCU_buffer)) {
                coef->MCU_vert_offset = yoffset;
                coef->MCU_ctr = MCU_col_num;
                return JPEG_SUSPENDED;
            }
        }
        coef->MCU_ctr = 0;
    }
    if (++(cinfo->input_iMCU_row) < cinfo->total_iMCU_rows) {
        start_iMCU_row(cinfo);
        return JPEG_ROW_COMPLETED;
    }
    (*cinfo->inputctl->finish_input_pass)(cinfo);
    return JPEG_SCAN_COMPLETED;
}

/* orig 0x44B670: a multi-scan file's output: one iMCU row inverse-transformed from the coefficient arrays, input
 * consumed first while the output would get ahead of it */
static int decompress_data(j_decompress_ptr cinfo, JSAMPIMAGE output_buf)
{
    my_coef_ptr coef = (my_coef_ptr)cinfo->coef;
    JDIMENSION last_iMCU_row = cinfo->total_iMCU_rows - 1;
    JDIMENSION block_num;
    int ci, block_row, block_rows;
    JBLOCKARRAY buffer;
    JBLOCKROW buffer_ptr;
    JSAMPARRAY output_ptr;
    JDIMENSION output_col;
    jpeg_component_info *compptr;
    inverse_DCT_method_ptr inverse_DCT;

    while (cinfo->input_scan_number < cinfo->output_scan_number ||
           (cinfo->input_scan_number == cinfo->output_scan_number && cinfo->input_iMCU_row <= cinfo->output_iMCU_row)) {
        if ((*cinfo->inputctl->consume_input)(cinfo) == JPEG_SUSPENDED)
            return JPEG_SUSPENDED;
    }
    for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
        if (!compptr->component_needed)
            continue;
        buffer = (*cinfo->mem->access_virt_barray)((j_common_ptr)cinfo, coef->whole_image[ci],
                                                   cinfo->output_iMCU_row * compptr->v_samp_factor,
                                                   (JDIMENSION)compptr->v_samp_factor, 0);
        if (cinfo->output_iMCU_row < last_iMCU_row)
            block_rows = compptr->v_samp_factor;
        else {
            block_rows = (int)(compptr->height_in_blocks % compptr->v_samp_factor);
            if (block_rows == 0)
                block_rows = compptr->v_samp_factor;
        }
        inverse_DCT = cinfo->idct->inverse_DCT[ci];
        output_ptr = output_buf[ci];
        for (block_row = 0; block_row < block_rows; block_row++) {
            buffer_ptr = buffer[block_row];
            output_col = 0;
            for (block_num = 0; block_num < compptr->width_in_blocks; block_num++) {
                (*inverse_DCT)(cinfo, compptr, (JCOEFPTR)buffer_ptr, output_ptr, output_col);
                buffer_ptr++;
                output_col += compptr->DCT_scaled_size;
            }
            output_ptr += compptr->DCT_scaled_size;
        }
    }
    if (++(cinfo->output_iMCU_row) < cinfo->total_iMCU_rows)
        return JPEG_ROW_COMPLETED;
    return JPEG_SCAN_COMPLETED;
}

/* orig 0x44B830: smoothing helps only for a progressive file whose low AC coefficients are still incomplete (and
 * every quantization value it needs is known); the current coef_bits latched for it */
static boolean smoothing_ok(j_decompress_ptr cinfo)
{
    my_coef_ptr coef = (my_coef_ptr)cinfo->coef;
    boolean smoothing_useful = 0;
    int ci, coefi;
    jpeg_component_info *compptr;
    JQUANT_TBL *qtable;
    int *coef_bits;
    int *coef_bits_latch;

    if (!cinfo->progressive_mode || cinfo->coef_bits == NULL)
        return 0;
    if (coef->coef_bits_latch == NULL)
        coef->coef_bits_latch = (int *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                                  cinfo->num_components * (SAVED_COEFS * sizeof(int)));
    coef_bits_latch = coef->coef_bits_latch;
    for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
        if ((qtable = compptr->quant_table) == NULL)
            return 0;
        if (qtable->quantval[0] == 0 || qtable->quantval[1] == 0 || qtable->quantval[8] == 0 ||
            qtable->quantval[16] == 0 || qtable->quantval[9] == 0 || qtable->quantval[2] == 0)
            return 0;
        coef_bits = cinfo->coef_bits[ci];
        if (coef_bits[0] < 0)
            return 0;
        for (coefi = 1; coefi <= 5; coefi++) {
            coef_bits_latch[coefi] = coef_bits[coefi];
            if (coef_bits[coefi] != 0)
                smoothing_useful = 1;
        }
        coef_bits_latch += SAVED_COEFS;
    }
    return smoothing_useful;
}

/* one estimated AC coefficient (k) from the neighbourhood's DC values, its quantization value Q */
#define SMOOTH_AC(k, numerator, Q)                                  \
    if ((Al = coef_bits[k]) != 0 && workspace[AC_POS_##k] == 0) {   \
        num = (numerator);                                          \
        if (num >= 0) {                                             \
            pred = (int)(((Q << 7) + num) / (Q << 8));              \
            if (Al > 0 && pred >= (1 << Al))                        \
                pred = (1 << Al) - 1;                               \
        } else {                                                    \
            pred = (int)(((Q << 7) - num) / (Q << 8));              \
            if (Al > 0 && pred >= (1 << Al))                        \
                pred = (1 << Al) - 1;                               \
            pred = -pred;                                           \
        }                                                           \
        workspace[AC_POS_##k] = (JCOEF)pred;                        \
    }
#define AC_POS_1 1
#define AC_POS_2 8
#define AC_POS_3 16
#define AC_POS_4 9
#define AC_POS_5 2

/* orig 0x44B950: as decompress_data, but missing low-frequency AC coefficients estimated from the DC values of the
 * 3x3 block neighbourhood */
static int decompress_smooth_data(j_decompress_ptr cinfo, JSAMPIMAGE output_buf)
{
    my_coef_ptr coef = (my_coef_ptr)cinfo->coef;
    JDIMENSION last_iMCU_row = cinfo->total_iMCU_rows - 1;
    int DC1, DC2, DC3, DC4, DC5, DC6, DC7, DC8, DC9;
    JDIMENSION block_num, last_block_column;
    int ci, block_row, block_rows, access_rows;
    JBLOCKARRAY buffer;
    JBLOCKROW buffer_ptr, prev_block_row, next_block_row;
    JSAMPARRAY output_ptr;
    JDIMENSION output_col;
    jpeg_component_info *compptr;
    inverse_DCT_method_ptr inverse_DCT;
    boolean first_row, last_row;
    JBLOCK workspace;
    int *coef_bits;
    JQUANT_TBL *quanttbl;
    long Q00, Q01, Q02, Q10, Q11, Q20, num;
    int Al, pred;

    while (cinfo->input_scan_number <= cinfo->output_scan_number && !cinfo->inputctl->eoi_reached) {
        if (cinfo->input_scan_number == cinfo->output_scan_number) {
            int delta = (cinfo->Ss == 0) ? 1 : 0;
            if (cinfo->input_iMCU_row > cinfo->output_iMCU_row + delta)
                break;
        }
        if ((*cinfo->inputctl->consume_input)(cinfo) == JPEG_SUSPENDED)
            return JPEG_SUSPENDED;
    }
    for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
        if (!compptr->component_needed)
            continue;
        if (cinfo->output_iMCU_row < last_iMCU_row) {
            block_rows = compptr->v_samp_factor;
            access_rows = block_rows * 2;
            last_row = 0;
        } else {
            block_rows = (int)(compptr->height_in_blocks % compptr->v_samp_factor);
            if (block_rows == 0)
                block_rows = compptr->v_samp_factor;
            access_rows = block_rows;
            last_row = 1;
        }
        if (cinfo->output_iMCU_row > 0) {
            access_rows += compptr->v_samp_factor;
            buffer = (*cinfo->mem->access_virt_barray)((j_common_ptr)cinfo, coef->whole_image[ci],
                                                       (cinfo->output_iMCU_row - 1) * compptr->v_samp_factor,
                                                       (JDIMENSION)access_rows, 0);
            buffer += compptr->v_samp_factor;
            first_row = 0;
        } else {
            buffer = (*cinfo->mem->access_virt_barray)((j_common_ptr)cinfo, coef->whole_image[ci], (JDIMENSION)0,
                                                       (JDIMENSION)access_rows, 0);
            first_row = 1;
        }
        coef_bits = coef->coef_bits_latch + (ci * SAVED_COEFS);
        quanttbl = compptr->quant_table;
        Q00 = quanttbl->quantval[0];
        Q01 = quanttbl->quantval[1];
        Q10 = quanttbl->quantval[8];
        Q20 = quanttbl->quantval[16];
        Q11 = quanttbl->quantval[9];
        Q02 = quanttbl->quantval[2];
        inverse_DCT = cinfo->idct->inverse_DCT[ci];
        output_ptr = output_buf[ci];
        for (block_row = 0; block_row < block_rows; block_row++) {
            buffer_ptr = buffer[block_row];
            if (first_row && block_row == 0)
                prev_block_row = buffer_ptr;
            else
                prev_block_row = buffer[block_row - 1];
            if (last_row && block_row == block_rows - 1)
                next_block_row = buffer_ptr;
            else
                next_block_row = buffer[block_row + 1];
            DC1 = DC2 = DC3 = (int)prev_block_row[0][0];
            DC4 = DC5 = DC6 = (int)buffer_ptr[0][0];
            DC7 = DC8 = DC9 = (int)next_block_row[0][0];
            output_col = 0;
            last_block_column = compptr->width_in_blocks - 1;
            for (block_num = 0; block_num <= last_block_column; block_num++) {
                jcopy_block_row(buffer_ptr, (JBLOCKROW)workspace, (JDIMENSION)1);
                if (block_num < last_block_column) {
                    DC3 = (int)prev_block_row[1][0];
                    DC6 = (int)buffer_ptr[1][0];
                    DC9 = (int)next_block_row[1][0];
                }
                SMOOTH_AC(1, 36 * Q00 * (DC4 - DC6), Q01)
                SMOOTH_AC(2, 36 * Q00 * (DC2 - DC8), Q10)
                SMOOTH_AC(3, 9 * Q00 * (DC2 + DC8 - 2 * DC5), Q20)
                SMOOTH_AC(4, 5 * Q00 * (DC1 - DC3 - DC7 + DC9), Q11)
                SMOOTH_AC(5, 9 * Q00 * (DC4 + DC6 - 2 * DC5), Q02)
                (*inverse_DCT)(cinfo, compptr, (JCOEFPTR)workspace, output_ptr, output_col);
                DC1 = DC2;
                DC2 = DC3;
                DC4 = DC5;
                DC5 = DC6;
                DC7 = DC8;
                DC8 = DC9;
                buffer_ptr++, prev_block_row++, next_block_row++;
                output_col += compptr->DCT_scaled_size;
            }
            output_ptr += compptr->DCT_scaled_size;
        }
    }
    if (++(cinfo->output_iMCU_row) < cinfo->total_iMCU_rows)
        return JPEG_ROW_COMPLETED;
    return JPEG_SCAN_COMPLETED;
}

/* orig 0x44B000: the controller (pool 1): whole-image coefficient arrays for a multi-scan file (three iMCU rows
 * accessible for a progressive one, for smoothing), else one MCU's blocks */
void jinit_d_coef_controller(j_decompress_ptr cinfo, boolean need_full_buffer)
{
    my_coef_ptr coef;

    coef = (my_coef_ptr)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE, sizeof(my_coef_controller));
    cinfo->coef = (struct jpeg_d_coef_controller *)coef;
    coef->pub.start_input_pass = start_input_pass;
    coef->pub.start_output_pass = start_output_pass;
    coef->coef_bits_latch = NULL;
    if (need_full_buffer) {
        int ci, access_rows;
        jpeg_component_info *compptr;

        for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
            access_rows = compptr->v_samp_factor;
            if (cinfo->progressive_mode)
                access_rows *= 3;
            coef->whole_image[ci] = (*cinfo->mem->request_virt_barray)(
                (j_common_ptr)cinfo, JPOOL_IMAGE, 1,
                (JDIMENSION)jround_up((long)compptr->width_in_blocks, (long)compptr->h_samp_factor),
                (JDIMENSION)jround_up((long)compptr->height_in_blocks, (long)compptr->v_samp_factor),
                (JDIMENSION)access_rows);
        }
        coef->pub.consume_data = consume_data;
        coef->pub.decompress_data = decompress_data;
        coef->pub.coef_arrays = coef->whole_image;
    } else {
        JBLOCKROW buffer;
        int i;

        buffer = (JBLOCKROW)(*cinfo->mem->alloc_large)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                       D_MAX_BLOCKS_IN_MCU * sizeof(JBLOCK));
        for (i = 0; i < D_MAX_BLOCKS_IN_MCU; i++)
            coef->MCU_buffer[i] = buffer + i;
        coef->pub.consume_data = dummy_consume_data;
        coef->pub.decompress_data = decompress_onepass;
        coef->pub.coef_arrays = NULL;
    }
}
