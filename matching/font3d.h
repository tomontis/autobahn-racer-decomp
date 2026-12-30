// Font3D: the race's bitmap font, drawn as textured quads. Needs Material (material.h) before it.
#ifndef FONT3D_H
#define FONT3D_H
struct Image;
struct SpriteQuad;
struct Texture;
struct Device;
struct FontGlyph {
    Vec2 uv[2];             // +0x00 the texture rectangle
    int width;              // +0x10 pixels; 0: not in the font
    FontGlyph();
};
struct Font3D {
    int not_ready;          // +0x0000 1 until the font is loaded
    FontGlyph glyph[256];   // +0x0004 by character code
    int space;              // +0x1404 the advance of ' '
    int spacing;            // +0x1408 added after every glyph
    unsigned line_height;   // +0x140C the strip's height (unsigned: a glyph's bottom edge converts as unsigned)
    SpriteQuad *quad;       // +0x1410 drawn once per glyph
    Texture *texture;       // +0x1414 "Font"
    Material material;      // +0x1418 its texture is texture
    int small_hash;         // +0x1458 1: '#' draws its two dots closer
    Font3D(Image *strip, const char *chars, int space, int spacing);
    Font3D(Image *color, Image *alpha, const char *chars, int space, int spacing);
    Font3D(const char *file, const char *chars, int space, int spacing);
    Font3D(const char *colorfile, const char *alphafile, const char *chars, int space, int spacing);
    ~Font3D();
    void Load(Image *strip, const char *chars, int space, int spacing);    // orig 0x428AB0
    unsigned MeasureStrip(Image *strip, const char *chars, unsigned threshold);
    int PackStrip(Image *strip, Image *tex, const char *chars, unsigned threshold);  // orig 0x4283A0
    int Draw(Device *dev, int x, int y, const char *text);  // orig 0x428DE0
    int TextWidth(const char *text);
    int IsReady();
    int NotReady();
};
#endif
