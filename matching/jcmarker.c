/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's marker writer (jcmarker; orig 0x44F010-0x44F92F): SOI, the
 * JFIF and Adobe markers, DQT/DHT/DRI, SOF0/1/2/9, SOS and EOI through the destination manager, one byte at a time.
 * No arithmetic coding in this build (emit_dac is empty). Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin
 * by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md);
 * the structures are matching/jpegint.h. */
#include "jpegint.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders, address forms and
 * registers by how many identifiers the file has declared, and the original saw far more than matching/jpegint.h
 * declares. All 18 functions match with 180 to 400 or more, so the file carries 290. Never defined or used. */
extern int jcmarker_decl_1, jcmarker_decl_2, jcmarker_decl_3, jcmarker_decl_4, jcmarker_decl_5, jcmarker_decl_6,
    jcmarker_decl_7, jcmarker_decl_8, jcmarker_decl_9, jcmarker_decl_10, jcmarker_decl_11, jcmarker_decl_12,
    jcmarker_decl_13, jcmarker_decl_14, jcmarker_decl_15, jcmarker_decl_16, jcmarker_decl_17, jcmarker_decl_18,
    jcmarker_decl_19, jcmarker_decl_20, jcmarker_decl_21, jcmarker_decl_22, jcmarker_decl_23, jcmarker_decl_24,
    jcmarker_decl_25, jcmarker_decl_26, jcmarker_decl_27, jcmarker_decl_28, jcmarker_decl_29, jcmarker_decl_30,
    jcmarker_decl_31, jcmarker_decl_32, jcmarker_decl_33, jcmarker_decl_34, jcmarker_decl_35, jcmarker_decl_36,
    jcmarker_decl_37, jcmarker_decl_38, jcmarker_decl_39, jcmarker_decl_40, jcmarker_decl_41, jcmarker_decl_42,
    jcmarker_decl_43, jcmarker_decl_44, jcmarker_decl_45, jcmarker_decl_46, jcmarker_decl_47, jcmarker_decl_48,
    jcmarker_decl_49, jcmarker_decl_50, jcmarker_decl_51, jcmarker_decl_52, jcmarker_decl_53, jcmarker_decl_54,
    jcmarker_decl_55, jcmarker_decl_56, jcmarker_decl_57, jcmarker_decl_58, jcmarker_decl_59, jcmarker_decl_60,
    jcmarker_decl_61, jcmarker_decl_62, jcmarker_decl_63, jcmarker_decl_64, jcmarker_decl_65, jcmarker_decl_66,
    jcmarker_decl_67, jcmarker_decl_68, jcmarker_decl_69, jcmarker_decl_70, jcmarker_decl_71, jcmarker_decl_72,
    jcmarker_decl_73, jcmarker_decl_74, jcmarker_decl_75, jcmarker_decl_76, jcmarker_decl_77, jcmarker_decl_78,
    jcmarker_decl_79, jcmarker_decl_80, jcmarker_decl_81, jcmarker_decl_82, jcmarker_decl_83, jcmarker_decl_84,
    jcmarker_decl_85, jcmarker_decl_86, jcmarker_decl_87, jcmarker_decl_88, jcmarker_decl_89, jcmarker_decl_90,
    jcmarker_decl_91, jcmarker_decl_92, jcmarker_decl_93, jcmarker_decl_94, jcmarker_decl_95, jcmarker_decl_96,
    jcmarker_decl_97, jcmarker_decl_98, jcmarker_decl_99, jcmarker_decl_100, jcmarker_decl_101, jcmarker_decl_102,
    jcmarker_decl_103, jcmarker_decl_104, jcmarker_decl_105, jcmarker_decl_106, jcmarker_decl_107, jcmarker_decl_108,
    jcmarker_decl_109, jcmarker_decl_110, jcmarker_decl_111, jcmarker_decl_112, jcmarker_decl_113, jcmarker_decl_114,
    jcmarker_decl_115, jcmarker_decl_116, jcmarker_decl_117, jcmarker_decl_118, jcmarker_decl_119, jcmarker_decl_120,
    jcmarker_decl_121, jcmarker_decl_122, jcmarker_decl_123, jcmarker_decl_124, jcmarker_decl_125, jcmarker_decl_126,
    jcmarker_decl_127, jcmarker_decl_128, jcmarker_decl_129, jcmarker_decl_130, jcmarker_decl_131, jcmarker_decl_132,
    jcmarker_decl_133, jcmarker_decl_134, jcmarker_decl_135, jcmarker_decl_136, jcmarker_decl_137, jcmarker_decl_138,
    jcmarker_decl_139, jcmarker_decl_140, jcmarker_decl_141, jcmarker_decl_142, jcmarker_decl_143, jcmarker_decl_144,
    jcmarker_decl_145, jcmarker_decl_146, jcmarker_decl_147, jcmarker_decl_148, jcmarker_decl_149, jcmarker_decl_150,
    jcmarker_decl_151, jcmarker_decl_152, jcmarker_decl_153, jcmarker_decl_154, jcmarker_decl_155, jcmarker_decl_156,
    jcmarker_decl_157, jcmarker_decl_158, jcmarker_decl_159, jcmarker_decl_160, jcmarker_decl_161, jcmarker_decl_162,
    jcmarker_decl_163, jcmarker_decl_164, jcmarker_decl_165, jcmarker_decl_166, jcmarker_decl_167, jcmarker_decl_168,
    jcmarker_decl_169, jcmarker_decl_170, jcmarker_decl_171, jcmarker_decl_172, jcmarker_decl_173, jcmarker_decl_174,
    jcmarker_decl_175, jcmarker_decl_176, jcmarker_decl_177, jcmarker_decl_178, jcmarker_decl_179, jcmarker_decl_180,
    jcmarker_decl_181, jcmarker_decl_182, jcmarker_decl_183, jcmarker_decl_184, jcmarker_decl_185, jcmarker_decl_186,
    jcmarker_decl_187, jcmarker_decl_188, jcmarker_decl_189, jcmarker_decl_190, jcmarker_decl_191, jcmarker_decl_192,
    jcmarker_decl_193, jcmarker_decl_194, jcmarker_decl_195, jcmarker_decl_196, jcmarker_decl_197, jcmarker_decl_198,
    jcmarker_decl_199, jcmarker_decl_200, jcmarker_decl_201, jcmarker_decl_202, jcmarker_decl_203, jcmarker_decl_204,
    jcmarker_decl_205, jcmarker_decl_206, jcmarker_decl_207, jcmarker_decl_208, jcmarker_decl_209, jcmarker_decl_210,
    jcmarker_decl_211, jcmarker_decl_212, jcmarker_decl_213, jcmarker_decl_214, jcmarker_decl_215, jcmarker_decl_216,
    jcmarker_decl_217, jcmarker_decl_218, jcmarker_decl_219, jcmarker_decl_220, jcmarker_decl_221, jcmarker_decl_222,
    jcmarker_decl_223, jcmarker_decl_224, jcmarker_decl_225, jcmarker_decl_226, jcmarker_decl_227, jcmarker_decl_228,
    jcmarker_decl_229, jcmarker_decl_230, jcmarker_decl_231, jcmarker_decl_232, jcmarker_decl_233, jcmarker_decl_234,
    jcmarker_decl_235, jcmarker_decl_236, jcmarker_decl_237, jcmarker_decl_238, jcmarker_decl_239, jcmarker_decl_240,
    jcmarker_decl_241, jcmarker_decl_242, jcmarker_decl_243, jcmarker_decl_244, jcmarker_decl_245, jcmarker_decl_246,
    jcmarker_decl_247, jcmarker_decl_248, jcmarker_decl_249, jcmarker_decl_250, jcmarker_decl_251, jcmarker_decl_252,
    jcmarker_decl_253, jcmarker_decl_254, jcmarker_decl_255, jcmarker_decl_256, jcmarker_decl_257, jcmarker_decl_258,
    jcmarker_decl_259, jcmarker_decl_260, jcmarker_decl_261, jcmarker_decl_262, jcmarker_decl_263, jcmarker_decl_264,
    jcmarker_decl_265, jcmarker_decl_266, jcmarker_decl_267, jcmarker_decl_268, jcmarker_decl_269, jcmarker_decl_270,
    jcmarker_decl_271, jcmarker_decl_272, jcmarker_decl_273, jcmarker_decl_274, jcmarker_decl_275, jcmarker_decl_276,
    jcmarker_decl_277, jcmarker_decl_278, jcmarker_decl_279, jcmarker_decl_280, jcmarker_decl_281, jcmarker_decl_282,
    jcmarker_decl_283, jcmarker_decl_284, jcmarker_decl_285, jcmarker_decl_286, jcmarker_decl_287, jcmarker_decl_288,
    jcmarker_decl_289, jcmarker_decl_290;

