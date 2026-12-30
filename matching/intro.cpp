// Matching decompilation: the vector module and the intro's effects, one object as in the original (orig
// 0x409490-0x40BA3F: Vec3, Matrix and the game's random numbers, then the intro's random numbers, glow lines, flashes,
// comets and pixel converters, and ShowIntro; its .data has the vector module's seed (0x47B4E8) between the intro's
// globals). Built with /Ox /Oa /GX (Visual C++ 6.0 SP4; compared with ar.bin by tools/matching/cmpfn.py):
// - the vector part needs /GX (its by-value results have destructors); the intro's code has no EH frames, so its view
//   of the Image constructors and Display::GetFormat is non-throwing (a new-expression of a class whose constructor,
//   or an argument evaluated after the allocation, may throw gets an EH frame under /GX);
// - no /Ob2 (it would inline the intro's own small functions): SetScale copies through an inline row-wise Assign
//   (the out-of-line operator= at 0x409700 is the same loop);
// - ShowIntro's three identical messages are separate literals (no /Gf; /O2 pools them).
//
// The vector module (orig 0x409490-0x409A99): Set(const Vec3 &), GVertex's constructor and destructor and the folded
// empty ones (0x409390-0x40948F) are the car object's (car.cpp). The same Vec3 as in the world object: destructor,
// hand-written copy constructor and operator= (operator*=(const Matrix &) needs the hand-written operator= to keep x
// on the FPU stack until the end). SRand, which nothing calls, is kept as in the original.
#include <windows.h>
#include <string.h>
#include <math.h>
#include <iostream.h>
#include "vec3.h"
#include "vec2.h"
#include "color.h"
#include "gvertex.h"
#include "feinput.h"

// ALIBI's image (0x2C bytes; only what is used here)
struct Image {
    char pad04[0x0C - 0x04];
    int width;              // +0x0C
    int height;             // +0x10
    int pixel_count;        // +0x14
    char pad18[0x24 - 0x18];
    unsigned char *pixels;  // +0x24
    unsigned char *palette; // +0x28
    Image(const char *name) throw();                        // orig 0x4294B0
    Image(int width, int height, int format) throw();       // orig 0x429400
    virtual ~Image();
    virtual void Slot1();
    virtual void Resize(int w, int h);
    int IsOk();                                             // orig 0x42BCD0
    void Convert(int format);                               // orig 0x429A70
};
// ALIBI's DirectDraw display
struct Display {
    virtual ~Display();
    virtual void S04(); virtual void S08(); virtual void S0C(); virtual void S10(); virtual void S14();
    virtual void S18(); virtual void S1C();
    virtual void Present(Image *img);                       // +0x20
    int GetWidth();                                         // orig 0x42D710
    int GetHeight();                                        // orig 0x42D720
    int GetFormat() throw();                                // orig 0x42D730
};
#include "pixels.h"

int g_glow_a = 7;                // 0x47B4CC (7): added at a line's points
int g_glow_b = 3;                // 0x47B4D0 (3): added around them

// Zero-initialised: VC6 lays these out in definition order after the file's uninitialised data (the original's .bss
// 0x489A88-0x49CDAB; the gap at 0x49CDA4 is a variable nothing refers to)
unsigned char g_intro_mask[76800] = {0};  // 0x489A88
Image *g_intro_refl = 0;         // 0x49C688: refl.jpg in grey; loaded and never used
Image *g_intro_glow = 0;         // 0x49C68C: the 8-bit image the effects draw on
int g_intro_cy = 0;              // 0x49C690
int g_intro_cx = 0;              // 0x49C694
Image *g_intro_flare = 0;        // 0x49C698: the logo flash's image
int g_spark_y[64] = {0};         // 0x49C69C
int g_spark_x[64] = {0};         // 0x49C79C
Image *g_intro_logo = 0;         // 0x49C89C: the grey logo
float g_flash_angles[256] = {0}; // 0x49C8A0
float g_intro_clock = 0;         // 0x49CCA0: frames, 300 to 542
float g_burst_angles[64] = {0};  // 0x49CCA4
int g_unused_49CDA4 = 0;         // 0x49CDA4 nothing refers to it
int g_fx_frame = 0;              // 0x49CDA8: counts IntroFlash's frames

float g_comet_vx = -0.5f;             // 0x47B4D4: the comet's starting velocity
float g_comet_vy = 0.5f;             // 0x47B4D8
float g_comet_speed = 1.0f;          // 0x47B4DC: the step factor on the velocity
float g_comet_accel1 = 0.01f;         // 0x47B4E0: steering towards the first target
float g_comet_accel2 = 0.015f;         // 0x47B4E4: towards the second

// ---- the vector module (orig 0x409490)

struct Matrix;

// Vec3's members that the original has expanded in place in this file (vec3.h)
inline Vec3::Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
#include "vecfuncs.h"

