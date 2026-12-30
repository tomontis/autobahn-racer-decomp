/* From zlib 1.0.4, Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler. Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled zlib 1.0.4's Huffman coding (trees.c; orig 0x44FCE0-0x4534FF, the constant
 * tables at 0x485CD8-0x485E73, the tables built at run time at 0x5BC080-0x5BC96B): the static tables, the dynamic
 * trees with their length limit, the run-length coding of the code lengths, stored/static/dynamic block selection
 * and the bit output, least significant bit first through a 16-bit buffer. Visual C++ 5.0 Professional SP3 /Od,
 * compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its comments follow the
 * library's own (NOTICES.md); the structures are matching/zlib.h and matching/deflate.h. */
#include "deflate.h"

#define MAX_BL_BITS 7
#define END_BLOCK 256
#define REP_3_6 16
#define REPZ_3_10 17
#define REPZ_11_138 18

/* orig 0x485CD8: extra bits per length code */
static int extra_lbits[LENGTH_CODES] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                        2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};

/* orig 0x485D50: extra bits per distance code */
static int extra_dbits[D_CODES] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6,
                                   6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

/* orig 0x485DC8: extra bits per bit-length code */
static int extra_blbits[BL_CODES] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 3, 7};

/* orig 0x485E18: the order in which the bit-length code lengths are sent */
static uch bl_order[BL_CODES] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

/* the bit buffer's size */
#define Buf_size (8 * 2 * sizeof(char))

/* built once by tr_static_init */
static ct_data static_ltree[L_CODES + 2];             /* orig 0x5BC3F8 */
static ct_data static_dtree[D_CODES];                 /* orig 0x5BC878 */
static uch dist_code[512];                            /* orig 0x5BC1F8 */
static uch length_code[MAX_MATCH - MIN_MATCH + 1];    /* orig 0x5BC080 */
static int base_length[LENGTH_CODES];                 /* orig 0x5BC180 */
static int base_dist[D_CODES];                        /* orig 0x5BC8F0 */

struct static_tree_desc_s {
    ct_data *static_tree; /* static tree or NULL */
    intf *extra_bits;     /* extra bits for each code or NULL */
    int extra_base;       /* base index for extra_bits */
    int elems;            /* max number of elements in the tree */
    int max_length;       /* max bit length for the codes */
};

/* orig 0x485E30, 0x485E48, 0x485E60 */
static static_tree_desc static_l_desc = {static_ltree, extra_lbits, LITERALS + 1, L_CODES, MAX_BITS};
static static_tree_desc static_d_desc = {static_dtree, extra_dbits, 0, D_CODES, MAX_BITS};
static static_tree_desc static_bl_desc = {(ct_data *)0, extra_blbits, 0, BL_CODES, MAX_BL_BITS};

static void tr_static_init(void);
static void init_block(deflate_state *s);
static void pqdownheap(deflate_state *s, ct_data *tree, int k);
static void gen_bitlen(deflate_state *s, tree_desc *desc);
static void gen_codes(ct_data *tree, int max_code, ushf *bl_count);
static void build_tree(deflate_state *s, tree_desc *desc);
static void scan_tree(deflate_state *s, ct_data *tree, int max_code);
static void send_tree(deflate_state *s, ct_data *tree, int max_code);
static int build_bl_tree(deflate_state *s);
static void send_all_trees(deflate_state *s, int lcodes, int dcodes, int blcodes);
static void compress_block(deflate_state *s, ct_data *ltree, ct_data *dtree);
static void set_data_type(deflate_state *s);
static unsigned bi_reverse(unsigned code, int len);
static void bi_windup(deflate_state *s);
static void bi_flush(deflate_state *s);
static void copy_block(deflate_state *s, charf *buf, unsigned len, int header);

#define send_code(s, c, tree) send_bits(s, tree[c].Code, tree[c].Len)

/* the distance code of a distance minus one */
#define d_code(dist) ((dist) < 256 ? dist_code[dist] : dist_code[256 + ((dist) >> 7)])

/* a 16-bit value, least significant byte first */
#define put_short(s, w)                          \
    {                                            \
        put_byte(s, (uch)((w) & 0xff));          \
        put_byte(s, (uch)((ush)(w) >> 8));       \
    }

/* length bits of value into the bit buffer; when they don't fit, the buffer is written out and the rest starts the
 * next one */
