/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's marker reader (jdmarker; orig 0x447F10-0x449B7F): finding
 * markers, reading the frame and scan headers and the table segments (DQT, DHT, DAC, DRI), the JFIF and Adobe APP
 * markers, restart markers and resynchronisation. Every read can suspend (the ALIBI memory source never does).
 * Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and
 * many of its comments follow the library's own (NOTICES.md); the structures are matching/jpegint.h. */
#include "jpegint.h"

enum {
    M_SOF0 = 0xC0, M_SOF1 = 0xC1, M_SOF2 = 0xC2, M_SOF3 = 0xC3, M_SOF5 = 0xC5, M_SOF6 = 0xC6,
    M_SOF7 = 0xC7, M_JPG = 0xC8, M_SOF9 = 0xC9, M_SOF10 = 0xCA, M_SOF11 = 0xCB, M_SOF13 = 0xCD,
    M_SOF14 = 0xCE, M_SOF15 = 0xCF, M_DHT = 0xC4, M_DAC = 0xCC, M_RST0 = 0xD0, M_RST7 = 0xD7,
    M_SOI = 0xD8, M_EOI = 0xD9, M_SOS = 0xDA, M_DQT = 0xDB, M_DNL = 0xDC, M_DRI = 0xDD,
    M_APP0 = 0xE0, M_APP15 = 0xEF, M_COM = 0xFE, M_TEM = 0x01,
};

/* trace codes (6a's order) */
enum {
    JTRC_ADOBE = 0x4B, JTRC_APP0 = 0x4C, JTRC_APP14 = 0x4D, JTRC_DAC = 0x4E, JTRC_DHT = 0x4F,
    JTRC_DQT = 0x50, JTRC_DRI = 0x51, JTRC_EOI = 0x54, JTRC_HUFFBITS = 0x55, JTRC_JFIF = 0x56,
    JTRC_JFIF_BADTHUMBNAILSIZE = 0x57, JTRC_JFIF_MINOR = 0x58, JTRC_JFIF_THUMBNAIL = 0x59,
    JTRC_MISC_MARKER = 0x5A, JTRC_PARMLESS_MARKER = 0x5B, JTRC_QUANTVALS = 0x5C,
    JTRC_RECOVERY_ACTION = 0x60, JTRC_RST = 0x61, JTRC_SOF = 0x63, JTRC_SOF_COMPONENT = 0x64,
    JTRC_SOI = 0x65, JTRC_SOS = 0x66, JTRC_SOS_COMPONENT = 0x67, JTRC_SOS_PARAMS = 0x68,
};

/* ---- source access with suspension (return FALSE when the source has no data) ---- */
#define INPUT_VARS(cinfo)                                       \
    jpeg_source_mgr *datasrc = (cinfo)->src;                    \
    const JOCTET *next_input_byte = datasrc->next_input_byte;   \
    size_t bytes_in_buffer = datasrc->bytes_in_buffer
#define INPUT_SYNC(cinfo)                                       \
    (datasrc->next_input_byte = next_input_byte, datasrc->bytes_in_buffer = bytes_in_buffer)
#define INPUT_RELOAD(cinfo)                                     \
    (next_input_byte = datasrc->next_input_byte, bytes_in_buffer = datasrc->bytes_in_buffer)
#define MAKE_BYTE_AVAIL(cinfo)                                  \
    do {                                                        \
        if (bytes_in_buffer == 0) {                             \
            if (!(*datasrc->fill_input_buffer)(cinfo))          \
                return 0;                                       \
            INPUT_RELOAD(cinfo);                                \
        }                                                       \
    } while (0)
#define INPUT_BYTE(cinfo, V)                                    \
    do {                                                        \
        MAKE_BYTE_AVAIL(cinfo);                                 \
        bytes_in_buffer--;                                      \
        V = *next_input_byte++;                                 \
    } while (0)
