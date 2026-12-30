// Matching decompilation: ALIBI's image codecs BMP, PPM, IFF, TGA, PCX, Cel, XBM, XPM, XWD and Sun raster (platform
// library, /Ox /Oa; orig 0x433940-0x437B6F: each codec's loader, saver and constructor, with the raster codec's
// helpers). One object in the original: ALIBI's library gives it as one member (the image file names the codecs'
// constructors, the raster one first, and the XBM, XPM and XWD codecs, which nothing references, are linked). The PPM
// codec's region is /Ow without /Oa (#pragma optimize: its globals and __forceinline token reader are defined inside
// it, since an expanded body keeps the options of the region it is defined in); of the raster codec's helpers,
// Ras_ExpandBits, Ras_ReadBE32 and Ras_SwapRB are without /Oa. Each codec's loader, saver and constructor were once a
// file of their own (the pull order and the unreferenced XBM, XPM and XWD codecs say one object). Visual C++ 6.0 SP4,
// compared with ar.bin by tools/matching/cmpfn.py.

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <iostream.h>
#include <fstream.h>
#include "image.h"



struct ListNode {
    ListNode *next;         // +0x04
    ListNode *prev;         // +0x08
    ListNode() { next = prev = 0; }
    virtual ~ListNode() {}
};

struct ImageCodec : ListNode {
    const char *extensions; // +0x0C
    virtual int Load(Image *image, const char *file, int flags) = 0;
    virtual int Save(Image *image, const char *file, int flags) = 0;
};

#define CODEC(name) \
    struct name : ImageCodec { \
        name(); \
        int Load(Image *image, const char *file, int flags); \
        int Save(Image *image, const char *file, int flags); \
    }
CODEC(BmpCodec);
CODEC(PpmCodec);
CODEC(IffCodec);
CODEC(TgaCodec);
CODEC(PcxCodec);
CODEC(CelCodec);
CODEC(XbmCodec);
CODEC(XpmCodec);
CODEC(XwdCodec);
CODEC(RasCodec);

class lstream : public fstream {
public:
    int in_archive;         // +0x14
    unsigned char *data;    // +0x18
    int data_aux;           // +0x1C
    unsigned int pos;       // +0x20
    unsigned int size;      // +0x24
    int keyed;              // +0x28
    int error;              // +0x2C
    fstream *file;          // +0x30
    lstream(const char *name, int mode, int prot);
    virtual ~lstream();
    ostream &Seek(long off, int dir);
    istream &Read(char *buf, int n);
    istream &Read(unsigned char *buf, int n);
    long Tell();
    int IsOpen();
    char Fail();
    int Close();
};

struct PcxHeader {
    unsigned char manufacturer; // +0x00 0x0A
    unsigned char version;
    unsigned char encoding;
    unsigned char bits;
    short xmin;             // +0x04
    short ymin;             // +0x06
    short xmax;             // +0x08
    short ymax;             // +0x0A
    unsigned char misc[0x35];
    unsigned char planes;   // +0x41 1 or 3
    unsigned char rest[0x3E];
    unsigned int filesize;  // +0x80
    PcxHeader(lstream &s)
    {
        s.Seek(0, ios::end);
        filesize = s.Tell();
        s.Seek(0, ios::beg);
        s.Read((char *)this, 0x80);
    }
    void Decode8(lstream *s, Image *img);
    void Decode24(lstream *s, Image *img);
};

struct RasHeader {
    unsigned magic;         // 0x59A66A95
    int width, height, depth, length, type, maptype, maplength;
};

inline int Find(const char *s, const char *pat)
{
    if (!s || !pat) return -1;
    int k = 0;
    for (int i = 0; s[i]; i++) {
        if (s[i] == pat[k]) k++;
        else k = 0;
        if (!pat[k]) return i;
    }
    return -1;
}

// The codecs' extension lists as named arrays: initialised data, so VC6 puts them in .data ahead of every string
// literal of the file, in this order (the original's .data has the ten lists first, then the functions' strings in code
// order; as literals in the constructors each came after its codec's strings). Not const (that puts them in .rdata);
// 4-byte aligned like the literals. The constructors' code is the same.
static char s_ext_bmp[] = ".bmp";
static char s_ext_ppm[] = ".ppm";
static char s_ext_iff[] = ".iff;.lbm;.ham;.ham8;.ilbm;.ehb";
static char s_ext_tga[] = ".tga";
static char s_ext_pcx[] = ".pcx";
static char s_ext_cel[] = ".cel";
static char s_ext_xbm[] = ".xbm";
static char s_ext_xpm[] = ".xpm";
static char s_ext_xwd[] = ".xwd";
static char s_ext_ras[] = ".ras;.sun";

int Ras_WriteBE32(int v, fstream *f);
int Ras_ReadRle(unsigned char *dst, int width, int rows, lstream *s, int reset);
void Ras_ExpandBits(unsigned char *dst, const unsigned char *src, int n);
int Ras_ReadBE32(unsigned *out, lstream *s);
void Ras_SwapRB(unsigned char *p, int w, int h);

// orig 0x433940: pixel x of a 1- or 4-bit row (the first pixel in the byte's high bits once the caller flips x). The shift
// is written out twice (a local for it changes the registers)
unsigned Bits_GetPixel(const unsigned char *row, unsigned bits, unsigned x)
{
    unsigned mask = (1 << bits) - 1;
    unsigned low, shift, lg;
    if (bits == 1) {
        low = 7;
        shift = 3;
        lg = 0;
    } else {
        low = 1;
        lg = 2;
        shift = 1;
    }
    unsigned i = x & low;
    return (row[x >> shift] & (mask << (i << lg))) >> (i << lg);
}

// orig 0x4339A0: 1, 4, 8, 16, 24 and 32 bits, uncompressed, read in 64 KB chunks into rows bottom-up or top-down by the
// height's sign (right to left for a negative width). The row padding is skipped as (x & 3) ^ 3 (original bug, kept:
// one byte short, and for 1- and 4-bit rows counted from the pixels, not the bytes), biCompression isn't looked at and
// 16-bit files count as 5:6:5, although BMP's are 5:5:5; and the 1- and 4-bit rows are stored before y is checked (the
// original's); a failed read leaks the chunk. Every pixel is written as img->pixels[y * rowbytes + x], with no local
// for the pixels, the row or its step (VC6 steps img->pixels + y * rowbytes itself, after the loop's guard; a row
// pointer computed for each pixel gives the same code here, but other code in IffCodec::Load further down); the padding
// is counted in its own variable (the original tests x's sign twice); h is read before w, and rowbytes from img->width.
// The width and height are if/else stores, the four header checks have their own returns (the frame order), the read is
// tested through an ios pointer.
int BmpCodec::Load(Image *img, const char *file, int flags)
{
    if (!img || !file) return 0;
    unsigned char *colors = 0;
    lstream f(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.IsOpen()) return 0;
    f.Seek(0, ios::end);
    int fsize = f.Tell();
    f.Seek(0, ios::beg);
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    f.Read((unsigned char *)&fh, 14);
    f.Read((unsigned char *)&ih, 0x28);
    if (fh.bfType != 0x4D42) return 0;
    if (fh.bfSize != fsize) return 0;
    if (ih.biSize != 0x28) return 0;
    if (ih.biPlanes != 1) return 0;
    if (ih.biBitCount != 1 && ih.biBitCount != 4 && ih.biBitCount != 8 && ih.biBitCount != 16 && ih.biBitCount != 24 &&
        ih.biBitCount != 32)
        return 0;
    unsigned char *chunk = new unsigned char[0x10000];
    if (!chunk) return 0;
    if (ih.biWidth < 0) img->width = -ih.biWidth; else img->width = ih.biWidth;
    if (ih.biHeight < 0) img->height = -ih.biHeight; else img->height = ih.biHeight;
    img->format = ih.biBitCount;
    if (img->format < 8) img->format = 8;
    img->pixel_count = img->width * img->height;
    int h = img->height;
    int w = img->width;
    img->bytes_pp = (img->format + 1) >> 3;
    if (img->format == 8) {
        colors = new unsigned char[(1 << ih.biBitCount) * 4];
        if (!colors) {
            delete chunk;
            return 0;
        }
        f.Read(colors, (1 << ih.biBitCount) * 4);
        img->palette = new unsigned char[0x300];
        if (!img->palette) {
            delete chunk;
            delete colors;
            return 0;
        }
        for (int k = 0; k < 0x300; k++) img->palette[k] = 0;   // a loop (VC6 makes it rep stos), not memset
        for (int i = 0; i < (1 << ih.biBitCount); i++) {
            img->palette[i * 3] = colors[i * 4 + 2];
            img->palette[i * 3 + 1] = colors[i * 4 + 1];
            img->palette[i * 3 + 2] = colors[i * 4];
        }
    }
    delete colors;
    img->pixels = new unsigned char[img->bytes_pp * w * h];
    if (!img->pixels) {
        delete chunk;
        return 0;
    }
    f.Seek(fh.bfOffBits, ios::beg);
    int rowbytes = img->bytes_pp * img->width;
    int total = 0;
    int left = fsize - f.Tell();
    int n = left > 0x10000 ? 0x10000 : left;
    int x = ih.biWidth <= 0 ? rowbytes - 1 : 0;
    int y = ih.biHeight >= 0 ? h - 1 : 0;
    int dx = x ? -1 : 1;
    int dy = y ? -1 : 1;
    for (;;) {
        ios *r = &f.Read(chunk, n);
        if (!(void *)*r) break;
        if (f.Fail()) return 0;
        if (!n) break;
        if (ih.biBitCount >= 8) {
            for (int i = 0; i < n; i++) {
                if (y < 0 || y >= h) continue;
                img->pixels[y * rowbytes + x] = chunk[i];
                x += dx;
                if (x < 0 || x >= rowbytes) {
                    int pad = x;
                    if (pad < 0) pad = -pad;
                    pad &= 3;
                    if (pad) pad ^= 3;
                    i += pad;
                    x = dx == 1 ? 0 : rowbytes - 1;
                    y += dy;
                    if (y < 0 || y >= h) break;
                }
            }
        } else if (ih.biBitCount == 1) {
            for (int j = 0; j < n * 8; j++) {
                img->pixels[y * rowbytes + x] = Bits_GetPixel(chunk, 1, j ^ 7);
                x += dx;
                if (x < 0 || x >= rowbytes) {
                    int pad = x;
                    if (pad < 0) pad = -pad;
                    pad &= 3;
                    if (pad) pad ^= 3;
                    j += pad * 8;
                    x = dx == 1 ? 0 : rowbytes - 1;
                    y += dy;
                    if (y < 0 || y >= h) break;
                }
            }
        } else if (ih.biBitCount == 4) {
            for (int j = 0; j < n * 2; j++) {
                img->pixels[y * rowbytes + x] = Bits_GetPixel(chunk, 4, j ^ 1);
                x += dx;
                if (x < 0 || x >= rowbytes) {
                    int pad = x;
                    if (pad < 0) pad = -pad;
                    pad &= 3;
                    if (pad) pad ^= 3;
                    j += pad * 2;
                    x = dx == 1 ? 0 : rowbytes - 1;
                    y += dy;
                    if (y < 0 || y >= h) break;
                }
            }
        }
        total += n;
        left = fsize - f.Tell();
        n = left > 0x10000 ? 0x10000 : left;
    }
    delete chunk;
    return 1;
}

