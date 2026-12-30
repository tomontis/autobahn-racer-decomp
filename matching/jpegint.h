/* From the Independent JPEG Group's libjpeg 6a, Copyright (C) 1991-1996, Thomas G. Lane. Altered: a reconstruction.
 * Terms: notices/libjpeg-6a-README.txt. */
/* Matching decompilation: (the library's own terms: NOTICES.md) the bundled IJG libjpeg 6a's internal structures and
 * interface, for the matching sources (the j*.c in matching/; Visual C++ 5.0 Professional with Service Pack 3, /Ox).
 * The layouts were checked against the binary's field accesses. Like the library's own headers, this one brings in
 * the C library's (stddef, stdlib, stdio, string) and declares the whole interface: the amount declared decides some
 * of VC5's operand orders (see the interface's comment below). The names, the structure and many of the comments
 * follow the library's own (NOTICES.md). */
#ifndef JPEGINT_H
#define JPEGINT_H
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef int int32_t;

typedef uint8_t JSAMPLE;
typedef int16_t JCOEF;
typedef uint8_t JOCTET;
typedef uint32_t JDIMENSION;
/* libjpeg's boolean is an int (windows.h has an unsigned char one: include it first) */
typedef int jl_boolean;
#define boolean jl_boolean
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef JSAMPARRAY *JSAMPIMAGE;
typedef JCOEF JBLOCK[64];
typedef JBLOCK *JBLOCKROW;
typedef JBLOCKROW *JBLOCKARRAY;
typedef JCOEF *JCOEFPTR;

#define DCTSIZE 8
#define DCTSIZE2 64
#define MAXJSAMPLE 255
#define CENTERJSAMPLE 128
#define MAX_COMPONENTS 10
#define MAX_SAMP_FACTOR 4
#define JPEG_MAX_DIMENSION 65500L
/* this build's pixel order (a Windows DIB's): B, G, R */
#define RGB_RED 2
#define RGB_GREEN 1
#define RGB_BLUE 0
#define RGB_PIXELSIZE 3
#define NUM_QUANT_TBLS 4
#define NUM_HUFF_TBLS 4
#define NUM_ARITH_TBLS 16
#define MAX_COMPS_IN_SCAN 4
#define D_MAX_BLOCKS_IN_MCU 10
#define C_MAX_BLOCKS_IN_MCU 10
#define JPOOL_PERMANENT 0
#define JPOOL_IMAGE 1
#define JPOOL_NUMPOOLS 2

#define RE_JPEG_LIB_VERSION 61
#define JDECOMPRESS_SIZE 0x1D0
#define JCOMPRESS_SIZE 0x168

/* global_state values */
#define CSTATE_START 100
#define CSTATE_SCANNING 101
#define CSTATE_RAW_OK 102
#define CSTATE_WRCOEFS 103
#define DSTATE_START 200
#define DSTATE_INHEADER 201
#define DSTATE_READY 202
#define DSTATE_PRELOAD 203
#define DSTATE_PRESCAN 204
#define DSTATE_SCANNING 205
#define DSTATE_RAW_OK 206
#define DSTATE_BUFIMAGE 207
#define DSTATE_BUFPOST 208
#define DSTATE_RDCOEFS 209
#define DSTATE_STOPPING 210

/* J_COLOR_SPACE */
enum { JCS_UNKNOWN, JCS_GRAYSCALE, JCS_RGB, JCS_YCbCr, JCS_CMYK, JCS_YCCK };
/* J_DCT_METHOD */
enum { JDCT_ISLOW, JDCT_IFAST, JDCT_FLOAT };
/* J_BUF_MODE */
enum { JBUF_PASS_THRU, JBUF_SAVE_SOURCE, JBUF_CRANK_DEST, JBUF_SAVE_AND_PASS };
/* consume_input return codes */
#define JPEG_SUSPENDED 0
#define JPEG_HEADER_OK 1
#define JPEG_HEADER_TABLES_ONLY 2
#define JPEG_REACHED_SOS 1
#define JPEG_REACHED_EOI 2
#define JPEG_ROW_COMPLETED 3
#define JPEG_SCAN_COMPLETED 4