#define INPUT_2BYTES(cinfo, V)                                  \
    do {                                                        \
        MAKE_BYTE_AVAIL(cinfo);                                 \
        bytes_in_buffer--;                                      \
        V = ((unsigned int)*next_input_byte++) << 8;            \
        MAKE_BYTE_AVAIL(cinfo);                                 \
        bytes_in_buffer--;                                      \
        V += *next_input_byte++;                                \
    } while (0)


/* orig 0x448AA0: SOI: reset the per-image marker state */
static boolean get_soi(j_decompress_ptr cinfo)
{
    int i;

    TRACEMS(cinfo, 1, JTRC_SOI);
    if (cinfo->marker->saw_SOI)
        ERREXIT(cinfo, JERR_SOI_DUPLICATE);
    for (i = 0; i < NUM_ARITH_TBLS; i++) {
        cinfo->arith_dc_L[i] = 0;
        cinfo->arith_dc_U[i] = 1;
        cinfo->arith_ac_K[i] = 5;
    }
    cinfo->restart_interval = 0;
    cinfo->jpeg_color_space = JCS_UNKNOWN;
    cinfo->CCIR601_sampling = 0;
    cinfo->saw_JFIF_marker = 0;
    cinfo->density_unit = 0;
    cinfo->X_density = 1;
    cinfo->Y_density = 1;
    cinfo->saw_Adobe_marker = 0;
    cinfo->Adobe_transform = 0;
    cinfo->marker->saw_SOI = 1;
    return 1;
}

/* orig 0x448B50: SOFn frame header */
static boolean get_sof(j_decompress_ptr cinfo, boolean is_prog, boolean is_arith)
{
    int32_t length;
    int c, ci;
    jpeg_component_info *compptr;
    INPUT_VARS(cinfo);

    cinfo->progressive_mode = is_prog;
    cinfo->arith_code = is_arith;
    INPUT_2BYTES(cinfo, length);
    INPUT_BYTE(cinfo, cinfo->data_precision);
    INPUT_2BYTES(cinfo, cinfo->image_height);
    INPUT_2BYTES(cinfo, cinfo->image_width);
    INPUT_BYTE(cinfo, cinfo->num_components);
    length -= 8;
    TRACEMS4(cinfo, 1, JTRC_SOF, cinfo->unread_marker, (int)cinfo->image_width, (int)cinfo->image_height,
             cinfo->num_components);
    if (cinfo->marker->saw_SOF)
        ERREXIT(cinfo, JERR_SOF_DUPLICATE);
    if (cinfo->image_height <= 0 || cinfo->image_width <= 0 || cinfo->num_components <= 0)
        ERREXIT(cinfo, JERR_EMPTY_IMAGE);
    if (length != cinfo->num_components * 3)
        ERREXIT(cinfo, JERR_BAD_LENGTH);
    if (cinfo->comp_info == NULL)
        cinfo->comp_info = (*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                      cinfo->num_components * sizeof(jpeg_component_info));
    for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
        compptr->component_index = ci;
        INPUT_BYTE(cinfo, compptr->component_id);
        INPUT_BYTE(cinfo, c);
        compptr->h_samp_factor = (c >> 4) & 15;
        compptr->v_samp_factor = c & 15;
        INPUT_BYTE(cinfo, compptr->quant_tbl_no);
        TRACEMS4(cinfo, 1, JTRC_SOF_COMPONENT, compptr->component_id, compptr->h_samp_factor,
                 compptr->v_samp_factor, compptr->quant_tbl_no);
    }
    cinfo->marker->saw_SOF = 1;
    INPUT_SYNC(cinfo);
    return 1;
}

