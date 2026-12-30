// Matching decompilation: ALIBI's images (platform library, /O2 /Oa: the Rect copy constructor shows /Oa, the image's
// constructors have no EH frames; orig 0x4292C0-0x42BC2F: the rectangle, the image class and its operations). Visual
// C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
#include <string.h>
#include <iostream.h>

struct Rect {
    int left, top, right, bottom;
    Rect();
    Rect(int l, int t, int r, int b);
    Rect(const Rect &r);
    void Set(int l, int t, int r, int b);
};

struct Object {
    int error;              // +0x04 0: no error
    Object() { error = 0; }
    virtual ~Object() {}
    virtual const char *ErrorText();                        // orig 0x42BCC0
    int IsOk();                                             // orig 0x42BCD0
};

struct ImageCodec;
Rect Normalize(Rect r);             // orig 0x42BC30 (alibiobject.cpp)

// The image (0x2C bytes)
struct Image : Object {
    int valid;              // +0x08 1: pixels allocated or loaded (Image() sets it too)
    int width;              // +0x0C
    int height;             // +0x10
    int pixel_count;        // +0x14 width * height; with mipmaps the whole chain's
    int bytes_pp;           // +0x18
    int pitch;              // +0x1C bytes per row (more for a locked screen)
    int format;             // +0x20 8 (paletted), 0x0B (remapped 8-bit), 0x0F/0x10, 0x18, 0x20
    unsigned char *pixels;  // +0x24
    unsigned char *palette; // +0x28 for formats 8 and 0x0B, 0x300 bytes (a GIF's: see image.h)
    Image();
    Image(int w, int h, int fmt);
    Image(const char *file);
    Image(const char *file, int flags);
    Image(const char *file, void *opts);
    virtual ~Image();
    virtual const char *ErrorText();
    virtual void Resize(int w, int h);                      // orig 0x42A540
    void Convert(int fmt);                                  // orig 0x429A70
    int BytesPerPixel(int fmt);
    void RegisterCodecs();
    static void RegisterCodec(ImageCodec *codec);
    static int MatchExtension(const char *file, const char *extensions);
    void Load(const char *file);
    void Load(const char *file, int flags);
    int Save(const char *file);
    int Save(const char *file, int flags);
    Image *Clone();
    Image *SubImage(const Rect *rect);
    int Tile(const Rect *rect, Image *src);
    int AdjustHsl(float h, float s, float l);
    static int AdjustHslPixels(unsigned char *buf, int n, int dh, int ds, int dl);  // orig 0x42B630
    int Stub1(int a);
    int Stub2(int a, int b);
};

// A list element (its vtable 0x476868 holds only the destructor)
struct ListNode {
    ListNode *next;         // +0x04
    ListNode *prev;         // +0x08
    ListNode() { next = prev = 0; }
    virtual ~ListNode() {}
};

// An image file format (0x10 bytes; the codecs are in codecs.cpp, gifcodec.cpp, jpegcodec.cpp and pngcodec.cpp): the
// ';'-separated extensions it handles, a loader and a saver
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
CODEC(JpegCodec);             // orig 0x4387E0 ".jpg;.jpeg"
CODEC(PcxCodec);              // orig 0x4363E0 ".pcx"
CODEC(TgaCodec);              // orig 0x436000 ".tga"
CODEC(BmpCodec);              // orig 0x434330 ".bmp"
CODEC(GifCodec);              // orig 0x437D80 ".gif"
CODEC(PngCodec);              // orig 0x437D50 ".png"
CODEC(PpmCodec);              // orig 0x434D30 ".ppm"
CODEC(CelCodec);              // orig 0x436840 ".cel"
CODEC(IffCodec);              // orig 0x435730 ".iff;.lbm;.ham;.ham8;.ilbm;.ehb"
CODEC(RasCodec);              // orig 0x437B30 ".ras;.sun"

// The registered codecs, the last registered first
struct CodecList {
    ImageCodec *head;
    ImageCodec *tail;
    int count;
    CodecList() { head = tail = 0; count = 0; }
};
CodecList *g_image_codecs = 0;      // 0x5B4E20 (zero-initialised: after the uninitialised in .bss)

const char *Alibi_Copyright();      // orig 0x42BC70 (alibiobject.cpp)

static const char *g_image_errors[4] = {    // 0x481A34 by (error - 300) % 4
    "Ok", "Invalid Parameters", "Out of memory", "Could not retrieve image"
};

// orig 0x4292C0
const char *Image::ErrorText()
{
    if (error) return g_image_errors[(error - 300) % 4];
    return g_image_errors[0];
}

// orig 0x4292F0
Rect::Rect()
{
    left = right = top = bottom = 0;
}

// orig 0x429300
Rect::Rect(int l, int t, int r, int b)
{
    left = l;
    top = t;
    right = r;
    bottom = b;
}

// orig 0x429320
Rect::Rect(const Rect &r)
{
    left = r.left;
    top = r.top;
    right = r.right;
    bottom = r.bottom;
}

// orig 0x429340
void Rect::Set(int l, int t, int r, int b)
{
    left = l;
    top = t;
    right = r;
    bottom = b;
}

// The base of ALIBI's objects (its own functions are in alibiobject.cpp)

// orig 0x429360: an empty image
Image::Image()
{
    width = height = pixel_count = bytes_pp = pitch = 0;
    format = 0;
    pixels = palette = 0;
    valid = 1;
}

// orig 0x429390: bytes per pixel of a format; 0 for unknown ones
int Image::BytesPerPixel(int fmt)
{
    switch (fmt) {
    case 8: case 9: case 10: case 11:
        return 1;
    case 14: case 15: case 16: case 17:
        return 2;
    case 24:
        return 3;
    case 32:
        return 4;
    default:
        return 0;
    }
}

