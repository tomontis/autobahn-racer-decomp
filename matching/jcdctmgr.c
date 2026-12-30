/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's forward-DCT manager (jcdctmgr; orig 0x456E10-0x45718F, the
 * table at 0x477238): each component's divisor table (the quantizer times 8 for the slow DCT, scaled by the AA&N
 * factors for the fast one), and a row of blocks level-shifted, transformed and quantized (rounded, halves away from
 * zero). Built without the float DCT (error 47). Visual C++ 5.0 Professional SP3 /Ox, compared with ar.bin by
 * tools/matching/cmpfn.py. Its names, structure and many of its comments follow the library's own (NOTICES.md); the
 * structures are matching/jpegint.h and matching/jdct.h. */
#include "jpegint.h"
#include "jdct.h"

/* stand-ins for declarations the original file may have had and this one lacks (how many it had isn't known; the
 * number here is one that gives the original's code): VC5 picks between equivalent operand orders and registers by
 * how many identifiers the file has declared; with 4 or more, start_pass_fdctmgr's fast divisor loop steps through
 * the scale table as in the original (tools/matching/declscan.py). Never defined or used. */
extern int jcdctmgr_decl_1, jcdctmgr_decl_2, jcdctmgr_decl_3, jcdctmgr_decl_4;

typedef void (*forward_DCT_method_ptr)(DCTELEM *data);

typedef struct {
    struct jpeg_forward_dct pub;       /* +0x00 */
    forward_DCT_method_ptr do_dct;     /* +0x08 */
    DCTELEM *divisors[NUM_QUANT_TBLS]; /* +0x0C */
} my_fdct_controller;                  /* 0x1C */

typedef my_fdct_controller *my_fdct_ptr;

#define MULTIPLY16V16(var1, var2) ((var1) * (var2))

/* orig 0x456EB0: each component's table checked (error 51) and its divisors (pool 1, allocated once) */
static void start_pass_fdctmgr(j_compress_ptr cinfo)
{
    my_fdct_ptr fdct = (my_fdct_ptr)cinfo->fdct;
    int ci, qtblno, i;
    jpeg_component_info *compptr;
    JQUANT_TBL *qtbl;
    DCTELEM *dtbl;

    for (ci = 0, compptr = cinfo->comp_info; ci < cinfo->num_components; ci++, compptr++) {
        qtblno = compptr->quant_tbl_no;
        if (qtblno < 0 || qtblno >= NUM_QUANT_TBLS || cinfo->quant_tbl_ptrs[qtblno] == NULL)
            ERREXIT1(cinfo, JERR_NO_QUANT_TABLE, qtblno);
        qtbl = cinfo->quant_tbl_ptrs[qtblno];
        switch (cinfo->dct_method) {
        case JDCT_ISLOW:
            if (fdct->divisors[qtblno] == NULL) {
                fdct->divisors[qtblno] = (DCTELEM *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                                               DCTSIZE2 * sizeof(DCTELEM));
            }
            dtbl = fdct->divisors[qtblno];
            for (i = 0; i < DCTSIZE2; i++) {
                dtbl[i] = ((DCTELEM)qtbl->quantval[i]) << 3;
            }
            break;
        case JDCT_IFAST: {
#define CONST_BITS 14
            /* orig 0x477238: the AA&N scale factors, scaled up by 14 bits */
            static const short aanscales[DCTSIZE2] = {
                16384, 22725, 21407, 19266, 16384, 12873, 8867, 4520,
                22725, 31521, 29692, 26722, 22725, 17855, 12299, 6270,
                21407, 29692, 27969, 25172, 21407, 16819, 11585, 5906,
                19266, 26722, 25172, 22654, 19266, 15137, 10426, 5315,
                16384, 22725, 21407, 19266, 16384, 12873, 8867, 4520,
                12873, 17855, 16819, 15137, 12873, 10114, 6967, 3552,
                8867, 12299, 11585, 10426, 8867, 6967, 4799, 2446,
                4520, 6270, 5906, 5315, 4520, 3552, 2446, 1247
            };

            if (fdct->divisors[qtblno] == NULL) {
                fdct->divisors[qtblno] = (DCTELEM *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE,
                                                                               DCTSIZE2 * sizeof(DCTELEM));
            }
            dtbl = fdct->divisors[qtblno];
            for (i = 0; i < DCTSIZE2; i++) {
                dtbl[i] = (DCTELEM)DESCALE(MULTIPLY16V16((long)qtbl->quantval[i], (long)aanscales[i]), CONST_BITS - 3);
            }
        } break;
        default:
            ERREXIT(cinfo, JERR_NOT_COMPILED);
            break;
        }
    }
}

