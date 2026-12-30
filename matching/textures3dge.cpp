// Matching decompilation: the 3DGE's texture (3D engine, /O2 /G6 like nodes3dge.cpp; orig 0x45C030-0x45C2CF: an ALIBI
// image with a driver handle, its size fitted to a power of two; then its mip levels, to 0x45C69F). Visual C++ 6.0 SP4,
// compared with ar.bin by tools/matching/cmpfn.py.
#include <string.h>
#include "image.h"
#include "string3dge.h"
#include "color3.h"
#include "texture.h"
#include "device.h"

#include "error3dge.h"

struct Texture;

int PowerOfTwo(int);

// orig 0x45C030: loaded from a file (fatal when it isn't there)
Texture::Texture(const char *file, int convert_to, int f)
{
    width = height = pixel_count = bytes_pp = format = 0;
    pixels = palette = 0;
    driver = 0;
    name = file;
    Load(file);
    if (!IsOk()) Fatal3DGE("3DGE: File \"%s\" not found.", file);
    flags = f;
    Resize(width, height);
    if (convert_to) Convert(convert_to);
}

// orig 0x45C0F0: a copy of an image's pixels and palette
Texture::Texture(Image *img, const char *n, int convert_to, int f)
{
    driver = 0;
    name = n;
    width = img->width;
    height = img->height;
    pixel_count = img->pixel_count;
    bytes_pp = img->bytes_pp;
    format = img->format;
    if (img->pixels) {
        pixels = new unsigned char[pixel_count * bytes_pp];
        memcpy(pixels, img->pixels, pixel_count * bytes_pp);
    } else {
        pixels = 0;
    }
    if (img->palette) {
        palette = new unsigned char[0x300];
        memcpy(palette, img->palette, 0x300);
    } else {
        palette = 0;
    }
    flags = f;
    Resize(width, height);
    if (convert_to) Convert(convert_to);
}

// orig 0x45C1D0 (its scalar deleting destructor is orig 0x45C0D0)
Texture::~Texture()
{
}

// orig 0x45C1F0: in the driver's preferred format, then created and uploaded by the driver
int Texture::Upload(Device *dev)
{
    Convert(dev->texmgr->PreferredFormat(this));
    if (!dev->texmgr->Create(this)) return 0;
    return dev->texmgr->Upload(this) != 0;
}

// orig 0x45C230: square, the larger power of two (at most 256) of the two sizes; mipmaps when asked for. Image::Resize's
// override (the original vtable's third slot; the constructors' calls are direct, as in any constructor)
void Texture::Resize(int w, int h)
{
    int a = PowerOfTwo(w);
    int b = PowerOfTwo(h);
    int size = a > b ? a : b;
    for (log2size = 0; log2size < 9; log2size++)
        if (1 << log2size == size) break;
    if (size != width || size != height) Image::Resize(size, size);
    if (flags & 2) MakeMipmaps();
}

// orig 0x45C2A0: the largest power of two up to x, at most 256 (0 below 1)
int PowerOfTwo(int x)
{
    if (x >= 256) return 256;
    int r = 0;
    int p = 1;
    for (int i = 0; i < 9; i++) {
        if (x >= p) r = p;
        p <<= 1;
    }
    return r;
}

extern const int g_mip_pixels[11] = {1, 5, 21, 85, 341, 1365, 5461, 21845, 87381, 349525, 1398101};    // 0x4772C4 the pixels of a full mip chain of a 2^n square: 1, 5, 21, 85, ...

// orig 0x45C2D0: appends the mip levels to the pixels, each a box filter of level 0 (2^k blocks). True colour through
// 32 bits and back; paletted ones average the palette colours and take the nearest entry. Out starts as the chain,
// before shift and block, and steps over level 0 after the copy; the pixel count is its own variable; the doubled shift
// is one variable per level (shift << 1); each palette byte is read before its difference is taken
void Texture::MakeMipmaps()
{
    int fmt = format;
    if (format != 8 && format != 0x0B) {
        Convert(0x20);
        int total = g_mip_pixels[log2size];
        pixel_count = total;
        unsigned char *chain = new unsigned char[total * 4];
        int size = 1 << log2size;
        int area = size * size;
        unsigned char *out = chain;
        int shift = 1;
        int block = 2;
        memcpy(out, pixels, area * 4);
        out += area * 4;
        int n = size >> 1;
        do {
            int bits = shift << 1;
            unsigned char *row = pixels;
            for (int by = 0; by < n; by++) {
                unsigned char *src = row;
                for (int bx = 0; bx < n; bx++) {
                    unsigned char *line = src;
                    int s0 = 0, s1 = 0, s2 = 0, s3 = 0;
                    src += block * 4;
                    for (int y = 0; y < block; y++) {
                        unsigned char *p = line;
                        for (int x = 0; x < block; x++) {
                            s0 += p[0];
                            s1 += p[1];
                            s2 += p[2];
                            s3 += p[3];
                            p += 4;
                        }
                        line += size * 4;
                    }
                    out[0] = s0 >> bits;
                    out[1] = s1 >> bits;
                    out[2] = s2 >> bits;
                    out[3] = s3 >> bits;
                    out += 4;
                }
                row += width * block * 4;
            }
            n >>= 1;
            shift++;
            block <<= 1;
        } while (n);
        delete pixels;
        pixels = chain;
        Convert(fmt);
        return;
    }
    int total = g_mip_pixels[log2size];
    pixel_count = total;
    unsigned char *chain = new unsigned char[total];
    int size = 1 << log2size;
    int area = size * size;
    unsigned char *out = chain;
    int shift = 1;
    int block = 2;
    memcpy(out, pixels, area);
    out += area;
    int n = size >> 1;
    do {
        int bits = shift << 1;
        unsigned char *row = pixels;
        for (int by = 0; by < n; by++) {
            unsigned char *src = row;
            for (int bx = 0; bx < n; bx++) {
                int r = 0, g = 0, b = 0;
                unsigned char *line = src;
                src += block;
                for (int y = 0; y < block; y++) {
                    const unsigned char *p = line;
                    for (int x = 0; x < block; x++) {
                        unsigned char v = *p++;
                        const unsigned char *c = palette + v * 3;
                        r += c[0];
                        g += c[1];
                        b += c[2];
                    }
                    line += size;
                }
                b >>= bits;
                g >>= bits;
                r >>= bits;
                int best = 0, bestd = 0x1000000;
                const unsigned char *c = palette;
                for (int i = 0; i < 0x100; i++) {
                    int dr = *c++;
                    dr -= r;
                    int dg = *c++;
                    dg -= g;
                    int db = *c++;
                    db -= b;
                    int d = db * db + dg * dg + dr * dr;
                    if (d < bestd) {
                        bestd = d;
                        best = i;
                    }
                }
                *out++ = best;
            }
            row += width * block;
        }
        n >>= 1;
        shift++;
        block <<= 1;
    } while (n);
    delete pixels;
    pixels = chain;
}
