/* From libpng 0.96, Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc., and (c) 1996, 1997 Andreas Dilger.
 * Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled libpng 0.96's shared part (png.c; orig 0x43FB00-0x43FE0B, the version,
 * signature, chunk names and interlace tables at 0x484C60-0x484DCD): the signature check, zlib's allocator, the
 * chunk CRC and the info structure. Its version string says "0.95" while the application's png.h says "0.96". Visual
 * C++ 5.0 Professional SP3 /Ox /J, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of
 * its comments follow the library's own (NOTICES.md); the structures are matching/png.h. */
#define PNG_INTERNAL
#include "png.h"

/* orig 0x484C60: the library's version, checked against the application's by png_create_read_struct */
char png_libpng_ver[] = "0.95";

/* orig 0x484C68: the PNG file signature */
png_byte png_sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};

/* orig 0x484C70-0x484CEC: the known chunk types, in ASCII numbers */
png_byte png_IHDR[5] = {73, 72, 68, 82, '\0'};
png_byte png_IDAT[5] = {73, 68, 65, 84, '\0'};
png_byte png_IEND[5] = {73, 69, 78, 68, '\0'};
png_byte png_PLTE[5] = {80, 76, 84, 69, '\0'};
png_byte png_bKGD[5] = {98, 75, 71, 68, '\0'};
png_byte png_cHRM[5] = {99, 72, 82, 77, '\0'};
png_byte png_gAMA[5] = {103, 65, 77, 65, '\0'};
png_byte png_hIST[5] = {104, 73, 83, 84, '\0'};
png_byte png_oFFs[5] = {111, 70, 70, 115, '\0'};
png_byte png_pCAL[5] = {112, 67, 65, 76, '\0'};
png_byte png_pHYs[5] = {112, 72, 89, 115, '\0'};
png_byte png_sBIT[5] = {115, 66, 73, 84, '\0'};
png_byte png_tEXt[5] = {116, 69, 88, 116, '\0'};
png_byte png_tIME[5] = {116, 73, 77, 69, '\0'};
png_byte png_tRNS[5] = {116, 82, 78, 83, '\0'};
png_byte png_zTXt[5] = {122, 84, 88, 116, '\0'};

/* the interlace passes (0 - 6): orig 0x484CF0 the start of a block, 0x484D10 the offset to the next one, 0x484D30 and
 * 0x484D50 the same in y, 0x484D70 the pixels valid in a pass, 0x484D90 the pixels to overwrite while displaying */
int png_pass_start[] = {0, 4, 0, 2, 0, 1, 0};
int png_pass_inc[] = {8, 8, 4, 4, 2, 2, 1};
int png_pass_ystart[] = {0, 0, 4, 0, 2, 0, 1};
int png_pass_yinc[] = {8, 8, 8, 4, 4, 2, 2};
int png_pass_mask[] = {0x80, 0x08, 0x88, 0x22, 0xaa, 0x55, 0xff};
int png_pass_dsp_mask[] = {0xff, 0x0f, 0xff, 0x33, 0xff, 0x55, 0xff};

/* orig 0x43FB00: the first num_bytes signature bytes already handled by the application */
void png_set_sig_bytes(png_structp png_ptr, int num_bytes)
{
    if (num_bytes > 8)
        png_error(png_ptr, "Too many bytes for PNG signature.");

    png_ptr->sig_bytes = num_bytes < 0 ? 0 : num_bytes;
}

/* orig 0x43FB30: num_to_check bytes of the signature from start compared like memcmp */
int png_sig_cmp(png_bytep sig, png_size_t start, png_size_t num_to_check)
{
    if (num_to_check > 8)
        num_to_check = 8;
    else if (num_to_check < 1)
        return (0);

    if (start > 7)
        return (0);

    if (start + num_to_check > 8)
        num_to_check = 8 - start;

    return ((int)(png_memcmp(&sig[start], &png_sig[start], num_to_check)));
}

/* orig 0x43FB90: the older check, true on a match */
int png_check_sig(png_bytep sig, int num)
{
    return ((int)!png_sig_cmp(sig, (png_size_t)0, (png_size_t)num));
}

