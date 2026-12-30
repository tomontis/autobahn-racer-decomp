// ALIBI's Object (the base of its classes: an error code) and Image. The driver (d3d.vd) has its own copy of both.
// Files with their own Image: intro.cpp (its constructors are declared throw()), feblend.cpp (a part of it) and
// alibiimage.cpp, which defines it: in its Resize, VC6 swaps two loads as soon as anything declared before it changes,
// even the same text in a header. A file in which the original has Object's constructor and destructor expanded in
// place defines them `inline` after this header.
#ifndef IMAGE_H
#define IMAGE_H
struct Rect;
struct ImageCodec;
struct Object {
    int error;              // +0x04 0: no error; an image's: 0x12D invalid parameters, 0x12E out of memory,
                            // 0x12F could not be retrieved
    Object();
    virtual ~Object();
    virtual const char *ErrorText();                        // orig 0x42BCC0
    const char *NoErrors();
    int IsOk();                                             // orig 0x42BCD0
    int IsError();                                          // orig 0x42BD00
};
// (0x2C bytes; d3d.vd: vtable 0x1001750C, constructor 0x1000D7D0; its Lock describes the frame buffer with one)
struct Image : Object {
    int valid;              // +0x08 1: pixels allocated or loaded (Image() sets it too, without any)
    int width;              // +0x0C
    int height;             // +0x10
    int pixel_count;        // +0x14 width * height; with mipmaps the whole chain's
    int bytes_pp;           // +0x18
    int pitch;              // +0x1C bytes per row (more for a locked screen). Convert and Resize leave it as it was
    int format;             // +0x20 8 paletted, 9 grey, 0x0A 3:3:2, 0x0B remapped 8-bit, 0x0E RGB555, 0x0F ARGB1555, 0x10 RGB565,
                            // 0x11 ARGB4444, 0x18 RGB888, 0x20 ARGB8888
    unsigned char *pixels;  // +0x24 (a texture with mipmaps: followed by its smaller levels)
    unsigned char *palette; // +0x28 for formats 8 and 0x0B, 0x300 bytes (a GIF's only its number of colours; original bug, kept: copies
                            // still read 0x300)
    Image();                                                // orig 0x429360
    Image(int w, int h, int fmt);                           // orig 0x429400 (d3d.vd 0x1000D890)
    Image(const char *file);                                // orig 0x4294B0
    Image(const char *file, int flags);
    Image(const char *file, void *opts);
    virtual ~Image();                                       // orig 0x429570
    virtual const char *ErrorText();                        // orig 0x4292C0 (d3d.vd 0x1000D7A0)
    virtual void Resize(int w, int h);                      // orig 0x42A540 (d3d.vd 0x1000D990: empty)
    void Convert(int fmt);                                  // orig 0x429A70
    int BytesPerPixel(int fmt);                             // d3d.vd 0x1000D820
    void RegisterCodecs();
    static void RegisterCodec(ImageCodec *codec);
    static int MatchExtension(const char *file, const char *extensions);
    void Load(const char *file);                            // orig 0x429880
    void Load(const char *file, int flags);
    int Save(const char *file);
    int Save(const char *file, int flags);
    Image *Clone();
    Image *SubImage(const Rect *rect);                      // orig 0x42AA90
    int Tile(const Rect *rect, Image *src);                 // orig 0x42B380
    int AdjustHsl(float h, float s, float l);
    static int AdjustHslPixels(unsigned char *buf, int n, int dh, int ds, int dl);  // orig 0x42B630
    int Stub1(int a);
    int Stub2(int a, int b);
};
#endif
