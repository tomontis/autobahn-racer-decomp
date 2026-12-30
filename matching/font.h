// Font and Glyph: the menu's bitmap font.
#ifndef FONT_H
#define FONT_H
struct Image;
struct Glyph {
    int x, w;
};
struct Font {
    Glyph glyph[256];       // +0x000 by character; ' ' gets the space width
    int space_w;            // +0x800
    int spacing;            // +0x804 added after each glyph
    int height;             // +0x808 the image's height (also the line feed)
    Image *img;             // +0x80C converted to format 0x11
    Font(Image *img, const char *charset, int space_w, int spacing);     // orig 0x424B00
    ~Font();                                                // orig 0x424C30
    void DrawText(Image *dst, int x, int y, const char *fmt, ...);
    int TextWidth(const char *text);
};
#endif