struct Matrix {
    float m[4][4];      // rows 0-2: right, up, forward; row 3: translation
    Matrix() {}
    // ScaleMatrix's form (its only user; see there). c2's scheduler links a store through one pointer to a later one
    // through another pointer at the same displacement (for a row pointer m[i] also at its row offset plus the
    // displacement): each 3x3 store needs such a later partner (a greater height than the result flag's), and the
    // fourth column and row none, so they issue after the flag in list order, as the original. The pointers are a
    // stand-in for whatever the original wrote.
    Matrix(float a00, float a01, float a02, float a03, float a10, float a11, float a12, float a13,
           float a20, float a21, float a22, float a23, float a30, float a31, float a32, float a33)
    {
        float *c1 = &m[0][1]; float *c3 = &m[0][3]; float *r1 = m[1]; float *r2 = m[2]; float *r3 = m[3];
        m[0][0] = a00;
        m[0][1] = a01;
        m[0][2] = a02;
        r1[0] = a10;
        r1[1] = a11;
        r1[2] = a12;
        r2[0] = a20;
        c1[8] = a21;
        r2[2] = a22;
        m[0][3] = a03;
        c3[4] = a13;
        c3[8] = a23;
        m[3][0] = a30;
        r3[1] = a31;
        r3[2] = a32;
        m[3][3] = a33;
    }
    // Hand-written (the compiler's own copy is rep movsd), row by row through float pointers like operator=.
    // With m[i][j] = a.m[i][j] the products in operator* come out with their operands swapped; with one pointer
    // pair for all sixteen elements the FPU copy of element 0 is scheduled seven moves later than in the original.
    Matrix(const Matrix &a)
    {
        { const float *s = a.m[0]; float *d = m[0]; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3]; }
        { const float *s = a.m[1]; float *d = m[1]; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3]; }
        { const float *s = a.m[2]; float *d = m[2]; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3]; }
        { const float *s = a.m[3]; float *d = m[3]; d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3]; }
    }
    ~Matrix() {}
    void operator=(const Matrix &a);
    Matrix operator*(const Matrix &b) const;
    void SetScale(float sx, float sy, float sz);
    // The row-by-row copy inline (SetScale's; operator= is the out-of-line one, 0x409700)
    void Assign(const Matrix &a)
    {
        for (int i = 0; i < 4; i++) {
            m[i][0] = a.m[i][0];
            m[i][1] = a.m[i][1];
            m[i][2] = a.m[i][2];
            m[i][3] = a.m[i][3];
        }
    }
};
Matrix TranslationMatrix(const Vec3 &t);
Matrix TranslationMatrix(float tx, float ty, float tz);
Matrix IdentityMatrix();

// 0x409390, Set(const Vec3 &), is defined in car.cpp: its copy sits in the car object's inline tail.

// 0x4093D0 and 0x409420, GVertex's destructor and constructor, are car.cpp's inline copies (the car object's tail).

// orig 0x409490. The original calls it as Set and as the three-float constructor. The two would be the same code and the
// linker could have merged them; that is an assumption: no file here defines the constructor, and objalias.py leads its
// calls to Set
Vec3 &Vec3::Set(float ax, float ay, float az) { x = ax; y = ay; z = az; return *this; }

// orig 0x4094B0
Vec3 &Vec3::Copy(const Vec3 &v) { x = v.x; y = v.y; z = v.z; return *this; }

// orig 0x4094D0
Vec3 Vec3::operator-() const { return Vec3(-x, -y, -z); }

// orig 0x409500
void Vec3::operator+=(const Vec3 &b) { *this = *this + b; }

// orig 0x409530
void Vec3::operator-=(const Vec3 &b) { *this = *this - b; }

// orig 0x409560
void Vec3::operator*=(float s) { *this = *this * s; }

// orig 0x409590: this as a point (row vector, translation added) times a
void Vec3::operator*=(const Matrix &a)
{
    *this = Vec3(x * a.m[0][0] + y * a.m[1][0] + z * a.m[2][0] + a.m[3][0],
                 x * a.m[0][1] + y * a.m[1][1] + z * a.m[2][1] + a.m[3][1],
                 x * a.m[0][2] + y * a.m[1][2] + z * a.m[2][2] + a.m[3][2]);
}

// orig 0x409600. Each component is its first product, then minus the second, in two statements. With
// `x = a.y * b.z - a.z * b.y` the products that use a.z load their operands in the other order. VC6 ranks equally
// used operands by where they first appear; unused reads, operand order and parameter names change nothing, but
// splitting x's statement does (y and z can be either way).
void Vec3::SetCross(const Vec3 &a, const Vec3 &b)
{
    x = a.y * b.z; x -= a.z * b.y;
    y = a.z * b.x; y -= a.x * b.z;
    z = a.x * b.y; z -= a.y * b.x;
}