// orig 0x433F80 (original bugs, kept: biSizeImage is the number of pixels for 24-bit files too, bfSize is too large
// when 24-bit rows get padding, 8-bit rows get no padding, and 24-bit rows a wrong one when their length leaves 1 or 3
// over a multiple of 4; the loader then refuses the 24-bit files whose width isn't a multiple of 4): 8-bit images with
// their palette, the others as 24-bit rows (15- and 16-bit pixels widened), bottom-up. The failures share one exit at
// the end (a goto; early returns put it after the first test); the pixel offset is written out in each branch (a local
// for it lets VC6 strength-reduce the source pointers, as the original does not) Every pixel read is the whole
// expression (no s or v local); with /Oa VC6 merges the 15/16-bit word reads after the first (read as a byte), and the
// frame and registers fall into the original's places
int BmpCodec::Save(Image *img, const char *file, int flags)
{
    if (!img || !img->IsOk()) return 0;
    int w = img->width;
    int bpp = img->bytes_pp;
    int format = img->format;
    int h = img->height;
    int count = img->pixel_count;
    unsigned char *pixels = img->pixels;
    unsigned char *palette = img->palette;
    fstream f(file, ios::out | ios::binary);
    if (f.rdstate() || !w || !h || !format || !pixels) goto fail;
    if (format == 8) {
        if (!palette) goto fail;
    } else if (format != 15 && format != 16 && format != 24 && format != 32)
        goto fail;
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    fh.bfType = 0x4D42;
    fh.bfReserved1 = 0;
    fh.bfReserved2 = 0;
    ih.biSize = 0x28;
    ih.biWidth = w;
    ih.biHeight = h;
    ih.biPlanes = 1;
    ih.biCompression = 0;
    ih.biXPelsPerMeter = 0;
    ih.biYPelsPerMeter = 0;
    ih.biClrUsed = 0;
    ih.biClrImportant = 0;
    ih.biSizeImage = count;
    if (format == 8) {
        fh.bfOffBits = 0x436;
        fh.bfSize = count + 0x436;
        ih.biBitCount = 8;
        unsigned char *quad = new unsigned char[0x400];
        if (!quad) goto fail;
        for (int i = 0; i < 0x100; i++) {
            quad[i * 4 + 2] = palette[i * 3];
            quad[i * 4 + 1] = palette[i * 3 + 1];
            quad[i * 4] = palette[i * 3 + 2];
        }
        f.write((char *)&fh, 14);
        f.write((char *)&ih, 0x28);
        f.write((char *)quad, 0x400);
        delete quad;
        for (int y = h - 1; y >= 0; y--) f.write((char *)pixels + y * w, w);
    } else {
        int row3 = w * 3;
        fh.bfOffBits = 0x36;
        fh.bfSize = count * 3 + 0x36;
        ih.biBitCount = 24;
        unsigned char *row = new unsigned char[row3 + 0x10];
        if (!row) goto fail;
        int pad = row3 % 4;
        if (pad) fh.bfSize = (pad + w) * h * 3 + fh.bfOffBits;
        f.write((char *)&fh, 14);
        f.write((char *)&ih, 0x28);
        for (int y = h - 1; y >= 0; y--) {
            int x;
            for (x = 0; x < w; x++) {
                unsigned char *o = row + x * 3;
                if (format == 24 || format == 32) {
                    o[0] = pixels[(y * w + x) * bpp];
                    o[1] = pixels[(y * w + x) * bpp + 1];
                    o[2] = pixels[(y * w + x) * bpp + 2];
                } else if (format == 15) {
                    o[0] = (*(unsigned short *)(pixels + (y * w + x) * 2) & 0x1f) << 3;
                    o[1] = ((*(unsigned short *)(pixels + (y * w + x) * 2) >> 5) & 0x1f) << 3;
                    o[2] = ((*(unsigned short *)(pixels + (y * w + x) * 2) >> 10) & 0x1f) << 3;
                } else if (format == 16) {
                    o[0] = (*(unsigned short *)(pixels + (y * w + x) * 2) & 0x1f) << 3;
                    o[1] = ((*(unsigned short *)(pixels + (y * w + x) * 2) >> 5) & 0x3f) << 2;
                    o[2] = ((*(unsigned short *)(pixels + (y * w + x) * 2) >> 11) & 0x1f) << 3;
                }
            }
            f.write((char *)row, x * 3 + pad);
        }
        delete row;
    }
    f.close();
    return 1;
fail:
    return 0;
}

// orig 0x434330
BmpCodec::BmpCodec()
{
    extensions = s_ext_bmp;
}

#pragma optimize("a", off)
#pragma optimize("w", on)
char g_ppm_token[0x100];    // the token being read
// zero-initialised: after the uninitialised in .bss, in definition order (0x5B9764-0x5B978F)
int g_ppm_field = 0;        // 0 the magic, 1 width, 2 height, 3 maxval, 4 the samples
int g_ppm_format = 0;       // 1 P3, 2 P6
int g_ppm_phase = 0;        // 1 the header, 2 the samples
int g_ppm_width = 0;
int g_ppm_height = 0;
int g_ppm_scale = 0;        // 0xFF00 / maxval (0x100: unscaled)
int g_ppm_pos = 0;          // the next sample
int g_ppm_size = 0;         // width * height * 3
unsigned char *g_ppm_data = 0;
int g_ppm_comment = 0;      // the token is a '#' comment
int g_ppm_toklen = 0;

// One sample, scaled to 0-255, while there is room. The bounds test belongs here, after the sample is read (the
// original reads the P6 byte before the test), and each arm steps the position itself (the original has an inc per arm)
__forceinline void Ppm_Put(int v)
{
    if (g_ppm_pos < g_ppm_size) {
        if (g_ppm_scale == 0x100)
            g_ppm_data[g_ppm_pos++] = v;
        else
            g_ppm_data[g_ppm_pos++] = (g_ppm_scale * v) >> 8;
    }
}