/* message codes (6a's order) */
enum {
    JERR_ARITH_NOTIMPL = 1, JERR_BAD_BUFFER_MODE = 4, JERR_BAD_COMPONENT_ID = 5,
    JERR_BAD_DCTSIZE = 6, JERR_BAD_IN_COLORSPACE = 7, JERR_BAD_J_COLORSPACE = 8,
    JERR_BAD_LENGTH = 9, JERR_BAD_LIB_VERSION = 10, JERR_BAD_MCU_SIZE = 11,
    JERR_BAD_POOL_ID = 12, JERR_BAD_PRECISION = 13, JERR_BAD_PROGRESSION = 14,
    JERR_BAD_PROG_SCRIPT = 15, JERR_BAD_SAMPLING = 16, JERR_BAD_SCAN_SCRIPT = 17,
    JERR_BAD_STATE = 18, JERR_BAD_STRUCT_SIZE = 19, JERR_BAD_VIRTUAL_ACCESS = 20,
    JERR_BUFFER_SIZE = 21, JERR_CANT_SUSPEND = 22, JERR_CCIR601_NOTIMPL = 23,
    JERR_COMPONENT_COUNT = 24, JERR_CONVERSION_NOTIMPL = 25, JERR_DAC_INDEX = 26,
    JERR_DAC_VALUE = 27, JERR_DHT_COUNTS = 28, JERR_DHT_INDEX = 29, JERR_DQT_INDEX = 30,
    JERR_EMPTY_IMAGE = 31, JERR_EMS_READ = 32, JERR_EMS_WRITE = 33, JERR_EOI_EXPECTED = 34,
    JERR_FILE_READ = 35, JERR_FILE_WRITE = 36, JERR_FRACT_SAMPLE_NOTIMPL = 37,
    JERR_HUFF_CLEN_OVERFLOW = 38, JERR_HUFF_MISSING_CODE = 39, JERR_IMAGE_TOO_BIG = 40,
    JERR_INPUT_EMPTY = 41, JERR_INPUT_EOF = 42, JERR_MISMATCHED_QUANT_TABLE = 43,
    JERR_MISSING_DATA = 44, JERR_MODE_CHANGE = 45, JERR_NOTIMPL = 46,
    JERR_NOT_COMPILED = 47, JERR_NO_BACKING_STORE = 48, JERR_NO_HUFF_TABLE = 49,
    JERR_NO_IMAGE = 50, JERR_NO_QUANT_TABLE = 51, JERR_NO_SOI = 52, JERR_OUT_OF_MEMORY = 53,
    JERR_QUANT_COMPONENTS = 54, JERR_QUANT_FEW_COLORS = 55, JERR_QUANT_MANY_COLORS = 56,
    JERR_SOF_DUPLICATE = 57, JERR_SOF_NO_SOS = 58, JERR_SOF_UNSUPPORTED = 59,
    JERR_SOI_DUPLICATE = 60, JERR_SOS_NO_SOF = 61, JERR_TFILE_CREATE = 62,
    JERR_TFILE_READ = 63, JERR_TFILE_SEEK = 64, JERR_TFILE_WRITE = 65,
    JERR_TOO_LITTLE_DATA = 66, JERR_UNKNOWN_MARKER = 67, JERR_VIRTUAL_BUG = 68,
    JERR_WIDTH_OVERFLOW = 69, JERR_XMS_READ = 70, JERR_XMS_WRITE = 71,
    /* The JTRC_* trace codes, below 110: in the files that use them; passed to emit_message, but no text is ever
     * shown */
    JWRN_ADOBE_XFORM = 110, JWRN_BOGUS_PROGRESSION = 111, JWRN_EXTRANEOUS_DATA = 112,
    JWRN_HIT_MARKER = 113, JWRN_HUFF_BAD_CODE = 114, JWRN_JFIF_MAJOR = 115,
    JWRN_JPEG_EOF = 116, JWRN_MUST_RESYNC = 117, JWRN_NOT_SEQUENTIAL = 118,
    JWRN_TOO_MUCH_DATA = 119, JMSG_LASTMSGCODE = 120,
};
/* (checked against the binary: 0x71 hit marker, 0x72 bad Huffman code, 0x74 premature EOF,
 * 0x76 not sequential; jpeg_std_error sets last_jpeg_message = 0x77) */

/* ---------------------------------------------------------------- public structs */
typedef struct JQUANT_TBL {
    uint16_t quantval[DCTSIZE2]; /* +0x00 */
    boolean sent_table;          /* +0x80 */
} JQUANT_TBL;                    /* 0x84 */

typedef struct JHUFF_TBL {
    uint8_t bits[17];     /* +0x000 */
    uint8_t huffval[256]; /* +0x011 */
    boolean sent_table;   /* +0x114 */
} JHUFF_TBL;              /* 0x118 */

typedef struct jpeg_component_info {
    int component_id;              /* +0x00 */
    int component_index;           /* +0x04 */
    int h_samp_factor;             /* +0x08 */
    int v_samp_factor;             /* +0x0C */
    int quant_tbl_no;              /* +0x10 */
    int dc_tbl_no;                 /* +0x14 */
    int ac_tbl_no;                 /* +0x18 */
    JDIMENSION width_in_blocks;    /* +0x1C */
    JDIMENSION height_in_blocks;   /* +0x20 */
    int DCT_scaled_size;           /* +0x24 */
    JDIMENSION downsampled_width;  /* +0x28 */
    JDIMENSION downsampled_height; /* +0x2C */
    boolean component_needed;      /* +0x30 */
    int MCU_width;                 /* +0x34 */
    int MCU_height;                /* +0x38 */
    int MCU_blocks;                /* +0x3C */
    int MCU_sample_width;          /* +0x40 */
    int last_col_width;            /* +0x44 */
    int last_row_height;           /* +0x48 */
    JQUANT_TBL *quant_table;       /* +0x4C */
    void *dct_table;               /* +0x50 */
} jpeg_component_info;             /* 0x54 */

typedef struct jpeg_scan_info {
    int comps_in_scan;
    int component_index[MAX_COMPS_IN_SCAN];
    int Ss, Se, Ah, Al;
} jpeg_scan_info;

struct jpeg_common_struct;
typedef struct jpeg_common_struct *j_common_ptr;
typedef struct jpeg_decompress_struct *j_decompress_ptr;
typedef struct jpeg_compress_struct *j_compress_ptr;

typedef struct jpeg_error_mgr {
    void(*error_exit)(j_common_ptr);                    /* +0x00 */
    void(*emit_message)(j_common_ptr, int);             /* +0x04 */
    void(*output_message)(j_common_ptr);                /* +0x08 */
    void(*format_message)(j_common_ptr, char *);        /* +0x0C */
    void(*reset_error_mgr)(j_common_ptr);               /* +0x10 */
    int msg_code;                                                /* +0x14 */
    union { int i[8]; char s[80]; } msg_parm;                    /* +0x18 */
    int trace_level;                                             /* +0x68 */
    long num_warnings;                                           /* +0x6C */
    const char *const *jpeg_message_table;                       /* +0x70 */
    int last_jpeg_message;                                       /* +0x74 */
    const char *const *addon_message_table;                      /* +0x78 */
    int first_addon_message;                                     /* +0x7C */
    int last_addon_message;                                      /* +0x80 */
} jpeg_error_mgr;                                                /* 0x84 */

typedef struct jpeg_progress_mgr {
    void(*progress_monitor)(j_common_ptr);
    long pass_counter, pass_limit;
    int completed_passes, total_passes;
} jpeg_progress_mgr;

typedef struct jvirt_sarray_control *jvirt_sarray_ptr;
typedef struct jvirt_barray_control *jvirt_barray_ptr;