#define send_bits(s, value, length)                       \
    {                                                     \
        int len = length;                                 \
        if (s->bi_valid > (int)Buf_size - len) {          \
            int val = value;                              \
            s->bi_buf |= (val << s->bi_valid);            \
            put_short(s, s->bi_buf);                      \
            s->bi_buf = (ush)val >> (Buf_size - s->bi_valid); \
            s->bi_valid += len - Buf_size;                \
        } else {                                          \
            s->bi_buf |= (value) << s->bi_valid;          \
            s->bi_valid += len;                           \
        }                                                 \
    }

#define MAX(a, b) (a >= b ? a : b)

/* orig 0x44FD86: the length and distance code tables and the static trees, built on the first call */
static void tr_static_init(void)
{
    static int static_init_done = 0; /* orig 0x5BC968 */
    int n;      /* iterates over tree elements */
    int bits;   /* bit counter */
    int length; /* length value */
    int code;   /* code value */
    int dist;   /* distance index */
    ush bl_count[MAX_BITS + 1];

    if (static_init_done)
        return;

    length = 0;
    for (code = 0; code < LENGTH_CODES - 1; code++) {
        base_length[code] = length;
        for (n = 0; n < (1 << extra_lbits[code]); n++) {
            length_code[length++] = (uch)code;
        }
    }
    /* length 258 gets the last code, overwriting the entry for code 27 */
    length_code[length - 1] = (uch)code;

    dist = 0;
    for (code = 0; code < 16; code++) {
        base_dist[code] = dist;
        for (n = 0; n < (1 << extra_dbits[code]); n++) {
            dist_code[dist++] = (uch)code;
        }
    }
    dist >>= 7; /* from now on, all distances are divided by 128 */
    for (; code < D_CODES; code++) {
        base_dist[code] = dist << 7;
        for (n = 0; n < (1 << (extra_dbits[code] - 7)); n++) {
            dist_code[256 + dist++] = (uch)code;
        }
    }

    for (bits = 0; bits <= MAX_BITS; bits++)
        bl_count[bits] = 0;
    n = 0;
    while (n <= 143)
        static_ltree[n++].Len = 8, bl_count[8]++;
    while (n <= 255)
        static_ltree[n++].Len = 9, bl_count[9]++;
    while (n <= 279)
        static_ltree[n++].Len = 7, bl_count[7]++;
    while (n <= 287)
        static_ltree[n++].Len = 8, bl_count[8]++;
    gen_codes((ct_data *)static_ltree, L_CODES + 1, bl_count);

    for (n = 0; n < D_CODES; n++) {
        static_dtree[n].Len = 5;
        static_dtree[n].Code = bi_reverse((unsigned)n, 5);
    }
    static_init_done = 1;
}

/* orig 0x44FCE0 */
void _tr_init(deflate_state *s)
{
    tr_static_init();

    s->compressed_len = 0L;

    s->l_desc.dyn_tree = s->dyn_ltree;
    s->l_desc.stat_desc = &static_l_desc;

    s->d_desc.dyn_tree = s->dyn_dtree;
    s->d_desc.stat_desc = &static_d_desc;

    s->bl_desc.dyn_tree = s->bl_tree;
    s->bl_desc.stat_desc = &static_bl_desc;

    s->bi_buf = 0;
    s->bi_valid = 0;
    s->last_eob_len = 8; /* enough lookahead for inflate */

    init_block(s);
}

/* orig 0x450031 */
static void init_block(deflate_state *s)
{
    int n;

    for (n = 0; n < L_CODES; n++)
        s->dyn_ltree[n].Freq = 0;
    for (n = 0; n < D_CODES; n++)
        s->dyn_dtree[n].Freq = 0;
    for (n = 0; n < BL_CODES; n++)
        s->bl_tree[n].Freq = 0;

    s->dyn_ltree[END_BLOCK].Freq = 1;
    s->opt_len = s->static_len = 0L;
    s->last_lit = s->matches = 0;
}

#define SMALLEST 1

/* the smallest node off the heap into top */
#define pqremove(s, tree, top)                         \
    {                                                  \
        top = s->heap[SMALLEST];                       \
        s->heap[SMALLEST] = s->heap[s->heap_len--];    \
        pqdownheap(s, tree, SMALLEST);                 \
    }