// A finished token: the magic, the width, the height, the maximum, then the samples. 0 on an error. Each magic sets
// the format, then the field (the original stores P3's format from the register that holds the field's 1)
__forceinline int Ppm_Token()
{
    if (g_ppm_field == 0) {
        if (!strcmp(g_ppm_token, "P3")) {
            g_ppm_format = 1;
            g_ppm_field = 1;
        } else if (!strcmp(g_ppm_token, "P6")) {
            g_ppm_format = 2;
            g_ppm_field = 1;
        } else
            return 0;
        return 1;
    } else if (g_ppm_field == 1) {
        g_ppm_width = atoi(g_ppm_token);
        if (g_ppm_width <= 0) return 0;
    } else if (g_ppm_field == 2) {
        g_ppm_height = atoi(g_ppm_token);
        if (g_ppm_height <= 0) return 0;
    } else if (g_ppm_field == 3) {
        g_ppm_scale = atoi(g_ppm_token);
        if (g_ppm_scale <= 0) return 0;
        g_ppm_scale = 0xFF00 / g_ppm_scale;
        g_ppm_size = g_ppm_height * g_ppm_width * 3;
        g_ppm_data = new unsigned char[g_ppm_size];
        if (!g_ppm_data) return 0;
        g_ppm_phase = 2;
    } else {
        int v = atoi(g_ppm_token);
        if (v >= 0) Ppm_Put(v);
    }
    if (g_ppm_field < 4) g_ppm_field++;
    return 1;
}

// One byte: -1 on an error, 1 when a token ended, 0 otherwise. Tokens end at bytes below 0x21, comments below 0x20
__forceinline int Ppm_Byte(unsigned char c)
{
    g_ppm_comment = g_ppm_token[0] == '#';
    if (c < 0x21 - g_ppm_comment) {
        g_ppm_token[g_ppm_toklen] = 0;
        if (g_ppm_token[0] && g_ppm_token[0] != '#' && !Ppm_Token()) return -1;
        g_ppm_toklen = 0;
        return 1;
    }
    g_ppm_token[g_ppm_toklen] = c;
    if (++g_ppm_toklen > 0xFF) g_ppm_toklen = 0;
    return 0;
}

// orig 0x434350: n more bytes; 1 when they were taken with the header complete, 0 on an error or while the header is
// still incomplete. The helpers are inlined twice (__forceinline: plain inline runs out of budget); the field tests are
// an if chain (a switch becomes a jump table); one shared failure exit (separate returns give the same code here, but
// other code in IffCodec::Load further down). The header loop's end-of-header break steps i itself, before the step for
// the next byte. The bounds test inside Ppm_Put and format before field in each magic's branch
int Ppm_Parse(const unsigned char *buf, int n)
{
    int i = 0;
    if (!buf) goto fail;
    if (g_ppm_phase == 1) {
        if (n <= 0) goto fail;
        for (;;) {
            int r = Ppm_Byte(buf[i]);
            if (r < 0) goto fail;
            if (r > 0 && g_ppm_phase != 1) {
                i++;
                break;
            }
            i++;
            if (i >= n) goto fail;
        }
    }
    if (g_ppm_phase != 2) goto fail;
    if (g_ppm_format == 1) {
        for (; i < n; i++)
            if (Ppm_Byte(buf[i]) < 0) goto fail;
    } else if (g_ppm_format == 2) {
        for (; i < n; i++)
            Ppm_Put(buf[i]);
    } else
        goto fail;
    return 1;
fail:
    return 0;
}

// orig 0x4348F0: the file through the parser in 64 KB chunks. Original bug, kept: an empty file gives success, no
// pixels and the size of the last PPM; one with too few samples gives success with the rest of the pixels unset, and so
// does a text PPM that ends right after its last digit (a token is taken only at the byte after it). The bytes left
// computed in the loop (size - off, clamped by an if): the original's second counter is VC6's strength reduction of it
// (a counter of the source's own swaps the offset's and the size's registers); the width and height read into locals
// (width first) and the pixel pointer read before the width store, as the original's loads
int PpmCodec::Load(Image *img, const char *file, int flags)
{
    strcpy(g_ppm_token, "");
    g_ppm_toklen = 0;
    g_ppm_field = 0;
    g_ppm_format = 0;
    g_ppm_phase = 0;
    g_ppm_pos = 0;
    g_ppm_size = 0;
    g_ppm_data = 0;
    g_ppm_comment = 0;
    lstream f(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.IsOpen()) return 0;
    f.Seek(0, ios::end);
    unsigned size = f.Tell();
    f.Seek(0, ios::beg);
    unsigned char *buf = new unsigned char[0x10000];
    if (!buf) return 0;
    g_ppm_phase = 1;
    for (unsigned off = 0; off < size; off += 0x10000) {
        f.Read(buf, 0x10000);
        int left = size - off;
        if (left > 0x10000) left = 0x10000;
        if (!Ppm_Parse(buf, left)) {
            delete g_ppm_data;
            g_ppm_data = 0;
            delete buf;
            return 0;
        }
    }
    int w = g_ppm_width;
    int h = g_ppm_height;
    img->height = h;
    img->pixel_count = h * w;
    unsigned char *px = g_ppm_data;
    img->width = w;
    img->format = 0x18;
    img->bytes_pp = 3;
    img->pixels = px;
    img->palette = 0;
    delete buf;
    return 1;
}

// orig 0x434AA0: a binary PPM (maxval 255) from a 24-bit copy unless the image is 24-bit. Original bug, kept: red and
// blue are swapped, here and in the loader (images are blue first, PPM red first). A rejected image still creates the
// file. The failures share one exit (a goto); the number buffer takes 16 bytes. The last test reads the format through
// a volatile int, a stand-in: the original loads the format into eax and compares the register (VC6 compares an
// ordinary read in memory), and only a volatile read is kept as a load.
int PpmCodec::Save(Image *img, const char *file, int flags)
{
    char num[16];
    char head[0x100];
    if (!img || !img->IsOk()) return 0;
    int w = img->width;
    int h = img->height;
    strcpy(head, "");
    fstream f(file, ios::out | ios::binary);
    unsigned char *pixels;
    if (f.rdstate() || !w || !h || !img->format || !(pixels = img->pixels)) goto fail;
    if (img->format == 8) {
        if (!img->palette) goto fail;
    } else if (img->format != 15 && img->format != 16 && img->format != 24 && img->format != 32)
        goto fail;
    strcpy(head, "P6\n# ALIBI PPM\n");
    itoa(w, num, 10);
    strcat(head, num);
    strcat(head, " ");
    itoa(h, num, 10);
    strcat(head, num);
    strcat(head, "\n255\n");
    f.write(head, strlen(head));
    if (*(volatile int *)&img->format != 24) {
        Image *rgb = img->Clone();
        if (!rgb) {
            f.close();
            goto fail;
        }
        rgb->Convert(0x18);
        f.write((char *)rgb->pixels, rgb->height * rgb->width * 3);
        delete rgb;
    } else
        f.write((char *)pixels, h * w * 3);
    f.close();
    return 1;
fail:
    return 0;
}

// orig 0x434D30
PpmCodec::PpmCodec()
{
    extensions = s_ext_ppm;
}
#pragma optimize("", on)

// Stand-ins (no code, no symbols in the object). VC6 numbers labels and locals with one counter for the whole file, and
// IffCodec::Load's block layout depends on that number modulo 64 at its start (the original's inline row-loop start and
// size, 2501 bytes, need residues 35-40 or 51-56 of its first $L; this file puts it at 57). The original file used a
// different count before it; the declarations below stand in for it. 28 since IffCodec::Load has its final form (it
// then matches alone in a file of its own with no stand-in; here of 0 to 47 only 28 gives the original's order of the
// three loads at `dims`; no other function changes at any of them).
extern int iff_sd_0, iff_sd_1, iff_sd_2, iff_sd_3, iff_sd_4, iff_sd_5, iff_sd_6, iff_sd_7, iff_sd_8, iff_sd_9,
    iff_sd_10, iff_sd_11, iff_sd_12, iff_sd_13, iff_sd_14, iff_sd_15, iff_sd_16, iff_sd_17, iff_sd_18, iff_sd_19,
    iff_sd_20, iff_sd_21, iff_sd_22, iff_sd_23, iff_sd_24, iff_sd_25, iff_sd_26, iff_sd_27;

