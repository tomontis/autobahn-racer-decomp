// Matching decompilation: the 3D font (orig 0x428270-0x42911F: glyphs packed into one texture, drawn as one textured
// quad per character; game main's HUD digits and texts). Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py.
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "image.h"
#include "string3dge.h"
#include "vec2.h"
#include "color3.h"
#include "material.h"
#include "texture.h"
#include "device.h"
#include "font3d.h"

// Vec2's member-wise assignment (vec2.h) is the original's: Font3D::Draw's uv copies (q->v[0].uv[0] = glyph[c].uv[0])
// then schedule as the original's; no copy of it is emitted.

struct Material;
struct SpriteQuad;

// A quad's corner (gvertex.h's GVertex)
struct QuadVertex {
    float x, y, z;          // +0x00
    float normal[3];        // +0x0C
    float color[4];         // +0x18
    Vec2 uv[2];             // +0x28
    void SetPos(float a, float b, float c) { x = a; y = b; z = c; }
};

// A textured quad (spritequad.h's)
struct SpriteQuad {
    Material *material;     // +0x00
    QuadVertex v[2];        // +0x04 top left, bottom right
    float w;                // +0x74
    int unused78;           // +0x78
    SpriteQuad(Material *m);
    ~SpriteQuad();
};

struct Font3D;
int Font3D_MergeAlpha(Image *color, Image *alpha);

// orig 0x428270 (the glyph array's constructor calls it)
FontGlyph::FontGlyph()
{
    uv[0].u = 0;
    uv[0].v = 0;
    uv[1].u = 0;
    uv[1].v = 0;
    width = 0;
}

// orig 0x4282A0: adds each glyph's width in columns (a run of columns whose alpha exceeds threshold) to its entry
// and returns the glyphs' total area, or 0 unless every character of chars was found
// The column pointer addresses the pixel and its alpha is read as p[3]: that keeps pixels + 3 and the height after the
// loop's guard and pitch in a slot. inglyph is declared before total.
unsigned Font3D::MeasureStrip(Image *strip, const char *chars, unsigned threshold)
{
    int inglyph = 0;
    unsigned total = 0;
    int bpp = strip->bytes_pp;
    int pitch = strip->width * bpp;
    unsigned ci = 0;
    unsigned len = strlen(chars);
    for (int x = 0; x < strip->width; x++) {
        unsigned m = 0;
        const unsigned char *p = strip->pixels + x * bpp;
        for (int r = 0; r < strip->height; r++, p += pitch)
            if (p[3] > m) m = p[3];
        if (!inglyph) {
            if (m <= threshold) continue;
            inglyph = 1;
        }
        if (m < threshold) {
            ci++;
            inglyph = 0;
            if (ci >= len) break;
        } else {
            total += strip->height;
            glyph[(unsigned char)chars[ci]].width++;
        }
    }
    return ci == len ? total : 0;
}

// orig 0x4283A0: copies the glyphs (the pixels whose alpha exceeds half the threshold) into the texture left to right,
// a new row of the strip's height when the next glyph would reach the texture's width, and sets each glyph's texture
// rectangle (one texel in at the top left). 1 when every glyph was placed; 0 when a pixel would land in the texture's
// last 4 bytes. Shape: no `if (w > 0)` around the loop; both column pointers address the pixel (alpha read as a[3],
// s[3]); strip->height read in place; the uv stores indexed through glyph[] each time with the conversions inline; the
// texel stores as tex->pixels[o++] with s[3] read twice; x, y, u0 and v0 declared after len and before tpitch.
int Font3D::PackStrip(Image *strip, Image *tex, const char *chars, unsigned threshold)
{
    int inglyph = 0;
    unsigned ci = 0;
    int bpp = strip->bytes_pp;
    int pitch = strip->width * bpp;
    unsigned len = strlen(chars);
    unsigned x = 0, y = 0, u0 = 0, v0 = 0;
    int tpitch = tex->width * tex->bytes_pp;
    unsigned tbytes = tex->pixel_count * tex->bytes_pp;
    for (int cx = 0; cx < strip->width; cx++) {
        unsigned m = 0;
        unsigned char *a = strip->pixels + cx * bpp;
        for (int r = 0; r < strip->height; r++, a += pitch)
            if (a[3] > m) m = a[3];
        if (!inglyph) {
            if (m <= threshold) continue;
            inglyph = 1;
            if (glyph[(unsigned char)chars[ci]].width + x >= (unsigned)tex->width) {
                x = 0;
                y += strip->height;
            }
            u0 = x + 1;
            v0 = y + 1;
        }
        if (m < threshold) {
            inglyph = 0;
            glyph[(unsigned char)chars[ci]].uv[0].u = u0 / (float)tex->width;
            glyph[(unsigned char)chars[ci]].uv[0].v = v0 / (float)tex->height;
            glyph[(unsigned char)chars[ci]].uv[1].u = x / (float)tex->width;
            glyph[(unsigned char)chars[ci]].uv[1].v = (strip->height + y) / (float)tex->height;
            ci++;
            if (ci >= len) break;
        } else {
            unsigned char *s = strip->pixels + cx * bpp;
            for (unsigned r = y; r < strip->height + y; s += pitch, r++) {   // s stepped first: pitch's slot before tpitch's
                if (s[3] > threshold >> 1) {
                    unsigned o = r * tpitch + x * 4;
                    if (o + 4 >= tbytes) return 0;
                    tex->pixels[o++] = s[0];
                    tex->pixels[o++] = s[1];
                    tex->pixels[o++] = s[2];
                    tex->pixels[o++] = s[3];
                }
            }
            x++;
        }
    }
    return ci == len;
}