/* orig 0x448E70: SOS scan header */
static boolean get_sos(j_decompress_ptr cinfo)
{
    int32_t length;
    int i, ci, n, c, cc;
    jpeg_component_info *compptr;
    INPUT_VARS(cinfo);
    if (!cinfo->marker->saw_SOF)
        ERREXIT(cinfo, JERR_SOS_NO_SOF);
    INPUT_2BYTES(cinfo, length);
    INPUT_BYTE(cinfo, n);
    if (length != (n * 2 + 6) || n < 1 || n > MAX_COMPS_IN_SCAN)
        ERREXIT(cinfo, JERR_BAD_LENGTH);
    TRACEMS1(cinfo, 1, JTRC_SOS, n);
    cinfo->comps_in_scan = n;
    for (i = 0; i < n; i++) {
        INPUT_BYTE(cinfo, cc);
        INPUT_BYTE(cinfo, c);
        for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++)
            if (cc == compptr->component_id)
                goto id_found;
        ERREXIT1(cinfo, JERR_BAD_COMPONENT_ID, cc);
    id_found:
        cinfo->cur_comp_info[i] = compptr;
        compptr->dc_tbl_no = (c >> 4) & 15;
        compptr->ac_tbl_no = c & 15;
        TRACEMS3(cinfo, 1, JTRC_SOS_COMPONENT, cc, compptr->dc_tbl_no, compptr->ac_tbl_no);
    }
    INPUT_BYTE(cinfo, c);
    cinfo->Ss = c;
    INPUT_BYTE(cinfo, c);
    cinfo->Se = c;
    INPUT_BYTE(cinfo, c);
    cinfo->Ah = (c >> 4) & 15;
    cinfo->Al = c & 15;
    TRACEMS4(cinfo, 1, JTRC_SOS_PARAMS, cinfo->Ss, cinfo->Se, cinfo->Ah, cinfo->Al);
    cinfo->marker->next_restart_num = 0;
    cinfo->input_scan_number++;
    INPUT_SYNC(cinfo);
    return 1;
}

/* orig 0x449190: DAC (arithmetic conditioning; stored although arithmetic decoding is
 * not compiled in) */
static boolean get_dac(j_decompress_ptr cinfo)
{
    int32_t length;
    int index, val;
    INPUT_VARS(cinfo);
    INPUT_2BYTES(cinfo, length);
    length -= 2;
    while (length > 0) {
        INPUT_BYTE(cinfo, index);
        INPUT_BYTE(cinfo, val);
        length -= 2;
        TRACEMS2(cinfo, 1, JTRC_DAC, index, val);
        if (index < 0 || index >= 2 * NUM_ARITH_TBLS)
            ERREXIT1(cinfo, JERR_DAC_INDEX, index);
        if (index >= NUM_ARITH_TBLS) {
            cinfo->arith_ac_K[index - NUM_ARITH_TBLS] = (uint8_t)val;
        } else {
            cinfo->arith_dc_L[index] = (uint8_t)(val & 0x0F);
            cinfo->arith_dc_U[index] = (uint8_t)(val >> 4);
            if (cinfo->arith_dc_L[index] > cinfo->arith_dc_U[index])
                ERREXIT1(cinfo, JERR_DAC_VALUE, val);
        }
    }
    INPUT_SYNC(cinfo);
    return 1;
}

/* orig 0x449330: DHT. Original bug, kept: huffval is not set to anything first and only count bytes are read into
 * it, but all 256 are copied into the table */
static boolean get_dht(j_decompress_ptr cinfo)
{
    int32_t length;
    uint8_t bits[17];
    uint8_t huffval[256];
    int i, index, count;
    JHUFF_TBL **htblptr;
    INPUT_VARS(cinfo);
    INPUT_2BYTES(cinfo, length);
    length -= 2;
    while (length > 0) {
        INPUT_BYTE(cinfo, index);
        TRACEMS1(cinfo, 1, JTRC_DHT, index);
        bits[0] = 0;
        count = 0;
        for (i = 1; i <= 16; i++) {
            INPUT_BYTE(cinfo, bits[i]);
            count += bits[i];
        }
        length -= 1 + 16;
        TRACEMS8(cinfo, 2, JTRC_HUFFBITS, bits[1], bits[2], bits[3], bits[4], bits[5], bits[6], bits[7], bits[8]);
        TRACEMS8(cinfo, 2, JTRC_HUFFBITS, bits[9], bits[10], bits[11], bits[12], bits[13], bits[14], bits[15],
                 bits[16]);
        if (count > 256 || count > length)
            ERREXIT(cinfo, JERR_DHT_COUNTS);
        for (i = 0; i < count; i++)
            INPUT_BYTE(cinfo, huffval[i]);
        length -= count;
        if (index & 0x10) {
            index -= 0x10;
            htblptr = &cinfo->ac_huff_tbl_ptrs[index];
        } else {
            htblptr = &cinfo->dc_huff_tbl_ptrs[index];
        }
        if (index < 0 || index >= NUM_HUFF_TBLS)
            ERREXIT1(cinfo, JERR_DHT_INDEX, index);
        if (*htblptr == NULL)
            *htblptr = jpeg_alloc_huff_table((j_common_ptr)cinfo);
        memcpy((*htblptr)->bits, bits, sizeof((*htblptr)->bits));
        memcpy((*htblptr)->huffval, huffval, sizeof((*htblptr)->huffval));
    }
    INPUT_SYNC(cinfo);
    return 1;
}

