// Matching decompilation: the 3DGE's sprites (3D engine, /O2 /G6 /Oa like pick.cpp and sceneloader3dge.cpp; orig
// 0x461710-0x461EA0: the sprite element, its screen-space quad, and the sprites node). Visual C++ 6.0 SP4, compared
// with ar.bin by tools/matching/cmpfn.py.

#include "vec3.h"
struct Vec2 {
    float x, y;
    Vec2() {}                                               // out-of-line copy orig 0x409470 (folded)
    Vec2(float a, float b) { x = a; y = b; }
    void operator=(const Vec2 &v) { x = v.x; y = v.y; }
};
// The corner of a position offset by a screen-space vector (the depth kept). The sum is written offset first: VC6 then
// loads the first corner's t.y before u.y, as the original (the fourth corner comes out the same either way)
inline Vec3 operator+(const Vec3 &p, const Vec2 &d) { return Vec3(d.x + p.x, d.y + p.y, p.z); }
inline Vec3 operator-(const Vec3 &p, const Vec2 &d) { return Vec3(p.x - d.x, p.y - d.y, p.z); }
struct Color {
    float r, g, b, a;
};
#include "gvertex.h"
inline GVertex::GVertex() {}
inline GVertex::~GVertex() {}
#include "matrix.h"
struct Texture;
#include "string3dge.h"
#include "color3.h"
#include "material.h"
#include "device.h"
#include "extent.h"
#include "node.h"
#include "camera.h"
#include "sprites.h"

// orig 0x461710: a two-sided material of its own with the texture, no shading; at the origin, size 1, the corner basis
// (1, 0), (0, 1) (the inline Zero and the Vec2 assignments give the original's store order)
SpriteElem::SpriteElem(Texture *tex)
{
    depth_bias = 0;
    material = new Material;
    material->texture = tex;
    material->flags |= 2;
    material->SetShade(0);
    pos.Zero();
    size = 1.0f;
    axis[0] = Vec2(1.0f, 0);
    axis[1] = Vec2(0, 1.0f);
}

// orig 0x461770 (the material is not freed)
SpriteElem::~SpriteElem()
{
}

// orig 0x461780: a white quad around the projected centre, the corners (p - v) + u, (p - v) - u, (v + p) - u and (v +
// p) + u for the corner basis u, v scaled by scale * size, each pulled towards the eye by the depth bias but not behind
// it. The texture's u runs against the basis: with the default one the picture is mirrored left to right, and
// SetRotation's negative cosine turns it back (the static vertex's clean-up is orig 0x461B40). The static vertex is a
// one-element array: VC6 then builds its uv pair with a call of the vector constructor iterator (the out-of-line Vec2
// constructor), as for the elements of new SpriteElem[n] in Sprites::Sprites; as a single object the empty constructors
// inline to nothing. The corners' coordinates in float locals (y first), each corner's base a named vector, the offset
// by inline operators.
int SpriteElem::Draw(Device *dev, float *proj, float scale)
{
    if (!dev) return 0;
    static GVertex verts[1];
    GVertex &v = verts[0];
    float s = scale * size;
    Vec2 u(s * axis[0].x, s * axis[0].y);
    Vec2 w(s * axis[1].x, s * axis[1].y);
    v.c.r = 1.0f;
    v.c.g = 1.0f;
    v.c.b = 1.0f;
    v.c.a = 1.0f;
    dev->Begin(7);
    float y = proj[1] - w.y;
    float x = proj[0] - w.x;
    float z = proj[2];
    {
        Vec3 t(x, y, z);
        v.pos = t + u;
    }
    if (v.pos.z > 0) {
        v.pos.z -= depth_bias;
        if (v.pos.z < 0) v.pos.z = 0;
    }
    v.uv[0].x = 0;
    v.uv[0].y = 0;
    dev->Vertex(&v);
    {
        Vec3 t(x, y, z);
        v.pos = t - u;
    }
    if (v.pos.z > 0) {
        v.pos.z -= depth_bias;
        if (v.pos.z < 0) v.pos.z = 0;
    }
    v.uv[0].x = 1.0f;
    v.uv[0].y = 0;
    dev->Vertex(&v);
    float y2 = w.y + proj[1];
    float x2 = w.x + proj[0];
    float z2 = proj[2];
    {
        Vec3 t(x2, y2, z2);
        v.pos = t - u;
    }
    if (v.pos.z > 0) {
        v.pos.z -= depth_bias;
        if (v.pos.z < 0) v.pos.z = 0;
    }
    v.uv[0].x = 1.0f;
    v.uv[0].y = 1.0f;
    dev->Vertex(&v);
    {
        Vec3 t(x2, y2, z2);
        v.pos = t + u;
    }
    if (v.pos.z > 0) {
        v.pos.z -= depth_bias;
        if (v.pos.z < 0) v.pos.z = 0;
    }
    v.uv[0].x = 0;
    v.uv[0].y = 1.0f;
    dev->Vertex(&v);
    dev->Vertex(0);
    return 1;
}

// orig 0x461B50: n elements, unset
Sprites::Sprites(int n)
{
    type = 5;
    light_mask = 0;
    count = n;
    elems = new SpriteElem[n];
}

// orig 0x461C00: n copies of the first of the elements given (the source is never advanced; the hand-written Vec3
// assignment gives the loop's pointer biased to pos.z)
Sprites::Sprites(int n, SpriteElem *src)
{
    type = 5;
    light_mask = 0;
    count = n;
    elems = new SpriteElem[n];
    for (int i = 0; i < n; i++) elems[i] = *src;
}

// orig 0x461D10 (the scalar deleting destructor, orig 0x461BE0, comes with the vtable)
Sprites::~Sprites()
{
    delete[] elems;
}

// orig 0x461D60
void Sprites::SetDepthBias(float b)
{
    for (int i = 0; i < count; i++) elems[i].depth_bias = b;
}

// orig 0x461D90: the driver's projection off while drawing (the corners are screen points); each element in front of
// the eye and nearer than the far plane, scaled by half the viewport's height times the zoom over its depth
int Sprites::Render(Device *dev, Node *camera)
{
    if (!dev || !camera) return 0;
    Camera *cam = (Camera *)camera;
    float zfar = cam->zfar;
    float k = dev->GetViewport().h * cam->zoom * 0.5f;
    unsigned int project = dev->IsStateSet(2);
    dev->SetState(2, 0);
    dev->SetObjectMatrix(&world);
    Viewport vp = dev->GetViewport();
    for (int i = 0; i < count; i++) {
        SpriteElem *e = &elems[i];
        float p[3];
        dev->Project((Vec3 *)p, &e->pos);
        if (p[2] > 0 && p[2] < zfar) {
            dev->SetMaterial(e->material);
            e->Draw(dev, p, k / p[2]);
        }
    }
    dev->SetState(2, project);
    return 1;
}