/* node n sorts before node m: lower frequency, then smaller depth */
#define smaller(tree, n, m, depth) \
    (tree[n].Freq < tree[m].Freq || (tree[n].Freq == tree[m].Freq && depth[n] <= depth[m]))

/* orig 0x451003: restores the heap property from node k down */
static void pqdownheap(deflate_state *s, ct_data *tree, int k)
{
    int v = s->heap[k];
    int j = k << 1; /* left son of k */

    while (j <= s->heap_len) {
        if (j < s->heap_len && smaller(tree, s->heap[j + 1], s->heap[j], s->depth)) {
            j++;
        }
        if (smaller(tree, v, s->heap[j], s->depth))
            break;
        s->heap[k] = s->heap[j];
        k = j;
        j <<= 1;
    }
    s->heap[k] = v;
}

/* orig 0x4511A2: the code lengths of the finished tree, limited to max_length, and opt_len and static_len */
static void gen_bitlen(deflate_state *s, tree_desc *desc)
{
    ct_data *tree = desc->dyn_tree;
    int max_code = desc->max_code;
    ct_data *stree = desc->stat_desc->static_tree;
    intf *extra = desc->stat_desc->extra_bits;
    int base = desc->stat_desc->extra_base;
    int max_length = desc->stat_desc->max_length;
    int h; /* heap index */
    int n, m;
    int bits;
    int xbits;
    ush f;
    int overflow = 0;

    for (bits = 0; bits <= MAX_BITS; bits++)
        s->bl_count[bits] = 0;

    /* the root has length 0 */
    tree[s->heap[s->heap_max]].Len = 0;

    for (h = s->heap_max + 1; h < HEAP_SIZE; h++) {
        n = s->heap[h];
        bits = tree[tree[n].Dad].Len + 1;
        if (bits > max_length)
            bits = max_length, overflow++;
        tree[n].Len = (ush)bits;

        if (n > max_code)
            continue; /* not a leaf */

        s->bl_count[bits]++;
        xbits = 0;
        if (n >= base)
            xbits = extra[n - base];
        f = tree[n].Freq;
        s->opt_len += (ulg)f * (bits + xbits);
        if (stree)
            s->static_len += (ulg)f * (stree[n].Len + xbits);
    }
    if (overflow == 0)
        return;

    /* moves overflowing leaves down by splitting a shorter leaf */
    do {
        bits = max_length - 1;
        while (s->bl_count[bits] == 0)
            bits--;
        s->bl_count[bits]--;
        s->bl_count[bits + 1] += 2;
        s->bl_count[max_length]--;
        overflow -= 2;
    } while (overflow > 0);

    /* reassigns the lengths in frequency order (h is HEAP_SIZE here) */
    for (bits = max_length; bits != 0; bits--) {
        n = s->bl_count[bits];
        while (n != 0) {
            m = s->heap[--h];
            if (m > max_code)
                continue;
            if (tree[m].Len != (unsigned)bits) {
                s->opt_len += ((long)bits - (long)tree[m].Len) * (long)tree[m].Freq;
                tree[m].Len = (ush)bits;
            }
            n--;
        }
    }
}

/* orig 0x4500FA: the codes of a tree from its bit-length counts */
static void gen_codes(ct_data *tree, int max_code, ushf *bl_count)
{
    ush next_code[MAX_BITS + 1];
    ush code = 0;
    int bits;
    int n;

    for (bits = 1; bits <= MAX_BITS; bits++) {
        next_code[bits] = code = (code + bl_count[bits - 1]) << 1;
    }

    for (n = 0; n <= max_code; n++) {
        int len = tree[n].Len;
        if (len == 0)
            continue;
        tree[n].Code = bi_reverse(next_code[len]++, len);
    }
}