// orig 0x409640 (cdecl), the same form in locals: with one expression per component the products that use a.z
// load a.z first.
Vec3 Cross(const Vec3 &a, const Vec3 &b)
{
    float x = a.y * b.z; x -= a.z * b.y;
    float y = a.z * b.x; y -= a.x * b.z;
    float z = a.x * b.y; z -= a.y * b.x;
    return Vec3(x, y, z);
}

// orig 0x409690 (cdecl): v / |v|, or (0, 0, 0) when |v| is 0 or NaN
Vec3 Normalized(const Vec3 &v)
{
    float len = (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len == 0) return Vec3(0, 0, 0);
    float s = 1.0f / len;
    return Vec3(v.x * s, v.y * s, v.z * s);
}

// orig 0x409700. Row by row: the double loop over elements compiles to rep movsd.
void Matrix::operator=(const Matrix &a)
{
    for (int i = 0; i < 4; i++) {
        m[i][0] = a.m[i][0];
        m[i][1] = a.m[i][1];
        m[i][2] = a.m[i][2];
        m[i][3] = a.m[i][3];
    }
}

// orig 0x409740
Matrix Matrix::operator*(const Matrix &b) const
{
    Matrix r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += m[i][k] * b.m[k][j];
            r.m[i][j] = s;
        }
    return r;
}

// orig 0x409830
void Matrix::SetScale(float sx, float sy, float sz) { Assign(ScaleMatrix(sx, sy, sz)); }

// orig 0x409890 (cdecl). By the constructor's row/column pointers (see Matrix's 16-float constructor): all through
// m[i][j], the 3x3 stores tie with the result flag, which is listed first. sx written (sx * 1.0f).
Matrix ScaleMatrix(float sx, float sy, float sz)
{
    return Matrix((sx * 1.0f), 0, 0, 0,
                  0, sy, 0, 0,
                  0, 0, sz, 0,
                  0, 0, 0, 1);
}

// orig 0x4098E0 (cdecl)
Matrix TranslationMatrix(const Vec3 &t) { return TranslationMatrix(t.x, t.y, t.z); }

// orig 0x409910 (cdecl)
Matrix TranslationMatrix(float tx, float ty, float tz)
{
    Matrix r = IdentityMatrix();
    r.m[3][0] = tx;
    r.m[3][1] = ty;
    r.m[3][2] = tz;
    return r;
}

// orig 0x4099A0 (cdecl)
Matrix IdentityMatrix() { return ScaleMatrix(1, 1, 1); }

// orig 0x4099D0: this as a point times a
Vec3 Vec3::operator*(const Matrix &a) const
{
    return Vec3(x * a.m[0][0] + y * a.m[1][0] + z * a.m[2][0] + a.m[3][0],
                x * a.m[0][1] + y * a.m[1][1] + z * a.m[2][1] + a.m[3][1],
                x * a.m[0][2] + y * a.m[1][2] + z * a.m[2][2] + a.m[3][2]);
}

// orig 0x409A40
void Vec3::Assign(float ax, float ay, float az) { x = ax; y = ay; z = az; }

// The game's own random numbers (the CRT's rand() algorithm with its own seed, orig 0x47B4E8).
static long seed = 1;

// orig 0x409A60
void SRand(unsigned s) { seed = s; }

// orig 0x409A70
int Rand() { return ((seed = seed * 214013 + 2531011) >> 16) & 0x7fff; }

// ---- the intro (orig 0x409AA0)
float g_intro_seed = 59.528442f;          // 0x47B4EC (59.528442 at start)
int Rand();                         // orig 0x409A70 (intro.cpp)
void GlowLineFade(int x0, int y0, int x1, int y1, Image *img, int over_mask);   // orig 0x409AD0

// adds v to the pixel at p, saturating at 255 (v is read at each use)
#define SAT_ADD(p, v) \
    if (*(p) < 255 - (v)) *(p) += (v); \
    else *(p) = 255

// orig 0x409AA0: the intro's random numbers, a chaotic sequence in [0, 11.7317). Returned straight, the fmod is
// a tail jump; through a local it is a call (the original).
float IntroRand()
{
    g_intro_seed = (float)fmod(g_intro_seed, 100.0) * 1.7313767671585083f;
    float r = (float)fmod(g_intro_seed, 11.7317f);
    return r;
}

