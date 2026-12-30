// Matching decompilation: the Gif image codec (ALIBI, /Ox /Oa; orig 0x437D70 to the end of the loader, which starts at
// 0x438160). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py. Its own object, like the PNG and JPEG
// codecs
#include <fstream.h>
#include <string.h>
#include "image.h"
#include "listnode.h"
#include "lstream.h"

#include "imagecodec.h"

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
CODEC(PngCodec);
CODEC(GifCodec);
CODEC(JpegCodec);

// orig 0x437D70
int GifCodec::Save(Image *image, const char *file, int flags)
{
    return 0;
}

// orig 0x437D80
GifCodec::GifCodec()
{
    extensions = ".gif";
}

// orig 0x437DA0 (the GIF codec's): a little-endian word, 0 when the stream fails (the word goes through a local: the
// bytes are then composed in ah/al)
unsigned short Gif_ReadLE16(lstream *s)
{
    unsigned char b[2];
    b[0] = 0;
    b[1] = 0;
    s->Read((char *)b, 2);
    if (!s->IsOpen()) return 0;
    unsigned short v = b[1] << 8 | b[0];
    return v;
}

// orig 0x437DE0: one data sub-block (its length byte, then the data) into buf; the length, 0 for the terminator or
// when the stream fails
int Gif_ReadSubBlock(char *buf, lstream *s)
{
    char n;
    s->Read(&n, 1);
    if (!s->IsOpen()) return 0;
    if (!n) return 0;
    s->Read(buf, (unsigned char)n);
    if (!s->IsOpen()) return 0;
    return (unsigned char)n;
}

// orig 0x437E40: the LZW-coded pixels (the minimum code size byte, then sub-blocks) into img's pixels; 1 when all were
// decoded, else the rest is zeroed and 0 returned (also for no image or a failed allocation, which leaks the other
// buffers). The minimum code size is not checked, a code above the next free one or the end code stops, decoding stops
// when the table is full (0x1000 entries), which fails the load. The end code has a variable of its own (eoi), the
// pixel count is read from img each time, datum is shifted before bits drops; the table init is one loop (VC6 makes the
// prefix half a rep stos under the shared guard).
int Gif_DecodeLZW(Image *img, lstream *s)
{
    if (!img) return 0;
    unsigned char *buf = new unsigned char[0x100];
    short *prefix = new short[0x1000];
    unsigned char *suffix = new unsigned char[0x1000];
    unsigned char *stack = new unsigned char[0x1001];
    if (!buf || !prefix || !suffix || !stack) return 0;
    unsigned char c;
    s->Read(&c, 1);
    int clear = 1 << c;
    int codesize = c + 1;
    int oldcode = -1;
    int avail = clear + 2;
    int mask = (1 << codesize) - 1;
    int eoi = clear + 1;
    int i;
    for (i = 0; i < clear; i++) {
        prefix[i] = 0;
        suffix[i] = i;
    }
    unsigned datum = 0;
    int bits = 0;
    unsigned char *ptr = 0;
    unsigned char first = 0;
    int count = 0;
    unsigned char *sp = stack;
    unsigned char *out = img->pixels;
    i = 0;
    while (i < img->pixel_count) {
        if (sp == stack) {
            if (bits < codesize) {
                if (!count) {
                    count = Gif_ReadSubBlock((char *)buf, s);
                    if (count <= 0) break;
                    ptr = buf;
                }
                datum += *ptr++ << bits;
                bits += 8;
                count--;
                continue;
            }
            int code = datum & mask;
            datum >>= codesize;
            bits -= codesize;
            if (code > avail || code == eoi) break;
            if (code == clear) {
                codesize = c + 1;
                mask = (1 << codesize) - 1;
                avail = clear + 2;
                oldcode = -1;
                continue;
            }
            if (oldcode == -1) {
                *sp++ = suffix[code];
                oldcode = code;
                first = code;
                continue;
            }
            int incode = code;
            if (code == avail) {
                *sp++ = first;
                code = oldcode;
            }
            while (code > clear) {
                *sp++ = suffix[code];
                code = prefix[code];
            }
            first = suffix[code];
            if (avail >= 0x1000) break;
            *sp++ = first;
            prefix[avail] = oldcode;
            suffix[avail] = first;
            avail++;
            if (!(avail & mask) && avail < 0x1000) {
                codesize++;
                mask += avail;
            }
            oldcode = incode;
        }
        *out++ = *--sp;
        i++;
    }
    int ok = i == img->pixel_count;
    if (i < img->pixel_count) memset(out, 0, img->pixel_count - i);
    delete stack;
    delete suffix;
    delete prefix;
    delete buf;
    return ok;
}