// orig 0x429400: an image of the given size and format, its pixels (and palette, formats 8 and 0x0B) not cleared; error
// 302 when out of memory (original bug, kept: valid stays unset then, and without pixels palette too, which the
// destructor deletes)
Image::Image(int w, int h, int fmt)
{
    width = w;
    height = h;
    format = fmt;
    pixel_count = w * h;
    bytes_pp = BytesPerPixel(fmt);
    pitch = width * bytes_pp;
    pixels = new unsigned char[pixel_count * bytes_pp];
    if (!pixels) {
        error = 302;
        return;
    }
    palette = 0;
    if (fmt == 8 || fmt == 11) {
        palette = new unsigned char[0x300];
        if (!palette) {
            error = 302;
            return;
        }
    }
    valid = 1;
}

// orig 0x4294B0
Image::Image(const char *file)
{
    width = height = pixel_count = bytes_pp = pitch = 0;
    format = 0;
    pixels = palette = 0;
    Load(file);
}

// orig 0x4294F0 (unreferenced)
Image::Image(const char *file, int flags)
{
    width = height = pixel_count = bytes_pp = pitch = 0;
    format = 0;
    pixels = palette = 0;
    Load(file, flags);
}

// orig 0x429530 (unreferenced; the same code as the one before, the second argument's type is a guess)
Image::Image(const char *file, void *opts)
{
    width = height = pixel_count = bytes_pp = pitch = 0;
    format = 0;
    pixels = palette = 0;
    Load(file, (int)opts);
}

// orig 0x429570
Image::~Image()
{
    delete pixels;
    delete palette;
}

// orig 0x4295A0: the built-in codecs, once
void Image::RegisterCodecs()
{
    if (g_image_codecs) return;
    RegisterCodec(new JpegCodec);
    RegisterCodec(new PcxCodec);
    RegisterCodec(new TgaCodec);
    RegisterCodec(new BmpCodec);
    RegisterCodec(new GifCodec);
    RegisterCodec(new PngCodec);
    RegisterCodec(new PpmCodec);
    RegisterCodec(new CelCodec);
    RegisterCodec(new IffCodec);
    RegisterCodec(new RasCodec);
}

// The extension matcher's case folding: A-Z and the CP437 capitals A-ring, A-umlaut and O-umlaut
inline char FoldCase(char c)
{
    if (c >= 'A' && c <= 'Z') return c + 0x20;
    if (c == '\x8F') return '\x86';
    if (c == '\x8E') return '\x84';
    if (c == '\x99') return '\x94';
    return c;
}

// orig 0x4296F0: does the file's extension match one of the ';'-separated patterns (".jpg;.jpeg")? Without a '.' the
// whole name is compared; a path separator after the last '.' means no. Original bug, kept: a longer extension that
// begins with a pattern matches too.
int Image::MatchExtension(const char *file, const char *extensions)
{
    if (!file || !extensions) return 0;
    int dot = strlen(file);
    while (dot > 0) {
        char c = file[dot];
        if (c == '.') break;
        if (c == '\\' || c == '/' || c == ':') return 0;
        dot--;
    }
    int len = strlen(extensions);
    int j = 0;
    int k = dot;
    while (j < len) {
        char a = extensions[j];
        if (a == ';' || a == 0) return 1;
        char b = file[k];
        if (!b) return 0;
        if (FoldCase(a) != FoldCase(b)) {
            // the next pattern
            k = dot;
            do {
                if (!a) return 0;
                if (++j >= len) return 0;
                a = extensions[j];
            } while (a != ';');
            j++;
        } else {
            j++;
            k++;
        }
    }
    return 1;
}

// orig 0x429810: a codec at the head of the list (unless it has a neighbour in a list; a list's only element isn't
// noticed)
void Image::RegisterCodec(ImageCodec *codec)
{
    if (!g_image_codecs) {
        g_image_codecs = new CodecList;
        if (!g_image_codecs) return;
    }
    CodecList *l = g_image_codecs;
    if (codec->prev || codec->next) return;
    codec->prev = 0;
    codec->next = l->head;
    if (l->head) l->head->prev = codec;
    else l->tail = codec;
    l->head = codec;
    l->count++;
}

// orig 0x429880
void Image::Load(const char *file)
{
    if (!file) {
        error = 301;
        return;
    }
    Load(file, 0);
}

// orig 0x4298A0: through the first codec whose extensions match; error 303 when none does or it fails. Also checks
// a letter of ALIBI's banner (prints it when it was changed).
void Image::Load(const char *file, int flags)
{
    if (!file) {
        error = 301;
        return;
    }
    RegisterCodecs();
    if (Alibi_Copyright()[1] != 'A') cout << "A";
    for (ImageCodec *c = g_image_codecs->head; c; c = (ImageCodec *)c->next) {
        if (MatchExtension(file, c->extensions)) {
            valid = c->Load(this, file, flags);
            if (!valid) error = 303;
            pitch = bytes_pp * width;
            return;
        }
    }
    valid = 0;
    error = 303;
}

// orig 0x429940
int Image::Save(const char *file)
{
    return Save(file, 0);
}

// orig 0x429950: through the first codec whose extensions match; an image with a wider pitch (a locked screen) is
// copied to a packed one first. Original bug, kept: Convert and Resize never update pitch, so after them the copy can
// be made with the old stride, and the copy's palette is never filled. Nothing calls Save. The loop's exit returns the
// matcher's 0 (no xor): the found case is inside it.
int Image::Save(const char *file, int flags)
{
    if (!valid || error) return 0;
    if (!file) {
        error = 301;
        return 0;
    }
    RegisterCodecs();
    for (ImageCodec *c = g_image_codecs->head; c; c = (ImageCodec *)c->next) {
        if (MatchExtension(file, c->extensions)) {
            Image *img;
            if (pitch != width * bytes_pp) {
                img = new Image(width, height, format);
                for (int y = 0; y < height; y++)
                    memcpy(img->pixels + y * img->pitch, pixels + y * pitch, width * bytes_pp);
            } else {
                img = this;
            }
            int ok = c->Save(img, file, flags);
            if (img != this) delete img;
            return ok;
        }
    }
    return 0;
}