// orig 0x409AD0: a glow line that fades (over_mask: drawn over the masked pixels too, but never from a masked start):
// the glow amounts drop by one every len/a + 1 and len/b + 1 points (a and b as they are at the start). As GlowLine:
// the neighbours indexed through (y +- k) * 320, while loops, err shared, the absolute values in place; each counter
// declared next to its limit and reset before its amount drops.
void GlowLineFade(int x0, int y0, int x1, int y1, Image *img, int over_mask)
{
    if (x0 < 1 || x0 >= 319 || y0 < 1 || y0 >= 239) return;
    if (g_intro_mask[y0 * 320 + x0] > 15) return;
    int dx = x1 - x0;
    int dy = y1 - y0;
    int a = g_glow_a;
    int b = g_glow_b;
    int na = (int)(sqrt(dy * dy + dx * dx) / a);
    int ca = 0;
    int nb = (int)(sqrt(dy * dy + dx * dx) / b);
    int cb = 0;
    int ax = dx;
    if (ax < 0) ax = -ax;
    ax <<= 1;
    int ay = dy;
    if (ay < 0) ay = -ay;
    ay <<= 1;
    int sx = dx < 0 ? -1 : 1;
    int sy = dy < 0 ? -1 : 1;
    int x = x0;
    int y = y0;
    int err;
    if (ax > ay) {
        err = ay - (ax >> 1);
        while (x != x1) {
            if (x < 2 || x >= 318 || y < 2 || y >= 238) return;
            if (over_mask || g_intro_mask[y * 320 + x] < 16) {
                SAT_ADD(&img->pixels[y * 320 + x], a);
                SAT_ADD(&img->pixels[y * 320 + x + 1], b);
                SAT_ADD(&img->pixels[y * 320 + x + 2], b);
                SAT_ADD(&img->pixels[(y + 1) * 320 + x], b);
                SAT_ADD(&img->pixels[(y + 2) * 320 + x], b);
                SAT_ADD(&img->pixels[y * 320 + x - 1], b);
                SAT_ADD(&img->pixels[y * 320 + x - 2], b);
                SAT_ADD(&img->pixels[(y - 1) * 320 + x], b);
                SAT_ADD(&img->pixels[(y - 2) * 320 + x], b);
            }
            if (err >= 0) {
                y += sy;
                err -= ax;
            }
            x += sx;
            err += ay;
            ca++;
            cb++;
            if (ca > na) {
                ca = 0;
                a--;
                if (a <= 0) return;
            }
            if (cb > nb) {
                cb = 0;
                b--;
                if (b <= 0) return;
            }
        }
    } else {
        err = ax - (ay >> 1);
        while (y != y1) {
            if (x < 2 || x >= 318 || y < 2 || y >= 238) return;
            if (over_mask || g_intro_mask[y * 320 + x] < 16) {
                SAT_ADD(&img->pixels[y * 320 + x], a);
                SAT_ADD(&img->pixels[y * 320 + x + 1], b);
                SAT_ADD(&img->pixels[y * 320 + x + 2], b);
                SAT_ADD(&img->pixels[(y + 1) * 320 + x], b);
                SAT_ADD(&img->pixels[(y + 2) * 320 + x], b);
                SAT_ADD(&img->pixels[y * 320 + x - 1], b);
                SAT_ADD(&img->pixels[y * 320 + x - 2], b);
                SAT_ADD(&img->pixels[(y - 1) * 320 + x], b);
                SAT_ADD(&img->pixels[(y - 2) * 320 + x], b);
            }
            if (err >= 0) {
                x += sx;
                err -= ay;
            }
            y += sy;
            err += ax;
            ca++;
            cb++;
            if (ca > na) {
                ca = 0;
                a--;
                if (a <= 0) return;
            }
            if (cb > nb) {
                cb = 0;
                b--;
                if (b <= 0) return;
            }
        }
    }
}

