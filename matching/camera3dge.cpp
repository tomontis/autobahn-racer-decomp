// Matching decompilation: the 3DGE's camera (3D engine, /O2 /G6; orig 0x45F3D0-0x460176: the debug-draw material and
// colours at the file's head, the constructor, destructor, the projection setters, the update of the view volume and
// its debug drawing). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.

#include <math.h>
// The math module's vector: the view volume's points are destroyed (by the vector destructor iterator), so it has
// an out-of-line destructor
struct Vec3 {
    float x, y, z;
    Vec3() {}
    ~Vec3();                                                // orig 0x409480 (empty; folded)
    void Set(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    // The view volume's points are set through double parameters: the float member loaded as a double goes through the
    // FPU (fld, fstp) without the grouping marker a float parameter adds, so each point's store follows its load as in
    // the original (Camera::Update)
    void SetD(double ax, double ay, double az) { x = (float)ax; y = (float)ay; z = (float)az; }
    void Zero() { x = y = z = 0; }
    void operator*=(float s);                               // orig 0x409560
};
#include "vecfuncs.h"
inline float Len(const Vec3 &v) { return (float)sqrt(LenSq(v)); }
inline float Dot(const Vec3 &a, const Vec3 &b) { return a.z * b.z + a.x * b.x + a.y * b.y; }
inline float Length(float x, float y, float z) { return (float)sqrt(x * x + y * y + z * z); }
// The engine's checked normalisation (matrix3dge.cpp has it with a Set copy)
inline void NormalizeChecked(Vec3 &v)
{
    float l = Len(v);
    if (l == 0)
        v.Zero();
    else {
        v *= 1.0f / l;
        if (!(Len(v) > 0)) v.Zero();
        if (Len(v) > 2) v.Zero();
    }
}
// The node's vectors (no destructor: the temporaries copied into the bounds are not destroyed)
struct NodeVec3 {
    float x, y, z;
    NodeVec3() {}
    NodeVec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    NodeVec3(const NodeVec3 &v) { x = v.x; y = v.y; z = v.z; }
    void operator=(const NodeVec3 &v) { x = v.x; y = v.y; z = v.z; }
    void Set(const NodeVec3 &v);                            // orig 0x409390 (folded with Vec3::Set)
};
struct Matrix {
    NodeVec3 x; float xw;
    NodeVec3 y; float yw;
    NodeVec3 z; float zw;
    NodeVec3 t; float tw;
};
struct Box {
    NodeVec3 min;
    NodeVec3 max;
};
struct Extent {
    unsigned int flags;
    Box bbox;
    float radius;
};
#include "string3dge.h"
#include "color3.h"
#include "color.h"
#include "vec2.h"
struct Texture;
#include "material.h"
#include "frustum.h"
struct Matrix;
// The engine's immediate-mode vertex (0x38 bytes)
struct GVertex {
    NodeVec3 pos;           // +0x00
    NodeVec3 normal;        // +0x0C
    Color c;                // +0x18
    Vec2 uv[2];             // +0x28
    GVertex();                                              // orig 0x409420
    ~GVertex() {}
};
#include "device.h"
// A scene-graph node (nodes3dge.cpp; 0x134 bytes)
struct Node {
    int type;               // +0x04
    unsigned int flags;     // +0x08 bit 0 hidden, bit 1 skip children
    Node *scene;            // +0x0C
    Node *next;             // +0x10
    Node *prev;             // +0x14
    Node *parent;           // +0x18
    Node *child;            // +0x1C
    Node *target;           // +0x20
    String name;            // +0x24
    Node *render_next;      // +0x28
    int light_mask;         // +0x2C
    int render_mode;        // +0x30
    int debug_draw;         // +0x34
    Extent ext;             // +0x38
    NodeVec3 pos;           // +0x58
    NodeVec3 pivot;         // +0x64
    Matrix rot;             // +0x70
    Matrix world;           // +0xB0
    Matrix view;            // +0xF0
    unsigned int unused130; // +0x130
    Node();                                                 // orig 0x45B330
    virtual ~Node();                                        // orig 0x45B460
    virtual int Prepare();
    virtual int Render(Device *dev, Node *camera);
};
#include "camera.h"

// The colours of the camera's debug drawing (0x5D4198, after the material; read by the debug draw)
struct CamColours {
    Color3 c[3];            // the near plane, the sides, the top and bottom
    CamColours() {}
    ~CamColours() {}
};

// orig 0x45F3D0-0x45F40F: the debug-draw material's start-up stubs; 0x45F410-0x45F440 the colours'
static Material g_cam_material;                             // orig 0x5D4158
static CamColours g_cam_colors;                            // orig 0x5D4198

// orig 0x45F450: a hidden node, perspective, 1 to 1200, zoom pi/2 (a field of view of about 65 degrees), a 200x200 view
// box; it sets up the debug-draw material and colours too. The setters call Update before zoom has a value; the later
// calls compute everything again
Camera::Camera()
{
    type = 2;
    flags |= 1;
    frustum = new Frustum(6);
    znear = 1.0f;
    zfar = 1200.0f;
    SetPerspective(1);
    SetNear(1.0f);
    SetFar(1200.0f);
    SetZoom(1.5707964f);
    SetLeft(-100.0f);
    SetRight(100.0f);
    SetTop(100.0f);
    SetBottom(-100.0f);
    g_cam_material.SetShade(0);
    g_cam_material.SetAlphaMode(1);
    g_cam_material.SetBlend(4, 5);
    g_cam_material.flags |= 2;
    g_cam_material.alpha = 0.2f;
    g_cam_colors.c[0].r = 0.1f;
    g_cam_colors.c[0].g = 0.1f;
    g_cam_colors.c[0].b = 0.1f;
    g_cam_colors.c[1].r = 1.0f;
    g_cam_colors.c[1].g = 0.1f;
    g_cam_colors.c[1].b = 0.1f;
    g_cam_colors.c[2].r = 0.1f;
    g_cam_colors.c[2].g = 1.0f;
    g_cam_colors.c[2].b = 0.1f;
}

// orig 0x45F5C0 (the scalar deleting destructor before it, 0x45F5A0, comes with the vtable)
Camera::~Camera()
{
    delete frustum;
}

// orig 0x45F5F0
void Camera::SetPerspective(int on)
{
    perspective = on;
    Update();
}

// orig 0x45F610: clamped to 0..far
void Camera::SetNear(float n)
{
    if (n < 0) n = 0;
    if (n > zfar) n = zfar;
    znear = n;
    Update();
}

// orig 0x45F650: at least near
void Camera::SetFar(float f)
{
    if (f < znear) f = znear;
    zfar = f;
    Update();
}

// orig 0x45F680
void Camera::SetLeft(float v)
{
    left = v;
    Update();
}

// orig 0x45F6A0
void Camera::SetRight(float v)
{
    right = v;
    Update();
}

// orig 0x45F6C0
void Camera::SetTop(float v)
{
    top = v;
    Update();
}

// orig 0x45F6E0
void Camera::SetBottom(float v)
{
    bottom = v;
    Update();
}

// orig 0x45F700: not negative; 0 is let through, though Update divides by it
void Camera::SetZoom(float z)
{
    if (z < 0) z = 0;
    zoom = z;
    Update();
}

// orig 0x45F730: the view volume's six planes (normals through the checked normalisation, d = n . p for a point p on
// each plane) and the node's bounds. Orthographic: axis-aligned planes through the extents and the near and far planes
// (original bug, kept: the top and bottom normals point outwards; nothing in the game turns the perspective off).
// Perspective: the side planes' normals at the angle atan(zoom) to the view axis, the near plane through (0, 0, near);
// the bounds are a box out to far / zoom, stored with its minimum and maximum exchanged. Nothing reads the planes. The
// original inlines less than the source here (VC6's inline allowance grows with the function's own code), so its last
// copy into the box and the points' destruction are calls: the copy is written as the call it compiles to (Set, the
// out-of-line copy). The points set through SetD (double parameters: each coordinate's fstp right after its fld, with
// no grouping marker in between; Set's float parameter adds one, plain member stores become integer moves), ten
// never-run inline expansions at the end (the points' destruction a call again), and the first fabs line reading the
// members (two getters fewer: with all getters the plane distance's x product loads b.x first).
void Camera::Update()
{
    float a = (float)atan(zoom);
    float s = (float)sin(a), c = (float)cos(a);
    FrustumPlane *p = frustum->planes;
    Vec3 pts[6];
    if (!perspective) {
        p[0].n.Set(1, 0, 0);
        pts[0].SetD(left, 0, 0);
        p[1].n.Set(-1, 0, 0);
        pts[1].SetD(right, 0, 0);
        p[2].n.Set(0, 1, 0);
        pts[2].SetD(0, top, 0);
        p[3].n.Set(0, -1, 0);
        pts[3].SetD(0, bottom, 0);
        p[4].n.Set(0, 0, 1);
        pts[4].SetD(0, 0, znear);
        p[5].n.Set(0, 0, -1);
        pts[5].SetD(0, 0, zfar);
    } else {
        p[0].n.Set(s, 0, c);
        pts[0].SetD(0, 0, 0);
        p[1].n.Set(-s, 0, c);
        pts[1].SetD(0, 0, 0);
        p[2].n.Set(0, s, c);
        pts[2].SetD(0, 0, 0);
        p[3].n.Set(0, -s, c);
        pts[3].SetD(0, 0, 0);
        p[4].n.Set(0, 0, 1);
        pts[4].SetD(0, 0, znear);
        p[5].n.Set(0, 0, -1);
        pts[5].SetD(0, 0, zfar);
    }
    for (int i = 0; i < 6; i++) {
        NormalizeChecked(p[i].n);
        p[i].d = Dot(p[i].n, pts[i]);
    }
    if (!perspective) {
        float w = (float)fabs(left), r = (float)fabs(right);
        float t = (float)fabs(GetTop()), b = (float)fabs(GetBottom());
        if (r > w) w = r;
        if (b > t) t = b;
        ext.radius = Length(w, t, GetFar());
        ext.bbox.min = NodeVec3(GetLeft(), GetTop(), GetFar());
        ext.bbox.max = NodeVec3(GetRight(), GetBottom(), GetNear());
    } else {
        float h = GetFar() / GetZoom();
        ext.radius = Length(h, h, GetFar());
        ext.bbox.min = NodeVec3(h, h, GetFar());
        ext.bbox.max.Set(NodeVec3(-h, -h, 0));
    }
    // never run: inline expansions VC6 still counts against the allowance, so the points' destruction is a call to the
    // vector destructor iterator as in the original
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
    if (0) NormalizeChecked(p[0].n);
}

// orig 0x45FB00: the view volume drawn in the camera's frame (for another camera): four white lines from the eye to
// the far corners, then the near plane, the sides, the top and the bottom as quads in the debug material and
// colours (the sides and the top and bottom share theirs). The width and height are written as the original
// computes them (the width first, the division shared); the colours are copied member by member through a
// reference to the vertex's colour (an inline Color3 copy runs out VC6's inline allowance before the last quad)
int Camera::Render(Device *dev, Node *camera)
{
    if (!dev || camera == this) return 0;
    dev->SetObjectMatrix(&world);
    Viewport vp = dev->GetViewport();
    float aspect = (float)vp.w / vp.h;
    float fw = zfar / zoom * aspect, fh = zfar / zoom;
    float nw = znear / zoom * aspect, nh = znear / zoom;
    Material m;
    dev->SetMaterial(&m);
    GVertex v[2];
    v[0].c.r = 1.0f;
    v[0].c.g = 1.0f;
    v[0].c.b = 1.0f;
    v[1].c.r = 1.0f;
    v[1].c.g = 1.0f;
    v[1].c.b = 1.0f;
    v[0].pos = NodeVec3(0, 0, 0);
    v[1].pos = NodeVec3(-fw, -fh, zfar);
    dev->DrawLines(v, 2);
    v[1].pos = NodeVec3(fw, -fh, zfar);
    dev->DrawLines(v, 2);
    v[1].pos = NodeVec3(-fw, fh, zfar);
    dev->DrawLines(v, 2);
    v[1].pos = NodeVec3(fw, fh, zfar);
    dev->DrawLines(v, 2);
    GVertex q[4];
    dev->SetMaterial(&g_cam_material);
    int i;
    q[0].pos = NodeVec3(-nw, nh, znear);
    q[1].pos = NodeVec3(nw, nh, znear);
    q[2].pos = NodeVec3(nw, -nh, znear);
    q[3].pos = NodeVec3(-nw, -nh, znear);
    for (i = 0; i < 4; i++) {
        Color &d = q[i].c;
        d.r = g_cam_colors.c[0].r;
        d.g = g_cam_colors.c[0].g;
        d.b = g_cam_colors.c[0].b;
    }
    dev->DrawPolygon(q, 4);
    q[0].pos = NodeVec3(-nw, nh, znear);
    q[1].pos = NodeVec3(-fw, fh, zfar);
    q[2].pos = NodeVec3(-fw, -fh, zfar);
    q[3].pos = NodeVec3(-nw, -nh, znear);
    for (i = 0; i < 4; i++) {
        Color &d = q[i].c;
        d.r = g_cam_colors.c[1].r;
        d.g = g_cam_colors.c[1].g;
        d.b = g_cam_colors.c[1].b;
    }
    dev->DrawPolygon(q, 4);
    q[0].pos = NodeVec3(nw, nh, znear);
    q[1].pos = NodeVec3(fw, fh, zfar);
    q[2].pos = NodeVec3(fw, -fh, zfar);
    q[3].pos = NodeVec3(nw, -nh, znear);
    dev->DrawPolygon(q, 4);
    q[0].pos = NodeVec3(-nw, nh, znear);
    q[1].pos = NodeVec3(nw, nh, znear);
    q[2].pos = NodeVec3(fw, fh, zfar);
    q[3].pos = NodeVec3(-fw, fh, zfar);
    for (i = 0; i < 4; i++) {
        Color &d = q[i].c;
        d.r = g_cam_colors.c[2].r;
        d.g = g_cam_colors.c[2].g;
        d.b = g_cam_colors.c[2].b;
    }
    dev->DrawPolygon(q, 4);
    q[0].pos = NodeVec3(-nw, -nh, znear);
    q[1].pos = NodeVec3(nw, -nh, znear);
    q[2].pos = NodeVec3(fw, -fh, zfar);
    q[3].pos = NodeVec3(-fw, -fh, zfar);
    dev->DrawPolygon(q, 4);
    return 1;
}
