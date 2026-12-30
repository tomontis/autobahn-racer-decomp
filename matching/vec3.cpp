// Matching decompilation: the lens flare and the Vec3 operators of the car code (orig 0x401000-0x401D2F). Built with Visual C++ 6.0
// (/Ox /Oa /GX, like the rest of the game code) and compared with ar.bin by tools/matching/cmpfn.py.
// One object in the original: the flare's code (0x401000-0x401C3F), then its inline tail: the scalar deleting
// destructor, Vec3's +, - and * (inline, never expanded as they return a Vec3: these copies are the ones linked,
// the other files' are discarded), and LenSq and GroundProbe after Render in a code section of their own (as
// car.cpp's Set: their place after the operators' copies).
//
// The by-value operators return their result through the hidden pointer and keep a 4-byte local that is set to 0
// and never read (push ecx / mov [esp],0 / pop ecx): under /GX that is the "result constructed" flag of a class
// with a destructor. /Oa lets each component be stored as soon as it is computed.
#include <math.h>
#include <stdlib.h>
#include <iostream.h>
#include "image.h"
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "color.h"
#include "color3.h"
#include "matrix.h"
#include "material.h"
#include "texture.h"
#include "gvertex.h"
#include "extent.h"
#include "node.h"
#include "spritequad.h"
#include "pickresult.h"
#include "camera.h"
#include "lensflare.h"
#include "ray.h"
inline Ray::~Ray() {}
// a square of half-size size around c
inline void SpriteQuad::Place(const Vec3 &c, float size)
{
    Vec3 sv(size, size, 0);
    w = 0.1f;
    v[0].pos = c - sv;
    v[1].pos = c + sv;
    v[0].uv[0].u = 0;
    v[0].uv[0].v = 0;
    v[1].uv[0].u = 1;
    v[1].uv[0].v = 1;
}

// Vec3's members that the original has expanded in place in this file (vec3.h)
inline Vec3::Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
inline Vec3 Vec3::operator+(const Vec3 &b) const { return Vec3(x + b.x, y + b.y, z + b.z); }
inline Vec3 Vec3::operator-(const Vec3 &b) const { return Vec3(x - b.x, y - b.y, z - b.z); }
inline Vec3 Vec3::operator*(float s) const { return Vec3(x * s, y * s, z * s); }
#include "vecfuncs.h"
inline float Len(const Vec3 &v) { return (float)sqrt(LenSq(v)); }
// The lens flare (orig 0x401000-0x401C5F), then the Vec3 operators. Node has a virtual destructor here (the flare's
// destructor resets the vtable).
struct MeshFace;
struct SpriteQuad;
// A viewport rectangle
struct Viewport {
    int x, y, w, h;
    Viewport() {}
    ~Viewport() {}
};
// The render device (a driver's object, called through its vtable; slots by offset)
struct Device {
    virtual void S00(); virtual void S04(); virtual void S08(); virtual void S0C(); virtual void S10();
    virtual void S14(); virtual void S18(); virtual void S1C(); virtual void S20(); virtual void S24();
    virtual void S28(); virtual void S2C(); virtual void S30(); virtual void S34(); virtual void S38();
    virtual void S3C(); virtual void S40(); virtual void S44(); virtual void S48(); virtual void S4C();
    virtual void S50();
    virtual void SetMaterial(const struct Material *m);     // +0x54
    virtual void S58(); virtual void S5C();
    virtual void SetObjectMatrix(const Matrix *m);          // +0x60
    virtual void S64(); virtual void S68(); virtual void S6C();
    virtual Vec3 Project(const Vec3 &p);                    // +0x70 screen x, y and depth
    virtual void S74(); virtual void S78(); virtual void S7C();
    virtual void S80(); virtual void S84(); virtual void S88(); virtual void S8C(); virtual void S90();
    virtual void S94(); virtual void S98(); virtual void S9C(); virtual void SA0(); virtual void SA4();
    virtual void DrawSprite(const SpriteQuad *q);           // +0xA8
    // throw(): with a call that may throw, VC6 keeps the returned temporary in a slot of its own (and then gives
    // the flare's float locals frame slots instead of the dead parameters')
    Viewport GetViewport() throw();                         // orig 0x45C980
};
inline GVertex::GVertex() {}
inline GVertex::~GVertex() {}

