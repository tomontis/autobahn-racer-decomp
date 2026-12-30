/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's sequential Huffman entropy encoder (jchuff; orig
 * 0x456660-0x456E0F): the derived code tables, a bit buffer emptied a byte at a time with 0xFF stuffing, the DC
 * difference and run/size AC codes of each block, and restart markers. Built without table optimisation (gathering
 * statistics is error 47, not compiled). Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * structures are matching/jpegint.h and matching/jchuff.h. */
#include "jpegint.h"
#include "jchuff.h"

#define JPEG_RST0 0xD0 /* the first restart marker */

/* the bit buffer and DC predictions, saved between MCUs */
typedef struct {
    long put_buffer;                    /* +0x00 */
    int put_bits;                       /* +0x04 */
    int last_dc_val[MAX_COMPS_IN_SCAN]; /* +0x08 */
} savable_state;                        /* 0x18 */

#define ASSIGN_STATE(dest, src) ((dest) = (src))

typedef struct {
    struct jpeg_entropy_encoder pub;               /* +0x00 */
    savable_state saved;                           /* +0x0C */
    unsigned int restarts_to_go;                   /* +0x24 */
    int next_restart_num;                          /* +0x28 */
    c_derived_tbl *dc_derived_tbls[NUM_HUFF_TBLS]; /* +0x2C */
    c_derived_tbl *ac_derived_tbls[NUM_HUFF_TBLS]; /* +0x3C */
} huff_entropy_encoder;                            /* 0x4C */

typedef huff_entropy_encoder *huff_entropy_ptr;

/* an MCU's working copy of the destination and state */
typedef struct {
    JOCTET *next_output_byte; /* +0x00 */
    size_t free_in_buffer;    /* +0x04 */
    savable_state cur;        /* +0x08 */
    j_compress_ptr cinfo;     /* +0x20 */
} working_state;              /* 0x24 */

static boolean encode_mcu_huff(j_compress_ptr cinfo, JBLOCKROW *MCU_data);
static void finish_pass_huff(j_compress_ptr cinfo);

/* orig 0x4567D0: the methods (error 47 for statistics gathering); each scan component's tables checked (error 49)
 * and derived, its DC prediction cleared; the bit buffer empty and the restart count from the interval */
static void start_pass_huff(j_compress_ptr cinfo, boolean gather_statistics)
{
    huff_entropy_ptr entropy = (huff_entropy_ptr)cinfo->entropy;
    int ci, dctbl, actbl;
    jpeg_component_info *compptr;

    if (gather_statistics) {
        ERREXIT(cinfo, JERR_NOT_COMPILED);
    } else {
        entropy->pub.encode_mcu = encode_mcu_huff;
        entropy->pub.finish_pass = finish_pass_huff;
    }
    for (ci = 0; ci < cinfo->comps_in_scan; ci++) {
        compptr = cinfo->cur_comp_info[ci];
        dctbl = compptr->dc_tbl_no;
        actbl = compptr->ac_tbl_no;
        if (dctbl < 0 || dctbl >= NUM_HUFF_TBLS || (cinfo->dc_huff_tbl_ptrs[dctbl] == NULL && !gather_statistics))
            ERREXIT1(cinfo, JERR_NO_HUFF_TABLE, dctbl);
        if (actbl < 0 || actbl >= NUM_HUFF_TBLS || (cinfo->ac_huff_tbl_ptrs[actbl] == NULL && !gather_statistics))
            ERREXIT1(cinfo, JERR_NO_HUFF_TABLE, actbl);
        if (gather_statistics) {
        } else {
            jpeg_make_c_derived_tbl(cinfo, cinfo->dc_huff_tbl_ptrs[dctbl], &entropy->dc_derived_tbls[dctbl]);
            jpeg_make_c_derived_tbl(cinfo, cinfo->ac_huff_tbl_ptrs[actbl], &entropy->ac_derived_tbls[actbl]);
        }
        entropy->saved.last_dc_val[ci] = 0;
    }
    entropy->saved.put_buffer = 0;
    entropy->saved.put_bits = 0;
    entropy->restarts_to_go = cinfo->restart_interval;
    entropy->next_restart_num = 0;
}

/* orig 0x456660: a table's codes (pool 1, allocated once) from its code-length counts, codes assigned in length
 * order; symbols without one get length 0 */