// orig 0x434D50. The chunk loop runs while the result is still -1 and decodes and converts the BODY chunk inside it, so
// the allocation failures and the missing-BMHD exit are loop exits, which VC6 places after the epilogues as the
// original has them (in a while (1) loop it keeps them inline). The integers are declared together and cleared by one
// chained assignment (height before width, which orders height * width's loads). BMHD's width is read low byte first
// through a pointer that steps back. ByteRun1 reads through its own src and counts len down in its own copy (left); the
// packet's count stays in the control byte's variable c, and the run is filled by a loop (`for (; c > 0; c--) *dst++ =
// v;`: rep stos without widening v; memset widens it). The row variables o and rowp are shared by the indexed and the
// 24-bit conversion (one slot each). CAMG is read into its own variable; the pixel values are ints (the 24-plane split
// shifts arithmetically); ncols takes the computed colour count (a switch: sub/dec chain); the palette's components are
// cut to 4 bits and widened (original bug, kept: 8-bit ones lose their lower half. Two more: BMHD's masking byte isn't
// read, so a mask plane puts the rows out of step, and ByteRun1's no-operation byte 0x80 isn't counted), indexing
// img->palette directly (a pointer local gives VC6 a +2 base).
int IffCodec::Load(Image *img, const char *file, int flags)
{
    if (!img || !file) return 0;
    lstream f(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.IsOpen()) return 0;
    f.Seek(0, ios::end);
    unsigned size = f.Tell();
    f.Seek(0, ios::beg);
    int width, height, nplanes, ncols, have_bmhd, have_camg;
    have_bmhd = have_camg = width = height = nplanes = ncols = 0;
    unsigned char compression = 0;
    unsigned char *body;
    unsigned camg = 0;
    unsigned char *body_buf = 0;
    unsigned char *out = 0;
    unsigned char *data = new unsigned char[size];
    if (!data) return 0;
    f.Read(data, size);
    f.Close();
    if (strncmp((char *)data, "FORM", 4)) {
        delete data;
        return 0;
    }
    unsigned char *p = data + 8;
    if (strncmp((char *)p, "ILBM", 4)) {
        delete data;
        return 0;
    }
    p += 4;
    int result = -1;
    unsigned char *end = data + size;
    while (result == -1 && p < end) {
        unsigned char *q = p + 4;
        int len = *q++;
        len = (len << 8) + *q++;
        len = (len << 8) + *q++;
        len = ((len << 8) + *q + 1) & ~1;
        if (!strncmp((char *)p, "BMHD", 4)) {
            unsigned char *b = p + 9;
            width = *b--;
            width += *b << 8;
            height = (p[10] << 8) + p[11];
            nplanes = p[0x10];
            compression = p[0x12];
            have_bmhd = 1;
            p += len + 8;
        } else if (!strncmp((char *)p, "CMAP", 4)) {
            ncols = len / 3;
            img->palette = new unsigned char[0x300];
            if (!img->palette) {
                delete body_buf;
                delete data;
                return 0;
            }
            memcpy(img->palette, p + 8, ncols * 3);
            p += len + 8;
        } else if (!strncmp((char *)p, "CAMG", 4)) {
            unsigned char *c = p + 8;
            unsigned v = *c++;
            v = (v << 8) + *c++;
            v = (v << 8) + *c++;
            v = (v << 8) + *c;
            camg = v;
            have_camg = 1;
            p += len + 8;
        } else if (!strncmp((char *)p, "BODY", 4)) {
            body = p + 8;
            if (have_bmhd) {
            if (compression == 1) {
                int bsize = (((width + 15) >> 3) & ~1) * nplanes * height;
                body_buf = new unsigned char[bsize];
                if (!body_buf) {
                    delete data;
                    return 0;
                }
                int rem_out = bsize;
                unsigned char *src = body;
                int left = len;
                unsigned char *dst = body_buf;
                while (left > 0 && rem_out > 0) {
                    unsigned char c;
                    c = *src++;
                    if (c < 0x80) {
                        c++;
                        if (left <= c || rem_out < c) break;
                        rem_out -= c;
                        left += -1 - c;
                        if (c > 0) {
                            memcpy(dst, src, c);
                            dst += c;
                            src += c;
                        }
                    } else if (c > 0x80) {
                        c = 0x81 - (c & 0x7F);
                        if (rem_out < c) break;
                        unsigned char v = *src++;
                        left -= 2;
                        rem_out -= c;
                        for (; c > 0; c--) *dst++ = v;
                    }
                }
                body = body_buf;
                delete data;
                data = 0;
            }
            unsigned char *o, *rowp;
            int mode = 0;
            if (nplanes == 24) {
                mode = 4;
                goto rgb;
            } else if (nplanes == 8) {
                if (have_camg && (camg & 0x800)) {
                    mode = 3;
                    goto rgb;
                }
            } else if (nplanes > 5 && have_camg) {
                if (camg & 0x80) mode = 1;
                else if (camg & 0x800) mode = 2;
            }
            switch (mode) {
            case 0: ncols = 1 << nplanes; break;
            case 1: ncols = 0x20; break;
            case 2: ncols = 0x10; break;
            }
            {
                unsigned char *pal = img->palette;
                if (pal && ncols > 0) {
                    for (int i = 0; i < ncols; i++) {
                        img->palette[i * 3] = (img->palette[i * 3] >> 4) * 0x11;
                        img->palette[i * 3 + 1] = (img->palette[i * 3 + 1] >> 4) * 0x11;
                        img->palette[i * 3 + 2] = (img->palette[i * 3 + 2] >> 4) * 0x11;
                    }
                }
                if (mode == 2 || mode == 3 || mode == 4) goto rgb;
                if (mode != 0 && mode != 1) goto dims;
                out = new unsigned char[height * width];
                if (!out) {
                    delete data;
                    delete body_buf;
                    return 0;
                }
                if (mode == 1) {    // half-brite; original bug, kept: colours 32-63 are halved, not made from 0-31
                    unsigned char *q = pal + ncols * 3;
                    for (int i = 0x20; i; i--, q += 3) {
                        q[0] >>= 1;
                        q[1] >>= 1;
                        q[2] >>= 1;
                    }
                }
                o = out;
                rowp = body;
                int rowbytes = ((width + 15) >> 3) & ~1;
                for (int y = height; y > 0; y--) {
                    unsigned char *b = rowp;
                    unsigned char mask = 0x80;
                    for (int x = width; x > 0; x--) {
                        int v = 0, bit = 1;
                        unsigned char *q = b;
                        for (int k = nplanes; k > 0; k--) {
                            if (*q & mask) v += bit;
                            q += rowbytes;
                            bit <<= 1;
                        }
                        *o++ = v;
                        mask >>= 1;
                        if (!mask) {
                            mask = 0x80;
                            b++;
                        }
                    }
                    rowp += rowbytes * nplanes;
                }
                img->format = 8;
                img->bytes_pp = 1;
                goto dims;
            }
        rgb:
            out = new unsigned char[height * width * 3];
            if (!out) {
                delete data;
                delete body_buf;
                return 0;
            }
            {
                o = out;
                rowp = body;
                int rowbytes = ((width + 15) >> 3) & ~1;
                {
                    for (int y = height; y > 0; y--) {
                        unsigned char mask = 0x80;
                        unsigned char *b = rowp;
                        unsigned char r, g, bl;
                        if (img->palette) {
                            r = img->palette[0];
                            bl = img->palette[2];
                            g = img->palette[1];
                        } else {
                            bl = 0;
                            g = 0;
                            r = 0;
                        }
                        for (int x = width; x > 0; x--) {
                            int v = 0, bit = 1;
                            unsigned char *q = b;
                            for (int k = nplanes; k > 0; k--) {
                                if (*q & mask) v += bit;
                                q += rowbytes;
                                bit <<= 1;
                            }
                            if (mode == 2) {
                                switch (v & 0x30) {
                                case 0x00:
                                    if (img->palette) {
                                        r = img->palette[(v & 0xF) * 3];
                                        g = img->palette[(v & 0xF) * 3 + 1];
                                        bl = img->palette[(v & 0xF) * 3 + 2];
                                    }
                                    break;
                                case 0x10: bl = (v & 0xF) * 0x11; break;
                                case 0x20: r = (v & 0xF) * 0x11; break;
                                case 0x30: g = (v & 0xF) * 0x11; break;
                                }
                            } else if (mode == 3) {
                                switch (v & 0xC0) {
                                case 0x00:
                                    if (img->palette) {
                                        r = img->palette[(v & 0x3F) * 3];
                                        g = img->palette[(v & 0x3F) * 3 + 1];
                                        bl = img->palette[(v & 0x3F) * 3 + 2];
                                    }
                                    break;
                                case 0x40: bl = (unsigned char)(v << 2) | (bl & 3); break;
                                case 0x80: r = (unsigned char)(v << 2) | (r & 3); break;
                                // original slip kept: green takes red's low bits
                                case 0xC0: g = (unsigned char)(v << 2) | (r & 3); break;
                                }
                            } else {
                                r = (unsigned char)v;
                                g = (unsigned char)(v >> 8);
                                bl = (unsigned char)(v >> 16);
                            }
                            *o++ = bl;
                            *o++ = g;
                            *o++ = r;
                            mask >>= 1;
                            if (!mask) {
                                mask = 0x80;
                                b++;
                            }
                        }
                        rowp += rowbytes * nplanes;
                    }
                }
            }
            img->format = 0x18;
            img->bytes_pp = 3;
        dims:
            img->width = width;
            img->height = height;
            img->pixels = out;
            img->pixel_count = width * height;
            result = 1;
            } else {
                result = 0;
            }
        } else {
            p += len + 8;
        }
    }
    delete body_buf;
    delete data;
    if (result == 1) return 1;
    return 0;
}