// orig 0x428670 (not called anywhere): a font from one image (its alpha marks the glyphs). The glyph array's
// construction emits the glyph's destructor, orig 0x429110
Font3D::Font3D(Image *strip, const char *chars, int space, int spacing)
{
    not_ready = 1;
    texture = 0;
    Load(strip, chars, space, spacing);
}

// orig 0x428700 (not called anywhere): a font from a colour image and a grey alpha image, merged into a copy of the
// colour one
Font3D::Font3D(Image *color, Image *alpha, const char *chars, int space, int spacing)
{
    not_ready = 1;
    texture = 0;
    if (color && alpha) {
        Image *c = color->Clone();
        if (c) {
            Font3D_MergeAlpha(c, alpha);
            Load(c, chars, space, spacing);
            delete c;
        }
    }
}

// orig 0x4287C0: color becomes a 32-bit image with alpha's (grey) bytes as its alpha. The size test compares color's
// height with alpha's width (the original's)
int Font3D_MergeAlpha(Image *color, Image *alpha)
{
    if (!color || !alpha || !color->IsOk() || !alpha->IsOk()) return 0;
    if (color->width != alpha->width || color->height != alpha->width) {
        alpha->Resize(color->width, color->height);
        if (!color->IsOk() || !alpha->IsOk()) return 0;
    }
    if (alpha->format != 9) alpha->Convert(9);
    if (color->format != 0x20) color->Convert(0x20);
    if (!color->IsOk() || !alpha->IsOk()) return 0;
    unsigned char *d = color->pixels + 3;
    unsigned char *a = alpha->pixels;
    for (int n = color->pixel_count; n > 0; n--) {
        *d = *a;
        d += 4;
        a++;
    }
    return 1;
}

// orig 0x428890: a font from an image file. Original bug, kept: when the image fails, quad stays unset and the
// destructor deletes it (so do the two constructors from two images)
Font3D::Font3D(const char *file, const char *chars, int space, int spacing)
{
    not_ready = 1;
    texture = 0;
    if (file) {
        Image *img = new Image(file);
        if (img) {
            if (!img->IsOk())
                delete img;
            else {
                Load(img, chars, space, spacing);
                delete img;
            }
        }
    }
}

// orig 0x428970 (not called anywhere): a font from a colour image file and an alpha image file
Font3D::Font3D(const char *colorfile, const char *alphafile, const char *chars, int space, int spacing)
{
    not_ready = 1;
    texture = 0;
    if (!colorfile || !alphafile) return;
    Image *c = new Image(colorfile);
    Image *a = new Image(alphafile);
    if (c) {
        if (a && c->IsOk() && a->IsOk()) {
            Font3D_MergeAlpha(c, a);
            delete a;
            Load(c, chars, space, spacing);
            delete c;
            return;
        }
        delete c;
    }
    if (a) delete a;
}