// orig 0x401000
void LensFlare::Init()
{
    type = 5;
    light_mask = 0;
    name = "LenseFlare";
    sun = 0;
    quads = 0;
    rnd_a = 0;
    rnd_b = 0;
    count = 0;
    intensity = 0;
    size = 1.0f;
}

// orig 0x401050 (the sun's flare: no sun sprite)
LensFlare::LensFlare(Node *scene)
{
    this->scene = scene;
    Init();
    sun = 0;
}

// orig 0x4010B0 (unreferenced)
LensFlare::LensFlare(SpriteQuad *sun, Node *scene)
{
    this->scene = scene;
    Init();
    this->sun = sun;
}

// orig 0x401110 (unreferenced): a new sun sprite of material m
LensFlare::LensFlare(Material *m, Node *scene)
{
    this->scene = scene;
    Init();
    sun = new SpriteQuad(m);
}

// orig 0x4011A0 (the element arrays, sprites and materials are not freed). Its scalar deleting destructor,
// generated with the vtable (0x4751D0), is orig 0x401C40.
LensFlare::~LensFlare() {}

// A random number in [0, 1). The parentheses matter: VC6 does not fold constants across them, and the original
// multiplies by 1/32000 and then by 5 (folded, it would be one multiplication by 1/6400).
#define FRAND() ((float)(rand() % 32000) * (1.0f / 32000.0f))

// orig 0x4011B0: n elements from table, each with a new material whose texture is uploaded to dev (blend 1, 1) and
// a sprite quad of it. rnd_a and rnd_b get two rand() draws per element.
void LensFlare::Load(const FlareRecord *table, int n, Device *dev)
{
    quads = new SpriteQuad *[n];
    rnd_a = new float[n];
    rnd_b = new float[n];
    elem_size = new float[n];
    linepos = new float[n];
    distscale = new float[n];
    opaque = new int[n];
    count = n;
    for (int i = 0; i < n; i++) {
        Material *m = new Material;
        m->texture = new Texture(table[i].texture, 0x10, 3);
        m->texture->Upload(dev);
        m->SetBlend(1, 1);
        SpriteQuad *q = new SpriteQuad(m);
        q->material = m;
        quads[i] = q;
        elem_size[i] = table[i].size;
        distscale[i] = table[i].distscale;
        linepos[i] = table[i].linepos;
        rnd_a[i] = (FRAND() + 1.0f) * 0.5f;
        rnd_b[i] = FRAND() * 5.0f - 3.0f;
        opaque[i] = table[i].opaque;
    }
}

// orig 0x4013F0 (unreferenced): as Load, but sharing src's sprites (each element's copy writes its sprite and
// material onto themselves) and loading no textures
void LensFlare::LoadShared(const LensFlare *src, const FlareRecord *table, int n)
{
    quads = src->quads;
    rnd_a = new float[n];
    rnd_b = new float[n];
    elem_size = new float[n];
    linepos = new float[n];
    distscale = new float[n];
    opaque = new int[n];
    count = n;
    for (int i = 0; i < n; i++) {
        quads[i] = src->quads[i];
        quads[i]->material = src->quads[i]->material;
        elem_size[i] = table[i].size;
        distscale[i] = table[i].distscale;
        linepos[i] = table[i].linepos;
        rnd_a[i] = (FRAND() + 1.0f) * 0.5f;
        rnd_b[i] = FRAND() * 5.0f - 3.0f;
        opaque[i] = table[i].opaque;
    }
}