typedef enum {
    M_SOF0 = 0xc0, M_SOF1 = 0xc1, M_SOF2 = 0xc2, M_DHT = 0xc4, M_SOF9 = 0xc9,
    M_SOI = 0xd8, M_EOI = 0xd9, M_SOS = 0xda, M_DQT = 0xdb, M_DRI = 0xdd,
    M_APP0 = 0xe0, M_APP14 = 0xee
} JPEG_MARKER;

#define JTRC_16BIT_TABLES 74

/* orig 0x44F0E0: one byte into the destination buffer, emptied when full; error 22 (can't suspend) */
static void emit_byte(j_compress_ptr cinfo, int val)
{
    struct jpeg_destination_mgr *dest = cinfo->dest;

    *(dest->next_output_byte)++ = (JOCTET)val;
    if (--dest->free_in_buffer == 0) {
        if (!(*dest->empty_output_buffer)(cinfo))
            ERREXIT(cinfo, JERR_CANT_SUSPEND);
    }
}

/* orig 0x44F120 */
static void emit_marker(j_compress_ptr cinfo, JPEG_MARKER mark)
{
    emit_byte(cinfo, 0xFF);
    emit_byte(cinfo, (int)mark);
}

/* orig 0x44F150: big-endian */
static void emit_2bytes(j_compress_ptr cinfo, int value)
{
    emit_byte(cinfo, (value >> 8) & 0xFF);
    emit_byte(cinfo, value & 0xFF);
}

