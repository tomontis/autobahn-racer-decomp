/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: the bundled IJG libjpeg 6a's Huffman decoding interface, shared by the sequential and
 * progressive decoders (matching/jdhuff.c, jdphuff.c) only, as the library's own private header is: the derived
 * tables' builder, the bit-buffer refill and the slow decoder, and the bit-reading macros around them (the
 * structures are in matching/jpegint.h). The names, the structure and many of the comments follow the library's own
 * (NOTICES.md). */
#ifndef JDHUFF_H
#define JDHUFF_H

#define HUFF_LOOKAHEAD 8
#define MIN_GET_BITS 25

void jpeg_make_d_derived_tbl(j_decompress_ptr cinfo, JHUFF_TBL *htbl, d_derived_tbl **pdtbl);
boolean jpeg_fill_bit_buffer(bitread_working_state *state, long get_buffer, int bits_left, int nbits);
int jpeg_huff_decode(bitread_working_state *state, long get_buffer, int bits_left, d_derived_tbl *htbl, int min_bits);

/* a decoder's local copy of the bit reader: get_buffer and bits_left in registers, the rest in br_state */
#define BITREAD_STATE_VARS \
    long get_buffer;       \
    int bits_left;         \
    bitread_working_state br_state

#define BITREAD_LOAD_STATE(cinfop, permstate)                       \
    br_state.cinfo = cinfop;                                        \
    br_state.next_input_byte = cinfop->src->next_input_byte;        \
    br_state.bytes_in_buffer = cinfop->src->bytes_in_buffer;        \
    br_state.unread_marker = cinfop->unread_marker;                 \
    get_buffer = permstate.get_buffer;                              \
    bits_left = permstate.bits_left;                                \
    br_state.printed_eod_ptr = &permstate.printed_eod

#define BITREAD_SAVE_STATE(cinfop, permstate)                       \
    cinfop->src->next_input_byte = br_state.next_input_byte;        \
    cinfop->src->bytes_in_buffer = br_state.bytes_in_buffer;        \
    cinfop->unread_marker = br_state.unread_marker;                 \
    permstate.get_buffer = get_buffer;                              \
    permstate.bits_left = bits_left

/* at least nbits in the buffer, else the failure action (suspension) */
#define CHECK_BIT_BUFFER(state, nbits, action)                                  \
    {                                                                           \
        if (bits_left < (nbits)) {                                              \
            if (!jpeg_fill_bit_buffer(&(state), get_buffer, bits_left, nbits)) {\
                action;                                                         \
            }                                                                   \
            get_buffer = (state).get_buffer;                                    \
            bits_left = (state).bits_left;                                      \
        }                                                                       \
    }

#define GET_BITS(nbits) (((int)(get_buffer >> (bits_left -= (nbits)))) & ((1 << (nbits)) - 1))
#define PEEK_BITS(nbits) (((int)(get_buffer >> (bits_left - (nbits)))) & ((1 << (nbits)) - 1))
#define DROP_BITS(nbits) (bits_left -= (nbits))

/* one symbol: the 8-bit lookahead table, else (or with fewer than 8 bits left) the slow decoder from slowlabel */
#define HUFF_DECODE(result, state, htbl, failaction, slowlabel)                 \
    {                                                                           \
        int nb, look;                                                           \
        if (bits_left < HUFF_LOOKAHEAD) {                                       \
            if (!jpeg_fill_bit_buffer(&state, get_buffer, bits_left, 0)) {      \
                failaction;                                                     \
            }                                                                   \
            get_buffer = state.get_buffer;                                      \
            bits_left = state.bits_left;                                        \
            if (bits_left < HUFF_LOOKAHEAD) {                                   \
                nb = 1;                                                         \
                goto slowlabel;                                                 \
            }                                                                   \
        }                                                                       \
        look = PEEK_BITS(HUFF_LOOKAHEAD);                                       \
        if ((nb = htbl->look_nbits[look]) != 0) {                               \
            DROP_BITS(nb);                                                      \
            result = htbl->look_sym[look];                                      \
        } else {                                                                \
            nb = HUFF_LOOKAHEAD + 1;                                            \
        slowlabel:                                                              \
            if ((result = jpeg_huff_decode(&state, get_buffer, bits_left, htbl, nb)) < 0) { \
                failaction;                                                     \
            }                                                                   \
            get_buffer = state.get_buffer;                                      \
            bits_left = state.bits_left;                                        \
        }                                                                       \
    }

#endif