void NeuQuant_Quantize(Image *img, int sample);   // orig 0x438840 (sample isn't read)
void Remap_ImageToPalette(Image *img, const unsigned char *pal, int dither);   // orig 0x4393F0
unsigned char *App_GetPalette();                                            // orig 0x42CAE0
int App_GetDither();                                                        // orig 0x42CB20
void Pix_8to15(void *dst, void *src, unsigned n, unsigned char *pal);       // orig 0x42D480
void Pix_8to16(void *dst, void *src, unsigned n, unsigned char *pal);       // orig 0x42D4E0
void Pix_8to24(void *dst, void *src, unsigned n, unsigned char *pal);       // orig 0x42D540
void Pix_8to32(void *dst, void *src, unsigned n, unsigned char *pal);       // orig 0x42D590
void Pix_15to16(unsigned *dst, unsigned *src, unsigned n);                  // orig 0x42D0E0
void Pix_16to15(unsigned *dst, unsigned *src, unsigned n);                  // orig 0x42D110
void Pix_24to32(unsigned char *dst, unsigned char *src, unsigned n);        // orig 0x42D170
void Pix_32to24(unsigned char *dst, unsigned char *src, unsigned n);        // orig 0x42D1C0
void Pix_16to32(unsigned *dst, unsigned short *src, unsigned n);            // orig 0x42D1F0
void Pix_15to32(unsigned *dst, unsigned short *src, unsigned n);            // orig 0x42D240
void Pix_32to16(unsigned short *dst, unsigned *src, unsigned n);            // orig 0x42D2A0
void Pix_32to15(unsigned short *dst, unsigned *src, unsigned n);            // orig 0x42D2F0
void Pix_24to16(void *dst, void *src, unsigned n);                          // orig 0x42D350
void Pix_24to15(void *dst, void *src, unsigned n);                          // orig 0x42D3A0
void Pix_16to24(unsigned char *dst, unsigned short *src, unsigned n);       // orig 0x42D400
void Pix_15to24(unsigned char *dst, unsigned short *src, unsigned n);       // orig 0x42D440