/* orig 0x44F430: a DQT for one table unless sent; returns 1 when it needs 16-bit precision (computed either way);
 * error 51 (no such table) */
static int emit_dqt(j_compress_ptr cinfo, int index)
{
    JQUANT_TBL *qtbl = cinfo->quant_tbl_ptrs[index];
    int prec;
    int i;

    if (qtbl == NULL)
        ERREXIT1(cinfo, JERR_NO_QUANT_TABLE, index);
    prec = 0;
    for (i = 0; i < DCTSIZE2; i++) {
        if (qtbl->quantval[i] > 255)
            prec = 1;
    }
    if (!qtbl->sent_table) {
        emit_marker(cinfo, M_DQT);
        emit_2bytes(cinfo, prec ? DCTSIZE2 * 2 + 1 + 2 : DCTSIZE2 + 1 + 2);
        emit_byte(cinfo, index + (prec << 4));
        for (i = 0; i < DCTSIZE2; i++) {
            unsigned int qval = qtbl->quantval[jpeg_natural_order[i]];
            if (prec)
                emit_byte(cinfo, (int)(qval >> 8));
            emit_byte(cinfo, (int)(qval & 0xFF));
        }
        qtbl->sent_table = 1;
    }
    return prec;
}

/* orig 0x44F690: a DHT for one table unless sent (AC tables as index + 0x10); error 49 (no such table) */
static void emit_dht(j_compress_ptr cinfo, int index, boolean is_ac)
{
    JHUFF_TBL *htbl;
    int length, i;

    if (is_ac) {
        htbl = cinfo->ac_huff_tbl_ptrs[index];
        index += 0x10;
    } else {
        htbl = cinfo->dc_huff_tbl_ptrs[index];
    }
    if (htbl == NULL)
        ERREXIT1(cinfo, JERR_NO_HUFF_TABLE, index);
    if (!htbl->sent_table) {
        emit_marker(cinfo, M_DHT);
        length = 0;
        for (i = 1; i <= 16; i++)
            length += htbl->bits[i];
        emit_2bytes(cinfo, length + 2 + 1 + 16);
        emit_byte(cinfo, index);
        for (i = 1; i <= 16; i++)
            emit_byte(cinfo, htbl->bits[i]);
        for (i = 0; i < length; i++)
            emit_byte(cinfo, htbl->huffval[i]);
        htbl->sent_table = 1;
    }
}

/* orig 0x44F760: arithmetic conditioning tables: none in this build */
static void emit_dac(j_compress_ptr cinfo)
{
}

/* orig 0x44F770 */
static void emit_dri(j_compress_ptr cinfo)
{
    emit_marker(cinfo, M_DRI);
    emit_2bytes(cinfo, 4);
    emit_2bytes(cinfo, (int)cinfo->restart_interval);
}