/* orig 0x450C63: the Huffman tree of one descriptor: its max_code, lengths and codes */
static void build_tree(deflate_state *s, tree_desc *desc)
{
    ct_data *tree = desc->dyn_tree;
    ct_data *stree = desc->stat_desc->static_tree;
    int elems = desc->stat_desc->elems;
    int n, m;
    int max_code = -1;
    int node;

    s->heap_len = 0, s->heap_max = HEAP_SIZE;

    for (n = 0; n < elems; n++) {
        if (tree[n].Freq != 0) {
            s->heap[++(s->heap_len)] = max_code = n;
            s->depth[n] = 0;
        } else {
            tree[n].Len = 0;
        }
    }

    /* at least two codes of non-zero frequency (the pkzip format needs a distance code) */
    while (s->heap_len < 2) {
        node = s->heap[++(s->heap_len)] = (max_code < 2 ? ++max_code : 0);
        tree[node].Freq = 1;
        s->depth[node] = 0;
        s->opt_len--;
        if (stree)
            s->static_len -= stree[node].Len;
    }
    desc->max_code = max_code;

    for (n = s->heap_len / 2; n >= 1; n--)
        pqdownheap(s, tree, n);

    node = elems;
    do {
        pqremove(s, tree, n);
        m = s->heap[SMALLEST];

        s->heap[--(s->heap_max)] = n;
        s->heap[--(s->heap_max)] = m;

        tree[node].Freq = tree[n].Freq + tree[m].Freq;
        s->depth[node] = (uch)(MAX(s->depth[n], s->depth[m]) + 1);
        tree[n].Dad = tree[m].Dad = (ush)node;

        s->heap[SMALLEST] = node++;
        pqdownheap(s, tree, SMALLEST);
    } while (s->heap_len >= 2);

    s->heap[--(s->heap_max)] = s->heap[SMALLEST];

    gen_bitlen(s, (tree_desc *)desc);

    gen_codes((ct_data *)tree, max_code, s->bl_count);
}

/* orig 0x45158C: counts the run-length symbols that send a tree's code lengths; writes the guard
 * tree[max_code + 1].Len */
static void scan_tree(deflate_state *s, ct_data *tree, int max_code)
{
    int n;
    int prevlen = -1;
    int curlen;
    int nextlen = tree[0].Len;
    int count = 0;
    int max_count = 7;
    int min_count = 4;

    if (nextlen == 0)
        max_count = 138, min_count = 3;
    tree[max_code + 1].Len = (ush)0xffff; /* guard */

    for (n = 0; n <= max_code; n++) {
        curlen = nextlen;
        nextlen = tree[n + 1].Len;
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            s->bl_tree[curlen].Freq += count;
        } else if (curlen != 0) {
            if (curlen != prevlen)
                s->bl_tree[curlen].Freq++;
            s->bl_tree[REP_3_6].Freq++;
        } else if (count <= 10) {
            s->bl_tree[REPZ_3_10].Freq++;
        } else {
            s->bl_tree[REPZ_11_138].Freq++;
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138, min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6, min_count = 3;
        } else {
            max_count = 7, min_count = 4;
        }
    }
}

/* orig 0x451C4C: sends a tree's code lengths, run-length coded with the bit-length tree */
static void send_tree(deflate_state *s, ct_data *tree, int max_code)
{
    int n;
    int prevlen = -1;
    int curlen;
    int nextlen = tree[0].Len;
    int count = 0;
    int max_count = 7;
    int min_count = 4;

    if (nextlen == 0)
        max_count = 138, min_count = 3;

    for (n = 0; n <= max_code; n++) {
        curlen = nextlen;
        nextlen = tree[n + 1].Len;
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            do {
                send_code(s, curlen, s->bl_tree);
            } while (--count != 0);
        } else if (curlen != 0) {
            if (curlen != prevlen) {
                send_code(s, curlen, s->bl_tree);
                count--;
            }
            send_code(s, REP_3_6, s->bl_tree);
            send_bits(s, count - 3, 2);
        } else if (count <= 10) {
            send_code(s, REPZ_3_10, s->bl_tree);
            send_bits(s, count - 3, 3);
        } else {
            send_code(s, REPZ_11_138, s->bl_tree);
            send_bits(s, count - 11, 7);
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138, min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6, min_count = 3;
        } else {
            max_count = 7, min_count = 4;
        }
    }
}

/* orig 0x4514D5: the bit-length tree; returns the index in bl_order of the last code length to send (at least 3) */
static int build_bl_tree(deflate_state *s)
{
    int max_blindex;

    scan_tree(s, (ct_data *)s->dyn_ltree, s->l_desc.max_code);
    scan_tree(s, (ct_data *)s->dyn_dtree, s->d_desc.max_code);

    build_tree(s, (tree_desc *)(&(s->bl_desc)));

    for (max_blindex = BL_CODES - 1; max_blindex >= 3; max_blindex--) {
        if (s->bl_tree[bl_order[max_blindex]].Len != 0)
            break;
    }
    s->opt_len += 3 * (max_blindex + 1) + 5 + 5 + 4;

    return max_blindex;
}