/* orig 0x449690: DQT; 16-bit tables when the precision nibble is set */
static boolean get_dqt(j_decompress_ptr cinfo)
{
    int32_t length;
    int n, i, prec;
    unsigned int tmp;
    JQUANT_TBL *quant_ptr;
    INPUT_VARS(cinfo);
    INPUT_2BYTES(cinfo, length);
    length -= 2;
    while (length > 0) {
        INPUT_BYTE(cinfo, n);
        prec = n >> 4;
        n &= 0x0F;
        TRACEMS2(cinfo, 1, JTRC_DQT, n, prec);
        if (n >= NUM_QUANT_TBLS)
            ERREXIT1(cinfo, JERR_DQT_INDEX, n);
        if (cinfo->quant_tbl_ptrs[n] == NULL)
            cinfo->quant_tbl_ptrs[n] = jpeg_alloc_quant_table((j_common_ptr)cinfo);
        quant_ptr = cinfo->quant_tbl_ptrs[n];
        for (i = 0; i < DCTSIZE2; i++) {
            if (prec)
                INPUT_2BYTES(cinfo, tmp);
            else
                INPUT_BYTE(cinfo, tmp);
            quant_ptr->quantval[jpeg_natural_order[i]] = (uint16_t)tmp;
        }
        if (cinfo->err->trace_level >= 2) {
            for (i = 0; i < DCTSIZE2; i += 8)
                TRACEMS8(cinfo, 2, JTRC_QUANTVALS, quant_ptr->quantval[i], quant_ptr->quantval[i + 1],
                         quant_ptr->quantval[i + 2], quant_ptr->quantval[i + 3], quant_ptr->quantval[i + 4],
                         quant_ptr->quantval[i + 5], quant_ptr->quantval[i + 6], quant_ptr->quantval[i + 7]);
        }
        length -= DCTSIZE2 + 1;
        if (prec)
            length -= DCTSIZE2;
    }
    INPUT_SYNC(cinfo);
    return 1;
}

/* orig 0x449920: DRI */
static boolean get_dri(j_decompress_ptr cinfo)
{
    int32_t length;
    unsigned int tmp;
    INPUT_VARS(cinfo);
    INPUT_2BYTES(cinfo, length);
    if (length != 4)
        ERREXIT(cinfo, JERR_BAD_LENGTH);
    INPUT_2BYTES(cinfo, tmp);
    TRACEMS1(cinfo, 1, JTRC_DRI, (int)tmp);
    cinfo->restart_interval = tmp;
    INPUT_SYNC(cinfo);
    return 1;
}