// orig 0x429A70: 8 and 0x0B through the quantiser and the shared-palette mapper; 9 (grey), 10 (3:3:2), 14 and 17
// (4:4:4:4) to and from 32 bits; the rest through the row converters. Expansions to 32 bits go round the loop again (a
// rotated while (valid)). The format tests are one else-if chain with the row converters in its last else (with
// continue in the expansions VC6 keeps the last expansion's copy of the shared 32-bit tail; the chain keeps the first,
// as the original). The generic part reads the format member (no cur there: fmt then gets the register for the whole
// loop), each loop has its own counter (a shared one keeps VC6 from counting down on the pointers), the dither loop
// runs *src++ / *d++ with d shared by both branches, the 16-bit expansions read unsigned short, the dither resets are
// written eb = eg = er = 0 (er stored first, eb last), and the allocation multiplies the pixel_count member (n there
// gives imul into bpp).
void Image::Convert(int fmt)
{
    while (valid) {
        if (error) return;
        int cur = format;
        if (fmt == cur) return;
        if (fmt == 8) {
            NeuQuant_Quantize(this, 6);
            return;
        }
        if (fmt == 11) {
            Remap_ImageToPalette(this, App_GetPalette(), App_GetDither());
            return;
        }
        int n;
        if (fmt == 10) {
            Convert(32);
            n = pixel_count;
            unsigned char *dst = new unsigned char[n];
            if (!dst) {
                error = 302;
                return;
            }
            unsigned *src = (unsigned *)pixels;
            unsigned char *d = dst;
            for (int i = 0; i < n; i++) {
                unsigned x = *src++;
                *d++ = (unsigned char)(((x >> 16) & 0xE0) | ((x >> 11) & 0x1C) | ((x >> 6) & 0x03));
            }
            delete pixels;
            pixels = dst;
            format = 10;
            bytes_pp = 1;
            return;
        } else if (cur == 10) {
            n = pixel_count;
            unsigned *dst = new unsigned[n];
            if (!dst) {
                error = 302;
                return;
            }
            unsigned char *src = pixels;
            unsigned *d = dst;
            for (int i = 0; i < n; i++) {
                unsigned char b = *src++;
                *d++ = ((((b & 0xE0) | 0xFFFFFF00) << 5 | (b & 0x1C)) << 5 | (b & 0x03)) << 6;
            }
            delete pixels;
            pixels = (unsigned char *)dst;
            format = 32;
            bytes_pp = 4;
        } else if (fmt == 14) {
            Convert(32);
            n = pixel_count;
            unsigned short *dst = new unsigned short[n];
            if (!dst) {
                error = 302;
                return;
            }
            unsigned *src = (unsigned *)pixels;
            unsigned short *d = dst;
            for (int i = 0; i < n; i++) {
                unsigned x = *src++;
                *d++ = (unsigned short)(((x >> 9) & 0xFC00) | ((x >> 6) & 0x3E0) | ((x >> 3) & 0x1F) | 0x8000);
            }
            delete pixels;
            pixels = (unsigned char *)dst;
            format = 14;
            bytes_pp = 2;
            return;
        } else if (cur == 14) {
            n = pixel_count;
            unsigned *dst = new unsigned[n];
            if (!dst) {
                error = 302;
                return;
            }
            unsigned short *src = (unsigned short *)pixels;
            unsigned *d = dst;
            for (int i = 0; i < n; i++) {
                unsigned short w = *src++;      // original bug, kept: the masks let green's top bits into red, blue's into green
                *d++ = ((((w & 0xFF80) | 0xFFFF8000) << 3 | (w & 0x3FC)) << 3 | (w & 0x1F)) << 3;
            }
            delete pixels;
            pixels = (unsigned char *)dst;
            format = 32;
            bytes_pp = 4;
        } else if (fmt == 17) {
            Convert(32);
            n = pixel_count;
            unsigned short *dst = new unsigned short[n];
            if (!dst) {
                error = 302;
                return;
            }
            unsigned *src = (unsigned *)pixels;
            unsigned short *d = dst;
            if (App_GetDither()) {
                int er = 0, eg = 0, eb = 0;
                for (int i = 0; i < pixel_count; i++) {
                    unsigned x = *src++;
                    int r = (int)((x >> 16) & 0xFF) + er;
                    int g = (int)((x >> 8) & 0xFF) + eg;
                    int b = (int)(x & 0xFF) + eb;
                    if (r < 0) r = 0;
                    else if (r > 0xFF) r = 0xFF;
                    if (g < 0) g = 0;
                    else if (g > 0xFF) g = 0xFF;
                    if (b < 0) b = 0;
                    else if (b > 0xFF) b = 0xFF;
                    er += (r - (r & 0xF0)) - 7;
                    eg += (g - (g & 0xF0)) - 7;
                    eb += (b - (b & 0xF0)) - 7;
                    if (er < -16 || er > 16 || eg < -16 || eg > 16 || eb < -16 || eb > 16) eb = eg = er = 0;
                    if (i % width == 0) eb = eg = er = 0;
                    *d++ = (unsigned short)(((b >> 4) & 0x0F) | ((r & 0xF0) << 4) | ((x >> 16) & 0xF000) | (g & 0xF0));
                }
            } else {
                for (int i = 0; i < n; i++) {
                    unsigned x = *src++;
                    *d++ = (unsigned short)(((x >> 16) & 0xF000) | ((x >> 12) & 0x0F00) | ((x >> 8) & 0xF0) | ((x >> 4) & 0x0F));
                }
            }
            delete pixels;
            pixels = (unsigned char *)dst;
            format = 17;
            bytes_pp = 2;
            return;
        } else if (cur == 17) {
            n = pixel_count;
            unsigned *dst = new unsigned[n];
            if (!dst) {
                error = 302;
                return;
            }
            unsigned short *src = (unsigned short *)pixels;
            unsigned *d = dst;
            for (int i = 0; i < n; i++) {
                unsigned short w = *src++;      // original bug, kept: ABCD becomes ABBCCDD0, not AABBCCDD
                *d++ = (((((w & 0xFF00) << 4 | (w & 0xFF0)) << 4 | (w & 0xFF)) << 4) | (w & 0x0F)) << 4;
            }
            delete pixels;
            pixels = (unsigned char *)dst;
            format = 32;
            bytes_pp = 4;
        } else if (fmt == 9) {
            Convert(32);
            n = pixel_count;
            unsigned char *dst = new unsigned char[n];
            if (!dst) {
                error = 302;
                return;
            }
            unsigned *src = (unsigned *)pixels;
            unsigned char *d = dst;
            for (int i = 0; i < n; i++) {
                unsigned x = *src++;
                *d++ = (unsigned char)(((x >> 8) & 0xFF) * 0.587 + ((x >> 16) & 0xFF) * 0.299 + (x & 0xFF) * 0.114);
            }
            delete pixels;
            pixels = dst;
            format = 9;
            bytes_pp = 1;
            return;
        } else if (cur == 9) {
            n = pixel_count;
            unsigned *dst = new unsigned[n];
            if (!dst) {
                error = 302;
                return;
            }
            unsigned char *src = pixels;
            unsigned *d = dst;
            for (int i = 0; i < n; i++) {
                unsigned char b = *src++;
                *d++ = ((b | 0xFFFFFF00) << 8 | b) << 8 | b;
            }
            delete pixels;
            pixels = (unsigned char *)dst;
            format = 32;
            bytes_pp = 4;
        } else {
            if (Alibi_Copyright()[4] != 'B') cout << "B";
            n = pixel_count;
            int bpp = (fmt + 1) >> 3;
            unsigned char *dst = new unsigned char[pixel_count * bpp];
            if (!dst) {
                error = 302;
                return;
            }
            if ((format == 8 || format == 11) && fmt == 15) Pix_8to15(dst, pixels, n, palette);
            if ((format == 8 || format == 11) && fmt == 16) Pix_8to16(dst, pixels, n, palette);
            if ((format == 8 || format == 11) && fmt == 24) Pix_8to24(dst, pixels, n, palette);
            if ((format == 8 || format == 11) && fmt == 32) Pix_8to32(dst, pixels, n, palette);
            if (format == 15 && fmt == 16) Pix_15to16((unsigned *)dst, (unsigned *)pixels, n * 2);
            if (format == 15 && fmt == 24) Pix_15to24(dst, (unsigned short *)pixels, n * 2);
            if (format == 15 && fmt == 32) Pix_15to32((unsigned *)dst, (unsigned short *)pixels, n * 2);
            if (format == 16 && fmt == 15) Pix_16to15((unsigned *)dst, (unsigned *)pixels, n * 2);
            if (format == 16 && fmt == 24) Pix_16to24(dst, (unsigned short *)pixels, n * 2);
            if (format == 16 && fmt == 32) Pix_16to32((unsigned *)dst, (unsigned short *)pixels, n * 2);
            if (format == 24 && fmt == 15) Pix_24to15(dst, pixels, n * 3);
            if (format == 24 && fmt == 16) Pix_24to16(dst, pixels, n * 3);
            if (format == 24 && fmt == 32) Pix_24to32(dst, pixels, n * 3);
            if (format == 32 && fmt == 15) Pix_32to15((unsigned short *)dst, (unsigned *)pixels, n * 4);
            if (format == 32 && fmt == 16) Pix_32to16((unsigned short *)dst, (unsigned *)pixels, n * 4);
            if (format == 32 && fmt == 24) Pix_32to24(dst, pixels, n * 4);
            delete pixels;
            pixels = dst;
            format = fmt;
            bytes_pp = bpp;
            if (fmt != 8) {
                delete palette;
                palette = 0;
            }
            return;
        }
    }
}