/* orig 0x44F510: SOF with the frame's components; error 40 (image too big for 16 bits, signed compares) */
static void emit_sof(j_compress_ptr cinfo, JPEG_MARKER code)
{
    int ci;
    jpeg_component_info *compptr;

    emit_marker(cinfo, code);
    emit_2bytes(cinfo, 3 * cinfo->num_components + 2 + 5 + 1);
    if ((long)cinfo->image_height > 65535L || (long)cinfo->image_width > 65535L)
        ERREXIT1(cinfo, JERR_IMAGE_TOO_BIG, (unsigned int)65535);
    emit_byte(cinfo, cinfo->data_precision);
    emit_2bytes(cinfo, (int)cinfo->image_height);
    emit_2bytes(cinfo, (int)cinfo->image_width);
    emit_byte(cinfo, cinfo->num_components);
    for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
        emit_byte(cinfo, compptr->component_id);
        emit_byte(cinfo, (compptr->h_samp_factor << 4) + compptr->v_samp_factor);
        emit_byte(cinfo, compptr->quant_tbl_no);
    }
}

/* orig 0x44F7A0: SOS with the scan's components and tables (progressive scans name only the table they use) */
static void emit_sos(j_compress_ptr cinfo)
{
    int i, td, ta;
    jpeg_component_info *compptr;

    emit_marker(cinfo, M_SOS);
    emit_2bytes(cinfo, 2 * cinfo->comps_in_scan + 2 + 1 + 3);
    emit_byte(cinfo, cinfo->comps_in_scan);
    for (i = 0; i < cinfo->comps_in_scan; i++) {
        compptr = cinfo->cur_comp_info[i];
        emit_byte(cinfo, compptr->component_id);
        td = compptr->dc_tbl_no;
        ta = compptr->ac_tbl_no;
        if (cinfo->progressive_mode) {
            if (cinfo->Ss == 0) {
                ta = 0;
                if (cinfo->Ah != 0 && !cinfo->arith_code)
                    td = 0;
            } else {
                td = 0;
            }
        }
        emit_byte(cinfo, (td << 4) + ta);
    }
    emit_byte(cinfo, cinfo->Ss);
    emit_byte(cinfo, cinfo->Se);
    emit_byte(cinfo, (cinfo->Ah << 4) + cinfo->Al);
}

/* orig 0x44F1C0: JFIF APP0, version 1.01, no thumbnail */
static void emit_jfif_app0(j_compress_ptr cinfo)
{
    emit_marker(cinfo, M_APP0);
    emit_2bytes(cinfo, 2 + 4 + 1 + 2 + 1 + 2 + 2 + 1 + 1);
    emit_byte(cinfo, 0x4A);
    emit_byte(cinfo, 0x46);
    emit_byte(cinfo, 0x49);
    emit_byte(cinfo, 0x46);
    emit_byte(cinfo, 0);
    emit_byte(cinfo, 1);
    emit_byte(cinfo, 1);
    emit_byte(cinfo, cinfo->density_unit);
    emit_2bytes(cinfo, (int)cinfo->X_density);
    emit_2bytes(cinfo, (int)cinfo->Y_density);
    emit_byte(cinfo, 0);
    emit_byte(cinfo, 0);
}

/* orig 0x44F280: Adobe APP14, version 100, transform 1 for YCbCr, 2 for YCCK, else 0 */
static void emit_adobe_app14(j_compress_ptr cinfo)
{
    emit_marker(cinfo, M_APP14);
    emit_2bytes(cinfo, 2 + 5 + 2 + 2 + 2 + 1);
    emit_byte(cinfo, 0x41);
    emit_byte(cinfo, 0x64);
    emit_byte(cinfo, 0x6F);
    emit_byte(cinfo, 0x62);
    emit_byte(cinfo, 0x65);
    emit_2bytes(cinfo, 100);
    emit_2bytes(cinfo, 0);
    emit_2bytes(cinfo, 0);
    switch (cinfo->jpeg_color_space) {
    case JCS_YCbCr:
        emit_byte(cinfo, 1);
        break;
    case JCS_YCCK:
        emit_byte(cinfo, 2);
        break;
    default:
        emit_byte(cinfo, 0);
        break;
    }
}

/* orig 0x44F080: any marker with its data; nothing for more than 65533 bytes */
static void write_any_marker(j_compress_ptr cinfo, int marker, const JOCTET *dataptr, unsigned int datalen)
{
    if (datalen <= (unsigned int)65533) {
        emit_marker(cinfo, (JPEG_MARKER)marker);
        emit_2bytes(cinfo, (int)(datalen + 2));
        while (datalen--) {
            emit_byte(cinfo, *dataptr);
            dataptr++;
        }
    }
}

