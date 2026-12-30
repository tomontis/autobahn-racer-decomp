/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's compressor state, shared by matching/deflate.c and trees.c only,
 * as the library's own private header is: the tree and state layouts, checked against ar.bin. The names, the
 * structure and many of the comments follow the library's own (NOTICES.md). */
#ifndef DEFLATE_H
#define DEFLATE_H

#include "zlib.h"

#define LENGTH_CODES 29
#define LITERALS 256
#define L_CODES (LITERALS + 1 + LENGTH_CODES)
#define D_CODES 30
#define BL_CODES 19
#define HEAP_SIZE (2 * L_CODES + 1)
#define MAX_BITS 15

#define INIT_STATE 42
#define BUSY_STATE 113
#define FINISH_STATE 666

/* a tree node: frequency or code, then parent or length */
typedef struct ct_data_s {
    union {
        ush freq;
        ush code;
    } fc;
    union {
        ush dad;
        ush len;
    } dl;
} ct_data;

#define Freq fc.freq
#define Code fc.code
#define Dad dl.dad
#define Len dl.len

typedef struct static_tree_desc_s static_tree_desc;

typedef struct tree_desc_s {
    ct_data *dyn_tree;           /* +0x00 */
    int max_code;                /* +0x04 */
    static_tree_desc *stat_desc; /* +0x08 */
} tree_desc;                     /* 0x0C */

typedef ush Pos;
typedef Pos Posf;
typedef unsigned IPos;

typedef struct internal_state {
    z_streamp strm;                     /* +0x0000 */
    int status;                         /* +0x0004 */
    Bytef *pending_buf;                 /* +0x0008 */
    Bytef *pending_out;                 /* +0x000C */
    int pending;                        /* +0x0010 */
    int noheader;                       /* +0x0014 */
    Byte data_type;                     /* +0x0018 */
    Byte method;                        /* +0x0019 */
    int last_flush;                     /* +0x001C */
    uInt w_size;                        /* +0x0020 */
    uInt w_bits;                        /* +0x0024 */
    uInt w_mask;                        /* +0x0028 */
    Bytef *window;                      /* +0x002C */
    ulg window_size;                    /* +0x0030 */
    Posf *prev;                         /* +0x0034 */
    Posf *head;                         /* +0x0038 */
    uInt ins_h;                         /* +0x003C */
    uInt hash_size;                     /* +0x0040 */
    uInt hash_bits;                     /* +0x0044 */
    uInt hash_mask;                     /* +0x0048 */
    uInt hash_shift;                    /* +0x004C */
    long block_start;                   /* +0x0050 */
    uInt match_length;                  /* +0x0054 */
    IPos prev_match;                    /* +0x0058 */
    int match_available;                /* +0x005C */
    uInt strstart;                      /* +0x0060 */
    uInt match_start;                   /* +0x0064 */
    uInt lookahead;                     /* +0x0068 */
    uInt prev_length;                   /* +0x006C */
    uInt max_chain_length;              /* +0x0070 */
    uInt max_lazy_match;                /* +0x0074 */
    int level;                          /* +0x0078 */
    int strategy;                       /* +0x007C */
    uInt good_match;                    /* +0x0080 */
    int nice_match;                     /* +0x0084 */
    struct ct_data_s dyn_ltree[HEAP_SIZE];       /* +0x0088 */
    struct ct_data_s dyn_dtree[2 * D_CODES + 1]; /* +0x097C */
    struct ct_data_s bl_tree[2 * BL_CODES + 1];  /* +0x0A70 */
    struct tree_desc_s l_desc;          /* +0x0B0C */
    struct tree_desc_s d_desc;          /* +0x0B18 */
    struct tree_desc_s bl_desc;         /* +0x0B24 */
    ush bl_count[MAX_BITS + 1];         /* +0x0B30 */
    int heap[2 * L_CODES + 1];          /* +0x0B50 */
    int heap_len;                       /* +0x1444 */
    int heap_max;                       /* +0x1448 */
    uch depth[2 * L_CODES + 1];         /* +0x144C */
    uchf *l_buf;                        /* +0x168C */
    uInt lit_bufsize;                   /* +0x1690 */
    uInt last_lit;                      /* +0x1694 */
    ushf *d_buf;                        /* +0x1698 */
    ulg opt_len;                        /* +0x169C */
    ulg static_len;                     /* +0x16A0 */
    ulg compressed_len;                 /* +0x16A4 */
    uInt matches;                       /* +0x16A8 */
    int last_eob_len;                   /* +0x16AC */
    ush bi_buf;                         /* +0x16B0 */
    int bi_valid;                       /* +0x16B4 */
} deflate_state;                        /* 0x16B8 */

#define put_byte(s, c) \
    {                  \
        s->pending_buf[s->pending++] = (c); \
    }

#define MIN_LOOKAHEAD (MAX_MATCH + MIN_MATCH + 1)
#define MAX_DIST(s) ((s)->w_size - MIN_LOOKAHEAD)

void _tr_init(deflate_state *s);
int _tr_tally(deflate_state *s, unsigned dist, unsigned lc);
ulg _tr_flush_block(deflate_state *s, charf *buf, ulg stored_len, int eof);
void _tr_align(deflate_state *s);
void _tr_stored_block(deflate_state *s, charf *buf, ulg stored_len, int eof);

#endif