// The resizer's tables (built at start-up, freed at exit). The constructor matches: the index k gives the original's
// pointer bias (the third table), the int row its unreduced row address, and the inline 1 - f the x87 loads of the
// first three products. The scale is 255.5 (the original's constant). In the fourth product the original keeps fx on
// the stack (fld fy; fmul st,st(1); fx popped at the end of the iteration): VC6 multiplies into a dying variable only
// when the other operand is a variable too, so fy is written (fy * 1.0f), a temporary until the multiply by one is
// folded (a stand-in; fy + 0.0f gives the same code).
struct ResizeTables {
    int *weights;           // [4][256] for (fy, fx) in 16ths: (1-fy)(1-fx), (1-fy)fx, (1-fx)fy, fy fx, * 255.5 << 8
    unsigned char *mul;     // [256][256] (a * b) >> 8
    ResizeTables()
    {
        weights = new int[0x400];
        if (!weights) return;
        for (int i = 0; i < 16; i++) {
            float fy = i * 0.0625f;
            for (int j = 0; j < 16; j++) {
                float fx = j * 0.0625f;
                int k = i * 16 + j;
                weights[k] = (int)((1.0f - fy) * (1.0f - fx) * 255.5f) << 8;
                weights[k + 0x100] = (int)((1.0f - fy) * fx * 255.5f) << 8;
                weights[k + 0x200] = (int)((1.0f - fx) * fy * 255.5f) << 8;
                weights[k + 0x300] = (int)((fy * 1.0f) * fx * 255.5f) << 8;
            }
        }
        mul = new unsigned char[0x10000];
        if (!mul) return;
        for (int a = 0; a < 256; a++) {
            int row = a << 8;
            for (int b = 0; b < 256; b++)
                mul[row + b] = (a * b) >> 8;
        }
    }
    ~ResizeTables()
    {
        delete weights;
        delete mul;
    }
};

// orig 0x42A3B0 (its initialiser), 0x42A3C0 (the constructor), 0x42A510 (the atexit registration), 0x42A520 (the
// destructor)
ResizeTables g_resize_tables;       // 0x5B4E18

// A 32-bit pixel and its bytes (the resizer reads the channels from the copies in memory)
union Pixel32 {
    unsigned u;
    unsigned char b[4];
};

// orig 0x42A540: 8-bit images nearest-neighbour, the others through 32 bits, bilinear with 4-bit fractions through the
// tables. Error 301 for no size (original bug, kept: only when both are 0; one alone divides by zero), 302 out of
// memory. Original bug, kept: the test for the last row looks at the next output row's place, so when enlarging, or
// shrinking by a fraction, a row between the last two loses its blend with the last one. The blend also darkens: its
// weights add up to at most 255 of 256, rounded down, so a channel that isn't 0 loses at least 1, in a 15- or 16-bit
// image a whole step. The neighbours as unions of their bytes (VC6 then reads each channel with a dword load and a
// mask, as the original), the channels ORed from the lowest byte down.
void Image::Resize(int w, int h)
{
    if (!valid || error) return;
    if (w <= 0 && h <= 0) {
        error = 301;
        return;
    }
    if (w == width && h == height) return;
    int y;
    int x;
    int fx;
    int dx = (width << 16) / w;
    int dy = (height << 16) / h;
    if (Alibi_Copyright()[10] != 'y') cout << "y";
    if (bytes_pp == 1) {
        int n = w * h;
        unsigned char *buf = new unsigned char[n];
        if (!buf) {
            error = 302;
            return;
        }
        int fy = 0;
        for (y = 0; y < h; y++) {
            int row = (fy >> 16) * width;
            fx = 0;
            unsigned char *out = buf + y * w;
            for (x = 0; x < w; x++) {
                out[x] = pixels[row + (fx >> 16)];
                fx += dx;
            }
            fy += dy;
        }
        delete pixels;
        pixels = buf;
        width = w;
        height = h;
        pixel_count = n;
        return;
    }
    int fmt = format;
    if (format != 0x20) Convert(0x20);
    unsigned *buf = (unsigned *)new unsigned char[bytes_pp * w * h];
    if (!buf) {
        error = 302;
        return;
    }
    int fy = 0;
    unsigned *src = (unsigned *)pixels;
    for (y = 0; y < h; y++) {
        fx = 0;
        int wy = (fy >> 8) & 0xF0;
        unsigned *rowp = src + (fy >> 16) * width;
        fy += dy;
        unsigned *d = (unsigned *)buf + y * w;
        int *wrow = g_resize_tables.weights + wy;
        int below = width;
        if ((fy >> 16) >= height - 1) below = 0;
        for (x = 0; x < w; x++) {
            int col = fx >> 16;
            int right = col < width - 1;
            int frac = (fx >> 12) & 0xF;
            unsigned *p = rowp + col;
            Pixel32 p00, p01, p10, p11;
            fx += dx;
            unsigned *q = p + below;
            p00.u = p[0];
            p01.u = p[right];
            p10.u = q[0];
            p11.u = q[right];
            unsigned char *m = g_resize_tables.mul;
            unsigned char *w00 = m + wrow[frac];
            unsigned char *w01 = m + wrow[0x100 + frac];
            unsigned char *w10 = m + wrow[0x200 + frac];
            unsigned char *w11 = m + wrow[0x300 + frac];
            *d++ = (w11[p11.b[0]] + w10[p10.b[0]] + w01[p01.b[0]] + w00[p00.b[0]]) |
                (w11[p11.b[3]] + w10[p10.b[3]] + w01[p01.b[3]] + w00[p00.b[3]]) << 24 |
                (w11[p11.b[2]] + w10[p10.b[2]] + w01[p01.b[2]] + w00[p00.b[2]]) << 16 |
                (w11[p11.b[1]] + w10[p10.b[1]] + w01[p01.b[1]] + w00[p00.b[1]]) << 8;
        }
    }
    if (Alibi_Copyright()[0x32] != 'M') cout << "M";
    delete src;
    width = w;
    pixels = (unsigned char *)buf;
    height = h;
    pixel_count = w * h;
    if (fmt != 0x20) Convert(fmt);
}

// orig 0x42A9E0: a deep copy of a valid image (the object copied whole, vtable included); error 302 (on this image)
// when out of memory, the half-built copy is leaked
Image *Image::Clone()
{
    if (!valid || error) return 0;
    Image *img = new Image;
    if (img) {
        memcpy(img, this, sizeof(Image));
        int n = bytes_pp * pixel_count;
        img->pixels = new unsigned char[n];
        if (img->pixels) {
            memcpy(img->pixels, pixels, n);
            if (palette) {
                img->palette = new unsigned char[0x300];
                if (!img->palette) {
                    error = 302;
                    return 0;
                }
                memcpy(img->palette, palette, 0x300);
            }
            return img;
        }
    }
    error = 302;
    return 0;
}