// orig 0x40A0C0: a line of glow points where the intro's mask is clear (stops at the screen's border margin) Every
// neighbour is indexed as img->pixels[(y +- k) * 320 + x], so that VC6 strength-reduces y * 320 itself and forms the
// +320, +640 and -640 rows from one row + 640 base. The loops are whiles (a do-while behind an x0 == x1 test gets its
// first bounds test rotated into the back edge), err is shared by both branches, and the absolute values are taken in
// place (ax = dx; if (ax < 0) ax = -ax; ax <<= 1;), which puts ax and ay in the original's registers.
void GlowLine(int x0, int y0, int x1, int y1, Image *img)
{
    int dx = x1 - x0;
    int dy = y1 - y0;
    int ax = dx;
    if (ax < 0) ax = -ax;
    ax <<= 1;
    int ay = dy;
    if (ay < 0) ay = -ay;
    ay <<= 1;
    int sx = dx < 0 ? -1 : 1;
    int sy = dy < 0 ? -1 : 1;
    int x = x0;
    int y = y0;
    int err;
    if (ax > ay) {
        err = ay - (ax >> 1);
        while (x != x1) {
            if (x < 2 || x >= 318 || y < 2 || y >= 238) return;
            if (g_intro_mask[y * 320 + x] < 16) {
                SAT_ADD(&img->pixels[y * 320 + x], g_glow_a);
                SAT_ADD(&img->pixels[y * 320 + x + 1], g_glow_b);
                SAT_ADD(&img->pixels[y * 320 + x + 2], g_glow_b);
                SAT_ADD(&img->pixels[(y + 1) * 320 + x], g_glow_b);
                SAT_ADD(&img->pixels[(y + 2) * 320 + x], g_glow_b);
                SAT_ADD(&img->pixels[y * 320 + x - 1], g_glow_b);
                SAT_ADD(&img->pixels[y * 320 + x - 2], g_glow_b);
                SAT_ADD(&img->pixels[(y - 1) * 320 + x], g_glow_b);
                SAT_ADD(&img->pixels[(y - 2) * 320 + x], g_glow_b);
            }
            if (err >= 0) {
                y += sy;
                err -= ax;
            }
            x += sx;
            err += ay;
        }
    } else {
        err = ax - (ay >> 1);
        while (y != y1) {
            if (x < 2 || x >= 318 || y < 2 || y >= 238) return;
            if (g_intro_mask[y * 320 + x] < 16) {
                SAT_ADD(&img->pixels[y * 320 + x], g_glow_a);
                SAT_ADD(&img->pixels[y * 320 + x + 1], g_glow_b);
                SAT_ADD(&img->pixels[y * 320 + x + 2], g_glow_b);
                SAT_ADD(&img->pixels[(y + 1) * 320 + x], g_glow_b);
                SAT_ADD(&img->pixels[(y + 2) * 320 + x], g_glow_b);
                SAT_ADD(&img->pixels[y * 320 + x - 1], g_glow_b);
                SAT_ADD(&img->pixels[y * 320 + x - 2], g_glow_b);
                SAT_ADD(&img->pixels[(y - 1) * 320 + x], g_glow_b);
                SAT_ADD(&img->pixels[(y - 2) * 320 + x], g_glow_b);
            }
            if (err >= 0) {
                x += sx;
                err -= ay;
            }
            y += sy;
            err += ax;
        }
    }
}

// orig 0x40A580: darkens a 320x240 8-bit image to 7/8
void IntroDarken(Image *img)
{
    for (int i = 0; i < 320 * 240; i++) img->pixels[i] = img->pixels[i] * 7 >> 3;
}

// orig 0x40A5B0: the logo flash at (cx, cy): the flare image minus the intro's mask max-blended in (while the centre is
// inside 2..318 x 2..238; the flare's own edges are not clipped, so near the left and right edge a part appears on the
// other side), 256 rays (a glow line out to fmod(i * 3.17, 5) + 14, a fading one from there to fmod(i, 200) + 350,
// every fourth over the mask too), each turning a little, and 64 sparkles re-rolled in a frame-dependent pattern, drawn
// as two small crosses away from the centre. The difference written in the comparison and again in the body (a local
// before it reorders the pixel loop), x0 computed before h is read, the flare's width read where used. The ray
// coordinates' products in parentheses: VC6 keeps a grouping marker (an instruction-list entry with no code) for each
// parenthesised x87 product, and its scheduler reorders only within regions of at most 81 entries; the six markers end
// the ray loop's region right after the angle update, so the pointer and counter steps stay after it as in the original
// (without them the whole loop body is one region and VC6 moves the steps into the update)
void IntroFlash(int cx, int cy, Image *img)
{
    int x0 = cx - g_intro_flare->width / 2;
    int h = g_intro_flare->height;
    int y0 = cy - h / 2;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < g_intro_flare->width; x++)
            if (cx > 1 && cx < 319 && cy > 1 && cy < 239) {
                if (img->pixels[(y + y0) * 320 + x + x0] < g_intro_flare->pixels[y * g_intro_flare->width + x] - g_intro_mask[(y + y0) * 320 + x + x0]) {
                    int v = g_intro_flare->pixels[y * g_intro_flare->width + x] - g_intro_mask[(y + y0) * 320 + x + x0];
                    if (v < 0) v = 0;
                    img->pixels[(y + y0) * 320 + x + x0] = v;
                }
            }
    for (int i = 0; i < 256; i++) {
        GlowLine(cx, cy, (int)((sin(g_flash_angles[i]) * (fmod(i * 3.17f, 5.0) + 14.0)) + cx),
                 (int)((cos(g_flash_angles[i]) * (fmod(i * 3.17f, 5.0) + 14.0)) + cy), img);
        GlowLineFade((int)((sin(g_flash_angles[i]) * (fmod(i * 3.17f, 5.0) + 14.0)) + cx),
                     (int)((cos(g_flash_angles[i]) * (fmod(i * 3.17f, 5.0) + 14.0)) + cy),
                     (int)((sin(g_flash_angles[i]) * (fmod(i, 200.0) + 350.0)) + cx),
                     (int)((cos(g_flash_angles[i]) * (fmod(i, 200.0) + 350.0)) + cy), img, (i & 3) == 3);
        g_flash_angles[i] += ((i & 127) * 0.05 + 1.0) * 0.0015;
    }
    for (int j = 0; j < 32; j++)
        if (!((g_fx_frame ^ j) & 3)) {
            g_spark_x[j] = (Rand() & 31) + (Rand() & 31) + (Rand() & 15) + cx + (Rand() & 15) - 48;
            g_spark_y[j] = (Rand() & 31) + (Rand() & 31) + (Rand() & 15) + cy + (Rand() & 15) - 48;
        }
    for (int k = 32; k < 64; k++)
        if (!((g_fx_frame ^ k) & 1)) {
            g_spark_x[k] = (Rand() & 31) + (Rand() & 31) + (Rand() & 15) + cx + (Rand() & 15) - 48;
            g_spark_y[k] = (Rand() & 31) + (Rand() & 31) + (Rand() & 15) + cy + (Rand() & 15) - 48;
        }
    for (int m = 0; m < 64; m++) {
        int x = g_spark_x[m], y = g_spark_y[m];
        if (x < cx - 14 || x > cx + 14 || y < cy - 14 || y > cy + 14) {
            GlowLineFade(x - 3, y - 3, x + 4, y + 4, img, 0);
            GlowLineFade(x + 3, y - 3, x - 4, y + 4, img, 0);
            GlowLineFade(x - 1, y - 1, x + 2, y + 2, img, 0);
            GlowLineFade(x + 1, y - 1, x - 2, y + 2, img, 0);
        }
    }
    g_fx_frame++;
}