/* orig 0x43FBB0: zlib's allocator, zeroed through png_malloc */
voidpf png_zalloc(voidpf png_ptr, uInt items, uInt size)
{
    png_voidp ptr;
    png_uint_32 num_bytes;

    num_bytes = (png_uint_32)items * size;
    ptr = png_malloc((png_structp)png_ptr, num_bytes);
    if (num_bytes > (png_uint_32)0x8000) {
        png_memset(ptr, 0, (png_size_t)0x8000L);
        png_memset((png_bytep)ptr + (png_size_t)0x8000L, 0, (png_size_t)(num_bytes - (png_uint_32)0x8000L));
    } else {
        png_memset(ptr, 0, (png_size_t)num_bytes);
    }
    return ((voidpf)ptr);
}

/* orig 0x43FC20 */
void png_zfree(voidpf png_ptr, voidpf ptr)
{
    png_free((png_structp)png_ptr, (png_voidp)ptr);
}

/* orig 0x43FC40 */
void png_reset_crc(png_structp png_ptr)
{
    png_ptr->crc = crc32(0, Z_NULL, 0);
}

/* orig 0x43FC60: skipped for an ancillary chunk whose CRC is used without a warning, and for a critical one whose CRC is
 * ignored */
void png_calculate_crc(png_structp png_ptr, png_bytep ptr, png_size_t length)
{
    int need_crc = 1;

    if (png_ptr->chunk_name[0] & 0x20) /* ancillary */
    {
        if ((png_ptr->flags & PNG_FLAG_CRC_ANCILLARY_MASK) ==
            (PNG_FLAG_CRC_ANCILLARY_USE | PNG_FLAG_CRC_ANCILLARY_NOWARN))
            need_crc = 0;
    } else /* critical */
    {
        if (png_ptr->flags & PNG_FLAG_CRC_CRITICAL_IGNORE)
            need_crc = 0;
    }

    if (need_crc)
        png_ptr->crc = crc32(png_ptr->crc, ptr, (uInt)length);
}

/* orig 0x43FCC0 */
png_infop png_create_info_struct(png_structp png_ptr)
{
    png_infop info_ptr;

    if ((info_ptr = (png_infop)png_create_struct(PNG_STRUCT_INFO)) != NULL) {
        png_info_init(info_ptr);
    }

    return (info_ptr);
}

/* orig 0x43FCE0 */
void png_destroy_info_struct(png_structp png_ptr, png_infopp info_ptr_ptr)
{
    png_infop info_ptr = NULL;

    if (info_ptr_ptr != NULL)
        info_ptr = *info_ptr_ptr;

    if (info_ptr != NULL) {
        png_info_destroy(png_ptr, info_ptr);

        png_destroy_struct((png_voidp)info_ptr);
        *info_ptr_ptr = (png_infop)NULL;
    }
}

/* orig 0x43FD20 */
void png_info_init(png_infop info_ptr)
{
    /* set everything to 0 */
    png_memset(info_ptr, 0, sizeof(png_info));
}

/* orig 0x43FD30: the memory the info structure points to freed (png_free takes NULL), then the structure cleared */
void png_info_destroy(png_structp png_ptr, png_infop info_ptr)
{
    int i;

    if (info_ptr->text != NULL) {
        for (i = 0; i < info_ptr->num_text; i++) {
            png_free(png_ptr, info_ptr->text[i].key);
        }

        png_free(png_ptr, info_ptr->text);
    }
    png_free(png_ptr, info_ptr->pcal_purpose);
    png_free(png_ptr, info_ptr->pcal_units);
    if (info_ptr->pcal_params != NULL) {
        for (i = 0; i < info_ptr->pcal_nparams; i++) {
            png_free(png_ptr, info_ptr->pcal_params[i]);
        }
        png_free(png_ptr, info_ptr->pcal_params);
    }

    png_info_init(info_ptr);
}

/* orig 0x43FDF0 */
png_voidp png_get_io_ptr(png_structp png_ptr)
{
    return (png_ptr->io_ptr);
}

/* orig 0x43FE00: reading from a stdio file */
void png_init_io(png_structp png_ptr, FILE *fp)
{
    png_ptr->io_ptr = (png_voidp)fp;
}
