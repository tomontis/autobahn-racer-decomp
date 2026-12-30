/* From libpng 0.96, Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc., and (c) 1996, 1997 Andreas Dilger.
 * Altered: a reconstruction. Terms: NOTICES.md. */
/* Matching decompilation: the bundled libpng 0.96's information storage (pngset.c; orig 0x454AE0-0x454FA4): chunk
 * data stored in png_info, the chunk's PNG_INFO_* bit set; a NULL info pointer is ignored. Visual C++ 5.0
 * Professional SP3 /Ox /J, compared with ar.bin by tools/matching/cmpfn.py. Its names, structure and many of its
 * comments follow the library's own (NOTICES.md); the structures are matching/png.h. */
#define PNG_INTERNAL
#include "png.h"

/* orig 0x454AE0 */
void png_set_bKGD(png_structp png_ptr, png_infop info_ptr, png_color_16p background)
{
    if (info_ptr == NULL)
        return;

    png_memcpy(&(info_ptr->background), background, sizeof(png_color_16));
    info_ptr->valid |= PNG_INFO_bKGD;
}

/* orig 0x454B10: stored as floats */
void png_set_cHRM(png_structp png_ptr, png_infop info_ptr, double white_x, double white_y, double red_x,
                  double red_y, double green_x, double green_y, double blue_x, double blue_y)
{
    if (info_ptr == NULL)
        return;

    info_ptr->x_white = (float)white_x;
    info_ptr->y_white = (float)white_y;
    info_ptr->x_red = (float)red_x;
    info_ptr->y_red = (float)red_y;
    info_ptr->x_green = (float)green_x;
    info_ptr->y_green = (float)green_y;
    info_ptr->x_blue = (float)blue_x;
    info_ptr->y_blue = (float)blue_y;
    info_ptr->valid |= PNG_INFO_cHRM;
}

/* orig 0x454B70 */
void png_set_gAMA(png_structp png_ptr, png_infop info_ptr, double file_gamma)
{
    if (info_ptr == NULL)
        return;

    info_ptr->gamma = (float)file_gamma;
    info_ptr->valid |= PNG_INFO_gAMA;
}

/* orig 0x454B90 */
void png_set_hIST(png_structp png_ptr, png_infop info_ptr, png_uint_16p hist)
{
    if (info_ptr == NULL)
        return;

    info_ptr->hist = hist;
    info_ptr->valid |= PNG_INFO_hIST;
}

/* orig 0x454BB0: the channels, pixel depth and row size follow from the colour type and depth */
void png_set_IHDR(png_structp png_ptr, png_infop info_ptr, png_uint_32 width, png_uint_32 height, int bit_depth,
                  int color_type, int interlace_type, int compression_type, int filter_type)
{
    if (info_ptr == NULL)
        return;

    info_ptr->width = width;
    info_ptr->height = height;
    info_ptr->bit_depth = (png_byte)bit_depth;
    info_ptr->color_type = (png_byte)color_type;
    info_ptr->compression_type = (png_byte)compression_type;
    info_ptr->filter_type = (png_byte)filter_type;
    info_ptr->interlace_type = (png_byte)interlace_type;
    if (info_ptr->color_type == PNG_COLOR_TYPE_PALETTE)
        info_ptr->channels = 1;
    else if (info_ptr->color_type & PNG_COLOR_MASK_COLOR)
        info_ptr->channels = 3;
    else
        info_ptr->channels = 1;
    if (info_ptr->color_type & PNG_COLOR_MASK_ALPHA)
        info_ptr->channels++;
    info_ptr->pixel_depth = (png_byte)(info_ptr->channels * info_ptr->bit_depth);
    info_ptr->rowbytes = ((info_ptr->width * info_ptr->pixel_depth + 7) >> 3);
}

/* orig 0x454C30 */
void png_set_oFFs(png_structp png_ptr, png_infop info_ptr, png_uint_32 offset_x, png_uint_32 offset_y,
                  int unit_type)
{
    if (info_ptr == NULL)
        return;

    info_ptr->x_offset = offset_x;
    info_ptr->y_offset = offset_y;
    info_ptr->offset_unit_type = (png_byte)unit_type;
    info_ptr->valid |= PNG_INFO_oFFs;
}

