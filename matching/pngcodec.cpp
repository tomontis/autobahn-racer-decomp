// Matching decompilation: ALIBI's PNG loader (platform library, /Ox /Oa like the other codecs; orig 0x437B70-0x437D5F:
// the loader, the empty saver and the constructor). The work is the bundled PNG library's, through the glue in
// pngglue.cpp. Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.

#include <fstream.h>
#include "image.h"
#include "listnode.h"
#include "lstream.h"
#include "pngglue.h"

// An image file format (codecs.cpp's)
struct ImageCodec : ListNode {
    const char *extensions; // +0x0C
    virtual int Load(Image *image, const char *file, PngOptions *opts) = 0;
    virtual int Save(Image *image, const char *file, PngOptions *opts) = 0;
};

struct PngCodec : ImageCodec {
    PngCodec();
    int Load(Image *image, const char *file, PngOptions *opts);
    int Save(Image *image, const char *file, PngOptions *opts);
};

unsigned char *g_png_file;  // the file being decoded

// orig 0x437B70: the whole file into memory, then decoded (as JpegCodec::Load, without the pitch); the warnings go
// back to the caller's options either way
int PngCodec::Load(Image *img, const char *file, PngOptions *opts)
{
    if (opts && opts->size != sizeof(PngOptions)) return 0;
    PngOptions o;
    if (!opts) {
        o.size = sizeof(PngOptions);
        o.gamma = 0.0f;
        o.bg[0] = o.bg[1] = o.bg[2] = 0.0f;
        o.warnings = 0;
    } else {
        o = *opts;
    }
    lstream *s = new lstream(file, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!s || !s->IsOpen()) return 0;
    s->Seek(0, ios::end);
    unsigned size = s->Tell();
    g_png_file = new unsigned char[size];
    if (!g_png_file) {
        delete s;
        return 0;
    }
    s->Seek(0, ios::beg);
    s->Read((char *)g_png_file, size);
    delete s;
    if (PngDecodeMem(file, &o, g_png_file, size)) {
        int w = PngGetWidth();
        img->width = w;
        int h = PngGetHeight();
        img->height = h;
        img->pixel_count = h * w;
        img->format = PngGetBits();
        img->bytes_pp = PngGetBpp();
        img->pixels = PngGetPixels();
        img->palette = 0;
        if (g_png_file) {
            delete g_png_file;
            g_png_file = 0;
        }
        if (opts) opts->warnings = PngGetWarnings();
        return 1;
    }
    if (g_png_file) {
        delete g_png_file;
        g_png_file = 0;
    }
    if (opts) opts->warnings = PngGetWarnings();
    return 0;
}

// orig 0x437D40
int PngCodec::Save(Image *image, const char *file, PngOptions *opt)
{
    return 0;
}

// orig 0x437D50
PngCodec::PngCodec()
{
    extensions = ".png";
}