// orig 0x438160: the image(s) of a GIF87a/89a file as 8-bit indexed pixels with a palette of 3 * colours bytes; the
// extensions are skipped (the label's four cases alike), each image descriptor decoded (a later image replaces an
// earlier one; its pixels and palette leak). Original quirks kept: only five bytes of the signature are compared, the
// interlace flag is ignored, a zero-sized image or a failed allocation leaks the global palette, a file that ends
// without its 0x3B trailer loops for ever (it fails to load when the zero byte that ends the image's data is missing
// too). Once an image has all its pixels, the rest of its data isn't skipped, and Load takes it for the next blocks
// (harmless when it is only the closing zero byte, or an end code in a sub-block of its own except with a minimum code
// size of 5, where the code's byte can be 0x21, an extension's; surplus pixel data can hold any of 0x21, 0x2C and
// 0x3B). At the end of an archive member Gif_ReadSubBlock's length is whatever the stack held (of a plain file, 0). The
// result is the last decode's when there are pixels.
// - The reads go through the char overload (0x432D30), the bytes cast at each call.
// - The palette is written through img->palette itself (a local copy bases the copy loop's pointer on byte 2).
// - The colour count's ternary tests "no local table" first; the header buffer takes a 12-byte slot.
int GifCodec::Load(Image *img, const char *file, int flags)
{
    lstream s(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!s.IsOpen()) return 0;
    unsigned char hdr[10];                                  // 6 used
    int ok = 0;
    s.Read((char *)hdr, 6);
    if (strncmp((char *)hdr, "GIF87", 5) && strncmp((char *)hdr, "GIF89", 5)) return 0;
    int gcolors = 0;
    unsigned char *gpal = 0;
    Gif_ReadLE16(&s);
    Gif_ReadLE16(&s);
    unsigned char fl, bg, block;
    char buf[256];
    s.Read((char *)&fl, 1);
    s.Read((char *)&bg, 1);
    s.Read((char *)&block, 1);
    if ((fl & 0x80) == 0x80) {
        gcolors = 1 << ((fl & 7) + 1);
        gpal = new unsigned char[gcolors * 3];
        if (!gpal) return 0;
        s.Read((char *)gpal, gcolors * 3);
    }
    s.Read((char *)&block, 1);
    while (block != 0x3B) {
        if (block == 0x21) {
            s.Read((char *)&block, 1);
            switch (block) {
            case 0xF9:
                while (Gif_ReadSubBlock(buf, &s) > 0) {}
                break;
            case 0xFE:
                while (Gif_ReadSubBlock(buf, &s) > 0) {}
                break;
            case 0xFF:
                while (Gif_ReadSubBlock(buf, &s) > 0) {}
                break;
            default:
                while (Gif_ReadSubBlock(buf, &s) > 0) {}
                break;
            }
        }
        if (block == 0x2C) {
            Gif_ReadLE16(&s);
            Gif_ReadLE16(&s);
            unsigned short w = Gif_ReadLE16(&s);
            img->width = w;
            unsigned short h = Gif_ReadLE16(&s);
            img->height = h;
            s.Read((char *)&fl, 1);
            int colors = (fl & 0x80) != 0x80 ? gcolors : 1 << ((fl & 7) + 1);
            img->pixel_count = h * w;
            if (!img->pixel_count) return 0;
            img->pixels = new unsigned char[img->pixel_count];
            if (!img->pixels) return 0;
            img->palette = new unsigned char[colors * 3];
            if (!img->palette) return 0;
            if (!(fl & 0x80)) {
                unsigned char *src = gpal;
                for (int i = 0; i < colors; i++) {
                    img->palette[i * 3] = *src++;
                    img->palette[i * 3 + 1] = *src++;
                    img->palette[i * 3 + 2] = *src++;
                }
            } else {
                unsigned char *tmp = new unsigned char[colors * 3];
                if (!tmp) return 0;
                s.Read((char *)tmp, colors * 3);
                unsigned char *src = tmp;
                for (int i = 0; i < colors; i++) {
                    img->palette[i * 3] = *src++;
                    img->palette[i * 3 + 1] = *src++;
                    img->palette[i * 3 + 2] = *src++;
                }
                delete tmp;
            }
            ok = Gif_DecodeLZW(img, &s);
            if (!ok) break;
        }
        s.Read((char *)&block, 1);
    }
    delete gpal;
    if (!img->pixels) return 0;
    img->format = 8;
    img->bytes_pp = 1;
    return ok;
}