// orig 0x435720: saving is not supported
int IffCodec::Save(Image *image, const char *file, int flags)
{
    return 0;
}

// orig 0x435730
IffCodec::IffCodec()
{
    extensions = s_ext_iff;
}

// Stand-ins: 20 more declarations, as before IffCodec::Load (see there).
extern int tga_sd_0, tga_sd_1, tga_sd_2, tga_sd_3, tga_sd_4, tga_sd_5, tga_sd_6, tga_sd_7, tga_sd_8, tga_sd_9,
    tga_sd_10, tga_sd_11, tga_sd_12, tga_sd_13, tga_sd_14, tga_sd_15, tga_sd_16, tga_sd_17, tga_sd_18, tga_sd_19;

// orig 0x435750. The colour map is stored RGB; RLE type 9 counts packets against the chunk (no + 1 in its length), type
// 10 a 16-bit packet length; original bugs, kept: type 10 compares a packet's pixels with the bytes left in the chunk,
// so it drops whole runs near its end and may read a raw packet past it, and it doesn't go back to the packet it
// stopped at, so after the first 64 KB of the file the picture is garbled; and type 9 (none of the game's files) goes
// on reading at the wrong place (it adds the packet number, not the byte's, to the position), reads past the buffer in
// a long file (its bytes aren't counted) and loops for ever when a chunk's first count is higher than the chunk is
// long. Each picture-full exit reads the file position itself and breaks (`{ end = f.Tell(); break; }`): VC6 merges the
// calls into one block, and with a shared `stop:` label instead it keeps chunk in a register and buf in edi. Type 10's
// packet loop is a while loop; the chunk loop is a label loop; the read is tested through its null-checked conversion
// to a pointer (`!` calls another operator). chunk is a conditional on left (one store per arm in the original's tail);
// y = 0 comes before ydir = 1 (VC6 merges that store with the else's); type 9's raw run steps x in its own statement,
// type 10's reads buf[bp++] in a k loop; the clear goes through its own pointer; format is stored before pixels at the
// end.
int TgaCodec::Load(Image *img, const char *file, int flags)
{
    if (!img) return 0;
    unsigned char *pal = 0;
    lstream f(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.IsOpen()) return 0;
    f.Seek(0, ios::end);
    unsigned end = f.Tell();
    f.Seek(0, ios::beg);
    unsigned char hdr[18];
    f.Read(hdr, 18);
    switch (hdr[2]) {
    case 1: case 2: case 9: case 10: break;
    default: return 0;
    }
    switch (hdr[16]) {
    case 8: case 16: case 24: case 32: break;
    default: return 0;
    }
    if (hdr[1] > 1) return 0;
    if (hdr[2] == 1 || hdr[2] == 9) {
        if (hdr[7] != 24) return 0;
        if ((unsigned)((hdr[6] << 8) + hdr[5]) > 0x100) return 0;
    }
    f.Seek(hdr[0], ios::cur);
    unsigned char *buf = new unsigned char[0x10000];
    if (!buf) return 0;
    switch (hdr[2]) {
    case 2: case 10:
        f.Seek(((hdr[6] << 8) + hdr[5]) * ((hdr[7] + 1) >> 3), ios::cur);
        break;
    case 1: case 9: {
        pal = new unsigned char[0x300];
        if (!pal) {
            delete buf;
            return 0;
        }
        f.Read(buf, ((hdr[6] << 8) + hdr[5]) * 3);
        memset(pal, 0, 0x300);
        for (int i = 0; (unsigned)i < (unsigned)(((hdr[6] << 8) + hdr[5]) * 3); i++) pal[i - i % 3 * 2 + 2] = buf[i];
        break;
    }
    }
    int w = (hdr[13] << 8) + hdr[12];
    int h = (hdr[15] << 8) + hdr[14];
    int depth = hdr[16];
    if (depth == 16) depth = 15;
    int npix = h * w;
    int bpp = (depth + 1) >> 3;
    int size = bpp * npix;
    unsigned char *out = new unsigned char[size + 0x10];
    if (!out) {
        delete pal;
        delete buf;
        return 0;
    }
    // a dword loop, not memset: VC6 makes it the original's guarded rep stos (sar by 2, test, jle)
    int *cl = (int *)out;
    for (int i = 0; i < (size + 0x10) >> 2; i++) *cl++ = 0;
    int pitch = bpp * w;
    unsigned pos = f.Tell();
    int total = 0;
    if (end > size + pos) end = size + pos;
    int left = end - pos;
    int chunk = left > 0x10000 ? 0x10000 : left;
    int x = 0, y, ydir;
    if (hdr[17] & 0x20) {
        y = 0;
        ydir = 1;
    } else {
        ydir = -1;
        y = h - 1;
        if (!y) ydir = 1;
    }
read:
        ios *r = &f.Read(buf, chunk);
        if (!(void *)*r) goto done;
        if (f.Fail()) return 0;
        if (!chunk) goto done;
        switch (hdr[2]) {
        case 1: case 2: {
            for (int i = 0; i < chunk; i++) {
                out[y * pitch + x++] = buf[i];
                if (x >= pitch) {
                    x = 0;
                    y += ydir;
                    if (y < 0 || y >= h) { end = f.Tell(); break; }
                }
            }
            break;
        }
        case 9: {
            unsigned char ph = 0;
            unsigned cnt = 0;
            int rewind = 0, bp = 0;
            for (int i = 0; i < chunk; i++) {
                if (!cnt) {
                    ph = buf[bp++];
                    rewind = i + pos;
                    cnt = ph & 0x7F;
                }
                if (i + cnt > (unsigned)chunk) {
                    f.Seek(rewind, ios::beg);
                    chunk = i;
                    break;
                }
                if (ph & 0x80) {
                    if (cnt > 0) {
                        unsigned char v = buf[bp];
                        do {
                            out[y * pitch + x++] = v;
                            if (x >= pitch) {
                                x = 0;
                                y += ydir;
                                if (y < 0 || y >= h) break;
                            }
                        } while (--cnt);
                    }
                    bp++;
                } else if (cnt > 0) {
                    do {
                        out[y * pitch + x] = buf[bp++];
                        x++;
                        if (x >= pitch) {
                            x = 0;
                            y += ydir;
                            if (y < 0 || y >= h) break;
                        }
                    } while (--cnt);
                }
                if (y < 0 || y >= h) { end = f.Tell(); break; }
            }
            break;
        }
        case 10: {
            unsigned char ph = 0;
            short cnt = 0;
            unsigned bp = 0;
            while (bp < (unsigned)chunk) {
                if (!cnt) {
                    ph = buf[bp++];
                    cnt = (ph & 0x7F) + 1;
                }
                if (cnt + bp > (unsigned)chunk) {
                    chunk = bp;
                    break;
                }
                if (ph & 0x80) {
                    while (cnt > 0) {
                        for (int k = 0; k < bpp; k++) out[(y * w + x) * bpp + k] = buf[bp + k];   // a loop: VC6 makes the rep movs
                        if (++x >= w) {
                            x = 0;
                            y += ydir;
                            if (y < 0 || y >= h) break;
                        }
                        cnt--;
                    }
                    bp += bpp;
                } else {
                    while (cnt > 0) {
                        for (int k = 0; k < bpp; k++) out[(y * w + x) * bpp + k] = buf[bp++];
                        if (++x >= w) {
                            x = 0;
                            y += ydir;
                            if (y < 0 || y >= h) break;
                        }
                        cnt--;
                    }
                }
                if (y < 0 || y >= h) { end = f.Tell(); break; }
            }
            break;
        }
        }
        pos = f.Tell();
        total += chunk;
        left = end - pos;
        chunk = left > 0x10000 ? 0x10000 : left;
        goto read;
done:
    delete buf;
    img->width = w;
    img->height = h;
    img->pixel_count = npix;
    img->bytes_pp = bpp;
    img->format = depth;
    img->pixels = out;
    img->palette = pal;
    return 1;
}