void jpeg_make_c_derived_tbl(j_compress_ptr cinfo, JHUFF_TBL *htbl, c_derived_tbl **pdtbl)
{
    c_derived_tbl *dtbl;
    int p, i, l, lastp, si;
    char huffsize[257];
    unsigned int huffcode[257];
    unsigned int code;

    if (*pdtbl == NULL)
        *pdtbl = (c_derived_tbl *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE, sizeof(c_derived_tbl));
    dtbl = *pdtbl;

    p = 0;
    for (l = 1; l <= 16; l++) {
        for (i = 1; i <= (int)htbl->bits[l]; i++)
            huffsize[p++] = (char)l;
    }
    huffsize[p] = 0;
    lastp = p;

    code = 0;
    si = huffsize[0];
    p = 0;
    while (huffsize[p]) {
        while (((int)huffsize[p]) == si) {
            huffcode[p++] = code;
            code++;
        }
        code <<= 1;
        si++;
    }

    memset(dtbl->ehufsi, 0, sizeof(dtbl->ehufsi));
    for (p = 0; p < lastp; p++) {
        dtbl->ehufco[htbl->huffval[p]] = huffcode[p];
        dtbl->ehufsi[htbl->huffval[p]] = huffsize[p];
    }
}

/* one byte out; the buffer emptied when full, action on suspension */
#define emit_byte(state, val, action)                \
    {                                                \
        *(state)->next_output_byte++ = (JOCTET)(val); \
        if (--(state)->free_in_buffer == 0)          \
            if (!dump_buffer(state)) {               \
                action;                              \
            }                                        \
    }

/* orig 0x456CA0: the destination emptied; FALSE when it suspends */
static boolean dump_buffer(working_state *state)
{
    struct jpeg_destination_mgr *dest = state->cinfo->dest;

    if (!(*dest->empty_output_buffer)(state->cinfo))
        return 0;
    state->next_output_byte = dest->next_output_byte;
    state->free_in_buffer = dest->free_in_buffer;
    return 1;
}

/* orig 0x456BC0: size bits of code appended (error 39 for a symbol without a code), whole bytes emitted with a 0
 * after each 0xFF */
static boolean emit_bits(working_state *state, unsigned int code, int size)
{
    long put_buffer = (long)code;
    int put_bits = state->cur.put_bits;

    if (size == 0)
        ERREXIT(state->cinfo, JERR_HUFF_MISSING_CODE);
    put_buffer &= (((long)1) << size) - 1;
    put_bits += size;
    put_buffer <<= 24 - put_bits;
    put_buffer |= state->cur.put_buffer;
    while (put_bits >= 8) {
        int c = (int)((put_buffer >> 16) & 0xFF);

        emit_byte(state, c, return 0);
        if (c == 0xFF) {
            emit_byte(state, 0, return 0);
        }
        put_buffer <<= 8;
        put_bits -= 8;
    }
    state->cur.put_buffer = put_buffer;
    state->cur.put_bits = put_bits;
    return 1;
}

/* orig 0x456D60: the last byte filled with 1 bits */
static boolean flush_bits(working_state *state)
{
    if (!emit_bits(state, 0x7F, 7))
        return 0;
    state->cur.put_buffer = 0;
    state->cur.put_bits = 0;
    return 1;
}

/* orig 0x456A60: one block: the DC difference's size code and bits, then the AC coefficients in zigzag order as
 * run/size codes (0xF0 for each 16 zeros) and bits, and an end-of-block code after trailing zeros */
static boolean encode_one_block(working_state *state, JCOEFPTR block, int last_dc_val, c_derived_tbl *dctbl,
                                c_derived_tbl *actbl)
{
    int temp, temp2;
    int nbits;
    int k, r, i;

    temp = temp2 = block[0] - last_dc_val;
    if (temp < 0) {
        temp = -temp;
        temp2--;
    }
    nbits = 0;
    while (temp) {
        nbits++;
        temp >>= 1;
    }
    if (!emit_bits(state, dctbl->ehufco[nbits], dctbl->ehufsi[nbits]))
        return 0;
    if (nbits)
        if (!emit_bits(state, (unsigned int)temp2, nbits))
            return 0;

    r = 0;
    for (k = 1; k < DCTSIZE2; k++) {
        if ((temp = block[jpeg_natural_order[k]]) == 0) {
            r++;
        } else {
            while (r > 15) {
                if (!emit_bits(state, actbl->ehufco[0xF0], actbl->ehufsi[0xF0]))
                    return 0;
                r -= 16;
            }
            temp2 = temp;
            if (temp < 0) {
                temp = -temp;
                temp2--;
            }
            nbits = 1;
            while ((temp >>= 1))
                nbits++;
            i = (r << 4) + nbits;
            if (!emit_bits(state, actbl->ehufco[i], actbl->ehufsi[i]))
                return 0;
            if (!emit_bits(state, (unsigned int)temp2, nbits))
                return 0;
            r = 0;
        }
    }
    if (r > 0)
        if (!emit_bits(state, actbl->ehufco[0], actbl->ehufsi[0]))
            return 0;
    return 1;
}

