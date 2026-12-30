// Matching decompilation: d3d.vd's matrix inverse file, the object at orig 0x10015A70-0x10015E21: a global object whose
// destructor guards a static (the 4 start-up stubs) and the 3DGE's 3x3 determinant and inverses. The matrix code is the
// game's own (matching/matrix3dge.cpp, orig 0x45E560-0x45E8CF): the same source, unchanged, compiles to the driver's
// copies. Visual C++ 6.0 SP4 /O2 /G6, compared with d3d.vd by tools/matching/cmpfn.py.
//
#include <math.h>
#include "matrix.h"
// Vec3's members that the original has expanded in place in this file (vec3.h)
inline void Vec3::SetCross(const Vec3 &a, const Vec3 &b) { x = a.y * b.z - b.y * a.z; y = b.x * a.z - b.z * a.x; z = b.y * a.x - a.y * b.x; }
inline Vec3 Vec3::operator-(const Vec3 &b) const { return Vec3(x - b.x, y - b.y, z - b.z); }
// The products go to locals first (as a constructor's arguments would); VC6 keeps them on the x87 stack
inline Vec3 operator*(float s, const Vec3 &v)
{
    float x = s * v.x, y = s * v.y, z = s * v.z;
    Vec3 r;
    r.x = x;
    r.y = y;
    r.z = z;
    return r;
}
#include "vecfuncs.h"
inline float Len(const Vec3 &v) { return (float)sqrt(LenSq(v)); }
// The engine's checked normalisation (also in the mesh normals and the camera): zero for a length of 0 or NaN,
// else scaled by 1/length; zero again if the new length is not positive or above 2
inline void NormalizeChecked(Vec3 &v)
{
    float l = Len(v);
    if (l == 0)
        v.Zero();
    else {
        v.Set(v * (1.0f / l));
        if (!(Len(v) > 0)) v.Zero();
        if (Len(v) > 2) v.Zero();
    }
}
// The copy into a result calls Vec3::Set for the first row in the original (VC6's inline budget, as in the mesh copy);
// written so here
inline void Matrix::operator=(const Matrix &a)
{
    x.Set(a.x);
    xw = a.xw;
    y = a.y;
    yw = a.yw;
    z = a.z;
    zw = a.zw;
    t = a.t;
    tw = a.tw;
}
// An object nothing refers to: its destructor initialises a static local whose initialiser leaves no code (only the
// guard bit at 0x10042A80 is set; written as a self-initialisation, the original's is unknown). The static sits in a
// file-local inline helper: a static local of an inline member function is a common symbol, which LINK places after
// every object's .bss (ours was last, one byte past the original's .data), while a file-local function's guard is this
// object's own .bss, laid out by hash bucket (analysis/link6_layout.md, "The guard at 0x10042A80"). The static itself
// keeps its 4 bytes there although nothing refers to it (no symbol; bucket 536, at 0x10042674).
static inline void InitStatic() { static int e = e; }
struct Guard10015A70 {
    Guard10015A70() {}
    ~Guard10015A70() { InitStatic(); }
};
Guard10015A70 g_guard_10015A70;         // initialiser orig 0x10015A70
// The rest of the original's 0x40C bytes between this object (0x10042670) and the guard (0x10042A80): nothing refers
// to them (bucket 842, after e's 536 and before the guard's 1010; the object is 452). The 0x19C bytes after the guard,
// up to the commons, are a dropped engine member's (vddropped2.cpp), whose dropped code also stands in for the
// relocations here.
int g_unused_10042678[0x102];

// orig 0x10015AC0: the determinant of the 3x3 part
float Matrix::Det3() const
{
    return z.x * x.y * y.z + x.z * y.x * z.y + z.z * x.x * y.y - z.x * x.z * y.y - z.z * x.y * y.x - x.x * z.y * y.z;
}

// orig 0x10015B00: the 3x3 part inverted in place (1/det kept unrounded)
void Matrix::Invert3()
{
    float inv = 1.0f / Det3();
    Matrix a;
    a.x.x = (y.y * z.z - y.z * z.y) * inv;
    a.y.x = (z.x * y.z - y.x * z.z) * inv;
    a.z.x = (y.x * z.y - z.x * y.y) * inv;
    a.x.y = (x.z * z.y - x.y * z.z) * inv;
    a.y.y = (z.z * x.x - z.x * x.z) * inv;
    a.z.y = (z.x * x.y - x.x * z.y) * inv;
    a.x.z = (x.y * y.z - y.y * x.z) * inv;
    a.y.z = (y.x * x.z - y.z * x.x) * inv;
    a.z.z = (y.y * x.x - y.x * x.y) * inv;
    x = a.x;
    y = a.y;
    z = a.z;
}

// orig 0x10015C00: this = a with its 3x3 part inverted (the determinant written out: its third and last terms' products
// are shared with the first cofactor)
void Matrix::SetInverse3(const Matrix &a)
{
    float inv = 1.0f / (a.z.x * a.x.y * a.y.z + a.x.z * a.y.x * a.z.y + a.z.z * a.y.y * a.x.x
                        - a.z.x * a.x.z * a.y.y - a.z.z * a.x.y * a.y.x - a.z.y * a.y.z * a.x.x);
    x.x = (a.z.z * a.y.y - a.z.y * a.y.z) * inv;
    y.x = (a.z.x * a.y.z - a.z.z * a.y.x) * inv;
    z.x = (a.y.x * a.z.y - a.z.x * a.y.y) * inv;
    x.y = (a.x.z * a.z.y - a.z.z * a.x.y) * inv;
    y.y = (a.z.z * a.x.x - a.z.x * a.x.z) * inv;
    z.y = (a.z.x * a.x.y - a.x.x * a.z.y) * inv;
    x.z = (a.x.y * a.y.z - a.x.z * a.y.y) * inv;
    y.z = (a.x.z * a.y.x - a.x.x * a.y.z) * inv;
    z.z = (a.x.x * a.y.y - a.x.y * a.y.x) * inv;
    t = a.t;
    xw = a.xw;
    yw = a.yw;
    zw = a.zw;
    tw = a.tw;
}

// orig 0x10015D30: a with its 3x3 part inverted. STAND-IN: the original returns the Matrix by value, as in the game
// (matrix3dge.cpp); here the hidden pointer to the result is written out, because that gives the original's copy.
Matrix *InverseOf(Matrix *out, const Matrix *a)
{
    Matrix r = *a;
    r.Invert3();
    *out = r;
    return out;
}