// orig 0x435FF0
int TgaCodec::Save(Image *image, const char *file, int flags)
{
    return 0;
}

// orig 0x436000
TgaCodec::TgaCodec()
{
    extensions = s_ext_tga;
}

// orig 0x436020: one plane of run-length rows, then the palette after its 0x0C marker. Original bugs, kept: the
// header's bytes per line are ignored, so files with padded rows come out skewed, and what a run has beyond a row's end
// is overwritten by the next row, or written past the buffer in the last one. Each row is walked by a pointer of its
// own (dst starts at line, and line = end after the row), and the run's length is a local n.
void PcxHeader::Decode8(lstream *s, Image *img)
{
    img->bytes_pp = 1;
    img->format = 8;
    img->pixels = new unsigned char[img->width * img->height];
    img->palette = new unsigned char[0x300];
    unsigned char *data = new unsigned char[filesize];
    s->Read(data, filesize);
    unsigned char *src = data;
    unsigned char *line = img->pixels;
    unsigned char *pal = img->palette;
    for (int y = img->height; y > 0; y--) {
        unsigned char *end = line + img->width;
        unsigned char *dst = line;
        while (dst < end) {
            unsigned char b = *src++;
            if (b < 0xC0) {
                *dst++ = b;
            } else {
                int n = b & 0x3F;
                memset(dst, *src++, n);
                dst += n;
            }
        }
        line = end;
    }
    memcpy(pal, src + 1, 0x300);
    delete data;
}

// orig 0x436120: three planes per row (red, green, blue), stored as blue, green, red, 0xFF. w * 4 and w * 2 are locals
// of their own, h is read before w, and the output is indexed as out[i + k] with i = x << 2: these give the registers,
// the frame and the unreduced addresses.
void PcxHeader::Decode24(lstream *s, Image *img)
{
    img->bytes_pp = 4;
    img->format = 0x20;     // with bytes_pp
    int h = img->height;    // h before w, both named, h for both loop counters: w alone or
    int w = img->width;     // before h loads h first in the prologue
    int size = w * h * 4;
    img->pixels = new unsigned char[size];
    img->palette = 0;
    unsigned char *data = new unsigned char[filesize];
    s->Read(data, filesize);
    unsigned char *planes = new unsigned char[size];
    int row3 = w * 3;
    unsigned char *src = data;
    unsigned char *line = planes;
    int y = h;
    while (y-- > 0) {     // this form numbers the live ranges so that the reloads after the inline memset
                          // come src, w, end: the original's slots (a for loop: w, src, end)
        unsigned char *end = line + row3;
        unsigned char *dst = line;
        while (dst < end) {
            unsigned char b = *src++;
            if (b < 0xC0) {
                *dst++ = b;
            } else {
                int n = b & 0x3F;
                unsigned char c = *src++;
                memset(dst, c, n);
                dst += n;
            }
        }
        line = end;
    }
    int w2 = w * 2;
    unsigned char *row = planes;
    int row4 = w * 4;
    unsigned char *out = img->pixels;   // read back here, not `out = img->pixels = new` (that makes VC6 base the plane
                                        // loop on out + 2)
    for (y = h; y > 0; y--) {
        for (int x = 0; x < w; x++) {
            int i = x << 2;     // the shift in a local: VC6 leaves out[i + k] unreduced
            out[i + 3] = 0xFF;
            out[i + 2] = row[x];
            out[i + 1] = row[x + w];
            out[i] = row[x + w2];
        }
        out += row4;
        row += row3;
    }
    delete planes;
    delete data;
}

// orig 0x4362B0: a bad header leaks the header
int PcxCodec::Load(Image *img, const char *file, int flags)
{
    lstream f(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.IsOpen()) return 0;
    PcxHeader *hdr = new PcxHeader(f);
    if (hdr->manufacturer != 0x0A) return 0;
    if (hdr->planes != 1 && hdr->planes != 3) return 0;
    img->width = hdr->xmax - hdr->xmin + 1;
    img->height = hdr->ymax - hdr->ymin + 1;
    img->pixel_count = img->height * img->width;
    if (hdr->planes == 1)
        hdr->Decode8(&f, img);
    else
        hdr->Decode24(&f, img);
    delete hdr;
    return 1;
}

// orig 0x4363D0
int PcxCodec::Save(Image *image, const char *file, int flags)
{
    return 0;
}

// orig 0x4363E0
PcxCodec::PcxCodec()
{
    extensions = s_ext_pcx;
}

// orig 0x436400: the 4-bit rows expand the row's first width bytes into twice as many pixels (the original's: the
// pixel buffer overflows); other depths leave the pixels unset; 8-bit cels print "readin" and "ok". The header
// buffer is the KiSS header's 32 bytes; h is declared before w (their slots); the row loop has its own guard (the
// input pointer is set after it); the depth is a switch, 256 first (the compare tree tests 16 first)
int CelCodec::Load(Image *img, const char *file, int flags)
{
    if (!img || !file) return 0;
    lstream f(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.IsOpen()) return 0;
    unsigned char hdr[0x20];
    f.Read((char *)hdr, 4);
    if (!f.IsOpen()) return 0;
    int colors;
    if (strncmp((char *)hdr, "KiSS", 4)) {
        img->width = (hdr[1] << 8) + hdr[0];
        img->height = (hdr[3] << 8) + hdr[2];
        colors = 16;
    } else {
        f.Read((char *)hdr, 0x1C);
        colors = 1 << hdr[1];
        img->width = (hdr[5] << 8) + hdr[4];
        img->height = (hdr[7] << 8) + hdr[6];
    }
    int h = img->height;
    int w = img->width;
    img->pixel_count = w * h;
    img->format = 9;
    img->bytes_pp = 1;
    img->palette = 0;
    unsigned char *pixels = img->pixels = new unsigned char[w * h];
    switch (colors) {
    case 256:
        cout << "readin" << endl << flush;
        f.Read(pixels, w * h);
        if (!f.IsOpen()) return 0;
        cout << "ok" << endl << flush;
        break;
    case 16: {
        unsigned char *row = new unsigned char[w];
        if (!row) return 0;
        unsigned char *out = pixels;
        for (int y = 0; y < h; y++) {
            f.Read(row, (w + 1) >> 1);
            if (!f.IsOpen()) {
                delete row;
                return 0;
            }
            if (w * 2 > 0) {
                unsigned char *in = row;
                for (int x = 0; x < w * 2; x += 2) {
                    *out++ = *in & 0xF0;
                    *out++ = *in << 4;
                    in++;
                }
            }
        }
        delete row;
        break;
    }
    }
    f.Close();
    return 1;
}

// orig 0x4366C0: the image as a grey cel (a converted copy unless it is one); one byte per pixel. The copy leaks
// when the file can't be created
int CelCodec::Save(Image *img, const char *file, int flags)
{
    if (!img || !file || !img->IsOk() || img->width <= 0 || img->height <= 0 || !img->format || !img->bytes_pp ||
        !img->pixels)
        return 0;
    Image *src = img;
    if (img->format != 9) {
        src = img->Clone();
        if (!src) return 0;
        src->Convert(9);
    }
    fstream f(file, ios::out | ios::binary);
    if (f.rdstate()) return 0;
    unsigned char head[0x20];
    memset(head, 0, 0x20);
    strcpy((char *)head, "KiSS");
    head[4] = 0x20;
    head[5] = 8;
    head[8] = src->width % 256;
    head[9] = src->width >> 8;
    head[10] = src->height % 256;
    head[11] = src->height >> 8;
    f.write((char *)head, 0x20);
    f.write((char *)src->pixels, src->pixel_count);
    if (src != img) delete src;
    return 1;
}

// orig 0x436840
CelCodec::CelCodec()
{
    extensions = s_ext_cel;
}

