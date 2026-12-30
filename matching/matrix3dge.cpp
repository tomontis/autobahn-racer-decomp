// Matching decompilation: the 3DGE's matrix helpers (3D engine, /O2 /G6; orig 0x45E0E0-0x45EA31: rotations from Euler
// angles and an axis, orthonormalisation, the 3x3 determinant, inverse and transpose). Visual C++ 6.0 SP4, compared
// with ar.bin by tools/matching/cmpfn.py.
//
// The transpose writes its rows back as vectors: VC6 then drops the round trip of the first row's diagonal element
// only, as in the original (element by element, it drops more).

#include <math.h>
#include "matrix.h"
// Vec3's members that the original has expanded in place in this file (vec3.h), (a.y) in redundant parentheses:
// Orthonormalize then loads a.y first, as the original
inline void Vec3::SetCross(const Vec3 &a, const Vec3 &b) { x = (a.y) * b.z - b.y * a.z; y = b.x * a.z - b.z * a.x; z = b.y * a.x - a.y * b.x; }
inline Vec3 Vec3::operator-(const Vec3 &b) const { return Vec3(x - b.x, y - b.y, z - b.z); }
// The products go to locals first, as in mesh3dge.cpp, which needs it (here plain assignments give the same code)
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
Matrix FromEuler(float ax, float ay, float az);

// orig 0x45E0E0: the rotation by Euler angles (radians; x, then y, then z)
Matrix FromEuler(float ax, float ay, float az)
{
    float sx = (float)sin(ax), cx = (float)cos(ax);
    float sy = (float)sin(ay), cy = (float)cos(ay);
    float cz = (float)cos(az), sz = (float)sin(az);
    float sysx = sy * sx;
    float sycx = sy * cx;
    Matrix r;
    r.x.x = cz * cy;
    r.x.y = sz * cy;
    r.x.z = -sy;
    r.xw = 0;
    r.y.x = sysx * cz - sz * cx;
    r.y.y = sysx * sz + cz * cx;
    r.y.z = cy * sx;
    r.yw = 0;
    r.z.x = sycx * cz + sz * sx;
    r.z.y = sycx * sz - cz * sx;
    r.z.z = cy * cx;
    r.zw = 0;
    r.t.x = r.t.y = r.t.z = 0;
    r.tw = 1;
    return r;
}

// orig 0x45E220: the rotation by -angle (radians) about the unit axis a, in the sense FromEuler and Quat::ToMatrix use.
// Tx and tz are reused for the cross terms (tx *= a.y), so the sums sz + tx and sx + tz are two plain variables, which
// VC6 evaluates left first (with a named txy, or tx * a.y written twice, it propagates the product and loads it first);
// the sine first.
Matrix FromAxisAngle(const Vec3 &a, float angle)
{
    float s = (float)sin(angle), c = (float)cos(angle);
    float t = 1 - c;
    float tx = t * a.x, tz = t * a.z;
    float sx = s * a.x, sy = s * a.y, sz = s * a.z;
    Matrix r;
    r.x.x = tx * a.x + c;
    r.x.z = tx * a.z + sy;
    tx *= a.y;
    r.x.y = tx - sz;
    r.y.x = sz + tx;
    r.z.x = tz * a.x - sy;
    r.z.z = tz * a.z + c;
    tz *= a.y;
    r.y.z = tz - sx;
    r.z.y = sx + tz;
    r.y.y = a.y * a.y * t + c;
    r.xw = 0;
    r.yw = 0;
    r.zw = 0;
    r.t.x = r.t.y = r.t.z = 0;
    r.tw = 1;
    return r;
}

// orig 0x45E350: this = FromEuler(ax, ay, az), copied row by row out of the temporary (VC6 accepts its address;
// a reference bound to it, or an assignment, compile differently)
void Matrix::SetEuler(float ax, float ay, float az)
{
    float (*d)[4] = (float (*)[4])this;
    float (*s)[4] = (float (*)[4])&FromEuler(ax, ay, az);
    for (int i = 0; i < 4; i++) {
        d[i][0] = s[i][0];
        d[i][1] = s[i][1];
        d[i][2] = s[i][2];
        d[i][3] = s[i][3];
    }
}

// orig 0x45E3B0: the rotation part re-orthonormalised (Gram-Schmidt on x and y, z = x cross y).
// The y row goes through a reference declared after the first normalisation and the cross product through an inline
// member (both needed for the registers); x through a reference in the dot product gives its terms' order (z, y, x).
void Matrix::Orthonormalize()
{
    NormalizeChecked(x);
    Vec3 &b = y;
    Vec3 &a = x;
    // the first product in redundant parentheses (VC6 counts their node)
    float d = (b.z * a.z) + b.y * a.y + b.x * a.x;
    b = b - d * x;
    NormalizeChecked(b);
    z.SetCross(x, b);
}

// orig 0x45E560: the determinant of the 3x3 part
float Matrix::Det3() const
{
    return z.x * x.y * y.z + x.z * y.x * z.y + z.z * x.x * y.y - z.x * x.z * y.y - z.z * x.y * y.x - x.x * z.y * y.z;
}

// orig 0x45E5A0: the 3x3 part inverted in place (1/det kept unrounded)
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

// orig 0x45E6A0: this = a with its 3x3 part inverted (the determinant written out: its third and last terms' products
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

// orig 0x45E7D0: a with its 3x3 part inverted. STAND-IN: the original returns the Matrix by value, as the callers
// declare it (pick.cpp, game.cpp); here the hidden pointer to the result is written out, because that gives the
// original's copy.
Matrix *InverseOf(Matrix *out, const Matrix *a)
{
    Matrix r = *a;
    r.Invert3();
    *out = r;
    return out;
}

// orig 0x45E8D0: the 3x3 part transposed in place
void Matrix::Transpose3()
{
    Matrix a;
    a.x.x = x.x; a.x.y = y.x; a.x.z = z.x;
    a.y.x = x.y; a.y.y = y.y; a.y.z = z.y;
    a.z.x = x.z; a.z.y = y.z; a.z.z = z.z;
    x = a.x;
    y = a.y;
    z = a.z;
}

// orig 0x45E940: a with its 3x3 part transposed. STAND-IN: the original returns the Matrix by value, as the callers
// declare it (pick.cpp, game.cpp); here the hidden pointer to the result is written out, because that gives the
// original's copy.
Matrix *TransposeOf(Matrix *out, const Matrix *a)
{
    Matrix r = *a;
    r.Transpose3();
    *out = r;
    return out;
}