/* orig 0x44F180: SOI, then the JFIF and Adobe markers when wanted */
static void write_file_header(j_compress_ptr cinfo)
{
    emit_marker(cinfo, M_SOI);
    if (cinfo->write_JFIF_header)
        emit_jfif_app0(cinfo);
    if (cinfo->write_Adobe_marker)
        emit_adobe_app14(cinfo);
}

/* orig 0x44F330: every component's DQT, then SOF9, SOF2, SOF0 (baseline: 8-bit, tables 0-1, 8-bit quantisers) or
 * SOF1 */
static void write_frame_header(j_compress_ptr cinfo)
{
    int ci, prec;
    boolean is_baseline;
    jpeg_component_info *compptr;

    prec = 0;
    for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
        prec += emit_dqt(cinfo, compptr->quant_tbl_no);
    }
    if (cinfo->arith_code || cinfo->progressive_mode || cinfo->data_precision != 8) {
        is_baseline = 0;
    } else {
        is_baseline = 1;
        for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
            if (compptr->dc_tbl_no > 1 || compptr->ac_tbl_no > 1)
                is_baseline = 0;
        }
        if (prec && is_baseline) {
            is_baseline = 0;
            TRACEMS(cinfo, 0, JTRC_16BIT_TABLES);
        }
    }
    if (cinfo->arith_code) {
        emit_sof(cinfo, M_SOF9);
    } else {
        if (cinfo->progressive_mode)
            emit_sof(cinfo, M_SOF2);
        else if (is_baseline)
            emit_sof(cinfo, M_SOF0);
        else
            emit_sof(cinfo, M_SOF1);
    }
}

/* orig 0x44F5E0: the scan's DHTs (progressive: the DC one on a first DC scan, none on a DC refinement scan, the AC one
 * on an AC scan), DRI when restarts are on, SOS */
static void write_scan_header(j_compress_ptr cinfo)
{
    int i;
    jpeg_component_info *compptr;

    if (cinfo->arith_code) {
        emit_dac(cinfo);
    } else {
        for (i = 0; i < cinfo->comps_in_scan; i++) {
            compptr = cinfo->cur_comp_info[i];
            if (cinfo->progressive_mode) {
                if (cinfo->Ss == 0) {
                    if (cinfo->Ah == 0)
                        emit_dht(cinfo, compptr->dc_tbl_no, 0);
                } else {
                    emit_dht(cinfo, compptr->ac_tbl_no, 1);
                }
            } else {
                emit_dht(cinfo, compptr->dc_tbl_no, 0);
                emit_dht(cinfo, compptr->ac_tbl_no, 1);
            }
        }
    }
    if (cinfo->restart_interval)
        emit_dri(cinfo);
    emit_sos(cinfo);
}

/* orig 0x44F890 */
static void write_file_trailer(j_compress_ptr cinfo)
{
    emit_marker(cinfo, M_EOI);
}

/* orig 0x44F8B0: SOI, every defined DQT and (unless arithmetic) DHT, EOI */
static void write_tables_only(j_compress_ptr cinfo)
{
    int i;

    emit_marker(cinfo, M_SOI);
    for (i = 0; i < NUM_QUANT_TBLS; i++) {
        if (cinfo->quant_tbl_ptrs[i] != NULL)
            (void)emit_dqt(cinfo, i);
    }
    if (!cinfo->arith_code) {
        for (i = 0; i < NUM_HUFF_TBLS; i++) {
            if (cinfo->dc_huff_tbl_ptrs[i] != NULL)
                emit_dht(cinfo, i, 0);
            if (cinfo->ac_huff_tbl_ptrs[i] != NULL)
                emit_dht(cinfo, i, 1);
        }
    }
    emit_marker(cinfo, M_EOI);
}

/* orig 0x44F010: the writer (pool 1): its six methods, no private state */
void jinit_marker_writer(j_compress_ptr cinfo)
{
    cinfo->marker = (struct jpeg_marker_writer *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                                            sizeof(struct jpeg_marker_writer));
    cinfo->marker->write_any_marker = write_any_marker;
    cinfo->marker->write_file_header = write_file_header;
    cinfo->marker->write_frame_header = write_frame_header;
    cinfo->marker->write_scan_header = write_scan_header;
    cinfo->marker->write_file_trailer = write_file_trailer;
    cinfo->marker->write_tables_only = write_tables_only;
}