typedef struct jpeg_memory_mgr {
    void *(*alloc_small)(j_common_ptr, int pool_id, size_t sizeofobject);          /* +0x00 */
    void *(*alloc_large)(j_common_ptr, int pool_id, size_t sizeofobject);          /* +0x04 */
    JSAMPARRAY(*alloc_sarray)(j_common_ptr, int, JDIMENSION, JDIMENSION);          /* +0x08 */
    JBLOCKARRAY(*alloc_barray)(j_common_ptr, int, JDIMENSION, JDIMENSION);         /* +0x0C */
    jvirt_sarray_ptr(*request_virt_sarray)(j_common_ptr, int, boolean, JDIMENSION,
                                                    JDIMENSION, JDIMENSION);                /* +0x10 */
    jvirt_barray_ptr(*request_virt_barray)(j_common_ptr, int, boolean, JDIMENSION,
                                                    JDIMENSION, JDIMENSION);                /* +0x14 */
    void(*realize_virt_arrays)(j_common_ptr);                                      /* +0x18 */
    JSAMPARRAY(*access_virt_sarray)(j_common_ptr, jvirt_sarray_ptr, JDIMENSION,
                                             JDIMENSION, boolean);                          /* +0x1C */
    JBLOCKARRAY(*access_virt_barray)(j_common_ptr, jvirt_barray_ptr, JDIMENSION,
                                              JDIMENSION, boolean);                         /* +0x20 */
    void(*free_pool)(j_common_ptr, int pool_id);                                   /* +0x24 */
    void(*self_destruct)(j_common_ptr);                                            /* +0x28 */
    long max_memory_to_use;                                                                 /* +0x2C */
} jpeg_memory_mgr;                                                                          /* 0x30 */

typedef struct jpeg_source_mgr {
    const JOCTET *next_input_byte;                                          /* +0x00 */
    size_t bytes_in_buffer;                                                 /* +0x04 */
    void(*init_source)(j_decompress_ptr);                          /* +0x08 */
    boolean(*fill_input_buffer)(j_decompress_ptr);                 /* +0x0C */
    void(*skip_input_data)(j_decompress_ptr, long num_bytes);      /* +0x10 */
    boolean(*resync_to_restart)(j_decompress_ptr, int desired);    /* +0x14 */
    void(*term_source)(j_decompress_ptr);                          /* +0x18 */
} jpeg_source_mgr;                                                          /* 0x1C */

struct jpeg_common_struct {
    jpeg_error_mgr *err;         /* +0x00 */
    jpeg_memory_mgr *mem;        /* +0x04 */
    jpeg_progress_mgr *progress; /* +0x08 */
    boolean is_decompressor;     /* +0x0C */
    int global_state;            /* +0x10 */
};

typedef struct jpeg_decompress_struct {
    jpeg_error_mgr *err;              /* +0x000 */
    jpeg_memory_mgr *mem;             /* +0x004 */
    jpeg_progress_mgr *progress;      /* +0x008 */
    boolean is_decompressor;          /* +0x00C */
    int global_state;                 /* +0x010 */
    jpeg_source_mgr *src;             /* +0x014 */
    JDIMENSION image_width;           /* +0x018 */
    JDIMENSION image_height;          /* +0x01C */
    int num_components;               /* +0x020 */
    int jpeg_color_space;             /* +0x024 */
    int out_color_space;              /* +0x028 */
    unsigned int scale_num;           /* +0x02C */
    unsigned int scale_denom;         /* +0x030 */
    int pad_34;                       /* +0x034 alignment of the double */
    double output_gamma;              /* +0x038 */
    boolean buffered_image;           /* +0x040 */
    boolean raw_data_out;             /* +0x044 */
    int dct_method;                   /* +0x048 */
    boolean do_fancy_upsampling;      /* +0x04C */
    boolean do_block_smoothing;       /* +0x050 */
    boolean quantize_colors;          /* +0x054 */
    int dither_mode;                  /* +0x058 */
    boolean two_pass_quantize;        /* +0x05C */
    int desired_number_of_colors;     /* +0x060 */
    boolean enable_1pass_quant;       /* +0x064 */
    boolean enable_external_quant;    /* +0x068 */
    boolean enable_2pass_quant;       /* +0x06C */
    JDIMENSION output_width;          /* +0x070 */
    JDIMENSION output_height;         /* +0x074 */
    int out_color_components;         /* +0x078 */
    int output_components;            /* +0x07C */
    int rec_outbuf_height;            /* +0x080 */
    int actual_number_of_colors;      /* +0x084 */
    JSAMPARRAY colormap;              /* +0x088 */
    JDIMENSION output_scanline;       /* +0x08C */
    int input_scan_number;            /* +0x090 */
    JDIMENSION input_iMCU_row;        /* +0x094 */
    int output_scan_number;           /* +0x098 */
    JDIMENSION output_iMCU_row;       /* +0x09C */
    int (*coef_bits)[DCTSIZE2];       /* +0x0A0 */
    JQUANT_TBL *quant_tbl_ptrs[NUM_QUANT_TBLS];  /* +0x0A4 */
    JHUFF_TBL *dc_huff_tbl_ptrs[NUM_HUFF_TBLS];  /* +0x0B4 */
    JHUFF_TBL *ac_huff_tbl_ptrs[NUM_HUFF_TBLS];  /* +0x0C4 */
    int data_precision;               /* +0x0D4 */
    jpeg_component_info *comp_info;   /* +0x0D8 */
    boolean progressive_mode;         /* +0x0DC */
    boolean arith_code;               /* +0x0E0 */
    uint8_t arith_dc_L[NUM_ARITH_TBLS]; /* +0x0E4 */
    uint8_t arith_dc_U[NUM_ARITH_TBLS]; /* +0x0F4 */
    uint8_t arith_ac_K[NUM_ARITH_TBLS]; /* +0x104 */
    unsigned int restart_interval;    /* +0x114 */
    boolean saw_JFIF_marker;          /* +0x118 */
    uint8_t density_unit;             /* +0x11C */
    uint16_t X_density;               /* +0x11E */
    uint16_t Y_density;               /* +0x120 */
    boolean saw_Adobe_marker;         /* +0x124 */
    uint8_t Adobe_transform;          /* +0x128 */
    boolean CCIR601_sampling;         /* +0x12C */
    int max_h_samp_factor;            /* +0x130 */
    int max_v_samp_factor;            /* +0x134 */
    int min_DCT_scaled_size;          /* +0x138 */
    JDIMENSION total_iMCU_rows;       /* +0x13C */
    JSAMPLE *sample_range_limit;      /* +0x140 */
    int comps_in_scan;                /* +0x144 */
    jpeg_component_info *cur_comp_info[MAX_COMPS_IN_SCAN]; /* +0x148 */
    JDIMENSION MCUs_per_row;          /* +0x158 */
    JDIMENSION MCU_rows_in_scan;      /* +0x15C */
    int blocks_in_MCU;                /* +0x160 */
    int MCU_membership[D_MAX_BLOCKS_IN_MCU]; /* +0x164 */
    int Ss, Se, Ah, Al;               /* +0x18C +0x190 +0x194 +0x198 */
    int unread_marker;                /* +0x19C */
    struct jpeg_decomp_master *master;        /* +0x1A0 */
    struct jpeg_d_main_controller *main;      /* +0x1A4 */
    struct jpeg_d_coef_controller *coef;      /* +0x1A8 */
    struct jpeg_d_post_controller *post;      /* +0x1AC */
    struct jpeg_input_controller *inputctl;   /* +0x1B0 */
    struct jpeg_marker_reader *marker;        /* +0x1B4 */
    struct jpeg_entropy_decoder *entropy;     /* +0x1B8 */
    struct jpeg_inverse_dct *idct;            /* +0x1BC */
    struct jpeg_upsampler *upsample;          /* +0x1C0 */
    struct jpeg_color_deconverter *cconvert;  /* +0x1C4 */
    struct jpeg_color_quantizer *cquantize;   /* +0x1C8 */
    int pad_1cc;                              /* +0x1CC */
} jpeg_decompress_struct;                     /* 0x1D0 */