// orig 0x40A9B0: 64 rays around (cx, cy): a glow line out to fmod(i, 15) + 3, a fading one from there to
// fmod(i, 30) + 18; then each ray turns a little. The repeated terms are written out: VC6 shares them as unaligned
// temporaries, while named double locals make it align the frame to 8 bytes.
void IntroBurst(int cx, int cy, Image *img)
{
    for (int i = 0; i < 64; i++) {
        GlowLine(cx, cy, (int)(sin(g_burst_angles[i]) * (fmod(i, 15.0) + 3.0) + cx),
                 (int)(cos(g_burst_angles[i]) * (fmod(i, 15.0) + 3.0) + cy), img);
        GlowLineFade((int)(sin(g_burst_angles[i]) * (fmod(i, 15.0) + 3.0) + cx),
                     (int)(cos(g_burst_angles[i]) * (fmod(i, 15.0) + 3.0) + cy),
                     (int)(sin(g_burst_angles[i]) * (fmod(i, 30.0) + 18.0) + cx),
                     (int)(cos(g_burst_angles[i]) * (fmod(i, 30.0) + 18.0) + cy), img, 1);
        g_burst_angles[i] += ((i & 127) * 0.05 + 1.0) * 0.0025;
    }
}

// orig 0x40AAE0: a comet from (160, -10) homing on (x1, y1) for up to 201 steps, then on (x0, y0) up to step 800,
// sparkling along its path. The step is written out in both loops (a macro here); the random offsets are two casts
// added as floats (their int temporaries in img's argument slot), the second loop a do-while (no entry test), the
// position assigned before the velocity. Only the first bound of each arrival test is hoisted (the rest is
// conditional), so the test is the && chain of the loop's top.
#define COMET_STEP(tx, ty, accel) \
    { \
        px += g_comet_speed * vx; \
        py += g_comet_speed * vy; \
        if (px < tx) { \
            vx += accel; \
            if (vx > 0.5) vx = 0.5f; \
        } else if (px > tx) { \
            vx -= accel; \
            if (vx < -0.5) vx = -0.5f; \
        } \
        if (py < ty) { \
            vy += accel; \
            if (vy > 0.5) vy = 0.5f; \
        } else if (py > ty) { \
            vy -= accel; \
            if (vy < -0.5) vy = -0.5f; \
        } \
        int x = (int)((float)(Rand() & 7) + (float)(Rand() & 7) + px - 8.0f); \
        int y = (int)((float)(Rand() & 7) + (float)(Rand() & 7) + py - 8.0f); \
        if (y < 100 || g_intro_mask[y * 320 + x] < 16) { \
            if (!(Rand() & 31)) { \
                GlowLineFade(x - 3, y - 3, x + 4, y + 4, img, 0); \
                GlowLineFade(x + 3, y - 3, x - 4, y + 4, img, 0); \
                GlowLineFade(x - 1, y - 1, x + 2, y + 2, img, 0); \
                GlowLineFade(x + 1, y - 1, x - 2, y + 2, img, 0); \
                GlowLineFade(x - 3, y - 3, x + 4, y + 4, img, 0); \
                GlowLineFade(x + 3, y - 3, x - 4, y + 4, img, 0); \
                GlowLineFade(x - 1, y - 1, x + 2, y + 2, img, 0); \
                GlowLineFade(x + 1, y - 1, x - 2, y + 2, img, 0); \
            } else if (x >= 1 && x < 319 && y >= 1 && y < 239) { \
                SAT_ADD(img->pixels + y * 320 + x, 13); \
                SAT_ADD(img->pixels + y * 320 + x + 1, 7); \
                SAT_ADD(img->pixels + (y + 1) * 320 + x, 7); \
                SAT_ADD(img->pixels + y * 320 + x - 1, 7); \
                SAT_ADD(img->pixels + (y - 1) * 320 + x, 7); \
            } \
        } \
    }
