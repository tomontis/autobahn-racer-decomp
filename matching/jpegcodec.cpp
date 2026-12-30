// Matching decompilation: ALIBI's JPEG codec (platform library, /Ox /Oa like the other codecs; orig 0x438580-0x4387D8:
// the loader and the saver; the constructor follows at 0x4387E0). The work is the bundled JPEG library's, through the
// glue in jpegglue.cpp. Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.

#include <fstream.h>
#include "image.h"
#include "listnode.h"
#include "lstream.h"
#include "jpegglue.h"

// An image file format (codecs.cpp's)
struct ImageCodec : ListNode {
    const char *extensions; // +0x0C
    virtual int Load(Image *image, const char *file, JpegOptions *opts) = 0;
    virtual int Save(Image *image, const char *file, JpegOptions *opts) = 0;
};

struct JpegCodec : ImageCodec {
    JpegCodec();
    int Load(Image *image, const char *file, JpegOptions *opts);
    int Save(Image *image, const char *file, JpegOptions *opts);
};

unsigned char *g_jpeg_file;  // the file being decoded

// orig 0x438580: the whole file into memory, then decoded. A stream that fails to open is leaked (the original's).
// The success path inside the decode test (the original's layout). The size check its own statement before the copy
// (inside the copy's if, its return shares the final epilogue)
int JpegCodec::Load(Image *img, const char *file, JpegOptions *opts)
{
    if (opts && opts->size != sizeof(JpegOptions)) return 0;
    JpegOptions o;
    if (!opts) {
        o.size = sizeof(JpegOptions);
        o.mode = 0;
        o.scale = 1;
        o.warnings = 0;
    } else {
        o = *opts;
    }
    lstream *s = new lstream(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!s || !s->IsOpen()) return 0;
    s->Seek(0, ios::end);
    unsigned size = s->Tell();
    g_jpeg_file = new unsigned char[size];
    if (!g_jpeg_file) {
        delete s;
        return 0;
    }
    s->Seek(0, ios::beg);
    s->Read((char *)g_jpeg_file, size);
    delete s;
    if (JpegDecodeMem(file, &o, g_jpeg_file, size)) {
        int w = JpegGetWidth();
        img->width = w;
        int h = JpegGetHeight();
        img->height = h;
        img->pixel_count = h * w;
        img->format = JpegGetBits();
        int bpp = JpegGetBpp();
        img->bytes_pp = bpp;
        img->pitch = bpp * w;
        img->pixels = JpegGetPixels();
        img->palette = 0;
        if (opts) {
            opts->scale = JpegGetScale();
            opts->warnings = JpegGetWarnings();
        }
        if (g_jpeg_file) {
            delete g_jpeg_file;
            g_jpeg_file = 0;
        }
        return 1;
    }
    if (g_jpeg_file) {
        delete g_jpeg_file;
        g_jpeg_file = 0;
    }
    return 0;
}

// orig 0x438730: 24-bit images directly, others through a 24-bit copy (leaked when the copy is in error); the quality
// is opts->mode, 100 without options
int JpegCodec::Save(Image *img, const char *file, JpegOptions *opts)
{
    if (!img || !file || !img->IsOk()) return 0;
    int quality = 100;
    if (opts) quality = opts->mode;
    if (img->format == 0x18) return JpegWriteFile(file, quality, img->pixels, img->width, img->height);
    Image *rgb = img->Clone();
    if (!rgb || !rgb->IsOk()) return 0;
    rgb->Convert(0x18);
    int r = JpegWriteFile(file, quality, rgb->pixels, rgb->width, rgb->height);
    delete rgb;
    return r;
}

// orig 0x4387E0
JpegCodec::JpegCodec()
{
    extensions = ".jpg;.jpeg";
}