typedef struct jpeg_destination_mgr {
    JOCTET *next_output_byte;                              /* +0x00 */
    size_t free_in_buffer;                                 /* +0x04 */
    void(*init_destination)(j_compress_ptr);      /* +0x08 */
    boolean(*empty_output_buffer)(j_compress_ptr); /* +0x0C */
    void(*term_destination)(j_compress_ptr);      /* +0x10 */
} jpeg_destination_mgr;                                    /* 0x14 */

/* Compressor object (0x168 bytes). Offsets from jpeg_set_defaults 0x441870 and the jcapimin/jcapistd entry points. */
typedef struct jpeg_compress_struct {
    jpeg_error_mgr *err;              /* +0x000 */
    jpeg_memory_mgr *mem;             /* +0x004 */
    jpeg_progress_mgr *progress;      /* +0x008 */
    boolean is_decompressor;          /* +0x00C */
    int global_state;                 /* +0x010 */
    jpeg_destination_mgr *dest;       /* +0x014 */
    JDIMENSION image_width;           /* +0x018 */
    JDIMENSION image_height;          /* +0x01C */
    int input_components;             /* +0x020 */
    int in_color_space;               /* +0x024 */
    double input_gamma;               /* +0x028 */
    int data_precision;               /* +0x030 */
    int num_components;               /* +0x034 */
    int jpeg_color_space;             /* +0x038 */
    jpeg_component_info *comp_info;   /* +0x03C */
    JQUANT_TBL *quant_tbl_ptrs[NUM_QUANT_TBLS]; /* +0x040 */
    JHUFF_TBL *dc_huff_tbl_ptrs[NUM_HUFF_TBLS]; /* +0x050 */
    JHUFF_TBL *ac_huff_tbl_ptrs[NUM_HUFF_TBLS]; /* +0x060 */
    uint8_t arith_dc_L[NUM_ARITH_TBLS]; /* +0x070 */
    uint8_t arith_dc_U[NUM_ARITH_TBLS]; /* +0x080 */
    uint8_t arith_ac_K[NUM_ARITH_TBLS]; /* +0x090 */
    int num_scans;                    /* +0x0A0 */
    const jpeg_scan_info *scan_info;  /* +0x0A4 */
    boolean raw_data_in;              /* +0x0A8 */
    boolean arith_code;               /* +0x0AC */
    boolean optimize_coding;          /* +0x0B0 */
    boolean CCIR601_sampling;         /* +0x0B4 */
    int smoothing_factor;             /* +0x0B8 */
    int dct_method;                   /* +0x0BC */
    unsigned int restart_interval;    /* +0x0C0 */
    int restart_in_rows;              /* +0x0C4 */
    boolean write_JFIF_header;        /* +0x0C8 */
    uint8_t density_unit;             /* +0x0CC */
    uint16_t X_density;               /* +0x0CE */
    uint16_t Y_density;               /* +0x0D0 */
    boolean write_Adobe_marker;       /* +0x0D4 */
    JDIMENSION next_scanline;         /* +0x0D8 */
    boolean progressive_mode;         /* +0x0DC */
    int max_h_samp_factor;            /* +0x0E0 */
    int max_v_samp_factor;            /* +0x0E4 */
    JDIMENSION total_iMCU_rows;       /* +0x0E8 */
    int comps_in_scan;                /* +0x0EC */
    jpeg_component_info *cur_comp_info[MAX_COMPS_IN_SCAN]; /* +0x0F0 */
    JDIMENSION MCUs_per_row;          /* +0x100 */
    JDIMENSION MCU_rows_in_scan;      /* +0x104 */
    int blocks_in_MCU;                /* +0x108 */
    int MCU_membership[C_MAX_BLOCKS_IN_MCU]; /* +0x10C */
    int Ss, Se, Ah, Al;               /* +0x134 +0x138 +0x13C +0x140 */
    struct jpeg_comp_master *master;          /* +0x144 */
    struct jpeg_c_main_controller *main;      /* +0x148 */
    struct jpeg_c_prep_controller *prep;      /* +0x14C */
    struct jpeg_c_coef_controller *coef;      /* +0x150 */
    struct jpeg_marker_writer *marker;        /* +0x154 */
    struct jpeg_color_converter *cconvert;    /* +0x158 */
    struct jpeg_downsampler *downsample;      /* +0x15C */
    struct jpeg_forward_dct *fdct;            /* +0x160 */
    struct jpeg_entropy_encoder *entropy;     /* +0x164 */
} jpeg_compress_struct;               /* 0x168 */