/* orig 0x4481C0: APP0, JFIF header */
#define JFIF_LEN 14
static boolean get_app0(j_decompress_ptr cinfo)
{
    int32_t length;
    uint8_t b[JFIF_LEN];
    int buffp;
    INPUT_VARS(cinfo);
    INPUT_2BYTES(cinfo, length);
    length -= 2;
    if (length >= JFIF_LEN) {
        for (buffp = 0; buffp < JFIF_LEN; buffp++)
            INPUT_BYTE(cinfo, b[buffp]);
        length -= JFIF_LEN;
        if (b[0] == 'J' && b[1] == 'F' && b[2] == 'I' && b[3] == 'F' && b[4] == 0) {
            if (b[5] != 1)
                WARNMS2(cinfo, JWRN_JFIF_MAJOR, b[5], b[6]);
            else if (b[6] > 2)
                TRACEMS2(cinfo, 1, JTRC_JFIF_MINOR, b[5], b[6]);
            cinfo->saw_JFIF_marker = 1;
            cinfo->density_unit = b[7];
            cinfo->X_density = (uint16_t)((b[8] << 8) + b[9]);
            cinfo->Y_density = (uint16_t)((b[10] << 8) + b[11]);
            TRACEMS3(cinfo, 1, JTRC_JFIF, cinfo->X_density, cinfo->Y_density, cinfo->density_unit);
            if (b[12] | b[13])
                TRACEMS2(cinfo, 1, JTRC_JFIF_THUMBNAIL, b[12], b[13]);
            if (length != (int32_t)b[12] * (int32_t)b[13] * 3)
                TRACEMS1(cinfo, 1, JTRC_JFIF_BADTHUMBNAILSIZE, (int)length);
        } else {
            TRACEMS1(cinfo, 1, JTRC_APP0, (int)length + JFIF_LEN);
        }
    } else {
        TRACEMS1(cinfo, 1, JTRC_APP0, (int)length);
    }
    INPUT_SYNC(cinfo);
    if (length > 0)
        (*cinfo->src->skip_input_data)(cinfo, (long)length);
    return 1;
}

/* orig 0x448470: APP14, Adobe marker */
#define ADOBE_LEN 12
static boolean get_app14(j_decompress_ptr cinfo)
{
    int32_t length;
    uint8_t b[ADOBE_LEN];
    int buffp;
    INPUT_VARS(cinfo);
    INPUT_2BYTES(cinfo, length);
    length -= 2;
    if (length >= ADOBE_LEN) {
        for (buffp = 0; buffp < ADOBE_LEN; buffp++)
            INPUT_BYTE(cinfo, b[buffp]);
        length -= ADOBE_LEN;
        if (b[0] == 'A' && b[1] == 'd' && b[2] == 'o' && b[3] == 'b' && b[4] == 'e') {
            unsigned int version = (b[5] << 8) + b[6], flags0 = (b[7] << 8) + b[8], flags1 = (b[9] << 8) + b[10];
            unsigned int transform = b[11];
            TRACEMS4(cinfo, 1, JTRC_ADOBE, (int)version, (int)flags0, (int)flags1, (int)transform);
            cinfo->saw_Adobe_marker = 1;
            cinfo->Adobe_transform = (uint8_t)transform;
        } else {
            TRACEMS1(cinfo, 1, JTRC_APP14, (int)length + ADOBE_LEN);
        }
    } else {
        TRACEMS1(cinfo, 1, JTRC_APP14, (int)length);
    }
    INPUT_SYNC(cinfo);
    if (length > 0)
        (*cinfo->src->skip_input_data)(cinfo, (long)length);
    return 1;
}

/* orig 0x448660: skip a marker segment we don't care about (also COM/APPn handler) */
static boolean skip_variable(j_decompress_ptr cinfo)
{
    int32_t length;
    INPUT_VARS(cinfo);
    INPUT_2BYTES(cinfo, length);
    TRACEMS2(cinfo, 1, JTRC_MISC_MARKER, cinfo->unread_marker, (int)length);
    INPUT_SYNC(cinfo);
    (*cinfo->src->skip_input_data)(cinfo, (long)length - 2); /* (no check for length < 2) */
    return 1;
}