void IntroComet(int x0, int y0, int x1, int y1, Image *img)
{
    float px = 160.0f, py = -10.0f;
    float vx = g_comet_vx, vy = g_comet_vy;
    int n;
    for (n = 0; n <= 200; n++) {
        if (px >= x1 - 9 && px <= x1 + 9 && py >= y1 - 9 && py <= y1 + 9) break;
        COMET_STEP(x1, y1, g_comet_accel1)
    }
    do {
        if (px >= x0 - 10 && px <= x0 + 10 && py >= y0 - 10 && py <= y0 + 10) break;
        COMET_STEP(x0, y0, g_comet_accel2)
    } while (++n <= 800);
}

// orig 0x40B290: converts img to 24-bit in place; returns a new 8-bit image of its channel averages
Image *IntroGreyCopy(Image *img)
{
    img->Convert(0x18);
    Image *g = new Image(img->width, img->height, 8);
    int n = img->height * img->width;
    for (int i = 0; i < n; i++) g->pixels[i] = (img->pixels[i * 3 + 2] + img->pixels[i * 3 + 1] + img->pixels[i * 3]) / 3;
    return g;
}

// orig 0x40B320 (not called anywhere): a 320x240 picture of 8-bit pixels doubled to 640x480: each pixel twice in the
// row, and every row after the first followed by a skipped one
void Double8To16(unsigned short *dst, const unsigned char *src)
{
    int i;
    for (i = 0; i < 320; i++) {
        unsigned char c = *src++;
        *dst++ = c << 8 | c;
    }
    for (int r = 0; r < 239; r++) {
        for (i = 0; i < 320; i++) {
            unsigned char c = *src++;
            *dst++ = c << 8 | c;
        }
        dst += 320;
    }
}

// orig 0x40B380: the same for 16-bit pixels (each written twice as one 32-bit value); n, the number of pixels, isn't
// read
void Double16To32(unsigned int *dst, const unsigned short *src, int n)
{
    int i;
    for (i = 0; i < 320; i++) {
        unsigned short c = *src++;
        *dst++ = c << 16 | c;
    }
    for (int r = 0; r < 239; r++) {
        for (i = 0; i < 320; i++) {
            unsigned short c = *src++;
            *dst++ = c << 16 | c;
        }
        dst += 320;
    }
}

// The front end's message pump (mainmenu.cpp's): up to five messages per round while any are waiting; 0 on WM_QUIT
inline int PumpMessages(MSG *m)
{
    while (1) {
        if (!PeekMessage(m, 0, 0, 0, PM_NOREMOVE)) return 1;
        int n = 0;
        while (PeekMessage(m, 0, 0, 0, PM_NOREMOVE)) {
            if (n++ >= 5) break;
            if (!GetMessage(m, 0, 0, 0)) {
                n = -1;
                break;
            }
            TranslateMessage(m);
            DispatchMessage(m);
        }
        if (n == -1) return 0;
    }
}
void Double16To32(unsigned int *dst, const unsigned short *src, int n);