/* ------------------------------------------------------------ compressor modules */
struct jpeg_comp_master {
    void(*prepare_for_pass)(j_compress_ptr); /* +0x00 */
    void(*pass_startup)(j_compress_ptr);     /* +0x04 */
    void(*finish_pass)(j_compress_ptr);      /* +0x08 */
    boolean call_pass_startup;                        /* +0x0C */
    boolean is_last_pass;                             /* +0x10 */
};
struct jpeg_c_main_controller {
    void(*start_pass)(j_compress_ptr, int pass_mode);                        /* +0x00 */
    void(*process_data)(j_compress_ptr, JSAMPARRAY, JDIMENSION *, JDIMENSION); /* +0x04 */
};
struct jpeg_c_prep_controller {
    void(*start_pass)(j_compress_ptr, int pass_mode);  /* +0x00 */
    void(*pre_process_data)(j_compress_ptr, JSAMPARRAY, JDIMENSION *, JDIMENSION, JSAMPIMAGE,
                                     JDIMENSION *, JDIMENSION); /* +0x04 */
};
struct jpeg_c_coef_controller {
    void(*start_pass)(j_compress_ptr, int pass_mode);  /* +0x00 */
    boolean(*compress_data)(j_compress_ptr, JSAMPIMAGE); /* +0x04 */
};
struct jpeg_marker_writer {
    void(*write_any_marker)(j_compress_ptr, int marker, const JOCTET *, unsigned int); /* +0x00 */
    void(*write_file_header)(j_compress_ptr);  /* +0x04 */
    void(*write_frame_header)(j_compress_ptr); /* +0x08 */
    void(*write_scan_header)(j_compress_ptr);  /* +0x0C */
    void(*write_file_trailer)(j_compress_ptr); /* +0x10 */
    void(*write_tables_only)(j_compress_ptr);  /* +0x14 */
};                                                      /* 0x18 */
struct jpeg_color_converter {
    void(*start_pass)(j_compress_ptr);                                          /* +0x00 */
    void(*color_convert)(j_compress_ptr, JSAMPARRAY, JSAMPIMAGE, JDIMENSION, int); /* +0x04 */
};
struct jpeg_downsampler {
    void(*start_pass)(j_compress_ptr);                                          /* +0x00 */
    void(*downsample)(j_compress_ptr, JSAMPIMAGE, JDIMENSION, JSAMPIMAGE, JDIMENSION); /* +0x04 */
    boolean need_context_rows;                                                           /* +0x08 */
};
struct jpeg_forward_dct {
    void(*start_pass)(j_compress_ptr);                                          /* +0x00 */
    void(*forward_DCT)(j_compress_ptr, jpeg_component_info *, JSAMPARRAY, JBLOCKROW,
                                JDIMENSION, JDIMENSION, JDIMENSION);                     /* +0x04 */
};
struct jpeg_entropy_encoder {
    void(*start_pass)(j_compress_ptr, boolean gather_statistics); /* +0x00 */
    boolean(*encode_mcu)(j_compress_ptr, JBLOCKROW *);           /* +0x04 */
    void(*finish_pass)(j_compress_ptr);                           /* +0x08 */
};
/* ---------------------------------------------------------- decompressor modules */
struct jpeg_decomp_master {
    void(*prepare_for_output_pass)(j_decompress_ptr); /* +0x00 */
    void(*finish_output_pass)(j_decompress_ptr);      /* +0x04 */
    boolean is_dummy_pass;                                     /* +0x08 */
};
typedef struct my_decomp_master {
    struct jpeg_decomp_master pub; /* +0x00 */
    int pass_number;               /* +0x0C */
    boolean using_merged_upsample; /* +0x10 */
    struct jpeg_color_quantizer *quantizer_1pass; /* +0x14 */
    struct jpeg_color_quantizer *quantizer_2pass; /* +0x18 */
} my_decomp_master;                /* 0x1C */

struct jpeg_input_controller {
    int(*consume_input)(j_decompress_ptr);         /* +0x00 */
    void(*reset_input_controller)(j_decompress_ptr); /* +0x04 */
    void(*start_input_pass)(j_decompress_ptr);     /* +0x08 */
    void(*finish_input_pass)(j_decompress_ptr);    /* +0x0C */
    boolean has_multiple_scans;                             /* +0x10 */
    boolean eoi_reached;                                    /* +0x14 */
};
typedef struct my_input_controller {
    struct jpeg_input_controller pub; /* +0x00 */
    boolean inheaders;                /* +0x18 */
} my_input_controller;                /* 0x1C */

struct jpeg_d_main_controller {
    void(*start_pass)(j_decompress_ptr, int pass_mode);
    void(*process_data)(j_decompress_ptr, JSAMPARRAY, JDIMENSION *, JDIMENSION);
};
typedef struct my_main_controller { /* jdmainct.c, 0x50 */
    struct jpeg_d_main_controller pub;  /* +0x00 */
    JSAMPARRAY buffer[MAX_COMPONENTS];  /* +0x08 */
    boolean buffer_full;                /* +0x30 */
    JDIMENSION rowgroup_ctr;            /* +0x34 */
    JSAMPIMAGE xbuffer[2];              /* +0x38 */
    int whichptr;                       /* +0x40 */
    int context_state;                  /* +0x44 */
    JDIMENSION rowgroups_avail;         /* +0x48 */
    JDIMENSION iMCU_row_ctr;            /* +0x4C */
} my_main_controller;

