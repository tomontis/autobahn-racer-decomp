// Matching decompilation: ALIBI's key tracks and quaternions for the 3DS keyframer (orig 0x4728A0-0x47312F, linked
// after the CRT, unlike the rest of the ALIBI library). Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py.
//
// /O2 /G6, no /Oa (unlike ALIBI's image file): Track::Insert reloads `last` after a store through another key, and the
// track update and Log match only with /G6 (Cos's single-expression form matches with either).
#include <math.h>
#include <float.h>
#include "matrix.h"

// The sums of squares as ALIBI's inline helpers take them (by value: the components are loaded first)
inline float SumSq(float x, float y, float z) { return x * x + y * y + z * z; }
inline float SumSq(float x, float y, float z, float w) { return x * x + y * y + z * z + w * w; }

// A rotation (x, y, z, w)
struct Quat {
    float x, y, z, w;
    void Invert();
    void Exp();
    void Log();
    float Length() const;
    float Cos(const Quat &p) const;
    Quat operator*(const Quat &p) const
    {
        Quat d;
        // the rows grouped explicitly: VC6 reorders a flat sum's products but keeps an explicit grouping, even C's own
        // left one, and each row's order follows the rows before it, so x, y and z are all written so (the first
        // product in parentheses as before)
        d.x = (((x * p.w) + w * p.x) + y * p.z) - z * p.y;
        d.y = (((z * p.x) + w * p.y) + y * p.w) - x * p.z;
        d.z = (((w * p.z) + x * p.y) + z * p.w) - y * p.x;
        d.w = w * p.w - x * p.x - y * p.y - z * p.z;
        return d;
    }
    void LnDif(const Quat &p);
    void Slerp(const Quat &a, const Quat &b, float t, int spins);
    void Squad(const Quat &q0, const Quat &c0, const Quat &c1, const Quat &q1, float t);
    void FromAxisAngle(const struct Vec3 &axis, float angle);
    Matrix ToMatrix() const;
};

struct Track;
// A key of a track (the key types are in loader3ds.h, their Interpolate in load3dskeys.cpp)
struct Key {
    Track *track;           // +0x04
    Key *next;              // +0x08
    Key *prev;              // +0x0C
    int frame;              // +0x10
    // The value between k0 and k1 at t (0..1, slightly below 0 too: see Track::Update) into this prototype; p and pp are the keys before k0
    virtual void Interpolate(Key *pp, Key *p, Key *k0, Key *k1, float t) = 0;
};
// A track: its keys in frame order and the prototype that holds the interpolated value (0x10 bytes)
struct Track {
    Key *first;             // +0x00
    Key *last;              // +0x04
    Key *proto;             // +0x08
    int loop;               // +0x0C
    Track(Key *p);
    int Insert(Key *k, int frame);
    int Update(float t);
};

// orig 0x4728A0
Track::Track(Key *p)
{
    loop = 0;
    first = last = 0;
    proto = p;
}

// orig 0x4728C0: after all keys of the same or an earlier frame; none for no key or a negative frame. A return in every
// branch (not one after the if/else chain): each branch then ends in its own epilogue, and VC6 schedules the pops of
// edi and esi before the branch's last stores, as the original does
int Track::Insert(Key *k, int frame)
{
    if (!k || frame < 0) return 0;
    k->frame = frame;
    k->track = this;
    if (!first) {
        k->prev = 0;
        k->next = 0;
        last = k;
        first = k;
        return 1;
    }
    Key *p;
    for (p = first; p; p = p->next)
        if (p->frame > frame) break;
    if (!p) {
        last->next = k;
        k->prev = last;
        k->next = 0;
        last = k;
        return 1;
    } else if (p == first) {
        k->prev = 0;
        k->next = first;
        first->prev = k;
        first = k;
        return 1;
    } else {
        k->next = p;
        k->prev = p->prev;
        k->prev->next = k;
        k->next->prev = k;
        return 1;
    }
}

