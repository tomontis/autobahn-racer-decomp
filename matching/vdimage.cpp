// Matching decompilation: d3d.vd's image class, the object at orig 0x1000D7A0-0x1000D992 (vtable 0x1001750C, its base's
// 0x10017518): a pixel buffer with its size and format. A Device's frame buffer description (Lock) is one without
// pixels of its own; GetILogo's logo is a real one. Visual C++ 6.0 SP4 /O2 /G6, compared with d3d.vd by
// tools/matching/cmpfn.py.
#include "image.h"

// The base: the error code (set before the image's vtable: the base's constructor), a destructor and the error text
// (0x1000DDF0, vdimgerr.cpp's)
inline Object::Object() { error = 0; }
inline Object::~Object() {}

const char *g_image_errors[4] = {"Ok", "Invalid Parameters", "Out of memory", "Could not retrieve image"};   // 0x10024250 "Ok", "Invalid Parameters", "Out of memory", "Could not retrieve image"

// orig 0x1000D7A0 (vtable slot 1): the text for 0, 0x12D, 0x12E, 0x12F. Other values index the table by
// (error - 300) % 4 (a value below 300 reads before it)
const char *Image::ErrorText()
{
    if (error)
        return g_image_errors[(error - 300) % 4];
    return g_image_errors[0];
}

// orig 0x1000D7D0: an empty image
Image::Image()
{
    width = height = pixel_count = bytes_pp = pitch = 0;
    format = 0;
    pixels = palette = 0;
    valid = 1;
}

// orig 0x1000D820: bytes per pixel of a format (bits per pixel): 8-11 one, 14-17 two, 24 three, 32 four, else 0
int Image::BytesPerPixel(int format)
{
    switch (format) {
    case 8:
    case 9:
    case 10:
    case 11:
        return 1;
    case 14:
    case 15:
    case 16:
    case 17:
        return 2;
    case 24:
        return 3;
    case 32:
        return 4;
    }
    return 0;
}

// orig 0x1000D890: w x h pixels in format, with the pixel buffer and, for formats 8 and 11, a 256-colour palette. A
// failed allocation sets error 0x12E and leaves valid unset. Original bug, kept: without pixels palette stays unset too,
// and the destructor deletes it
Image::Image(int w, int h, int format)
{
    width = w;
    height = h;
    this->format = format;
    pixel_count = w * h;
    bytes_pp = BytesPerPixel(format);
    pitch = width * bytes_pp;
    pixels = new unsigned char[pixel_count * bytes_pp];
    if (!pixels) {
        error = 0x12E;
        return;
    }
    palette = 0;
    if (format == 8 || format == 11) {
        palette = new unsigned char[0x300];
        if (!palette) {
            error = 0x12E;
            return;
        }
    }
    valid = 1;
}

// orig 0x1000D940
Image::~Image()
{
    delete pixels;
    delete palette;
}

// orig 0x1000D990 (vtable slot 2): does nothing
void Image::Resize(int w, int h) {}