struct jpeg_d_coef_controller {
    void(*start_input_pass)(j_decompress_ptr);              /* +0x00 */
    int(*consume_data)(j_decompress_ptr);                   /* +0x04 */
    void(*start_output_pass)(j_decompress_ptr);             /* +0x08 */
    int(*decompress_data)(j_decompress_ptr, JSAMPIMAGE);    /* +0x0C */
    jvirt_barray_ptr *coef_arrays;                                   /* +0x10 */
};
typedef struct my_coef_controller { /* jdcoefct.c, 0x74 */
    struct jpeg_d_coef_controller pub;          /* +0x00 */
    JDIMENSION MCU_ctr;                         /* +0x14 */
    int MCU_vert_offset;                        /* +0x18 */
    int MCU_rows_per_iMCU_row;                  /* +0x1C */
    JBLOCKROW MCU_buffer[D_MAX_BLOCKS_IN_MCU];  /* +0x20 */
    jvirt_barray_ptr whole_image[MAX_COMPONENTS]; /* +0x48 */
    int *coef_bits_latch;                       /* +0x70 */
} my_coef_controller;

struct jpeg_d_post_controller {
    void(*start_pass)(j_decompress_ptr, int pass_mode);     /* +0x00 */
    void(*post_process_data)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION *, JDIMENSION,
                                      JSAMPARRAY, JDIMENSION *, JDIMENSION); /* +0x04 */
};
typedef struct my_post_controller {
    struct jpeg_d_post_controller pub; /* +0x00 */
    jvirt_sarray_ptr whole_image;      /* +0x08 */
    JSAMPARRAY buffer;                 /* +0x0C */
    JDIMENSION strip_height;           /* +0x10 */
    JDIMENSION starting_row;           /* +0x14 */
    JDIMENSION next_row;               /* +0x18 */
} my_post_controller;                  /* 0x1C */

struct jpeg_marker_reader {
    void(*reset_marker_reader)(j_decompress_ptr);   /* +0x00 */
    int(*read_markers)(j_decompress_ptr);           /* +0x04 */
    boolean(*read_restart_marker)(j_decompress_ptr); /* +0x08 */
    boolean(*process_COM)(j_decompress_ptr);        /* +0x0C */
    boolean(*process_APPn[16])(j_decompress_ptr);   /* +0x10 */
    boolean saw_SOI;                                         /* +0x50 */
    boolean saw_SOF;                                         /* +0x54 */
    int next_restart_num;                                    /* +0x58 */
    unsigned int discarded_bytes;                            /* +0x5C */
};                                                           /* 0x60 */

struct jpeg_entropy_decoder {
    void(*start_pass)(j_decompress_ptr);                   /* +0x00 */
    boolean(*decode_mcu)(j_decompress_ptr, JBLOCKROW *);   /* +0x04 */
};

typedef void(*inverse_DCT_method_ptr)(j_decompress_ptr, jpeg_component_info *, JCOEFPTR,
                                               JSAMPARRAY, JDIMENSION);
struct jpeg_inverse_dct {
    void(*start_pass)(j_decompress_ptr);         /* +0x00 */
    inverse_DCT_method_ptr inverse_DCT[MAX_COMPONENTS];   /* +0x04 */
};
typedef struct my_idct_controller {
    struct jpeg_inverse_dct pub;     /* +0x00 */
    int cur_method[MAX_COMPONENTS];  /* +0x2C */
} my_idct_controller;                /* 0x54 */

struct jpeg_upsampler {
    void(*start_pass)(j_decompress_ptr);                    /* +0x00 */
    void(*upsample)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION *, JDIMENSION,
                             JSAMPARRAY, JDIMENSION *, JDIMENSION);  /* +0x04 */
    boolean need_context_rows;                                       /* +0x08 */
};
typedef void(*upsample1_ptr)(j_decompress_ptr, jpeg_component_info *, JSAMPARRAY, JSAMPARRAY *);
typedef struct my_upsampler { /* jdsample.c */
    struct jpeg_upsampler pub;              /* +0x00 */
    JSAMPARRAY color_buf[MAX_COMPONENTS];   /* +0x0C */
    upsample1_ptr methods[MAX_COMPONENTS];  /* +0x34 */
    int next_row_out;                       /* +0x5C */
    JDIMENSION rows_to_go;                  /* +0x60 */
    int rowgroup_height[MAX_COMPONENTS];    /* +0x64 */
    uint8_t h_expand[MAX_COMPONENTS];       /* +0x8C */
    uint8_t v_expand[MAX_COMPONENTS];       /* +0x96 */
} my_upsampler;                             /* 0xA0 */

typedef struct my_merged_upsampler { /* jdmerge.c */
    struct jpeg_upsampler pub;  /* +0x00 */
    void(*upmethod)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION, JSAMPARRAY); /* +0x0C */
    int *Cr_r_tab;              /* +0x10 */
    int *Cb_b_tab;              /* +0x14 */
    int32_t *Cr_g_tab;          /* +0x18 */
    int32_t *Cb_g_tab;          /* +0x1C */
    JSAMPROW spare_row;         /* +0x20 */
    boolean spare_full;         /* +0x24 */
    JDIMENSION out_row_width;   /* +0x28 */
    JDIMENSION rows_to_go;      /* +0x2C */
} my_merged_upsampler;          /* 0x30 */

struct jpeg_color_deconverter {
    void(*start_pass)(j_decompress_ptr);                                    /* +0x00 */
    void(*color_convert)(j_decompress_ptr, JSAMPIMAGE, JDIMENSION, JSAMPARRAY, int); /* +0x04 */
};
typedef struct my_color_deconverter { /* jdcolor.c */
    struct jpeg_color_deconverter pub; /* +0x00 */
    int *Cr_r_tab;                     /* +0x08 */
    int *Cb_b_tab;                     /* +0x0C */
    int32_t *Cr_g_tab;                 /* +0x10 */
    int32_t *Cb_g_tab;                 /* +0x14 */
} my_color_deconverter;                /* 0x18 */

struct jpeg_color_quantizer {
    void(*start_pass)(j_decompress_ptr, boolean);
    void(*color_quantize)(j_decompress_ptr, JSAMPARRAY, JSAMPARRAY, int);
    void(*finish_pass)(j_decompress_ptr);
    void(*new_color_map)(j_decompress_ptr);
};