// orig 0x401580: the elements for the sun at screen point sun (its z is zeroed), along the line from the viewport's
// centre through it. The last argument (pushed by Render) is not used.
// The half-size s is computed once and the quad pointer is read after sv is built (read before s, VC6 keeps quads in
// edi, the count in ebp and the zero in eax); the corners' texture coordinates go through Vec2 references as in Render,
// and the material is read after them. d.y read once into dy gives the frame order of the two squares.
void LensFlare::DrawElements(Device *dev, Vec3 *sun, float unused)
{
    SpriteQuad **q = quads;
    if (!q) return;
    int n = count;
    if (!n) return;
    Viewport vp = dev->GetViewport();
    Vec3 centre((vp.x * 2.0f + vp.w) * 0.5f, (vp.y * 2.0f + vp.h) * 0.5f, 0);
    sun->z = 0;
    float diag = (float)sqrt(((float)(vp.w * vp.w) + vp.h * vp.h) * 0.25f);
    float halfh = vp.h * 0.5f;
    Vec3 d = *sun - centre;
    for (int i = 0; i < n; i++) {
        Vec3 t = d * linepos[i];
        float r = (float)sqrt(t.x * t.x + t.y * t.y) / diag;
        t = t + centre;
        float dy = d.y;
        float alpha = 1.0f - (float)sqrt(d.x * d.x + dy * d.y + d.z * d.z) / halfh * 0.15f;
        if (alpha > 1) alpha = 1;
        else if (alpha < 0) alpha = 0;
        if (opaque[i]) alpha = 1;
        float s = vp.w * distscale[i] * r + elem_size[i];
        Vec3 sv(s, s, 0);
        SpriteQuad *sq = q[i];
        sq->w = 0.1f;
        sq->v[0].pos = t - sv;
        sq->v[1].pos = t + sv;
        Vec2 &a = sq->v[0].uv[0];
        Vec2 &b = sq->v[1].uv[0];
        a.u = 0;
        a.v = 0;
        b.u = 1;
        b.v = 1;
        sq->material->alpha = alpha * intensity;
        sq->material->SetAlphaMode(1);
        sq->material->SetBlend(4, 1);
        dev->SetMaterial(sq->material);
        dev->DrawSprite(sq);
    }
}

// orig 0x4018A0: the flare node's render (LensFlare vtable slot 2): the node's origin projected; when it is in front of
// the camera and nearer than the far plane, the scene is picked along the screen ray through it, and anything nearer
// than the flare fades the intensity out by 0.16 per frame (a ray that hits nothing fades it in; a hit beyond the flare
// changes nothing). The sun sprite is drawn at the projected point, and when the point is inside the viewport the
// elements along the line through the screen centre. The uv corners through Vec2 references (direct stores schedule the
// zeros later)
int LensFlare::Render(Device *dev, Node *camera)
{
    Camera *cam = (Camera *)camera;
    if (!dev || !cam) return 0;
    dev->SetObjectMatrix(&world);
    float zfar = cam->zfar;
    float zoom = cam->zoom;
    float k = dev->GetViewport().h * zoom * 0.5f;
    Viewport vp = dev->GetViewport();
    Vec3 scr = dev->Project(Vec3(0, 0, 0));
    if (scr.z > 0 && scr.z < zfar) {
        Ray ray;
        ray.FromScreen(&vp, cam, (int)scr.x, (int)scr.y);
        PickResult pick;
        int hit = pick.Pick(scene, &ray);
        if (hit) {
            const Vec3 &c = cam->world.t;
            float dhit = Len(Vec3(ray.hit.x - c.x, ray.hit.y - c.y, ray.hit.z - c.z));
            float dflare = Len(Vec3(c.x - world.t.x, c.y - world.t.y, c.z - world.t.z));
            if (dflare > dhit) {
                intensity -= 0.16f;
                if (intensity < 0) {
                    intensity = 0;
                    return 1;
                }
            }
        } else {
            intensity += 0.16f;
        }
        if (intensity > 1.0f) intensity = 1.0f;
        SpriteQuad *q = sun;
        if (q) {
            float s = size / scr.z * k;
            Vec3 sv(s, s, 0);
            q->w = scr.z;
            q->v[0].pos = scr - sv;
            q->v[1].pos = scr + sv;
            Vec2 &a = q->v[0].uv[0];
            Vec2 &b = q->v[1].uv[0];
            a.u = 0;
            b.u = 1;
            a.v = 0;
            b.v = 1;
            dev->SetMaterial(q->material);
            dev->DrawSprite(q);
        }
        if (scr.x > vp.x && scr.x < vp.x + vp.w && scr.y > vp.y && scr.y < vp.y + vp.h)
            DrawElements(dev, &scr, 1.0f - scr.z / zfar * 0.5f);
    }
    return 1;
}

#pragma code_seg(".text")
// orig 0x401CF0 (cdecl)
float LenSq(const Vec3 &v) { return v.x * v.x + v.y * v.y + v.z * v.z; }

extern int g_ground_probe;          // 0x489A7C

// orig 0x401D20 (cdecl, not called anywhere): the wheel being probed for the ground, 1 to 4; 0 outside the loops over
// the wheels
int GroundProbe()
{
    return g_ground_probe;
}
#pragma code_seg()