// orig 0x40B3E0: the "linefl" intro (shown when the launcher first starts ar.bin; after a race it passes /nologo). 0
// after Esc or when logo.jpg failed, otherwise 1. Original bugs, kept: WM_QUIT ends it with 1 too, so the quit is lost
// and the menu follows; the other pictures' failures are not noticed (IntroGreyCopy returns an image all the same).
// What it took: the four failure reports share one cout sequence (separate literals, see the top); the second palette
// ramp's double constants are VC6's folding of i * (2.0 - c) + 128 * c; the first ramp through g_intro_glow->palette
// (through pal the loop pointer starts at +2); the burst offsets through a float copy of the clock (one load for both,
// kept on the FPU stack across _ftol); the sine rounded through float. The logo rows are copied by a plain byte loop,
// which VC6 turns into the rep movs itself.
int ShowIntro(Image *back, Display *display, Input *input)
{
    Image *work = new Image(320, 240, display->GetFormat());
    if (!work) return 0;
    g_intro_glow = new Image(320, 240, 8);
    if (!g_intro_glow) return 0;
    unsigned char *pal = new unsigned char[0x300];
    g_intro_glow->palette = pal;
    int i;
    for (i = 0; i < 128; i++) {
        g_intro_glow->palette[i * 3] = (unsigned char)(i * 0.6f);
        g_intro_glow->palette[i * 3 + 1] = (unsigned char)(i * 0.9f);
        g_intro_glow->palette[i * 3 + 2] = (unsigned char)(i * 1.2f);
    }
    for (i = 0; i < 128; i++) {
        pal[0x180 + i * 3] = (unsigned char)(i * (2.0 - 0.6f) + 128 * 0.6f);
        pal[0x181 + i * 3] = (unsigned char)(i * (2.0 - 0.9f) + 128 * 0.9f);
        pal[0x182 + i * 3] = (unsigned char)(i * (2.0 - 1.2f) + 128 * 1.2f);
    }
    memset(g_intro_glow->pixels, 0, 320 * 240);
    memset(g_intro_mask, 0, 320 * 240 - 1);
    Image *img = new Image("ar.dat/linefl/logo.jpg");
    if (!img->IsOk()) {
        cout << "logo was bad." << endl;
        return 0;
    }
    img->Convert(24);
    if (!img) {
        cout << "Error opening library - Halted." << endl;
        return 0;
    }
    int h = img->height;
    int w = img->width;
    if (h > g_intro_glow->height) h = g_intro_glow->height;
    if (w != g_intro_glow->width) w = g_intro_glow->width;
    img->Resize(w, h);
    g_intro_logo = IntroGreyCopy(img);
    delete img;
    int lh = g_intro_logo->height;
    int top = g_intro_glow->height / 2 - lh / 2;
    for (int r = 0; r < lh; r++)
        for (int x = 0; x < g_intro_glow->width; x++)
            g_intro_mask[(top + r) * g_intro_glow->width + x] = g_intro_logo->pixels[g_intro_logo->width * r + x];
    delete g_intro_logo;
    img = new Image("ar.dat/linefl/flare.jpg");
    img->Convert(24);
    if (!img) {
        cout << "Error opening library - Halted." << endl;
        return 0;
    }
    g_intro_flare = IntroGreyCopy(img);
    delete img;
    img = new Image("ar.dat/linefl/refl.jpg");
    img->Convert(24);
    if (!img) {
        cout << "Error opening library - Halted." << endl;
        return 0;
    }
    g_intro_refl = IntroGreyCopy(img);
    delete img;
    int j, k;
    for (j = 0; j < 256; j++) g_flash_angles[j] = IntroRand();
    for (k = 0; k < 64; k++) g_burst_angles[k] = IntroRand();
    g_intro_cx = display->GetWidth() / 2;
    g_intro_cy = display->GetHeight() / 2;
    g_intro_clock = 300.0f;
    MSG msg;
    while (1) {
        if (!PumpMessages(&msg)) break;
        if (input->keys[1]) {
            delete g_intro_glow;
            delete work;
            return 0;
        }
        // the sine rounded through float, `(double)(float)(sin(...))` (as PhysicsStep's slip; without the
        // parentheses no change): the stack release after IntroBurst is then scheduled after the clock add
        g_intro_cx = (int)((double)(float)(sin(g_intro_clock * 0.015f)) * 140.0 + 152.0);
        g_intro_cy = 0x70;
        IntroDarken(g_intro_glow);
        IntroFlash(g_intro_cx, g_intro_cy, g_intro_glow);
        g_comet_vx = (float)(sin(g_intro_clock * 0.019f) * 0.5);
        g_comet_vy = (float)((cos(g_intro_clock * 0.019f) + 1.0) * 0.2f);
        g_comet_speed = (float)((sin(g_intro_clock * 0.037f) + 1.0) * 0.2f + 0.8f);
        IntroComet(g_intro_cx, g_intro_cy, (int)(sin(g_intro_clock * 0.035f) * 30.0 + 160.0),
                   (int)(cos(g_intro_clock * 0.027f) * 30.0 + 60.0), g_intro_glow);
        float t = g_intro_clock;
        int by = (int)(cos(t * 0.027f) * -10.0);
        int bx = (int)(sin(t * 0.035f) * -10.0);
        IntroBurst(g_intro_cx - bx, g_intro_cy - by, g_intro_glow);
        g_intro_clock += 1;
        if (display->GetFormat() == 15)
            Pix_8to15(work->pixels, g_intro_glow->pixels, g_intro_glow->pixel_count, g_intro_glow->palette);
        else
            Pix_8to16(work->pixels, g_intro_glow->pixels, g_intro_glow->pixel_count, g_intro_glow->palette);
        Double16To32((unsigned int *)back->pixels, (unsigned short *)work->pixels, work->pixel_count);
        memset(back->pixels, 0, 0x2800);
        if (g_intro_clock > 542.0f) break;
        display->Present(back);
    }
    delete g_intro_glow;
    delete work;
    return 1;
}