/* jdhuff.c */
typedef struct d_derived_tbl {
    int32_t mincode[17];    /* +0x000 */
    int32_t maxcode[18];    /* +0x044 maxcode[17] is a sentinel (0xFFFFF) */
    int valptr[17];         /* +0x08C */
    JHUFF_TBL *pub;         /* +0x0D0 */
    int look_nbits[256];    /* +0x0D4 */
    uint8_t look_sym[256];  /* +0x4D4 */
} d_derived_tbl;            /* 0x5D4 */

typedef struct bitread_perm_state {
    int32_t get_buffer;     /* +0x00 */
    int bits_left;          /* +0x04 */
    boolean printed_eod;    /* +0x08 */
} bitread_perm_state;

typedef struct bitread_working_state {
    const JOCTET *next_input_byte; /* +0x00 */
    size_t bytes_in_buffer;        /* +0x04 */
    int unread_marker;             /* +0x08 */
    int32_t get_buffer;            /* +0x0C */
    int bits_left;                 /* +0x10 */
    j_decompress_ptr cinfo;        /* +0x14 */
    boolean *printed_eod_ptr;      /* +0x18 */
} bitread_working_state;

typedef struct huff_savable_state {
    int last_dc_val[MAX_COMPS_IN_SCAN];
} huff_savable_state;

typedef struct huff_entropy_decoder {
    struct jpeg_entropy_decoder pub;          /* +0x00 */
    bitread_perm_state bitstate;              /* +0x08 */
    huff_savable_state saved;                 /* +0x14 */
    unsigned int restarts_to_go;              /* +0x24 */
    d_derived_tbl *dc_derived_tbls[NUM_HUFF_TBLS]; /* +0x28 */
    d_derived_tbl *ac_derived_tbls[NUM_HUFF_TBLS]; /* +0x38 */
} huff_entropy_decoder;                       /* 0x48 */

/* jdatasrc replacement (ALIBI): memory source, 0x28 bytes */
typedef struct my_source_mgr {
    jpeg_source_mgr pub;  /* +0x00 */
    void *infile;         /* +0x1C unused */
    JOCTET *buffer;       /* +0x20 0x1000 bytes */
    boolean start_of_file;/* +0x24 */
} my_source_mgr;


/* The message macros as libjpeg's jerror.h expands them */
#define ERREXIT(cinfo, code) \
    ((cinfo)->err->msg_code = (code), (*(cinfo)->err->error_exit)((j_common_ptr)(cinfo)))
#define ERREXIT1(cinfo, code, p1) \
    ((cinfo)->err->msg_code = (code), (cinfo)->err->msg_parm.i[0] = (p1), \
     (*(cinfo)->err->error_exit)((j_common_ptr)(cinfo)))
#define ERREXIT2(cinfo, code, p1, p2) \
    ((cinfo)->err->msg_code = (code), (cinfo)->err->msg_parm.i[0] = (p1), (cinfo)->err->msg_parm.i[1] = (p2), \
     (*(cinfo)->err->error_exit)((j_common_ptr)(cinfo)))
#define WARNMS(cinfo, code) \
    ((cinfo)->err->msg_code = (code), (*(cinfo)->err->emit_message)((j_common_ptr)(cinfo), -1))
#define WARNMS1(cinfo, code, p1) \
    ((cinfo)->err->msg_code = (code), (cinfo)->err->msg_parm.i[0] = (p1), \
     (*(cinfo)->err->emit_message)((j_common_ptr)(cinfo), -1))
#define TRACEMS(cinfo, lvl, code) \
    ((cinfo)->err->msg_code = (code), (*(cinfo)->err->emit_message)((j_common_ptr)(cinfo), (lvl)))
#define TRACEMS3(cinfo, lvl, code, p1, p2, p3) \
    { int *_mp = (cinfo)->err->msg_parm.i; _mp[0] = (p1); _mp[1] = (p2); _mp[2] = (p3); \
      (cinfo)->err->msg_code = (code); (*(cinfo)->err->emit_message)((j_common_ptr)(cinfo), (lvl)); }

/* the rest of the message macros: one or two parameters are stored after the code, more through a pointer before
 * it (as the original orders the stores) */
#define TRACEMS1(cinfo, lvl, code, p1) \
    ((cinfo)->err->msg_code = (code), (cinfo)->err->msg_parm.i[0] = (p1), \
     (*(cinfo)->err->emit_message)((j_common_ptr)(cinfo), (lvl)))
#define TRACEMS2(cinfo, lvl, code, p1, p2) \
    ((cinfo)->err->msg_code = (code), (cinfo)->err->msg_parm.i[0] = (p1), (cinfo)->err->msg_parm.i[1] = (p2), \
     (*(cinfo)->err->emit_message)((j_common_ptr)(cinfo), (lvl)))
#define TRACEMS4(cinfo, lvl, code, p1, p2, p3, p4)                                   \
    do {                                                                             \
        int *_mp = (cinfo)->err->msg_parm.i;                                         \
        _mp[0] = (p1); _mp[1] = (p2); _mp[2] = (p3); _mp[3] = (p4);                  \
        TRACEMS(cinfo, lvl, code);                                                \
    } while (0)
#define TRACEMS8(cinfo, lvl, code, p1, p2, p3, p4, p5, p6, p7, p8)                   \
    do {                                                                             \
        int *_mp = (cinfo)->err->msg_parm.i;                                         \
        _mp[0] = (p1); _mp[1] = (p2); _mp[2] = (p3); _mp[3] = (p4);                  \
        _mp[4] = (p5); _mp[5] = (p6); _mp[6] = (p7); _mp[7] = (p8);                  \
        TRACEMS(cinfo, lvl, code);                                                \
    } while (0)
#define WARNMS2(cinfo, code, p1, p2) \
    ((cinfo)->err->msg_code = (code), (cinfo)->err->msg_parm.i[0] = (p1), (cinfo)->err->msg_parm.i[1] = (p2), \
     (*(cinfo)->err->emit_message)((j_common_ptr)(cinfo), -1))

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* The library's interface: the public entry points (the application's and the modules') and every module's
 * initialiser and utility, as the library's own headers declare them for each of its files. VC5's choice between
 * equivalent operand orders and address forms follows how much the file declares before a function (a header with
 * more or fewer declarations flips some products in jdapistd, jdmaster and others), so every source sees all of
 * them, as it did in the original build. */