// orig 0x472980: the prototype at frame t (rounded by the FPU in the __asm block, which gives the ebp frame): past the
// last key it holds the last key's value, or wraps modulo the last frame - 1 when looping; the neighbours missing at
// the ends are the last key (looping) or the first. The fraction is taken of the unwrapped t (the original's), a
// negative span gets the last frame added. Nothing sets loop (with a last frame of 1 it would divide by zero). Original
// bugs, kept: the keys are chosen by the rounded time but the fraction uses the exact one, so where the time rounds up
// to a key it is negative (as low as -0.5 with a key on every frame, as in the start animation); a time before the
// first key divides by a span of 0; every track in the game's files starts at frame 0.
int Track::Update(float t)
{
    if (!proto || !first || !last) return 0;
    int i;
    __asm {
        fld t
        fistp i
    }
    int f = i;
    Key *l = last;
    int end = l->frame;
    if (f >= end) {
        if (loop) f %= end - 1;
        else {
            proto->Interpolate(l, l, l, l, 0);
            return 1;
        }
    }
    if (first == l) {
        proto->Interpolate(l, l, l, l, 0);
        return 1;
    }
    Key *k1 = first;
    while (k1 && k1->frame <= f) k1 = k1->next;
    Key *k0, *p, *pp;
    if (loop) {
        if (!k1) {
            k0 = l;
            k1 = first;
        } else {
            k0 = k1->prev;
            if (!k0) k0 = l;
        }
        p = k0->prev;
        if (!p) p = l;
        pp = p->prev;
        if (!pp) pp = l;
    } else {
        if (!k1) {
            k1 = l;
            k0 = l;
        } else {
            k0 = k1->prev;
            if (!k0) k0 = first;
        }
        p = k0->prev;
        if (!p) p = first;
        pp = p->prev;
        if (!pp) pp = first;
    }
    float f0 = (float)k0->frame;
    t -= f0;
    float span = k1->frame - f0;
    if (span < 0) span += end;
    t /= span;
    proto->Interpolate(pp, p, k0, k1, t);
    return 1;
}

// orig 0x472AD0: the inverse, conj(q) / |q|^2 (a zero norm taken as 1)
void Quat::Invert()
{
    float n = SumSq(x, y, z, w);
    if (n == 0) n = 1.0f;
    float r = -1.0f / n;
    x = r * x;
    y = r * y;
    z = r * z;
    w = -(r * w);
}

// orig 0x472B40: the exponential of the vector part
void Quat::Exp()
{
    float l = (float)sqrt(SumSq(x, y, z));
    float s;
    if (l > 1e-4) s = (float)sin(l) / l;
    else s = 1.0f;
    x = s * x;
    y = s * y;
    z = s * z;
    w = (float)cos(l);
}

// orig 0x472BA0: the log: the vector part times the angle (2 pi for w == 0), w = 0. Original bug, kept: the vector part
// isn't divided by its length first (LnDif does), and the angle for w == 0 would be pi / 2; only branches that never
// run call it
void Quat::Log()
{
    float a;
    if (w != 0) a = (float)atan2(sqrt(SumSq(x, y, z)), w);
    else a = 6.2831855f;
    w = 0;
    x = a * x;
    y = a * y;
    z = a * z;
}

// orig 0x472C00 (1 for a zero length)
float Quat::Length() const
{
    float l = (float)sqrt(SumSq(x, y, z, w));
    if (l == 0) l = 1.0f;
    return l;
}

// orig 0x472C50: the cosine of the angle between the two
float Quat::Cos(const Quat &p) const
{
    return (p.w * w + p.z * z + p.y * y + p.x * x) / (p.Length() * Length());
}