// orig 0x42AA90: a new image (same format) holding the rectangle; parts outside this image are zero. Original quirk
// kept: the copied span is clamped to the width but not to width - left, so a rectangle sticking out on the right reads
// into the next row; the zero fill on the left isn't clamped at all, and an 8-bit image's palette is not copied. One
// memcpy in each branch of the r.left test (VC6 cross-jumps their common tails, and the inline copies' weights give img
// ebp and n a register, after which the two zero fills share one tail too); one memcpy after a src variable ranks src
// first and spills img.
Image *Image::SubImage(const Rect *rect)
{
    Rect r(*rect);
    if (r.left == r.right || r.top == r.bottom) return 0;
    r = Normalize(r);
    int w = r.right - r.left;
    int h = r.bottom - r.top;
    Image *img = new Image(w, h, format);
    if (!img) return 0;
    for (int y = 0; y < h; y++) {
        int sy = r.top + y;
        if (sy >= 0 && sy < height) {
            int x = 0;
            if (r.left < 0) {
                memset(img->pixels + bytes_pp * y * w, 0, -(bytes_pp * r.left));
                x = -r.left;
            }
            if (x < w) {
                int n = w - x;
                if (n > width) n = width;
                if (r.left > 0) memcpy(img->pixels + (y * w + x) * bytes_pp, pixels + ((y + r.top) * width + r.left) * bytes_pp, bytes_pp * n);
                else memcpy(img->pixels + (y * w + x) * bytes_pp, pixels + (y + r.top) * width * bytes_pp, bytes_pp * n);
                x += n;
                if (x < w) memset(img->pixels + (y * w + x) * bytes_pp, 0, (w - x) * bytes_pp);
            }
        } else {
            memset(img->pixels + bytes_pp * y * w, 0, bytes_pp * w);
        }
    }
    return img;
}

Rect Normalize(Rect r);                                     // orig 0x42BC30 (alibiobject.cpp): left <= right, top <= bottom

// orig 0x42ACA0: a row of src over dst. 15: pixels with bit 15 copied. 17 (4:4:4:4): alpha 15 copied, 1-14 blended
// (alpha 15 written), 0 skipped. 32: alpha 255 copied, other ones blended (alpha 255 written), but skipped when bits
// 12-15 (green's) are 0 (the original's test). The source pixel read through *s at each use: with a local copy VC6
// walks dst and reaches src through the pointers' difference (the original walks src)
void Image_BlendRow(int format, unsigned char *dst, unsigned char *src, int n)
{
    switch (format) {
    case 32: {
        unsigned *s = (unsigned *)src, *d = (unsigned *)dst;
        for (int i = n >> 2; i > 0; i--, s++, d++) {
            if (!(*s & 0xF000)) continue;
            float a = (float)(*s >> 24);
            if (a == 255.0f) {
                *d = *s;
                continue;
            }
            a /= 255.0f;            // a division: VC6 multiplies by a reciprocal it names itself (__real@4@3ff7808080...),
                                    // so this file keeps its own copy after 1/15 as the original
            float inv = 1.0f - a;
            unsigned y = *d;
            int r = (int)(((*s >> 16) & 0xFF) * a + ((y >> 16) & 0xFF) * inv);
            int g = (int)(((*s >> 8) & 0xFF) * a + ((y >> 8) & 0xFF) * inv);
            int b = (int)((*s & 0xFF) * a + (y & 0xFF) * inv);
            *d = 0xFF000000 | (r << 16) | (g << 8) | b;
        }
        break;
    }
    case 17: {
        unsigned short *s = (unsigned short *)src, *d = (unsigned short *)dst;
        for (int i = n >> 1; i > 0; i--, s++, d++) {
            if (!(*s & 0xF000)) continue;
            float a = (unsigned short)(*s >> 12);
            if (a == 15.0f) {
                *d = *s;
                continue;
            }
            a *= 1.0f / 15.0f;
            float inv = 1.0f - a;
            unsigned short y = *d;
            int r = (int)(((*s >> 8) & 0xF) * a + ((y >> 8) & 0xF) * inv);
            int g = (int)(((*s >> 4) & 0xF) * a + ((y >> 4) & 0xF) * inv);
            int b = (int)((*s & 0xF) * a + (y & 0xF) * inv);
            *d = (unsigned short)(0xF000 | (r << 8) | (g << 4) | b);
        }
        break;
    }
    case 15: {
        unsigned short *s = (unsigned short *)src, *d = (unsigned short *)dst;
        for (int i = n >> 1; i > 0; i--, s++, d++) {
            if (*s & 0x8000) *d = *s;
        }
        break;
    }
    }
}