/* the application interface */
struct jpeg_error_mgr *jpeg_std_error(struct jpeg_error_mgr *err);
void jpeg_CreateCompress(j_compress_ptr cinfo, int version, size_t structsize);
void jpeg_CreateDecompress(j_decompress_ptr cinfo, int version, size_t structsize);
void jpeg_destroy_compress(j_compress_ptr cinfo);
void jpeg_destroy_decompress(j_decompress_ptr cinfo);
void jpeg_stdio_dest(j_compress_ptr cinfo, FILE *outfile);
void jpeg_alibi_mem_src(j_decompress_ptr cinfo, const JOCTET *data, uint32_t size);
int *jpeg_alibi_jmpbuf(void);
void jpeg_set_defaults(j_compress_ptr cinfo);
void jpeg_set_colorspace(j_compress_ptr cinfo, int colorspace);
void jpeg_default_colorspace(j_compress_ptr cinfo);
void jpeg_set_quality(j_compress_ptr cinfo, int quality, boolean force_baseline);
void jpeg_set_linear_quality(j_compress_ptr cinfo, int scale_factor, boolean force_baseline);
void jpeg_add_quant_table(j_compress_ptr cinfo, int which_tbl, const unsigned int *basic_table, int scale_factor,
                          boolean force_baseline);
int jpeg_quality_scaling(int quality);
void jpeg_suppress_tables(j_compress_ptr cinfo, boolean suppress);
JQUANT_TBL *jpeg_alloc_quant_table(j_common_ptr cinfo);
JHUFF_TBL *jpeg_alloc_huff_table(j_common_ptr cinfo);
void jpeg_start_compress(j_compress_ptr cinfo, boolean write_all_tables);
JDIMENSION jpeg_write_scanlines(j_compress_ptr cinfo, JSAMPARRAY scanlines, JDIMENSION num_lines);
void jpeg_finish_compress(j_compress_ptr cinfo);
JDIMENSION jpeg_write_raw_data(j_compress_ptr cinfo, JSAMPIMAGE data, JDIMENSION num_lines);
void jpeg_write_marker(j_compress_ptr cinfo, int marker, const JOCTET *dataptr, unsigned int datalen);
void jpeg_write_tables(j_compress_ptr cinfo);
int jpeg_read_header(j_decompress_ptr cinfo, boolean require_image);
boolean jpeg_start_decompress(j_decompress_ptr cinfo);
JDIMENSION jpeg_read_scanlines(j_decompress_ptr cinfo, JSAMPARRAY scanlines, JDIMENSION max_lines);
boolean jpeg_finish_decompress(j_decompress_ptr cinfo);
JDIMENSION jpeg_read_raw_data(j_decompress_ptr cinfo, JSAMPIMAGE data, JDIMENSION max_lines);
boolean jpeg_has_multiple_scans(j_decompress_ptr cinfo);
boolean jpeg_start_output(j_decompress_ptr cinfo, int scan_number);
boolean jpeg_finish_output(j_decompress_ptr cinfo);
boolean jpeg_input_complete(j_decompress_ptr cinfo);
void jpeg_new_colormap(j_decompress_ptr cinfo);
int jpeg_consume_input(j_decompress_ptr cinfo);
void jpeg_calc_output_dimensions(j_decompress_ptr cinfo);
void jpeg_set_marker_processor(j_decompress_ptr cinfo, int marker_code, boolean (*routine)(j_decompress_ptr));
void jpeg_abort_compress(j_compress_ptr cinfo);
void jpeg_abort_decompress(j_decompress_ptr cinfo);
void jpeg_abort(j_common_ptr cinfo);
void jpeg_destroy(j_common_ptr cinfo);
boolean jpeg_resync_to_restart(j_decompress_ptr cinfo, int desired);

/* the modules' initialisers */
void jinit_compress_master(j_compress_ptr cinfo);
void jinit_c_master_control(j_compress_ptr cinfo, boolean transcode_only);
void jinit_c_main_controller(j_compress_ptr cinfo, boolean need_full_buffer);
void jinit_c_prep_controller(j_compress_ptr cinfo, boolean need_full_buffer);
void jinit_c_coef_controller(j_compress_ptr cinfo, boolean need_full_buffer);
void jinit_color_converter(j_compress_ptr cinfo);
void jinit_downsampler(j_compress_ptr cinfo);
void jinit_forward_dct(j_compress_ptr cinfo);
void jinit_huff_encoder(j_compress_ptr cinfo);
void jinit_marker_writer(j_compress_ptr cinfo);
void jinit_master_decompress(j_decompress_ptr cinfo);
void jinit_d_main_controller(j_decompress_ptr cinfo, boolean need_full_buffer);
void jinit_d_coef_controller(j_decompress_ptr cinfo, boolean need_full_buffer);
void jinit_d_post_controller(j_decompress_ptr cinfo, boolean need_full_buffer);
void jinit_input_controller(j_decompress_ptr cinfo);
void jinit_marker_reader(j_decompress_ptr cinfo);
void jinit_huff_decoder(j_decompress_ptr cinfo);
void jinit_phuff_decoder(j_decompress_ptr cinfo);
void jinit_inverse_dct(j_decompress_ptr cinfo);
void jinit_upsampler(j_decompress_ptr cinfo);
void jinit_color_deconverter(j_decompress_ptr cinfo);
void jinit_merged_upsampler(j_decompress_ptr cinfo);
void jinit_memory_mgr(j_common_ptr cinfo);

/* utilities */
long jdiv_round_up(long a, long b);
long jround_up(long a, long b);
void jcopy_sample_rows(JSAMPARRAY input_array, int source_row, JSAMPARRAY output_array, int dest_row, int num_rows,
                       JDIMENSION num_cols);
void jcopy_block_row(JBLOCKROW input_row, JBLOCKROW output_row, JDIMENSION num_blocks);
void jzero_far(void *target, size_t bytestozero);
extern const int jpeg_natural_order[];

#endif