// orig 0x436860: lines are read up to a NUL byte or 256 characters; the bitmap's bytes are hex pairs, LSB first,
// 0x00/0xFF pixels (format 9). After each pair it reads a byte to the address given by each character's value
// (unreachable: width is always 0). Original bugs, kept: the search for the "0x" before a pair stops at once unless the
// second character is an x already; and for a member of an archive the first loop never ends when no line has "_width",
// as IsOpen stays true at the end of the data. The game doesn't register this codec. The new pixels tested through
// img->pixels and the output pointer taken after the table (taken from new's result directly, it moves every register
// of the bit loop); o stepped after bits
int XbmCodec::Load(Image *img, const char *file, int flags)
{
    if (!img || !file) return 0;
    lstream f(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.IsOpen()) return 0;
    f.Seek(0, ios::end);
    long size = f.Tell();
    f.Seek(0, ios::beg);
    if (!size) return 0;
    int bits = 0;
    char line[0x104];
    int i;
    for (;;) {
        i = 0;
        do {
            f.Read(line + i, 1);
            if (!f.IsOpen()) return 0;
            if (!line[i]) break;
        } while (++i < 0x100);
        line[0x100] = 0;
        if (Find(line, "#define") < 0) continue;
        if (Find(line, "_width") < 0) continue;
        break;
    }
    int width = atoi(line + Find(line, "_width"));
    img->width = width;
    for (;;) {
        i = 0;
        do {
            f.Read(line + i, 1);
            if (!f.IsOpen()) return 0;
            if (!line[i]) break;
        } while (++i < 0x100);
        line[0x100] = 0;
        if (Find(line, "#define") < 0) continue;
        if (Find(line, "_height") < 0) continue;
        break;
    }
    int height = atoi(line + Find(line, "_height"));
    img->height = height;
    if (width < 1 || height < 1 || width > 9999 || height > 9999) return 0;
    int n = height * width;
    img->pixel_count = n;
    img->format = 9;
    img->bytes_pp = 1;
    img->palette = 0;
    unsigned char c1, c2;
    f.Read((char *)&c1, 1);
    f.Read((char *)&c2, 1);
    while (f.IsOpen() && c1 != '0' && c2 == 'x') {
        c1 = 'x';
        f.Read((char *)&c2, 1);
    }
    if (!f.IsOpen()) return 0;
    img->pixels = new unsigned char[n];
    if (!img->pixels) return 0;
    unsigned char tab[0x100];
    memset(tab, 0xFF, sizeof tab);
    int c;
    for (c = '0'; c <= '9'; c++) tab[c] = c - '0';
    for (c = 'a'; c <= 'f'; c++) tab[c] = c - 'a' + 10;
    for (c = 'A'; c <= 'F'; c++) tab[c] = c - 'A' + 10;
    unsigned char *o = img->pixels;
    for (int y = 0; y < height; y++) {
        int k = 0;
        for (int x = 0; x < width; x++) {
            if (!k) {
                f.Read((char *)&c1, 1);
                f.Read((char *)&c2, 1);
                if (tab[c2] == 0xFF) bits = tab[c1] == 0xFF ? 0 : tab[c1];
                else bits = tab[c1] * 16 + tab[c2];
                f.Read((char *)c1, 1);
                f.Read((char *)c2, 1);
                while (f.IsOpen() && c1 != '0' && c2 == 'x') {
                    c1 = 'x';
                    f.Read((char *)&c2, 1);
                }
            }
            *o = (bits & 1) ? 0xFF : 0;
            bits >>= 1;
            o++;
            k = (k + 1) & 7;
        }
    }
    f.Close();
    return 1;
}

// orig 0x436E00 (the codec is not registered)
int XbmCodec::Save(Image *image, const char *file, int flags)
{
    return 0;
}

// orig 0x436E10
XbmCodec::XbmCodec()
{
    extensions = s_ext_xbm;
}

// orig 0x436E30: an empty loader (the codec is not registered; the test of file is dropped, its load stays)
int XpmCodec::Load(Image *image, const char *file, int flags)
{
    if (!image || !file) return 0;
    return 0;
}

// orig 0x436E50
int XpmCodec::Save(Image *image, const char *file, int flags)
{
    return 0;
}

// orig 0x436E60
XpmCodec::XpmCodec()
{
    extensions = s_ext_xpm;
}

// orig 0x436E80: an empty loader (the codec is not registered)
int XwdCodec::Load(Image *image, const char *file, int flags)
{
    if (!image || !file) return 0;
    return 0;
}

// orig 0x436EA0
int XwdCodec::Save(Image *image, const char *file, int flags)
{
    return 0;
}

// orig 0x436EB0
XwdCodec::XwdCodec()
{
    extensions = s_ext_xwd;
}

// orig 0x436ED0: depth 1/8/24/32, types old/standard/byte-encoded/RGB, colour map none/RGB/raw; rows padded to 16 bits.
// Prints the size, and "doing 32 bit copy" per 32-bit row. Original quirks kept: without a colour map a 1/8-bit image
// gets format 9 and no pixels copied (with a raw one the pixels but no palette); a 1-bit image's buffer has 0 bytes,
// and is written to; 24-bit rows stored swapped, then the image swapped back unless the type is RGB; 32-bit images get
// 3 bytes per pixel in a 4-byte-per-pixel buffer, with red and blue the other way round than 24-bit ones; the map size
// checked before it is known to be used; a short byte-encoded row ends the image with success; a colour map of fewer
// than 256 entries leaves the rest of the palette unset.
// Matching, compiled /Oa like the rest of the file: VC6 moves the loads past the byte stores there. The 24- and 32-bit
// loops re-read the width on every pass although nothing in them can change it; `img->width = img->width` leaves no
// code but stops the width from being kept in a register, which gives exactly that (a matching device, not necessarily
// the original's text). The 24-bit loop indexes the row by x; a stepped pointer starts on another byte. The palette is
// walked by pal itself, stepped by 3 in the loop's increment.
int RasCodec::Load(Image *img, const char *file, int flags)
{
    if (!img || !file) return 0;
    lstream s(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!s.IsOpen()) return 0;
    s.Seek(0, ios::end);
    s.Tell();
    s.Seek(0, ios::beg);
    RasHeader h;
    Ras_ReadBE32(&h.magic, &s);
    Ras_ReadBE32((unsigned *)&h.width, &s);
    Ras_ReadBE32((unsigned *)&h.height, &s);
    Ras_ReadBE32((unsigned *)&h.depth, &s);
    Ras_ReadBE32((unsigned *)&h.length, &s);
    Ras_ReadBE32((unsigned *)&h.type, &s);
    Ras_ReadBE32((unsigned *)&h.maptype, &s);
    Ras_ReadBE32((unsigned *)&h.maplength, &s);
    if (h.magic != 0x59A66A95) return 0;
    if (h.depth != 1 && h.depth != 8 && h.depth != 0x18 && h.depth != 0x20) return 0;
    if (h.type != 0 && h.type != 1 && h.type != 2 && h.type != 3) return 0;
    if (h.maptype != 2 && h.maptype != 0 && h.maptype != 1) return 0;
    img->width = h.width;
    img->bytes_pp = (h.depth + 1) >> 3;
    img->pixel_count = h.height * h.width;
    img->height = h.height;
    int mapskip = h.maptype ? h.maplength : 0;
    img->format = h.depth;
    if (h.maplength > 0x300) return 0;
    int rowbytes = h.width * h.depth;
    if (rowbytes % 16) rowbytes += 16 - rowbytes % 16;
    rowbytes /= 8;
    cout << "noh nyt m\x84nn\x94\x94 hyvin.. " << h.width << "x" << h.height << "x" << h.depth << endl << flush;
    if (h.maptype == 1 && mapskip) {
        unsigned char *map = new unsigned char[h.maplength];
        if (!map) return 0;
        unsigned char *pal = new unsigned char[0x300];
        img->palette = pal;
        if (!pal) {
            delete map;
            return 0;
        }
        s.Read(map, h.maplength);
        for (int i = 0; i < h.maplength / 3; i++, pal += 3) {
            pal[0] = map[i];
            pal[1] = map[h.maplength / 3 + i];
            pal[2] = map[h.maplength * 2 / 3 + i];
        }
        delete map;
    } else if (h.maptype == 2 && mapskip) {
        s.Seek(mapskip, ios::cur);
    } else if (h.depth == 1 || h.depth == 8) {
        img->format = 9;
    }
    unsigned char *pixels = new unsigned char[img->pixel_count * img->bytes_pp];
    img->pixels = pixels;
    unsigned char *row = new unsigned char[rowbytes];
    if (!pixels || !row) {
        delete row;
        return 0;
    }
    for (int y = 0; y < img->height; y++) {
        if (h.type == 2) {
            if (Ras_ReadRle(row, 1, rowbytes, &s, y == 0) != rowbytes) break;
        } else {
            s.Read(row, rowbytes);
            if (!s.IsOpen()) {
                delete row;
                return 0;
            }
        }
        switch (img->format) {
        case 1:
            Ras_ExpandBits(img->pixels + img->width * y, row, img->width);
            break;
        case 8:
            memcpy(img->pixels + img->width * y, row, img->width);
            break;
        case 0x18: {
            unsigned char *d = img->pixels + img->width * y * 3;
            for (int x = 0; x < img->width; x++) {
                d[2] = row[x * 3];
                d[1] = row[x * 3 + 1];
                d[0] = row[x * 3 + 2];
                d += 3;
                img->width = img->width;        // no effect and no code: keeps VC6 from holding the width in a register
            }
            break;
        }
        case 0x20: {
            cout << "doing 32 bit copy" << endl << flush;
            unsigned char *p = row;
            unsigned char *d = img->pixels + img->width * y * 3;
            for (int x = 0; x < img->width; x++) {
                *d++ = *++p;
                *d++ = *++p;
                *d++ = *++p;
                p++;
                img->width = img->width;        // no effect and no code: keeps VC6 from holding the width in a register
            }
            break;
        }
        }
    }
    delete row;
    if ((img->format == 0x18 || img->format == 0x20) && h.type != 3) Ras_SwapRB(img->pixels, img->width, img->height);
    s.Close();
    return 1;
}

