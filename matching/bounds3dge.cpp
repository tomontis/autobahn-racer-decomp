// Matching decompilation: the 3DGE's level-of-detail list and node bounds (3D engine, /O2 /G6; orig 0x4604B0-0x460A28:
// the LOD list's selection, the box and the sphere as debug drawings, each with its function-local statics' clean-ups,
// and the box's visibility on screen). One object in the original: the linker pulls it from the engine's library as one
// member (tools/matching/pullsim.py: as three, the box and the sphere would come before the LOD list). Visual C++ 6.0
// SP4, compared with ar.bin by tools/matching/cmpfn.py.
//
// DrawBox builds its static vertices by calls to GVertex's constructor, declared only (the out-of-line copy linked is
// the car code's, orig 0x409420); DrawSphere's static vertex is expanded in place, so its type has an inline
// constructor of its own (SVertex, GVertex's layout). One type for both does not give both: with GVertex's constructor
// inline anywhere in the file, even after DrawBox, VC6 builds DrawBox's array through the vector constructor iterator.
#include <math.h>
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "color.h"
#include "color3.h"
#include "material.h"
#include "gvertex.h"
#include "extent.h"
#include "device.h"
#include "lodlist.h"
#include "matrix.h"
#include "node.h"
#include "camera.h"

// Vec3's members that the original has expanded in place in this file (vec3.h)
inline Vec3::Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
inline GVertex::~GVertex() {}
// DrawSphere's vertex: GVertex's layout with an inline constructor (see the top)
struct SVertex {
    Vec3 pos;
    Vec3 normal;
    Color c;
    Vec2 uv[2];
    SVertex() {}
    ~SVertex() {}
};

// An entry: the item used from this distance on. Nothing in ar.bin adds one, so the lists are always empty
struct LodEntry {
    int unused00;           // +0x00 nothing reads it
    LodEntry *next;         // +0x04
    void *item;             // +0x08
    float dist;             // +0x0C
};

// orig 0x4604B0: the item of the last entry whose distance is not beyond d; none at a distance of 0 (or NaN)
void *LodList::Select(float d)
{
    if (d == 0) return 0;
    LodEntry *best = 0;
    for (LodEntry *e = head; e; e = e->next)
        if (d >= e->dist) best = e;
    return best ? best->item : 0;
}

// orig 0x4604F0: the box's 12 edges in white (the static material's and vertices' clean-ups are orig 0x460640 and
// 0x460610)
void Extent::DrawBox(Device *dev)
{
    if (!dev) return;
    static Material m;
    dev->SetMaterial(&m);
    static GVertex vertices[2];
    vertices[0].c.r = 1.0f;
    vertices[0].c.g = 1.0f;
    vertices[0].c.b = 1.0f;
    vertices[1].c.r = 1.0f;
    vertices[1].c.g = 1.0f;
    vertices[1].c.b = 1.0f;
    // the corners as indices into the box's six floats, the edges as pairs of corners
    static int edges[12][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
                                { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
    static int corners[8][3] = { { 0, 1, 2 }, { 3, 1, 2 }, { 3, 4, 2 }, { 0, 4, 2 },
                                 { 0, 1, 5 }, { 3, 1, 5 }, { 3, 4, 5 }, { 0, 4, 5 } };
    const float *b = &bbox.min.x;
    for (int e = 0; e < 12; e++) {
        for (int k = 0; k < 2; k++)
            for (int i = 0; i < 3; i++)
                (&vertices[k].pos.x)[i] = b[corners[edges[e][k]][i]];
        dev->DrawLines(vertices, 2);
    }
}

// orig 0x460650: the sphere as three circles of 33 points (xy, xz and yz planes) in grey-blue (the static
// material's and vertex's clean-ups are orig 0x460850 and 0x460840)
void Extent::DrawSphere(Device *dev)
{
    if (!dev)
        return;
    else {
        static Material sphere_mat;
        dev->SetMaterial(&sphere_mat);
        static SVertex g;
        g.c.r = 0.5f;
        g.c.g = 0.5f;
        g.c.b = 0.6f;
        int i;
        dev->Begin(3);
        for (i = 0; i < 33; i++) {
            float a = i * 0.19634955f;
            g.pos = Vec3((float)sin(a) * radius, (float)cos(a) * radius, 0);
            dev->Vertex((GVertex *)&g);
        }
        dev->Vertex(0);
        dev->Begin(3);
        for (i = 0; i < 33; i++) {
            float a = i * 0.19634955f;
            g.pos = Vec3((float)sin(a) * radius, 0, (float)cos(a) * radius);
            dev->Vertex((GVertex *)&g);
        }
        dev->Vertex(0);
        dev->Begin(3);
        for (i = 0; i < 33; i++) {
            float a = i * 0.19634955f;
            g.pos = Vec3(0, (float)sin(a) * radius, (float)cos(a) * radius);
            dev->Vertex((GVertex *)&g);
        }
        dev->Vertex(0);
    }
}

// orig 0x460860: whether the box is on screen for this camera: the 8 corners projected (those behind the eye mirrored
// through the viewport's centre), their screen bounds against the viewport and their depths against the camera's range
// (the edges computed in the original's order: y0 before y1)
int Extent::Visible(Device *dev, Camera *cam)
{
    Viewport vp = dev->GetViewport();
    float x0, x1, y1, y0;
    x0 = (float)vp.x;
    x1 = (float)(vp.w + vp.x);
    y0 = (float)vp.y;
    y1 = (float)(vp.h + vp.y);

    float lo[3] = { 1e6f, 1e6f, 1e6f };
    float hi[3] = { -1e6f, -1e6f, -1e6f };
    static int corners[8][3] = { { 0, 1, 2 }, { 3, 1, 2 }, { 3, 4, 2 }, { 0, 4, 2 },
                                 { 0, 1, 5 }, { 3, 1, 5 }, { 3, 4, 5 }, { 0, 4, 5 } };
    const float *b = &bbox.min.x;
    for (int c = 0; c < 8; c++) {
        float in[3], p[3];
        for (int k = 0; k < 3; k++) in[k] = b[corners[c][k]];
        dev->Project((Vec3 *)p, (const Vec3 *)in);
        if (p[2] < 0) {
            p[0] = x1 + x0 - p[0];
            p[1] = y1 + y0 - p[1];
        }
        for (k = 0; k < 3; k++) {
            if (lo[k] > p[k]) lo[k] = p[k];
            if (hi[k] < p[k]) hi[k] = p[k];
        }
    }
    if (lo[0] > x1) return 0;
    if (hi[0] < x0) return 0;
    if (lo[1] > y1) return 0;
    if (hi[1] < y0) return 0;
    if (cam->zfar < lo[2]) return 0;
    if (cam->znear > hi[2]) return 0;
    return 1;
}