// orig 0x42AF70: a row of src (format src_fmt) over dst (format dst_fmt) between the 16-bit formats 15 (1:5:5:5), 16
// (5:6:5) and 17 (4:4:4:4). Alpha at its maximum copies (converted), other nonzero ones blend; the destination's alpha
// set to its maximum. Channels go through 8 bits by shifts (no bit replication). The cases set the masks, then the
// shifts, then the bit counts (the slots follow it); the alpha test reads *s (with w there VC6 walks dst); the blend
// weight written 1.0f - a at each use (an inv local reverses the blue terms and moves dbbits to the busiest slot). The
// loop counts up and the alpha mask is computed inside it. VC6 reverses the loop (i is unused) and hoists the mask to
// the preheader, as the original; i > 0 counting down ranked the counter's live range 46, above sashift's split piece
// (41), so the switches' constants got other registers. A guarded do-while stores the counter before the guard and
// gives it its own slot
void Image_BlendRow16x(int src_fmt, int dst_fmt, unsigned char *dst, unsigned char *src, int n)
{
    int samax, sashift, srmask, srshift, srbits, sgmask, sgshift, sgbits, sbmask, sbbits;
    int damax, dashift, drmask, drshift, drbits, dgmask, dgshift, dgbits, dbmask, dbbits;
    switch (src_fmt) {
    case 15:
        samax = 1; srmask = 0x1F; sgmask = 0x1F; sbmask = 0x1F;
        sashift = 15; srshift = 10; sgshift = 5;
        srbits = 5; sgbits = 5; sbbits = 5;
        break;
    case 16:
        samax = 0; srmask = 0x1F; sgmask = 0x3F; sbmask = 0x1F;
        sashift = 0; srshift = 11; sgshift = 5;
        srbits = 5; sgbits = 6; sbbits = 5;
        break;
    case 17:
        samax = 15; srmask = 0xF; sgmask = 0xF; sbmask = 0xF;
        sashift = 12; srshift = 8; sgshift = 4;
        srbits = 4; sgbits = 4; sbbits = 4;
        break;
    default:
        return;
    }
    switch (dst_fmt) {
    case 15:
        damax = 1; drmask = 0x1F; dgmask = 0x1F; dbmask = 0x1F;
        dashift = 15; drshift = 10; dgshift = 5;
        drbits = 5; dgbits = 5; dbbits = 5;
        break;
    case 16:
        damax = 0; drmask = 0x1F; dgmask = 0x3F; dbmask = 0x1F;
        dashift = 0; drshift = 11; dgshift = 5;
        drbits = 5; dgbits = 6; dbbits = 5;
        break;
    case 17:
        damax = 15; drmask = 0xF; dgmask = 0xF; dbmask = 0xF;
        dashift = 12; drshift = 8; dgshift = 4;
        drbits = 4; dgbits = 4; dbbits = 4;
        break;
    default:
        return;
    }
    unsigned short *s = (unsigned short *)src, *d = (unsigned short *)dst;
    for (int i = 0; i < n >> 1; i++, s++, d++) {
        int amask = samax << sashift;
        int w = *s;
        if (!(*s & amask)) continue;
        float a = (float)((*s & amask) >> sashift);
        if (a == samax) {
            *d = (unsigned short)(((unsigned char)((unsigned char)((((sgmask << sgshift) & w) >> sgshift) << (8 - sgbits)) >> (8 - dgbits)) << dgshift)
                | ((unsigned char)((unsigned char)((((srmask << srshift) & w) >> srshift) << (8 - srbits)) >> (8 - drbits)) << drshift)
                | (unsigned char)((unsigned char)((sbmask & w) << (8 - sbbits)) >> (8 - dbbits))
                | ((damax & 0xFF) << dashift));
            continue;
        }
        a = a * (1.0f / samax);
        int p = *d;
        unsigned short g = (unsigned short)((unsigned char)((((sgmask << sgshift) & w) >> sgshift) << (8 - sgbits)) * a
            + (unsigned char)((((dgmask << dgshift) & p) >> dgshift) << (8 - dgbits)) * (1.0f - a));
        unsigned short r = (unsigned short)((unsigned char)((((srmask << srshift) & w) >> srshift) << (8 - srbits)) * a
            + (unsigned char)((((drmask << drshift) & p) >> drshift) << (8 - drbits)) * (1.0f - a));
        unsigned short b = (unsigned short)((unsigned char)((sbmask & w) << (8 - sbbits)) * a
            + (unsigned char)((dbmask & p) << (8 - dbbits)) * (1.0f - a));
        *d = (unsigned short)((g >> (8 - dgbits)) << dgshift | (r >> (8 - drbits)) << drshift | b >> (8 - dbbits)
            | (damax & 0xFF) << dashift);
    }
}

// orig 0x42B380: src repeated over the rectangle (from its top left), clipped to this image. Formats 15, 17 and 32 are
// blended, other ones copied; two different formats only when both are 16-bit (blended across). 0 for a missing or
// failed source or other different formats, else 1. Original bug, kept: a 5:6:5 source blended into another format
// draws nothing (it has no alpha), and a copied tile that lies wholly to the right or left of the image gives memcpy a
// negative size. The row number from the tile's top plus the source row (a second counter in the loop moves the
// registers); the clip offsets as ifs
int Image::Tile(const Rect *rect, Image *src)
{
    if (!src || !src->IsOk()) return 0;
    int cross = 0;
    if (src->format != format) {
        if (src->bytes_pp != 2 || bytes_pp != 2) return 0;
        cross = 1;
    }
    Rect r(*rect);
    if (r.left == r.right || r.top == r.bottom) return 1;
    r = Normalize(r);
    for (int ty = r.top; ty < r.bottom; ty += src->height) {
        int th = r.bottom - ty;
        if (th > src->height) th = src->height;
        for (int tx = r.left; tx < r.right; tx += src->width) {
            int tw = r.right - tx;
            if (tw > src->width) tw = src->width;
            for (int sy = 0; sy < th; sy++) {
                int y = ty + sy;
                if (y >= height) break;
                if (y < 0) continue;
                int sx0 = 0;
                if (tx < 0) sx0 = -tx;
                int dx0 = tx;
                if (tx < 0) dx0 = 0;
                int ex = tw;
                if (tw + tx > width) ex = width - tx;
                if (cross)
                    Image_BlendRow16x(src->format, format, pixels + (y * width + dx0) * bytes_pp,
                                      src->pixels + (src->width * sy + sx0) * src->bytes_pp, (ex - sx0) * bytes_pp);
                else if (format == 15 || format == 17 || format == 32)
                    Image_BlendRow(format, pixels + (y * width + dx0) * bytes_pp,
                                   src->pixels + (src->width * sy + sx0) * src->bytes_pp, (ex - sx0) * bytes_pp);
                else
                    memcpy(pixels + (y * width + dx0) * bytes_pp, src->pixels + (src->width * sy + sx0) * src->bytes_pp,
                           (ex - sx0) * bytes_pp);
            }
        }
    }
    return 1;
}

// The pixel converters (alibiapp.cpp), called through one pointer type
void Pix_24to32(unsigned char *dst, unsigned char *src, unsigned n);
void Pix_32to24(unsigned char *dst, unsigned char *src, unsigned n);
void Pix_16to32(unsigned *dst, unsigned short *src, unsigned n);
void Pix_15to32(unsigned *dst, unsigned short *src, unsigned n);
void Pix_32to16(unsigned short *dst, unsigned *src, unsigned n);
void Pix_32to15(unsigned short *dst, unsigned *src, unsigned n);
typedef void (*PixConv)(unsigned char *dst, unsigned char *src, unsigned n);

