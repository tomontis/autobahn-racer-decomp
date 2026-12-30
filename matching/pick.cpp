// Matching decompilation: 3D engine ray picking (orig 0x460B20-0x461479): two global objects, ScreenDir, Ray::FromScreen,
// Ray::HitSphere, Ray::HitFace, PickResult::Pick, Ray::HitDist. Built with Visual C++ 6.0 (/O2 /G6 /Oa) and
// compared with ar.bin by tools/matching/cmpfn.py. /Oa: ScreenDir and FromScreen store as they go (the other
// four match with and without it).
#include <math.h>
#include "pickresult.h"

struct Matrix;
struct Vec3;
#include "vecfuncs.h"

struct Vec3 {
    float x, y, z;
    Vec3() {}
    Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    Vec3 &operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; return *this; }
    void Set(const Vec3 &v);                                   // orig 0x409390
    Vec3 &Set(float ax, float ay, float az);                   // orig 0x409490
    void Zero() { x = y = z = 0; }
    Vec3 operator-(const Vec3 &b) const;                       // orig 0x401C90
    Vec3 operator-() const { return Vec3(-x, -y, -z); }
    Vec3 operator+(const Vec3 &b) const { return Vec3(x + b.x, y + b.y, z + b.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    float operator*(const Vec3 &b) const { return x * b.x + y * b.y + z * b.z; }
    Vec3 operator*(const Matrix &m) const;                     // orig 0x4099D0
    void operator*=(float s);                                  // orig 0x409560
    void operator*=(const Matrix &m);                          // orig 0x409590
    inline void XformTo(Vec3 &r, const Matrix &m) const;       // r = this as a point times m
    float Length() const { return (float)sqrt(LenSq(*this)); }
    void SumTo(Vec3 &r, const Vec3 &b) const { r.Set(x + b.x, y + b.y, z + b.z); }  // r = *this + b
    void Normalize()
    {
        float l = Length();
        if (l == 0) {
            Zero();
        } else {
            *this *= 1.0f / l;
            if (Length() <= 0) Zero();
            if (Length() > 2) Zero();
        }
    }
};

struct Matrix {
    float m[4][4];      // rows 0-2: right, up, forward; row 3: translation
    Matrix(const Matrix &a);                                   // orig 0x45EF30
    Matrix(float sx, float sy, float sz) { SetScale(sx, sy, sz); }
    ~Matrix();                                                 // orig 0x409480 (empty)
    Vec3 &Pos() { return *(Vec3 *)m[3]; }
    const Vec3 &Pos() const { return *(const Vec3 *)m[3]; }
    void SetScale(float sx, float sy, float sz);               // orig 0x409830
    void Mul3(const Matrix &b);                                // orig 0x45B830: rotation part times b's
};
Matrix InverseOf(const Matrix &a);                             // orig 0x45E7D0, cdecl

inline void Vec3::XformTo(Vec3 &r, const Matrix &m) const
{
    r.x = x * m.m[0][0] + y * m.m[1][0] + z * m.m[2][0] + m.m[3][0];
    r.y = x * m.m[0][1] + y * m.m[1][1] + z * m.m[2][1] + m.m[3][1];
    r.z = x * m.m[0][2] + y * m.m[1][2] + z * m.m[2][2] + m.m[3][2];
}

// The inverse of world, in ref's frame. Right only for a ref without rotation, as the identity that PickResult::Pick
// passes: for others the two rotations would have to be multiplied the other way round
inline Matrix LocalInverse(const Matrix &world, const Matrix &ref)
{
    Vec3 t = ref.Pos() - world.Pos();
    Matrix inv = InverseOf(world);
    inv.Pos().Zero();
    t *= inv;
    inv.Mul3(ref);
    inv.Pos().Set(t);
    return inv;
}

struct MeshFace {
    int n;              // +0x00 vertex count
    Vec3 **v;           // +0x04 vertex positions
    int pad[3];         // +0x08
    Vec3 normal;        // +0x14
};

#include "extent.h"
#include "mesh.h"

struct Node {
    int pad0;
    int type;           // +0x04 (4 = mesh object)
    char pad8[0x20];
    Node *render_next;  // +0x28
    char pad2c[0x28];
    float radius;       // +0x54 bounding sphere
    char pad58[0x58];
    Matrix world;       // +0xB0
    char padf0[0x44];
    Mesh *mesh;         // +0x134 (object nodes)
    char pad138[0x1C];
    float zoom;         // +0x154 (cameras) 1/tan(fov/2)
    char pad158[8];
    Node *render_list;  // +0x160 (scene nodes)
};
enum { NODE_OBJECT = 4 };

struct Viewport {
    int x, y;
    int w, h;           // +0x08, +0x0C
};

struct Sphere {
    Vec3 c;             // +0x00 centre
    float r;            // +0x0C radius
};

#include "ray.h"

// r = p as a point (row vector, translation added) times m
inline void PointXform(Vec3 &r, const Vec3 &p, const Matrix &m)
{
    r.Set(p.x * m.m[0][0] + p.y * m.m[1][0] + p.z * m.m[2][0] + m.m[3][0],
          p.x * m.m[0][1] + p.y * m.m[1][1] + p.z * m.m[2][1] + m.m[3][1],
          p.x * m.m[0][2] + p.y * m.m[1][2] + p.z * m.m[2][2] + m.m[3][2]);
}

// Two global objects of this file. The compiler's code for them comes first in the file (orig 0x460B20-0x460B9F):
// per object a dynamic initialiser (construct, then register the destructor), the constructor call, the atexit
// registration and the destructor call (the compiler's _$E4, _$E1, _$E3, _$E2 and _$E9, _$E6, _$E8, _$E7). Nothing in the code refers to the objects, so their
// type and names are unknown; any class with an empty inline constructor and destructor compiles to these bytes.
struct Unknown460B20 {
    Unknown460B20() {}
    ~Unknown460B20() {}
};
Unknown460B20 g_unknown_460B20;    // initialiser orig 0x460B20 (__xc table entry 0x47B05C)
Unknown460B20 g_unknown_460B60;    // initialiser orig 0x460B60 (__xc table entry 0x47B060)
int g_unused_5D42FC[6];            // .bss nothing refers to (the original's pick .bss is 0x19-0x20 bytes)

// orig 0x460BA0 (cdecl): the camera-space direction through screen point (sx, sy), written to out. Original bug, kept:
// the viewport's own x and y are ignored (always 0 in the game). The half sizes are an array (the original's 8-byte
// frame, only half[1] stored); the zoom in a local of its own decides the operand order of the last product.
Vec3 *ScreenDir(Vec3 *out, const Viewport *vp, const Node *cam, int sx, int sy)
{
    float half[2];
    half[0] = vp->w * 0.5f;
    half[1] = vp->h * 0.5f;
    float zoom = cam->zoom;
    out->x = sx - half[0];
    out->y = -(sy - half[1]);
    out->z = zoom * half[1];
    return out;
}

// orig 0x460BF0: the world-space ray from the camera through screen point (sx, sy). The direction is read through
// the pointer ScreenDir returns, and transformed by an inline member that writes into p; the matrix reference
// local is the extra assignment that decides the term order of the y and z sums (as in HitFace).
void Ray::FromScreen(const Viewport *vp, const Node *cam, int sx, int sy)
{
    Vec3 tmp, p;
    Vec3 *d = ScreenDir(&tmp, vp, cam, sx, sy);
    const Matrix &m = cam->world;
    d->XformTo(p, m);
    org = m.Pos();
    dir = Vec3(p.x - org.x, p.y - org.y, p.z - org.z);
}

// orig 0x460CE0: dir must have length 1. FromScreen's hasn't; PickResult::Pick, the only caller, normalises its copy
int Ray::HitSphere(const Sphere *sp)
{
    float ox = sp->c.x - org.x;
    float oy = sp->c.y - org.y;
    float oz = sp->c.z - org.z;
    float b = ox * dir.x + oy * dir.y + oz * dir.z;
    float disc = b * b - (ox * ox + oy * oy + oz * oz) + sp->r * sp->r;
    if (disc < 0) return 0;
    float s = (float)sqrt(disc);
    float t = s + b;
    if (t < 0) {
        t = b - s;
        if (t < 0) return 0;
    } else if (s > 0) {
        float t2 = b - s;
        if (t2 < t && t2 >= 0) t = t2;
    }
    hit = org + dir * t;
    return 1;
}

// orig 0x460E20. The plane constant and the two edge-side dot products are locals of their own: with the
// expressions inline the compiler orders the products of nrm * org differently (it ranks float operands by
// their uses, and the extra assignments change the ranking).
int Ray::HitFace(const MeshFace *f)
{
    float dn = f->normal * dir;
    if (dn >= 0) return 0;
    float d = *f->v[0] * f->normal;           // the face's plane: normal . x = d
    float t = (d - org * f->normal) / dn;
    if (t < 0) return 0;
    Vec3 p = org + dir * t;
    int n = f->n;
    Vec3 **v = f->v;
    for (int i = 0, j = 1; i < n; i++, j++) {
        if (j == n) j = 0;
        Vec3 c = Cross(*v[i] - org, *v[j] - org);
        Vec3 nrm = -c;
        float sp = nrm * p, so = nrm * org;    // the hit point and the origin against the edge's plane
        if (sp < so) return 0;
    }
    hit = p;
    return 1;
}

// orig 0x460FD0: an empty result (right before Pick, as in the original)
PickResult::PickResult() { node = 0; face = 0; }

// orig 0x460FE0 (PickResult::Pick): the nearest face that the ray hits, of the mesh objects in the scene's render list
// (what the last Cull kept). Each object is tested in its own frame (bounding sphere first, then every face); ray->hit
// gets the world-space hit point.
int PickResult::Pick(Node *scene, Ray *ray)
{
    Node *n = scene->render_list;
    Vec3 best_hit;
    node = 0;
    face = 0;
    float best = 1e7f;
    for (; n; n = n->render_next) {
        if (n->type != NODE_OBJECT) continue;
        Matrix ident(1, 1, 1);
        Matrix w = LocalInverse(n->world, ident);
        // Never used, but the original probably had such a read: the compiler ranks float operands by their uses before it
        // removes dead code, and without it the terms of the first PointXform's x come out in another order.
        float scale = w.m[0][0];
        Ray lr;
        Vec3 o, e, le, d;
        PointXform(o, ray->org, w);
        ray->org.SumTo(e, ray->dir);
        PointXform(le, e, w);
        lr.org = o;
        d.Set(le.x - o.x, le.y - o.y, le.z - o.z);
        lr.dir = d;
        lr.dir.Normalize();
        Sphere s;
        s.c.Zero();
        s.r = n->radius;
        if (lr.HitSphere(&s)) {
            MeshFace *f = n->mesh->faces;
            MeshFace *end = f + n->mesh->nfaces;
            for (; f < end; f++) {
                if (!lr.HitFace(f)) continue;
                if (lr.HitDist() < best) {
                    best = lr.HitDist();
                    best_hit.Set(lr.hit * n->world);
                    node = n;
                    face = f;
                }
            }
        }
    }
    if (face) {
        ray->hit.Set(best_hit);
        return 1;
    }
    return 0;
}

// orig 0x461450: |hit - org|. The horizontal part is a sum of its own: with the three squares in one sum the
// compiler adds them in another order.
float Ray::HitDist()
{
    float dx = hit.x - org.x, dy = hit.y - org.y, dz = hit.z - org.z;
    float s = dx * dx + dz * dz;
    return (float)sqrt(s + dy * dy);
}