/* orig 0x451729: the dynamic block's header: the code counts, the bit-length code lengths and both trees */
static void send_all_trees(deflate_state *s, int lcodes, int dcodes, int blcodes)
{
    int rank;

    send_bits(s, lcodes - 257, 5);
    send_bits(s, dcodes - 1, 5);
    send_bits(s, blcodes - 4, 4);
    for (rank = 0; rank < blcodes; rank++) {
        send_bits(s, s->bl_tree[bl_order[rank]].Len, 3);
    }

    send_tree(s, (ct_data *)s->dyn_ltree, lcodes - 1);

    send_tree(s, (ct_data *)s->dyn_dtree, dcodes - 1);
}

/* orig 0x4501BF: a stored block */
void _tr_stored_block(deflate_state *s, charf *buf, ulg stored_len, int eof)
{
    send_bits(s, (STORED_BLOCK << 1) + eof, 3);
    s->compressed_len = (s->compressed_len + 3 + 7) & (ulg)~7L;
    s->compressed_len += (stored_len + 4) << 3;

    copy_block(s, buf, (unsigned)stored_len, 1);
}

/* orig 0x45032F: an empty static block for Z_PARTIAL_FLUSH, sent twice when the receiver might lack the lookahead to
 * decode the previous end of block */
void _tr_align(deflate_state *s)
{
    send_bits(s, STATIC_TREES << 1, 3);
    send_code(s, END_BLOCK, static_ltree);
    s->compressed_len += 10L;
    bi_flush(s);
    if (1 + s->last_eob_len + 10 - s->bi_valid < 9) {
        send_bits(s, STATIC_TREES << 1, 3);
        send_code(s, END_BLOCK, static_ltree);
        s->compressed_len += 10L;
        bi_flush(s);
    }
    s->last_eob_len = 7;
}

/* orig 0x450848: chooses stored, static or dynamic coding for the block, sends it and returns the total compressed
 * length in bytes; buf is NULL when the block's start has left the window */
ulg _tr_flush_block(deflate_state *s, charf *buf, ulg stored_len, int eof)
{
    ulg opt_lenb, static_lenb;
    int max_blindex = 0;

    if (s->level > 0) {
        if (s->data_type == Z_UNKNOWN)
            set_data_type(s);

        build_tree(s, (tree_desc *)(&(s->l_desc)));

        build_tree(s, (tree_desc *)(&(s->d_desc)));

        max_blindex = build_bl_tree(s);

        opt_lenb = (s->opt_len + 3 + 7) >> 3;
        static_lenb = (s->static_len + 3 + 7) >> 3;

        if (static_lenb <= opt_lenb)
            opt_lenb = static_lenb;
    } else {
        opt_lenb = static_lenb = stored_len + 5;
    }

    if (stored_len + 4 <= opt_lenb && buf != (char *)0) {
        _tr_stored_block(s, buf, stored_len, eof);
    } else if (static_lenb == opt_lenb) {
        send_bits(s, (STATIC_TREES << 1) + eof, 3);
        compress_block(s, (ct_data *)static_ltree, (ct_data *)static_dtree);
        s->compressed_len += 3 + s->static_len;
    } else {
        send_bits(s, (DYN_TREES << 1) + eof, 3);
        send_all_trees(s, s->l_desc.max_code + 1, s->d_desc.max_code + 1, max_blindex + 1);
        compress_block(s, (ct_data *)s->dyn_ltree, (ct_data *)s->dyn_dtree);
        s->compressed_len += 3 + s->opt_len;
    }
    init_block(s);

    if (eof) {
        bi_windup(s);
        s->compressed_len += 7; /* align on byte boundary */
    }
    return s->compressed_len >> 3;
}

/* orig 0x452724: records a literal (dist 0) or a match; returns 1 when the block should be flushed now (the literal
 * buffer is full, or above level 2 every 4096 symbols when the block compresses well enough) */