// orig 0x472CA0: the log of the rotation from this to p: d = this^-1 p, its vector part scaled by atan2(|d.v|,
// |this|^2) / |d.v| (the original's: the squared norm of this, not d.w). With the inline product's rows grouped
// explicitly (see operator*): every order of a flat row's added terms compiles the same with the subtraction last, so
// the order had looked fixed; the copy of this field by field, the product through an inline operator (its w is
// dropped), the norm written out and the angle's test as Log's give the rest
void Quat::LnDif(const Quat &p)
{
    Quat a;
    a.x = x;
    a.y = y;
    a.z = z;
    a.w = w;
    a.Invert();
    Quat d = a * p;
    // (d.x * d.x) in redundant parentheses
    float l = (float)sqrt((d.x * d.x) + d.y * d.y + d.z * d.z);
    float n = w * w + z * z + y * y + x * x;
    float ang;
    if (n != 0) ang = (float)atan2(l, n);
    else ang = 6.2831855f;
    if (l != 0) ang /= l;
    w = 0;
    x = d.x * ang;
    y = d.y * ang;
    z = d.z * ang;
}

// orig 0x472DE0: this = the spherical blend of a and b at t with spins extra half turns of the quaternion (full turns
// of the object; always 0), the shorter way round (linear weights when the two are nearly equal). The angle phi * t is
// written in both sines and computed once by VC6 (stored in t's slot); assigned to t first (t = phi * t), VC6
// substitutes phi into it and computes phi after sin(theta), where the original computes it before
void Quat::Slerp(const Quat &a, const Quat &b, float t, int spins)
{
    float s1 = t;
    float sign = 1.0f;
    float c = a.Cos(b);
    if (c < 0.0) {
        sign = -1.0f;
        c = -c;
    }
    float s0;
    if (1.0f - c < FLT_EPSILON) {
        s0 = 1.0f - t;
    } else {
        float theta = (float)acos(c);
        float phi = spins * 3.1415927f + theta;
        float sth = (float)sin(theta);
        s0 = (float)sin(theta - phi * t) / sth;
        s1 = (float)sin(phi * t) / sth;
    }
    s1 *= sign;
    x = s0 * a.x + s1 * b.x;
    y = s0 * a.y + s1 * b.y;
    z = s0 * a.z + s1 * b.z;
    w = s0 * a.w + s1 * b.w;
}

// orig 0x472EE0: the spherical quadrangle blend: slerp(slerp(q0, q1, t), slerp(c0, c1, t), 2t(1 - t))
void Quat::Squad(const Quat &q0, const Quat &c0, const Quat &c1, const Quat &q1, float t)
{
    Quat a, b;
    a.Slerp(q0, q1, t, 0);
    b.Slerp(c0, c1, t, 0);
    Slerp(a, b, (1.0f - t) * t * 2.0f, 0);
}

// orig 0x472F50
void Quat::FromAxisAngle(const Vec3 &axis, float angle)
{
    float h = angle * 0.5f;
    float s = (float)sin(h);
    x = s * axis.x;
    y = s * axis.y;
    z = s * axis.z;
    w = (float)cos(h);
}

// orig 0x472F80: the rotation matrix (s = 2 / |q|^2, 1 for a zero norm)
Matrix Quat::ToMatrix() const
{
    float n = SumSq(x, y, z, w);
    float s;
    if (n != 0) s = 2.0f / n;
    else s = 1.0f;
    float xs = s * x, ys = s * y, zs = s * z;
    float wx = xs * w, wy = ys * w, wz = zs * w;
    float xx = xs * x, xy = ys * x, xz = zs * x;
    float yy = ys * y, yz = zs * y, zz = zs * z;
    Matrix m(1.0f, 1.0f, 1.0f);
    m.x.x = 1.0f - yy - zz;
    m.x.y = xy + wz;
    m.x.z = xz - wy;
    m.y.x = xy - wz;
    m.y.y = 1.0f - xx - zz;
    m.y.z = yz + wx;
    m.z.x = xz + wy;
    m.z.y = yz - wx;
    m.z.z = 1.0f - xx - yy;
    return m;
}