// orig 0x428AB0: the lowest alpha threshold (1-254) at which every glyph is found, a square power-of-two texture
// (2-512) from 1.1 times the glyphs' area, the glyphs packed into it, the "Font" texture and the quad. Any failure
// leaves the font not ready. area starts at 0 (VC6 then keeps the test after the loop instead of threading it)
void Font3D::Load(Image *strip, const char *chars, int space, int spacing)
{
    quad = 0;
    small_hash = 0;
    this->space = space;
    this->spacing = spacing;
    if (!strip || !chars || !strip->IsOk()) return;
    line_height = strip->height;
    strip->Convert(0x20);
    int thr;
    int area = 0;
    for (thr = 1; thr < 0xFF; thr++) {
        for (int c = 0; c < 0x100; c++) glyph[c].width = 0;
        area = MeasureStrip(strip, chars, thr);
        if (area) break;
    }
    if (!area) return;
    int side = (int)sqrt(area * 1.1f);
    int size;
    if (side < 2)
        size = 2;
    else if (side < 4)
        size = 4;
    else if (side < 8)
        size = 8;
    else if (side < 0x10)
        size = 0x10;
    else if (side < 0x20)
        size = 0x20;
    else if (side < 0x40)
        size = 0x40;
    else if (side < 0x80)
        size = 0x80;
    else if (side < 0x100)
        size = 0x100;
    else if (side < 0x200)
        size = 0x200;
    else
        return;
    Image *tex = new Image(size, size, 0x20);
    if (!tex) return;
    if (!tex->IsOk()) {
        delete tex;
        return;
    }
    for (int i = 0; i < size * size * 4; i++) tex->pixels[i] = 0;
    if (!PackStrip(strip, tex, chars, thr)) {
        delete tex;
        return;
    }
    Texture *t = new Texture(tex, "Font", 0x20, 1);
    texture = t;
    delete tex;
    if (!t || !t->IsOk()) return;
    material.texture = t;
    material.SetBlend(4, 5);
    quad = new SpriteQuad(&material);
    not_ready = 0;
}

// orig 0x428D40: the quad is deleted but left set (the original's)
Font3D::~Font3D()
{
    if (texture) {
        delete texture;
        texture = 0;
    }
    delete quad;
}

// orig 0x428DE0: one quad per glyph; ' ' advances by space, '\n' starts a new line at x, '#' is a 'u' with two dots (at
// the y argument, not the current line: the original's). The corners go through SetPos (float arguments: the original
// reloads the top left from memory). The bottom right's x passed through a reference: VC6 then keeps both its values on
// the FPU stack, as the original. Its y read from br itself (b.v issued the v[1].y store two instructions early;
// simsched: it needed a grouping marker into that store, which br.v's argument keeps and b.v's loses)
int Font3D::Draw(Device *dev, int x, int y, const char *text)
{
    if (not_ready || !dev || !text) return 0;
    int len = strlen(text);
    int cx = x;
    int cy = y;
    dev->SetMaterial(&material);
    for (int i = 0; i < len; i++) {
        unsigned char c = text[i];
        if (c == ' ')
            cx += space;
        else if (c == '\n') {
            cx = x;
            cy += line_height;
        } else if (c == '#') {
            Draw(dev, cx, y, "u");
            if (small_hash) {
                Draw(dev, cx + 1, y - 9, ".");
                Draw(dev, cx + 5, y - 9, ".");
            } else {
                Draw(dev, cx + 2, y - 12, ".");
                Draw(dev, cx + 8, y - 12, ".");
            }
            cx += spacing + glyph['u'].width;
        } else {
            int w = glyph[c].width;
            if (!w) continue;
            Vec2 tl((float)cx, (float)cy);
            Vec2 br((float)(cx + w), (float)(cy + line_height));
            SpriteQuad *q = quad;
            q->v[0].SetPos(tl.u, tl.v, 0);
            const Vec2 &b = br;
            q->v[1].SetPos(b.u, br.v, 0);
            q->v[0].uv[0] = glyph[c].uv[0];
            q->v[1].uv[0] = glyph[c].uv[1];
            dev->DrawSprite(q);
            cx += spacing + w;
        }
    }
    return 1;
}

// orig 0x429030: formats into a 256-byte buffer and draws it
int Font3D_Printf(Font3D *font, Device *dev, int x, int y, const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    return font->Draw(dev, x, y, buf);
}

// orig 0x429080: the width of a text in pixels: ' ' advances by space; '#' is drawn as a 'u' (and its dots). A
// character the font lacks counts as spacing here, though Draw skips it, and a line break doesn't start anew (original
// bug, kept). The pointer is set before the length is taken (VC6 scans with edi and copies it to ebx after).
int Font3D::TextWidth(const char *text)
{
    int w = 0;
    const char *p = text;
    for (int n = strlen(p); n > 0; n--, p++) {
        char c = *p;
        if (c == ' ') w += space;
        else if (c == '#') w += glyph['u'].width + spacing;
        else w += glyph[(unsigned char)c].width + spacing;
    }
    return w;
}

// orig 0x4290F0 (not called anywhere)
int Font3D::IsReady()
{
    return not_ready == 0;
}

// orig 0x429100
int Font3D::NotReady()
{
    return not_ready;
}
