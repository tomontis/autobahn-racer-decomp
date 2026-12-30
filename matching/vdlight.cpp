// Matching decompilation: d3d.vd's light file, the object at orig 0x10015E30-0x10015FE3: the 3DGE light's contribution
// at a point (directional: by the normal's dot with the light's +z row. Original bug, kept: that takes +z as the way to
// the light, but the engine aims it from the light at its target, so the sides turned away from the light are lit, and
// intensity isn't used; point: by (1/|d| intensity - falloff) (n . d), 1/|d| from the inverse square root table;
// nothing when negative). The point branch sets t and then passes it (two statements; passing t.Set's returned
// reference loses the original's lea of t); the directional branch adds an unnamed Vec3 with +=, whose inline body
// holds the sum's temporary (see Light::Apply). Visual C++ 6.0 SP4 /O2 /G6, compared with d3d.vd by
// tools/matching/cmpfn.py.

#include "matrix.h"
#include "vec3.h"
#include "vdlight.h"
// Vec3's members that the original has expanded in place in this file (vec3.h)
inline Vec3::Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
inline void Vec3::operator+=(const Vec3 &b) { *this = *this + b; }
extern unsigned g_rsqrt_table[0x2000];
// The game's (matrix3dge.cpp): the products go to locals first
inline Vec3 operator*(float s, const Vec3 &v)
{
    float x = s * v.x, y = s * v.y, z = s * v.z;
    Vec3 r;
    r.x = x;
    r.y = y;
    r.z = z;
    return r;
}
// The sign bit (by reference: the value is stored and read back)
inline int Negative(const float &f) { return *(const unsigned *)&f & 0x80000000; }
// orig 0x10015E30: adds the light's colour at p (normal n) to c
// Len2's bits read through a pointer local put the point light's x87 pops and its fmul before pop edi where the
// original has them. The slots: VC6 lets named locals of sibling blocks (switch cases too) share a slot, but a
// temporary made directly in one switch case shares with nothing in another case. With `c = c + a` the sum's temporary
// was such a one, so t shared a's slot; written `c += Vec3(...)` with the inline operator+=, the sum's temporary
// belongs to the inlined body (a block), the added vector is the statement's temporary, and t shares the sum's slot as
// in the original.
void Light::Apply(const Vec3 &p, const Vec3 &n, Vec3 &c) const
{
    switch (kind) {
    case 0: {
        float d = view.z.z * n.z + view.z.y * n.y + view.z.x * n.x;
        if (Negative(d))
            return;
        c += Vec3(d * color.x, d * color.y, d * color.z);
        return;
    }
    case 2:
        return;
    default: {
        float dx = view.t.x - p.x, dy = view.t.y - p.y, dz = view.t.z - p.z;
        float d = dz * n.z + dy * n.y + dx * n.x;
        if (Negative(d))
            return;
        float len2 = dz * dz + dy * dy + dx * dx;
        int *pu = (int *)&len2;     // the bits through a pointer local
        int u = *pu;
        unsigned e = 0x5F000000 - ((u >> 1) & 0x3FC00000);
        unsigned rb = (e & 0xFF800000) | g_rsqrt_table[(u >> 11) & 0x1FFF];
        float r = *(float *)&rb;
        float f = (r * intensity - falloff) * d;
        if (Negative(f))
            return;
        Vec3 fc = f * color;
        Vec3 t;
        t.Set(fc.x + c.x, fc.y + c.y, fc.z + c.z);
        c.Set(t);
    }
    }
}
