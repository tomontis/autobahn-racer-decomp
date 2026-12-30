// Matching decompilation: the menu font (front-end code, /Ox /Oa /GX; orig 0x424B00-0x424E4F: the glyph table from an
// ARGB strip image, text drawing and widths). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "image.h"
#include "rect.h"
#include "font.h"

// orig 0x424B00: a glyph starts after the first column whose highest alpha is over 0x60 and ends at the next column
// whose highest alpha is under 0x60; the glyphs take the charset's characters in order. Needs a 32-bit image (nothing
// is set up otherwise); converts it to format 0x11 afterwards. The column pointer is img->pixels + x * 4 inside the
// loop (VC6 makes it an induction variable after the loop guard, as in the original; a col variable walked by the loop
// is set up before the guard).
Font::Font(Image *img, const char *charset, int space_w, int spacing)
{
    if (charset && img->format == 0x20) {
        this->space_w = space_w;
        this->spacing = spacing;
        height = img->height;
        this->img = img;
        for (int i = 0; i < 256; i++) {
            glyph[i].x = 0;
            glyph[i].w = 0;
        }
        int ci = 0;
        int n = strlen(charset);
        char in = 0;
        int width = img->width;
        int start = 0;
        for (int x = 0; x < width; x++) {
            int a = 0;
            unsigned char *p = img->pixels + x * 4;
            for (int y = 0; y < img->height; y++) {
                if (p[3] > a) a = p[3];
                p += width * 4;
            }
            if (!in) {
                if (a <= 0x60) continue;
                in = 1;
                start = x + 1;
            }
            if (a >= 0x60) continue;
            in = 0;
            glyph[(unsigned char)charset[ci]].x = start;
            glyph[(unsigned char)charset[ci]].w = x - start;
            if (++ci >= n) break;
        }
        img->Convert(0x11);
        glyph[' '].w = space_w;
    }
}

// orig 0x424C30
Font::~Font()
{
}

// orig 0x424C40 (cdecl, variadic): formats into a 256-byte buffer, then tiles glyph by glyph; ' ' advances by
// space_w, '\n' starts a new line at x, '#' is a 'u' with ".." 11 pixels above it. A do/while over the length (an
// empty text would run on: the original's). The length is taken last (its order picks cx's register)
void Font::DrawText(Image *dst, int x, int y, const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    int cx = x;
    const char *p = buf;
    unsigned n = strlen(buf);
    do {
        unsigned char c = *p++;
        if (c == ' ')
            cx += space_w;
        else if (c == '\n') {
            y += height;
            cx = x;
        } else if (c == '#') {
            if (glyph['u'].w && glyph['.'].w) {
                DrawText(dst, cx, y, "u");
                DrawText(dst, cx + 2, y - 11, "..");
                cx += spacing + glyph['u'].w;
            }
        } else {
            int w = glyph[c].w;
            if (w) {
                Rect r(glyph[c].x, 0, glyph[c].x + w, height);
                Image *g = img->SubImage(&r);
                r.Set(cx, y, cx + w, y + height);
                dst->Tile(&r, g);
                if (g) delete g;
                cx += spacing + w;
            }
        }
    } while (--n);
}

// orig 0x424E20: '#' (u umlaut) is as wide as 'u'. Original bugs, kept: characters from 0x80 on index before the table
// (char is signed), and the spacing Draw adds is left out. The return inside the endless loop keeps VC6 from rotating
// it (a while condition gets copied to the bottom).
int Font::TextWidth(const char *text)
{
    int w = 0;
    while (1) {
        char c = *text++;
        if (c == 0) return w;
        if (c == '#') w += glyph['u'].w;
        else w += glyph[c].w;
    }
}