/* orig 0x456CD0: the bit buffer flushed, an RSTn marker, the DC predictions cleared */
static boolean emit_restart(working_state *state, int restart_num)
{
    int ci;

    if (!flush_bits(state))
        return 0;
    emit_byte(state, 0xFF, return 0);
    emit_byte(state, JPEG_RST0 + restart_num, return 0);
    for (ci = 0; ci < state->cinfo->comps_in_scan; ci++)
        state->cur.last_dc_val[ci] = 0;
    return 1;
}

/* orig 0x456920: one MCU on a working copy of the state (a restart marker first when one is due), kept only when
 * every block went through; then the restart count */
static boolean encode_mcu_huff(j_compress_ptr cinfo, JBLOCKROW *MCU_data)
{
    huff_entropy_ptr entropy = (huff_entropy_ptr)cinfo->entropy;
    working_state state;
    int blkn, ci;
    jpeg_component_info *compptr;

    state.next_output_byte = cinfo->dest->next_output_byte;
    state.free_in_buffer = cinfo->dest->free_in_buffer;
    ASSIGN_STATE(state.cur, entropy->saved);
    state.cinfo = cinfo;
    if (cinfo->restart_interval) {
        if (entropy->restarts_to_go == 0)
            if (!emit_restart(&state, entropy->next_restart_num))
                return 0;
    }
    for (blkn = 0; blkn < cinfo->blocks_in_MCU; blkn++) {
        ci = cinfo->MCU_membership[blkn];
        compptr = cinfo->cur_comp_info[ci];
        if (!encode_one_block(&state, MCU_data[blkn][0], state.cur.last_dc_val[ci],
                              entropy->dc_derived_tbls[compptr->dc_tbl_no],
                              entropy->ac_derived_tbls[compptr->ac_tbl_no]))
            return 0;
        state.cur.last_dc_val[ci] = MCU_data[blkn][0][0];
    }
    cinfo->dest->next_output_byte = state.next_output_byte;
    cinfo->dest->free_in_buffer = state.free_in_buffer;
    ASSIGN_STATE(entropy->saved, state.cur);
    if (cinfo->restart_interval) {
        if (entropy->restarts_to_go == 0) {
            entropy->restarts_to_go = cinfo->restart_interval;
            entropy->next_restart_num++;
            entropy->next_restart_num &= 7;
        }
        entropy->restarts_to_go--;
    }
    return 1;
}

/* orig 0x456D90: the bit buffer flushed into the destination (error 22, can't suspend) */
static void finish_pass_huff(j_compress_ptr cinfo)
{
    huff_entropy_ptr entropy = (huff_entropy_ptr)cinfo->entropy;
    working_state state;

    state.next_output_byte = cinfo->dest->next_output_byte;
    state.free_in_buffer = cinfo->dest->free_in_buffer;
    ASSIGN_STATE(state.cur, entropy->saved);
    state.cinfo = cinfo;
    if (!flush_bits(&state))
        ERREXIT(cinfo, JERR_CANT_SUSPEND);
    cinfo->dest->next_output_byte = state.next_output_byte;
    cinfo->dest->free_in_buffer = state.free_in_buffer;
    ASSIGN_STATE(entropy->saved, state.cur);
}

/* orig 0x456790: the encoder (pool 1), no derived tables yet */
void jinit_huff_encoder(j_compress_ptr cinfo)
{
    huff_entropy_ptr entropy;
    int i;

    entropy = (huff_entropy_ptr)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                           sizeof(huff_entropy_encoder));
    cinfo->entropy = (struct jpeg_entropy_encoder *)entropy;
    entropy->pub.start_pass = start_pass_huff;
    for (i = 0; i < NUM_HUFF_TBLS; i++) {
        entropy->dc_derived_tbls[i] = entropy->ac_derived_tbls[i] = NULL;
    }
}
