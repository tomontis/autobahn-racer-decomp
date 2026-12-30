// Matching decompilation: the 3DGE's mesh (3D engine, /O2 /G6; orig 0x45CFC0-0x45E0D4: faces, the mesh's constructors
// and destructor, copy, normals, scale, bounds, the material list, the normals as debug lines, the weld and a global's
// start-up stubs). One file, as the 3DGE library's pull order shows (as three members meshops was pulled before mesh
// and the weld after matrix3dge). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
//
// VC6's inline allowance decides three calls here (analysis/link6_layout.md, "The mesh trio merged"): CopyFrom calls
// the vertex constructor where Mesh(int, int) and the weld expand it; the weld calls the vertex destructor and the lit
// colour's operator= where ~Mesh and the other assignments expand them. They are calls because the allowance (about the
// caller's own written size) runs out at them, which takes inline code of a written size the original's must have had:
// statements that compile to nothing (`do { } while (0)`, as a macro checked in a debug build would leave) in the
// vertex constructor (4; 1 to 12 give the original's calls) and destructor (4; 3 to 19), and in a check before
// CopyFrom's copy (63; 44 to 65). How many the original had isn't known.

#include <string.h>
#include <float.h>
#include <math.h>
#include "color3.h"
struct Vec3 {
    float x, y, z;
    Vec3() {}
    Vec3(float ax, float ay, float az);                     // out of line (orig 0x409490, folded with Vec3::Set)
    void Zero() { x = y = z = 0; }
    void operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    void Set(const Vec3 &v);                                // orig 0x409390
    Vec3 operator+(const Vec3 &b) const { return Vec3(x + b.x, y + b.y, z + b.z); }
    Vec3 operator-(const Vec3 &b) const;                    // orig 0x401C90
    Vec3 operator*(float s) const;                          // orig 0x401CC0
    void Normalize();                                       // orig 0x420890
    int operator==(const Vec3 &b) const { return x == b.x && y == b.y && z == b.z; }
};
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
inline float Length(float x, float y, float z) { return (float)sqrt(x * x + y * y + z * z); }
inline float Length(Vec3 v) { return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
#include "vec2.h"
// The driver's lit-colour cache in a vertex: the weld calls its assignment, car.cpp's Vec3::Set at 0x409390. Declared,
// not inline: an inline one left as a call leaves a copy in this object (0x20 bytes the original does not have, and
// identical-code folding never merges it with car's ordinary function); the weld's code is the same
struct LitColour {
    float r, g, b;
    void operator=(const LitColour &c);                     // orig 0x409390 (car.cpp's Vec3::Set)
};
struct Material;
// Whether m is among the first n entries of list
inline int Contains(Material **list, int n, Material *m)
{
    for (int i = 0; i < n; i++)
        if (list[i] == m) return 1;
    return 0;
}

// A mesh vertex (0x4C bytes)
struct MeshVertex {
    Vec3 pos;               // +0x00
    Vec3 normal;            // +0x0C
    float r, g, b, a;       // +0x18 the colour
    float sx, sy, sz, w;    // +0x28 the driver's transformed position
    LitColour lit;          // +0x38
    int valid;              // +0x44
    int clip;               // +0x48 the driver's clip flags; the weld's class
    // the constructor and the empty destructor, each with four statements that compile to nothing (see above)
    MeshVertex() { do { } while (0); do { } while (0); do { } while (0); do { } while (0); r = g = b = 0; a = 0; }
    ~MeshVertex() { do { } while (0); do { } while (0); do { } while (0); do { } while (0); }
};

#include "meshface.h"

#include "extent.h"
// The flags and bounds of a mesh (and of a node). Its inline constructor runs as the member's: the box is zeroed
// through Vec3::Zero, so VC6 keeps the load of flags after those stores.
inline Extent::Extent()
{
    bbox.min.Zero();
    bbox.max.Zero();
    radius = 0;
    flags |= 3;     // original bug, kept: the other bits are never cleared
}
// The engine's immediate-mode vertex (0x38 bytes); here without the uv pairs' constructors
struct GVertex {
    Vec3 pos;               // +0x00
    Vec3 normal;            // +0x0C
    Color3 c;               // +0x18
    float a;                // +0x24
    Vec2 uv[2];             // +0x28
    ~GVertex() {}
};
#include "string3dge.h"
#include "material.h"
#include "device.h"

#include "mesh.h"

// orig 0x45CFC0: a triangle
MeshFace::MeshFace()
{
    material = 0;
    n = 3;
    v = (MeshVertex **)new char[0x3C];
    uv[0] = (Vec2 *)(v + 3);
    uv[1] = uv[0] + 3;
}

// orig 0x45CFF0
MeshFace::~MeshFace()
{
    delete v;
}

// orig 0x45D000: for count vertices (the old ones dropped)
void MeshFace::Resize(int count)
{
    delete v;
    n = count;
    v = (MeshVertex **)new char[count * 20];
    uv[0] = (Vec2 *)(v + count);
    uv[1] = uv[0] + count;
}

// orig 0x45D040: a texture-coordinate wrap fix for a triangle: if the u (v) coordinates of uv set `set` span more
// than 0.8, the span rounded up is added to the coordinates below 0.5. The original's slip is kept: the v range
// starts from corner 0 of set 0 whatever the set. The rounded span is a float local (kept unrounded on the x87
// stack; a double local adds in the other operand order). It calls the runtime's ceil, which the build links from
// the toolchain's library.
void MeshFace::WrapUV(int set, int wrap_u, int wrap_v)
{
    if (wrap_u) {
        float mx, mn;
        mx = mn = uv[set][0].u;
        if (uv[set][1].u > mx) mx = uv[set][1].u;
        else if (uv[set][1].u < mn) mn = uv[set][1].u;
        if (uv[set][2].u > mx) mx = uv[set][2].u;
        else if (uv[set][2].u < mn) mn = uv[set][2].u;
        float d = mx - mn;
        if (d > 0.8f) {
            float k = (float)ceil(d);
            if (uv[set][0].u < 0.5f) uv[set][0].u += k;
            if (uv[set][1].u < 0.5f) uv[set][1].u += k;
            if (uv[set][2].u < 0.5f) uv[set][2].u += k;
        }
    }
    if (wrap_v) {
        float mx, mn;
        mx = mn = uv[0][0].v;
        if (uv[set][1].v > mx) mx = uv[set][1].v;
        else if (uv[set][1].v < mn) mn = uv[set][1].v;
        if (uv[set][2].v > mx) mx = uv[set][2].v;
        else if (uv[set][2].v < mn) mn = uv[set][2].v;
        float d = mx - mn;
        if (d > 0.8f) {
            float k = (float)ceil(d);
            if (uv[set][0].v < 0.5f) uv[set][0].v += k;
            if (uv[set][1].v < 0.5f) uv[set][1].v += k;
            if (uv[set][2].v < 0.5f) uv[set][2].v += k;
        }
    }
}

// Not in ar.bin: a function of this file that nothing called, dropped by the linker (/O2 makes every function a
// COMDAT). Its name and body are unknown; what is known is that it called asin after WrapUV's ceil: the runtime's
// asin.obj sits right after ceil.obj in the original (0x468200), and no code there calls it, so the reference came
// from a dropped function, next in this file's list of new external names. This stand-in has only that reference
// (asin is then pulled right after ceil, as in the original).
float UnreferencedAsin(float x)
{
    return (float)asin(x);
}

// orig 0x45D200: an empty mesh
Mesh::Mesh()
{
    unused00 = 0;
    verts = 0;
    faces = 0;
    nverts = 0;
    nfaces = 0;
}

// orig 0x45D240
Mesh::Mesh(int nv, int nf)
{
    unused00 = 0;
    verts = new MeshVertex[nv];
    faces = new MeshFace[nf];
    nverts = nv;
    nfaces = nf;
}

// orig 0x45D310: the faces destroyed last to first
Mesh::~Mesh()
{
    delete[] verts;
    delete[] faces;
}

// Stands for inline code before the copy that compiles to nothing (63 statements: see the file's head)
inline void CopyCheck(const Mesh *m)
{
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
}

// orig 0x45D360: a copy of m's vertices, faces (their vertex pointers redirected into the copy) and bounds. The
// material copied at the end of the face loop with the normal (the original copies +0x10..+0x1C there as four dwords),
// the uv pairs through Vec2's inline operator=, and eight empty statements for this function's own weight (with fewer
// the operator= expansions use up its inline allowance and the last Vec3 assignment of ext = m->ext stays a call; 7-16
// give the same code). Memcpy's size from the member nverts, not the local nv (same code, one value-numbering temp more
// before the k loop, so the uv base loads' temps move up a slot, 0x173 -> 0x174, whose hash ranks k*8 first: each uv
// element's address is k*8 + base in its own register)
void Mesh::CopyFrom(const Mesh *m)
{
    do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    CopyCheck(m);
    int nv = m->nverts;
    int nf = m->nfaces;
    unused00 = 0;
    verts = new MeshVertex[nv];
    faces = new MeshFace[nf];
    nfaces = nf;
    nverts = nv;
    memcpy(verts, m->verts, nverts * sizeof(MeshVertex));
    MeshFace *s = m->faces;
    MeshFace *d = faces;
    for (int i = 0; i < nfaces; i++, s++, d++) {
        int n = s->n;
        if (n != 3) d->Resize(n);
        for (int k = 0; k < n; k++) {
            d->v[k] = verts + (s->v[k] - m->verts);
            d->uv[0][k] = s->uv[0][k];
            d->uv[1][k] = s->uv[1][k];
        }
        d->material = s->material;
        d->normal = s->normal;
    }
    ext = m->ext;
}
// orig 0x45D5B0: the face normals (normalised cross products) and the vertex normals (the sum of their faces' normals,
// normalised); normals of length 0, NaN or above 2 are zeroed. Matches: the face normal is copied and normalised
// through a reference, and the vertex sum reads its y through that reference and x, z through f->normal (Add3, an
// inline shaped like operator+). The source's order inside the sums changes nothing; the corners as named pointers (a,
// c, b in that order), the cross product as a named local and the later checks through Length(x, y, z) were needed.
inline Vec3 Add3(const Vec3 &a, const Vec3 &b, const Vec3 &c) { return Vec3(a.x + b.x, a.y + c.y, a.z + b.z); }
void Mesh::CalcNormals()
{
    int i;
    for (i = 0; i < nverts; i++)
        verts[i].normal.Zero();
    MeshFace *f = faces;
    for (i = 0; i < nfaces; i++, f++) {
        MeshVertex **v = f->v;
        MeshVertex *a = v[0], *c = v[2], *b = v[1];
        Vec3 n = Cross(b->pos - a->pos, c->pos - a->pos);
        Vec3 &fn = f->normal;
        fn = n;
        fn.Normalize();
        for (int k = 0; k < f->n; k++) {
            Vec3 &vn = f->v[k]->normal;
            vn = Add3(vn, f->normal, fn);
        }
    }
    for (i = 0; i < nverts; i++) {
        Vec3 &n = verts[i].normal;
        float l = Len(n);
        if (l == 0)
            n.Zero();
        else {
            n.Set(n * (1.0f / l));
            if (!(Len(n) > 0)) n.Zero();
            if (Len(n) > 2) n.Zero();
        }
        Vec3 &m = verts[i].normal;
        if (Length(m.x, m.y, m.z) > 2) m.Zero();
        else if (Length(m.x, m.y, m.z) < 0) m.Zero();
    }
}

// orig 0x45D7F0: every vertex position times s
void Mesh::Scale(float s)
{
    for (int i = 0; i < nverts; i++) {
        MeshVertex &v = verts[i];
        v.pos = s * v.pos;
    }
}
// orig 0x45D850: the axis-aligned box and the bounding radius about the origin (the box is copied through the
// inline Vec3::operator=, which keeps the radius store last)
void Mesh::CalcBounds()
{
    float maxr = 0;
    float lo[3] = { FLT_MAX, FLT_MAX, FLT_MAX };
    float hi[3] = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
    MeshVertex *v = verts;
    for (int n = nverts; n > 0; n--, v++) {
        float len = (float)sqrt(v->pos.x * v->pos.x + v->pos.y * v->pos.y + v->pos.z * v->pos.z);
        if (len > maxr) maxr = len;
        float *p = &v->pos.x;
        for (int c = 0; c < 3; c++) {
            if (p[c] < lo[c]) lo[c] = p[c];
            if (p[c] > hi[c]) hi[c] = p[c];
        }
    }
    ext.bbox.min = *(Vec3 *)lo;
    ext.bbox.max = *(Vec3 *)hi;
    ext.radius = maxr;
}
// orig 0x45D960: the faces' distinct materials in first-use order, null-terminated (0 without faces); the array grows
// by one slot per new material. The new block goes straight into list (the old one kept aside for the copy); the search
// is an inline helper, so a hit jumps straight to the loop's step.
Material **Mesh::ListMaterials()
{
    Material **list = 0;
    int count = 0;
    for (int f = 0; f < nfaces; f++) {
        Material *m = faces[f].material;
        if (Contains(list, count, m)) continue;
        count++;
        Material **old = list;
        list = (Material **)new char[count * 4 + 4];
        memcpy(list, old, (count - 1) * 4);
        list[count - 1] = m;
        list[count] = 0;
        delete old;
    }
    return list;
}
// orig 0x45DA30: every vertex normal as a line of length len in the colour rgb; 0 without a device (the statics' atexit
// destructors are orig 0x45DBD0, empty, and 0x45DBC0). The end point goes through the out-of-line Vec3(x, y, z) (the
// products of the inline operator* stay on the x87 stack, the sums are its arguments); the colour copy is Color3's
// inline operator=; the normals are read through a pointer set before the loop while the positions are indexed (verts
// is reloaded after each call).
// .bss: the braces raise the statics' scope to ?4? and the material is named mat, so that with DrawFaceNormals' statics
// (scope ?5?) and g_unknown_buf the hash buckets give the original's order: this g, both guards (DrawFaceNormals'
// first), this mat, DrawFaceNormals' g and m, g_unknown_buf (tools/matching/bssorder.py).
int Mesh::DrawVertexNormals(Device *dev, const Color3 *rgb, float len)
{
    if (!dev) { return 0; }
    static GVertex g;
    static Material mat;
    dev->SetMaterial(&mat);
    g.c = *rgb;
    MeshVertex *v = verts;
    for (int i = 0; i < nverts; i++, v++) {
        dev->Begin(2);
        g.pos = verts[i].pos;
        dev->Vertex(&g);
        g.pos = g.pos + len * v->normal;
        dev->Vertex(&g);
        dev->Vertex(0);
    }
    return 1;
}
// orig 0x45DBE0: every face normal as a line of length len from the face's centre (the corners' sum times 1/n); 0
// without a device (the statics' atexit destructors are orig 0x45DDF0, empty, and 0x45DDE0). The sums go through
// Vec3::Set; the centre is a named local (its address is passed again, not the returned one). .bss: the body in an else
// block raises the statics' scope by two to ?5? (see DrawVertexNormals).
int Mesh::DrawFaceNormals(Device *dev, const Color3 *rgb, float len)
{
    if (!dev) return 0;
    else {
    static GVertex g;
    static Material m;
    dev->SetMaterial(&m);
    g.c = *rgb;
    MeshFace *f = faces;
    for (int i = 0; i < nfaces; i++, f++) {
        dev->Begin(2);
        g.pos = f->v[0]->pos;
        for (int k = 1; k < f->n; k++)
            g.pos.Set(g.pos + f->v[k]->pos);
        Vec3 c = g.pos * (1.0f / f->n);
        g.pos.Set(c);
        dev->Vertex(&g);
        g.pos.Set(g.pos + len * f->normal);
        dev->Vertex(&g);
        dev->Vertex(0);
    }
    return 1;
    }
}

// orig 0x45DE00: positions snapped to a grid of eps, equal positions merged into one vertex (the last face corner's
// data), the faces redirected, the normals recomputed; returns the number of vertices removed. Original bug, kept: a
// vertex no face uses gets a place in the new array but no data. The snapped position is a local scaled through the
// inline operator*; the merge walks two vertex pointers.
// The weld's snap step, inline
inline void WeldSnap(MeshVertex *v, float inv, float eps)
{
    Vec3 p;
    p.x = (float)(int)(inv * v->pos.x);
    p.y = (float)(int)(inv * v->pos.y);
    p.z = (float)(int)(inv * v->pos.z);
    v->pos = eps * p;
    v->clip = -1;
}
int Mesh::Weld(float eps)
{
    float inv = 1.0f / eps;
    int old = nverts;
    MeshVertex *v = verts;
    int i;
    for (i = 0; i < nverts; i++, v++)
        WeldSnap(v, inv, eps);
    int classes = 0;
    v = verts;
    for (i = 0; i < nverts; i++, v++) {
        if (v->clip != -1) continue;
        MeshVertex *w = v + 1;
        for (int j = i + 1; j < nverts; j++, w++)
            if (w->pos == v->pos)
                w->clip = classes;
        v->clip = classes;
        classes++;
    }
    MeshVertex *nv = new MeshVertex[classes];
    MeshFace *f = faces;
    for (i = 0; i < nfaces; i++, f++)
        for (int k = 0; k < f->n; k++) {
            MeshVertex *s = f->v[k];
            MeshVertex *d = &nv[s->clip];
            *d = *s;
            f->v[k] = d;
        }
    delete[] verts;
    verts = nv;
    nverts = classes;
    CalcNormals();
    return old - nverts;
}

// orig 0x45E090-0x45E0D4: the start-up stubs of a global defined here or at the head of the next file. Its constructor
// is empty and its destructor only sets bit 0 of a byte at 0x5D4140; no other code touches that byte or the 0x3F8 bytes
// before it (0x5D3D48, after this file's neighbours' statics), so the object is probably those bytes with a flag after
// them. Stand-in names and layout; what the class was is unknown. 0x400 bytes before the flag, so that it starts at
// 0x5D3D40 right after DrawFaceNormals' material (the original's gap) and the flag stays at 0x5D4140; named
// g_unknown_buf for a hash bucket after the statics'.
struct Unknown45E090 {
    char data[0x400];
    unsigned char flags;    // +0x400
    Unknown45E090() {}
    ~Unknown45E090() { if (!(flags & 1)) flags |= 1; }
};
static Unknown45E090 g_unknown_buf;
// 0x5D4144-0x5D414B: 8 bytes nothing refers to before scene3dge's .bss (0x5D414C); zero-initialised, so after the
// hashed items (the old 0x48-byte Material stand-in had covered this gap and the one before objectnode's)
int g_unused_5D4144[2] = {0};