// One RGB channel of the HSL conversion from the two helper values and a hue position (wrapped once; 0x1555 is a
// sixth of the turn of 0x8000)
inline int HslChannel(int h, int m1, int m2)
{
    if (h < 0) h += 0x8000;
    if (h > 0x8000) h -= 0x8000;
    if (h < 0x1555) return ((m2 - m1) * h + 0xAAA) / 0x1555 + m1;
    if (h < 0x4000) return m2;
    if (h < 0x5555) return ((m2 - m1) * (0x5555 - h) + 0xAAA) / 0x1555 + m1;
    return m1;
}

// orig 0x42B630 (static; AdjustHsl's worker): n 4-byte pixels (bytes 0-2) from RGB to fixed-point HSL (original bug,
// kept: only a palette comes in as RGB, an image's rows are blue first, so their hue turns the other way), shifted by
// dh, ds, dl (s and l clamped, h wrapped once), and back. The spelling follows the original's code: indexed (a pointer
// of its own that is stepped gives the same, stepping buf itself other code), mx - mn written out in each place (a
// local is computed before the saturation test), the plain l clamp before one m2 test (an m2 for l < 0 folds to 0), the
// channels converted at once into r, g and b (new locals take other dead parameter slots), and the three bytes stored
// through a pixel pointer (indexed stores load r before b's product starts)
int Image::AdjustHslPixels(unsigned char *buf, int n, int dh, int ds, int dl)
{
    for (int i = 0; i < n; i++) {
        int r = buf[i * 4], g = buf[i * 4 + 1], b = buf[i * 4 + 2];
        int mx, mn;
        if ((r > g ? r : g) > b) mx = r > g ? r : g; else mx = b;
        if ((r < g ? r : g) < b) mn = r < g ? r : g; else mn = b;
        int sum = mn + mx;
        int l = ((sum << 15) + 0xFF) / 510;
        int s, h;
        if (mx == mn) {
            s = 0;
            h = 0;
        } else {
            if (l <= 0x4000) s = (((mx - mn) << 15) + (sum >> 1)) / sum;
            else s = (((510 - mn - mx) >> 1) + ((mx - mn) << 15)) / (510 - mn - mx);
            int hr = ((mx - r) * 0x1555 + ((mx - mn) >> 1)) / (mx - mn);
            int hg = ((mx - g) * 0x1555 + ((mx - mn) >> 1)) / (mx - mn);
            int hb = ((mx - b) * 0x1555 + ((mx - mn) >> 1)) / (mx - mn);
            if (r == mx) h = hb - hg;
            else if (g == mx) h = hr - hb + 0x2AAA;
            else h = hg - hr + 0x5555;
            if (h < 0) h += 0x8000;
            if (h > 0x8000) h -= 0x8000;
        }
        h += dh;
        s += ds;
        l += dl;
        if (s < 0) s = 0;
        else if (s > 0x8000) s = 0x8000;
        if (l < 0) l = 0;
        else if (l > 0x8000) l = 0x8000;
        int m2;
        if (l <= 0x4000) m2 = ((s + 0x8000) * l + 0x4000) >> 15;
        else m2 = s - ((s * l + 0x4000) >> 15) + l;
        int m1 = 2 * l - m2;
        r = (HslChannel(h + 0x2AAA, m1, m2) * 255 + 0x4000) >> 15;
        g = (HslChannel(h, m1, m2) * 255 + 0x4000) >> 15;
        b = (HslChannel(h - 0x2AAA, m1, m2) * 255 + 0x4000) >> 15;
        unsigned char *p = buf + i * 4;
        p[0] = (unsigned char)r;
        p[1] = (unsigned char)g;
        p[2] = (unsigned char)b;
    }
    return 1;
}

// orig 0x42BA30 (unreferenced): hue, saturation and lightness shifted by h, s, l (-1..1, x 32768) through a 32-bit
// buffer, row by row (the palette for 8-bit images). The converters get the 32-bit byte count as the source length
// (original bug, kept: palettes and rows of every format are read past their end and written past the buffer's); an
// unsupported format leaks the buffer. The buffer from two new expressions (VC6 merges the calls: an immediate pushed
// in one branch), the formats an if chain from 24 bits
int Image::AdjustHsl(float h, float s, float l)
{
    int fmt = format;
    unsigned char *buf;
    if (fmt == 8) buf = new unsigned char[0x300];
    else buf = new unsigned char[width * 4];
    if (!buf) return 0;
    PixConv to, from;
    if (fmt == 0x18) {
        to = Pix_24to32;
        from = Pix_32to24;
    } else if (fmt == 0x10) {
        to = (PixConv)Pix_16to32;
        from = (PixConv)Pix_32to16;
    } else if (fmt == 0x0F) {
        to = (PixConv)Pix_15to32;
        from = (PixConv)Pix_32to15;
    } else if (fmt == 8) {
        to = Pix_24to32;
        from = Pix_32to24;
    } else {
        return 0;
    }
    int dh = (int)(h * 32768.0);
    int ds = (int)(s * 32768.0);
    int dl = (int)(l * 32768.0);
    if (fmt != 8) {
        unsigned char *row = pixels;
        for (int y = 0; y < height; y++) {
            to(buf, row, width * 4);
            AdjustHslPixels(buf, width, dh, ds, dl);
            from(row, buf, width * 4);
            row += bytes_pp * width;
        }
    } else {
        unsigned char *pal = palette;
        if (pal) {
            to(buf, pal, 0x400);
            AdjustHslPixels(buf, 0x100, dh, ds, dl);
            from(pal, buf, 0x400);
        }
    }
    delete buf;
    return 1;
}

// orig 0x42BBD0 (unreferenced)
int Image::Stub1(int a)
{
    return 0;
}

// orig 0x42BBE0 (unreferenced)
int Image::Stub2(int a, int b)
{
    return 0;
}