int _tr_tally(deflate_state *s, unsigned dist, unsigned lc)
{
    s->d_buf[s->last_lit] = (ush)dist;
    s->l_buf[s->last_lit++] = (uch)lc;
    if (dist == 0) {
        s->dyn_ltree[lc].Freq++;
    } else {
        s->matches++;
        dist--; /* dist = match distance - 1 */
        s->dyn_ltree[length_code[lc] + LITERALS + 1].Freq++;
        s->dyn_dtree[d_code(dist)].Freq++;
    }

    if (s->level > 2 && (s->last_lit & 0xfff) == 0) {
        ulg out_length = (ulg)s->last_lit * 8L;
        ulg in_length = (ulg)((long)s->strstart - s->block_start);
        int dcode;
        for (dcode = 0; dcode < D_CODES; dcode++) {
            out_length += (ulg)s->dyn_dtree[dcode].Freq * (5L + extra_dbits[dcode]);
        }
        out_length >>= 3;
        if (s->matches < s->last_lit / 2 && out_length < in_length / 2)
            return 1;
    }
    return (s->last_lit == s->lit_bufsize - 1);
}

/* orig 0x452908: sends the buffered literals and matches with the given trees */
static void compress_block(deflate_state *s, ct_data *ltree, ct_data *dtree)
{
    unsigned dist;  /* distance of matched string */
    int lc;         /* match length or unmatched char (if dist == 0) */
    unsigned lx = 0;
    unsigned code;  /* the code to send */
    int extra;      /* number of extra bits to send */

    if (s->last_lit != 0)
        do {
            dist = s->d_buf[lx];
            lc = s->l_buf[lx++];
            if (dist == 0) {
                send_code(s, lc, ltree); /* send a literal byte */
            } else {
                /* the match length's code and extra bits */
                code = length_code[lc];
                send_code(s, code + LITERALS + 1, ltree);
                extra = extra_lbits[code];
                if (extra != 0) {
                    lc -= base_length[code];
                    send_bits(s, lc, extra);
                }
                dist--; /* dist is now the match distance - 1 */
                code = d_code(dist);

                send_code(s, code, dtree);
                extra = extra_dbits[code];
                if (extra != 0) {
                    dist -= base_dist[code];
                    send_bits(s, dist, extra);
                }
            }
        } while (lx < s->last_lit);

    send_code(s, END_BLOCK, ltree);
    s->last_eob_len = ltree[END_BLOCK].Len;
}

/* orig 0x453150: Z_BINARY when more than a fifth of the literals lie outside 7..127. Reached only when data_type
 * is Z_UNKNOWN, which this zlib never stores there (deflateReset sets the stream's instead). */
static void set_data_type(deflate_state *s)
{
    int n = 0;
    unsigned ascii_freq = 0;
    unsigned bin_freq = 0;

    while (n < 7)
        bin_freq += s->dyn_ltree[n++].Freq;
    while (n < 128)
        ascii_freq += s->dyn_ltree[n++].Freq;
    while (n < LITERALS)
        bin_freq += s->dyn_ltree[n++].Freq;
    s->data_type = (Byte)(bin_freq > (ascii_freq >> 2) ? Z_BINARY : Z_ASCII);
}

/* orig 0x453202: the low len bits of code reversed (len at least 1) */
static unsigned bi_reverse(unsigned code, int len)
{
    register unsigned res = 0;

    do {
        res |= code & 1;
        code >>= 1, res <<= 1;
    } while (--len > 0);
    return res >> 1;
}

/* orig 0x453243: the bit buffer's whole bytes out */
static void bi_flush(deflate_state *s)
{
    if (s->bi_valid == 16) {
        put_short(s, s->bi_buf);
        s->bi_buf = 0;
        s->bi_valid = 0;
    } else if (s->bi_valid >= 8) {
        put_byte(s, (Byte)s->bi_buf);
        s->bi_buf >>= 8;
        s->bi_valid -= 8;
    }
}

/* orig 0x45332C: the bit buffer out up to the next byte boundary */
static void bi_windup(deflate_state *s)
{
    if (s->bi_valid > 8) {
        put_short(s, s->bi_buf);
    } else if (s->bi_valid > 0) {
        put_byte(s, (Byte)s->bi_buf);
    }
    s->bi_buf = 0;
    s->bi_valid = 0;
}

/* orig 0x4533E8: a stored block's body, after its length and the length's complement when header is set */
static void copy_block(deflate_state *s, charf *buf, unsigned len, int header)
{
    bi_windup(s); /* align on byte boundary */
    s->last_eob_len = 8;

    if (header) {
        put_short(s, (ush)len);
        put_short(s, (ush)~len);
    }
    while (len--) {
        put_byte(s, *buf++);
    }
}