/* orig 0x456FF0: each block's samples level-shifted into the work area, transformed, and each coefficient divided
 * by its divisor with rounding (0 when smaller) */
static void forward_DCT(j_compress_ptr cinfo, jpeg_component_info *compptr, JSAMPARRAY sample_data,
                        JBLOCKROW coef_blocks, JDIMENSION start_row, JDIMENSION start_col, JDIMENSION num_blocks)
{
    my_fdct_ptr fdct = (my_fdct_ptr)cinfo->fdct;
    forward_DCT_method_ptr do_dct = fdct->do_dct;
    DCTELEM *divisors = fdct->divisors[compptr->quant_tbl_no];
    DCTELEM workspace[DCTSIZE2];
    JDIMENSION bi;

    sample_data += start_row;
    for (bi = 0; bi < num_blocks; bi++, start_col += DCTSIZE) {
        {
            DCTELEM *workspaceptr;
            JSAMPROW elemptr;
            int elemr;

            workspaceptr = workspace;
            for (elemr = 0; elemr < DCTSIZE; elemr++) {
                elemptr = sample_data[elemr] + start_col;
                *workspaceptr++ = *elemptr++ - CENTERJSAMPLE;
                *workspaceptr++ = *elemptr++ - CENTERJSAMPLE;
                *workspaceptr++ = *elemptr++ - CENTERJSAMPLE;
                *workspaceptr++ = *elemptr++ - CENTERJSAMPLE;
                *workspaceptr++ = *elemptr++ - CENTERJSAMPLE;
                *workspaceptr++ = *elemptr++ - CENTERJSAMPLE;
                *workspaceptr++ = *elemptr++ - CENTERJSAMPLE;
                *workspaceptr++ = *elemptr++ - CENTERJSAMPLE;
            }
        }

        (*do_dct)(workspace);

        {
            DCTELEM temp, qval;
            int i;
            JCOEFPTR output_ptr = coef_blocks[bi];

            for (i = 0; i < DCTSIZE2; i++) {
                qval = divisors[i];
                temp = workspace[i];
                if (temp < 0) {
                    temp = -temp;
                    temp += qval >> 1;
                    if (temp >= qval)
                        temp /= qval;
                    else
                        temp = 0;
                    temp = -temp;
                } else {
                    temp += qval >> 1;
                    if (temp >= qval)
                        temp /= qval;
                    else
                        temp = 0;
                }
                output_ptr[i] = (JCOEF)temp;
            }
        }
    }
}

/* orig 0x456E10: the manager (pool 1) with the slow or fast integer DCT (error 47 for the float one), no divisor
 * tables yet */
void jinit_forward_dct(j_compress_ptr cinfo)
{
    my_fdct_ptr fdct;
    int i;

    fdct = (my_fdct_ptr)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_IMAGE, sizeof(my_fdct_controller));
    cinfo->fdct = (struct jpeg_forward_dct *)fdct;
    fdct->pub.start_pass = start_pass_fdctmgr;
    switch (cinfo->dct_method) {
    case JDCT_ISLOW:
        fdct->pub.forward_DCT = forward_DCT;
        fdct->do_dct = jpeg_fdct_islow;
        break;
    case JDCT_IFAST:
        fdct->pub.forward_DCT = forward_DCT;
        fdct->do_dct = jpeg_fdct_ifast;
        break;
    default:
        ERREXIT(cinfo, JERR_NOT_COMPILED);
        break;
    }
    for (i = 0; i < NUM_QUANT_TBLS; i++) {
        fdct->divisors[i] = NULL;
    }
}