/* orig 0x454C60: the strings are copied, and the parameter array gets a NULL after the last */
void png_set_pCAL(png_structp png_ptr, png_infop info_ptr, png_charp purpose, png_int_32 X0, png_int_32 X1,
                  int type, int nparams, png_charp units, png_charpp params)
{
    png_uint_32 length;
    int i;

    if (info_ptr == NULL)
        return;

    length = png_strlen(purpose) + 1;
    info_ptr->pcal_purpose = (png_charp)png_malloc(png_ptr, length);
    png_memcpy(info_ptr->pcal_purpose, purpose, (png_size_t)length);

    info_ptr->pcal_X0 = X0;
    info_ptr->pcal_X1 = X1;
    info_ptr->pcal_type = (png_byte)type;
    info_ptr->pcal_nparams = (png_byte)nparams;

    length = png_strlen(units) + 1;
    info_ptr->pcal_units = (png_charp)png_malloc(png_ptr, length);
    png_memcpy(info_ptr->pcal_units, units, (png_size_t)length);

    info_ptr->pcal_params = (png_charpp)png_malloc(png_ptr, (png_uint_32)((nparams + 1) * sizeof(png_charp)));
    info_ptr->pcal_params[nparams] = NULL;

    for (i = 0; i < nparams; i++) {
        length = png_strlen(params[i]) + 1;
        info_ptr->pcal_params[i] = (png_charp)png_malloc(png_ptr, length);
        png_memcpy(info_ptr->pcal_params[i], params[i], (png_size_t)length);
    }

    info_ptr->valid |= PNG_INFO_pCAL;
}

/* orig 0x454DA0 */
void png_set_pHYs(png_structp png_ptr, png_infop info_ptr, png_uint_32 res_x, png_uint_32 res_y, int unit_type)
{
    if (info_ptr == NULL)
        return;

    info_ptr->x_pixels_per_unit = res_x;
    info_ptr->y_pixels_per_unit = res_y;
    info_ptr->phys_unit_type = (png_byte)unit_type;
    info_ptr->valid |= PNG_INFO_pHYs;
}

/* orig 0x454DD0 */
void png_set_PLTE(png_structp png_ptr, png_infop info_ptr, png_colorp palette, int num_palette)
{
    if (info_ptr == NULL)
        return;

    info_ptr->palette = palette;
    info_ptr->num_palette = (png_uint_16)num_palette;
    info_ptr->valid |= PNG_INFO_PLTE;
}

/* orig 0x454E00 */
void png_set_sBIT(png_structp png_ptr, png_infop info_ptr, png_color_8p sig_bit)
{
    if (info_ptr == NULL)
        return;

    png_memcpy(&(info_ptr->sig_bit), sig_bit, sizeof(png_color_8));
    info_ptr->valid |= PNG_INFO_sBIT;
}

/* orig 0x454E30: the entries appended to info_ptr->text, which grows by 8 more than needed; the strings are not
 * copied, and a NULL text becomes "" */
void png_set_text(png_structp png_ptr, png_infop info_ptr, png_textp text_ptr, int num_text)
{
    int i;

    if (info_ptr == NULL || num_text == 0)
        return;

    /* enough space in the info structure's text array for all the new entries */
    if (info_ptr->num_text + num_text > info_ptr->max_text) {
        if (info_ptr->text != NULL) {
            png_textp old_text;
            int old_max;

            old_max = info_ptr->max_text;
            info_ptr->max_text = info_ptr->num_text + num_text + 8;
            old_text = info_ptr->text;
            info_ptr->text = (png_textp)png_malloc(png_ptr, (png_uint_32)info_ptr->max_text * sizeof(png_text));
            png_memcpy(info_ptr->text, old_text, (png_size_t)(old_max * sizeof(png_text)));
            png_free(png_ptr, old_text);
        } else {
            info_ptr->max_text = num_text + 8;
            info_ptr->num_text = 0;
            info_ptr->text = (png_textp)png_malloc(png_ptr, (png_uint_32)info_ptr->max_text * sizeof(png_text));
        }
    }

    for (i = 0; i < num_text; i++) {
        png_textp textp = &(info_ptr->text[info_ptr->num_text]);

        if (text_ptr[i].text == NULL)
            text_ptr[i].text = "";

        if (text_ptr[i].text[0] == '\0') {
            textp->text_length = 0;
            textp->compression = -1;
        } else {
            textp->text_length = png_strlen(text_ptr[i].text);
            textp->compression = text_ptr[i].compression;
        }
        textp->text = text_ptr[i].text;
        textp->key = text_ptr[i].key;
        info_ptr->num_text++;
    }
}

/* orig 0x454F30 */
void png_set_tIME(png_structp png_ptr, png_infop info_ptr, png_timep mod_time)
{
    if (info_ptr == NULL)
        return;

    png_memcpy(&(info_ptr->mod_time), mod_time, sizeof(png_time));
    info_ptr->valid |= PNG_INFO_tIME;
}

/* orig 0x454F60 */
void png_set_tRNS(png_structp png_ptr, png_infop info_ptr, png_bytep trans, int num_trans,
                  png_color_16p trans_values)
{
    if (info_ptr == NULL)
        return;

    if (trans != NULL) {
        info_ptr->trans = trans;
    }

    if (trans_values != NULL) {
        png_memcpy(&(info_ptr->trans_values), trans_values, sizeof(png_color_16));
    }
    info_ptr->num_trans = (png_uint_16)num_trans;
    info_ptr->valid |= PNG_INFO_tRNS;
}