/* orig 0x448010: find the next marker, counting garbage bytes before it */
static boolean next_marker(j_decompress_ptr cinfo)
{
    int c;
    INPUT_VARS(cinfo);
    for (;;) {
        INPUT_BYTE(cinfo, c);
        while (c != 0xFF) {
            cinfo->marker->discarded_bytes++;
            INPUT_SYNC(cinfo);
            INPUT_BYTE(cinfo, c);
        }
        do
            INPUT_BYTE(cinfo, c);
        while (c == 0xFF);
        if (c != 0)
            break; /* a real marker */
        cinfo->marker->discarded_bytes += 2; /* stuffed FF 00 */
        INPUT_SYNC(cinfo);
    }
    if (cinfo->marker->discarded_bytes != 0) {
        WARNMS2(cinfo, JWRN_EXTRANEOUS_DATA, (int)cinfo->marker->discarded_bytes, c);
        cinfo->marker->discarded_bytes = 0;
    }
    cinfo->unread_marker = c;
    INPUT_SYNC(cinfo);
    return 1;
}

/* orig 0x449A10: the file must start with FF D8 */
static boolean first_marker(j_decompress_ptr cinfo)
{
    int c, c2;
    INPUT_VARS(cinfo);
    INPUT_BYTE(cinfo, c);
    INPUT_BYTE(cinfo, c2);
    if (c != 0xFF || c2 != M_SOI)
        ERREXIT2(cinfo, JERR_NO_SOI, c, c2);
    cinfo->unread_marker = c2;
    INPUT_SYNC(cinfo);
    return 1;
}

/* orig 0x448710: read markers until SOS or EOI */
static int read_markers(j_decompress_ptr cinfo)
{
    for (;;) {
        if (cinfo->unread_marker == 0) {
            if (!cinfo->marker->saw_SOI) {
                if (!first_marker(cinfo))
                    return JPEG_SUSPENDED;
            } else {
                if (!next_marker(cinfo))
                    return JPEG_SUSPENDED;
            }
        }
        switch (cinfo->unread_marker) {
        case M_SOI:
            if (!get_soi(cinfo))
                return JPEG_SUSPENDED;
            break;
        case M_SOF0: /* baseline */
        case M_SOF1: /* extended sequential, Huffman */
            if (!get_sof(cinfo, 0, 0))
                return JPEG_SUSPENDED;
            break;
        case M_SOF2: /* progressive, Huffman */
            if (!get_sof(cinfo, 1, 0))
                return JPEG_SUSPENDED;
            break;
        case M_SOF9: /* extended sequential, arithmetic */
            if (!get_sof(cinfo, 0, 1))
                return JPEG_SUSPENDED;
            break;
        case M_SOF10: /* progressive, arithmetic */
            if (!get_sof(cinfo, 1, 1))
                return JPEG_SUSPENDED;
            break;
        case M_SOF3: case M_SOF5: case M_SOF6: case M_SOF7: case M_JPG:
        case M_SOF11: case M_SOF13: case M_SOF14: case M_SOF15:
            ERREXIT1(cinfo, JERR_SOF_UNSUPPORTED, cinfo->unread_marker);
            break;
        case M_SOS:
            if (!get_sos(cinfo))
                return JPEG_SUSPENDED;
            cinfo->unread_marker = 0;
            return JPEG_REACHED_SOS;
        case M_EOI:
            TRACEMS(cinfo, 1, JTRC_EOI);
            cinfo->unread_marker = 0;
            return JPEG_REACHED_EOI;
        case M_DAC:
            if (!get_dac(cinfo))
                return JPEG_SUSPENDED;
            break;
        case M_DHT:
            if (!get_dht(cinfo))
                return JPEG_SUSPENDED;
            break;
        case M_DQT:
            if (!get_dqt(cinfo))
                return JPEG_SUSPENDED;
            break;
        case M_DRI:
            if (!get_dri(cinfo))
                return JPEG_SUSPENDED;
            break;
        case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: case 0xE5: case 0xE6: case 0xE7:
        case 0xE8: case 0xE9: case 0xEA: case 0xEB: case 0xEC: case 0xED: case 0xEE: case 0xEF:
            if (!(*cinfo->marker->process_APPn[cinfo->unread_marker - M_APP0])(cinfo))
                return JPEG_SUSPENDED;
            break;
        case M_COM:
            if (!(*cinfo->marker->process_COM)(cinfo))
                return JPEG_SUSPENDED;
            break;
        case 0xD0: case 0xD1: case 0xD2: case 0xD3: case 0xD4: case 0xD5: case 0xD6: case 0xD7:
        case M_TEM:
            TRACEMS1(cinfo, 1, JTRC_PARMLESS_MARKER, cinfo->unread_marker);
            break;
        case M_DNL:
            if (!skip_variable(cinfo))
                return JPEG_SUSPENDED;
            break;
        default:
            ERREXIT1(cinfo, JERR_UNKNOWN_MARKER, cinfo->unread_marker);
            break;
        }
        cinfo->unread_marker = 0;
    }
}