#pragma optimize("a", off)
// the Sun raster codec's run state, carried from one call to the next (.bss 0x5B9750 and 0x5B9760, after PPM's token by their names' hash) and 12 bytes nothing refers to
int g_ras_rep_count;
int g_unused_ras_5B9754[3];
int g_ras_rep_byte;

#pragma optimize("a", on)     // /Oa for this one
// orig 0x437440: width * rows bytes of run-length data (0x80 n v: n + 1 times v; 0x80 0: 0x80 itself); returns the
// rows read. A run carries over into the next call unless reset is set. The byte goes through an int (an int
// compare); the reset as one chained assignment (the run state's reloads come count first); the read buffer lands
// in the dead reset parameter's slot, as in the original
int Ras_ReadRle(unsigned char *dst, int width, int rows, lstream *s, int reset)
{
    if (reset) g_ras_rep_count = g_ras_rep_byte = 0;
    int total = width * rows;
    unsigned char c;
    int i;
    for (i = 0; i < total; i++) {
        if (g_ras_rep_count) {
            *dst++ = g_ras_rep_byte;
            g_ras_rep_count--;
            continue;
        }
        s->Read(&c, 1);
        if (!s->IsOpen()) break;
        int v = c;
        if (v == 0x80) {
            s->Read(&c, 1);
            if (!s->IsOpen()) break;
            g_ras_rep_count = c;
            if (g_ras_rep_count < 0) g_ras_rep_count &= 0xFF;
            if (!g_ras_rep_count) {
                *dst++ = 0x80;
            } else {
                s->Read(&c, 1);
                if (!s->IsOpen()) break;
                g_ras_rep_byte = c;
                *dst++ = g_ras_rep_byte;
            }
        } else
            *dst++ = v;
    }
    return i / width;
}
#pragma optimize("", on)
#pragma optimize("a", off)

// orig 0x437560 (the Sun raster codec's): a 1-bit row as bytes, a set bit black (0)
void Ras_ExpandBits(unsigned char *dst, const unsigned char *src, int n)
{
    int b = 0, bit = -1;
    for (int i = 0; i < n; i++) {
        if (bit < 0) {
            b = ~*src++;
            bit = 7;
        }
        *dst++ = (b >> bit) & 1;
        bit--;
    }
}

// orig 0x4375A0: a big-endian word; 0, or -1 when the stream fails (never for a member of an archive: IsOpen stays true
// at its end). The original re-masks the middle two bytes: as `& 0xff`, not `(unsigned char)` casts. Both give the same
// `and reg,0xff`, but with b1 cast VC6 gives b0 esi and ORs into it; with b1 & 0xff, b1 gets esi and the OR lands there
// as in the original (the OR operands' order makes no difference).
int Ras_ReadBE32(unsigned *out, lstream *s)
{
    unsigned char c;
    s->Read(&c, 1);
    int b0 = c;
    s->Read(&c, 1);
    int b1 = c;
    s->Read(&c, 1);
    int b2 = c;
    s->Read(&c, 1);
    *out = ((b0 << 8 | (b1 & 0xff)) << 8 | (b2 & 0xff)) << 8 | c;
    return s->IsOpen() ? 0 : -1;
}

// orig 0x437640: RGB to BGR in place
void Ras_SwapRB(unsigned char *p, int w, int h)
{
    int n = w * h;
    for (int i = 0; i < n; i++) {
        unsigned char t = p[0];
        p[0] = p[2];
        p[2] = t;
        p += 3;
    }
}

// orig 0x437670: 8-bit (grey or indexed, with a 768-byte colour map) and 24-bit files, anything else through a 24-bit
// copy; rows padded to an even length. Prints which kind it saves. Always returns 0 (the original's). The header is an
// int array (the original keeps one of its fields in memory). Compiled /Oa. Matching: `depth = 8` at the start of the
// row loop's `depth == 8` arm (a matching device: the value is already there, so it leaves no code) counts as
// references inside the loop and ranks depth above the height for a register.
#pragma optimize("a", on)     // /Oa from here to the end of the file: Save, Ras_WriteBE32 and the constructor
int RasCodec::Save(Image *img, const char *file, int flags)
{
    if (!img) return 0;
    Image *src = img;
    int depth, rowbytes;
    fstream f(file, ios::out | ios::binary);
    if (f.rdstate()) return 0;
    if (img->format == 9) {
        depth = 8;
        cout << "safe gray" << endl << flush;
        rowbytes = img->width;
    } else if (img->format == 0x18) {
        cout << "safe 24" << endl << flush;
        depth = 0x18;
        rowbytes = img->width * 3;
    } else if (img->format == 8) {
        depth = 8;
        cout << "safe index" << endl << flush;
        rowbytes = img->width;
    } else {
        cout << "safe freak" << endl << flush;
        src = img->Clone();
        if (!src) return 0;
        src->Convert(0x18);
        if (!src->IsOk()) {
            delete src;
            return 0;
        }
        depth = 0x18;
        rowbytes = src->bytes_pp * src->width;
    }
    if (rowbytes % 2) rowbytes++;
    unsigned char *row = new unsigned char[rowbytes];
    if (!row) return 0;
    int w = src->width;
    int hdr[8];
    hdr[0] = 0x59A66A95;
    hdr[1] = w;
    hdr[2] = src->height;
    hdr[3] = depth;
    hdr[4] = src->height * rowbytes;
    hdr[5] = 1;
    hdr[6] = depth != 0x18;
    hdr[7] = depth != 0x18 ? 0x300 : 0;
    Ras_WriteBE32(hdr[0], &f);
    Ras_WriteBE32(hdr[1], &f);
    Ras_WriteBE32(hdr[2], &f);
    Ras_WriteBE32(hdr[3], &f);
    Ras_WriteBE32(hdr[4], &f);
    Ras_WriteBE32(hdr[5], &f);
    Ras_WriteBE32(hdr[6], &f);
    Ras_WriteBE32(hdr[7], &f);
    int k;
    unsigned char b;
    if (depth == 8) {
        if (img->format == 9) {
            for (k = 0; k < 3; k++)
                for (int i = 0; i < 0x100; i++) {
                    b = i;
                    f.write((char *)&b, 1);
                }
        } else {
            unsigned char *pal = src->palette;
            for (k = 0; k < 3; k++)
                for (int i = 0; i < 0x100; i++) {
                    b = pal[k + i * 3];
                    f.write((char *)&b, 1);
                }
        }
    }
    row[rowbytes - 1] = 0;
    for (int y = 0; y < src->height; y++) {
        if (depth == 0x18)
            memcpy(row, src->pixels + y * w * 3, w * 3);
        else if (depth == 8) {
            depth = 8;   // no code: only raises depth's rank for a register (ebp)
            memcpy(row, src->pixels + y * w, w);
        }
        f.write((char *)row, rowbytes);
        if (f.rdstate()) {
            if (src != img) delete src;
            delete row;
            return 0;
        }
    }
    delete row;
    if (src != img) delete src;
    return 0;
}

// orig 0x437A70: a big-endian word; 0, or -1 when the file fails
int Ras_WriteBE32(int v, fstream *f)
{
    char c;
    c = v >> 24;
    f->write(&c, 1);
    if (f->rdstate()) return -1;
    c = v >> 16;
    f->write(&c, 1);
    if (f->rdstate()) return -1;
    c = v >> 8;
    f->write(&c, 1);
    if (f->rdstate()) return -1;
    c = v;
    f->write(&c, 1);
    return f->rdstate() ? -1 : 0;
}

// orig 0x437B30 (its scalar deleting destructor, orig 0x437B50, is the one all the codecs' vtables share: the
// linker folded the identical copies)
RasCodec::RasCodec()
{
    extensions = s_ext_ras;
}
#pragma optimize("", on)