/* orig 0x449AB0: expect RSTn with the right n, else let the source resync */
static boolean read_restart_marker(j_decompress_ptr cinfo)
{
    if (cinfo->unread_marker == 0) {
        if (!next_marker(cinfo))
            return 0;
    }
    if (cinfo->unread_marker == M_RST0 + cinfo->marker->next_restart_num) {
        TRACEMS1(cinfo, 3, JTRC_RST, cinfo->marker->next_restart_num);
        cinfo->unread_marker = 0;
    } else {
        if (!(*cinfo->src->resync_to_restart)(cinfo, cinfo->marker->next_restart_num))
            return 0;
    }
    cinfo->marker->next_restart_num = (cinfo->marker->next_restart_num + 1) & 7;
    return 1;
}

/* orig 0x447F10: default resync_to_restart (installed by the ALIBI memory source) */
boolean jpeg_resync_to_restart(j_decompress_ptr cinfo, int desired)
{
    int marker = cinfo->unread_marker;
    int action = 1;
    WARNMS2(cinfo, JWRN_MUST_RESYNC, marker, desired);
    for (;;) {
        if (marker < M_SOF0)
            action = 2; /* invalid marker: discard it */
        else if (marker < M_RST0 || marker > M_RST7)
            action = 3; /* a valid non-restart marker: leave it */
        else {
            if (marker == M_RST0 + ((desired + 1) & 7) || marker == M_RST0 + ((desired + 2) & 7))
                action = 3; /* one of the next two: leave it */
            else if (marker == M_RST0 + ((desired - 1) & 7) || marker == M_RST0 + ((desired - 2) & 7))
                action = 2; /* a prior one: discard it */
            else
                action = 1; /* desired or too far away: take it */
        }
        TRACEMS2(cinfo, 4, JTRC_RECOVERY_ACTION, marker, action);
        switch (action) {
        case 1:
            cinfo->unread_marker = 0;
            return 1;
        case 2:
            if (!next_marker(cinfo))
                return 0;
            marker = cinfo->unread_marker;
            break;
        case 3:
            return 1;
        }
    }
}

/* orig 0x449B40 */
static void reset_marker_reader(j_decompress_ptr cinfo)
{
    cinfo->comp_info = NULL;
    cinfo->input_scan_number = 0;
    cinfo->unread_marker = 0;
    cinfo->marker->saw_SOI = 0;
    cinfo->marker->saw_SOF = 0;
    cinfo->marker->discarded_bytes = 0;
}

/* orig 0x448130: lives in the permanent pool */
void jinit_marker_reader(j_decompress_ptr cinfo)
{
    int i;

    cinfo->marker = (*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT, sizeof(struct jpeg_marker_reader));
    cinfo->marker->reset_marker_reader = reset_marker_reader;
    cinfo->marker->read_markers = read_markers;
    cinfo->marker->read_restart_marker = read_restart_marker;
    cinfo->marker->process_COM = skip_variable;

    for (i = 0; i < 16; i++)
        cinfo->marker->process_APPn[i] = skip_variable;
    cinfo->marker->process_APPn[0] = get_app0;
    cinfo->marker->process_APPn[14] = get_app14;
    reset_marker_reader(cinfo);
}
