// Matching decompilation: the 3DGE's string, fatal error, scene nodes with their start-up objects, and the nodes' debug
// axes (3D engine, /O2 /G6 without /Oa; orig 0x45B110-0x45BE1F). Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py.
//
// One object in the original: it starts with VC6's vector destructor and constructor iterators (0x45B110, 0x45B150) and
// the debug axes come after Render, so the string, fatal error, node and debug parts are one file; the linker also
// pulls it from the engine's library as one member (tools/matching/pullsim.py). /O2 makes each function a COMDAT in the
// order VC6 emits them, which the linker keeps: Node's scalar deleting destructor comes right after the constructor
// (generated with the vtable there), as in the original. The sprite quad's functions are in spritequad3dge.cpp. Vec3 is
// the look-at's (constructors and a destructor; no /GX here, so no code for them) and the 3x3 product a NodeMatrix
// member (Matrix's destructor would be called on its local). String's assignment needs the file without /Oa (with it
// the store of the new buffer sinks below strlen). GVertex's constructor is declared only: the debug axes build their
// static vertices by calls to the car code's out-of-line copy (0x409420). Vec3's assignment is written out (the debug
// axes' copies need it).
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <iostream.h>
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "color.h"
#include "color3.h"
#include "material.h"
#include "gvertex.h"
#include "extent.h"
#include "device.h"
#include "spritequad.h"

// The vector (its out-of-line functions are the car code's math module's, folded by the linker)
struct Vec3;
#include "vecfuncs.h"
// Vec3's members that the original has expanded in place in this file (vec3.h)
inline Vec3::Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
inline float Vec3::Length() const { return (float)sqrt(LenSq(*this)); }
// A matrix row: a vector and its fourth component
struct Row {
    Vec3 v;
    float w;
};
inline Extent::Extent()
{
    bbox.min.Zero();
    bbox.max.Zero();
    radius = 0;
    flags |= 3;     // original bug, kept: the other bits are never cleared
}
inline GVertex::~GVertex() {}
// A pair of vertices with an inline constructor (inferred, nothing here uses it): VC6 compiles it at its declaration
// and emits the vector constructor iterator there, which puts that copy second in the object as in the original
// (0x45B150, after the destructor iterator that GVertex's inline destructor brings, 0x45B110)
struct GVertexPair {
    GVertex v[2];
    GVertexPair() {}
};
struct Matrix {
    float m[4][4];
    ~Matrix();                                              // orig 0x409480 (empty, folded)
};
// The node's matrices: assigned from the math module's values, but without a destructor (the node's
// destructor destroys none, while the constructor's temporaries are destroyed by a call)
struct NodeMatrix {
    float m[4][4];
    void operator=(const Matrix &a);                        // orig 0x409700 (folded with Matrix's)
    void Mul3(const NodeMatrix &b);                         // orig 0x45B830 (other files: Matrix::Mul3)
    Row &operator[](int i) { return *(Row *)m[i]; }         // a row: its vector and fourth component
};

// A scene-graph node (0x134 bytes; the subclasses follow)
struct Node {
    int type;               // +0x04
    unsigned int flags;     // +0x08 bit 0 hidden, bit 1 skip children
    Node *scene;            // +0x0C the root (a scene points to itself)
    Node *next;             // +0x10 next sibling
    Node *prev;             // +0x14
    Node *parent;           // +0x18
    Node *child;            // +0x1C first child
    Node *target;           // +0x20 look-at target
    String name;            // +0x24
    Node *render_next;      // +0x28 the scene's per-frame lists
    int light_mask;         // +0x2C lit only by lights whose mask overlaps it
    int render_mode;        // +0x30 2 solid, 1 wireframe, 0 skipped
    int debug_draw;         // +0x34
    Extent ext;             // +0x38 flags (bit 1: cull by bounding sphere), bounding box, radius
    Vec3 pos;               // +0x58
    Vec3 pivot;             // +0x64
    NodeMatrix rot;         // +0x70 local rotation
    NodeMatrix world;       // +0xB0
    NodeMatrix view;        // +0xF0 driver-side
    unsigned int unused130; // +0x130
    Node();
    virtual ~Node();
    virtual int Prepare();
    virtual int Render(Device *dev, Node *camera);
    void LookAt(const Vec3 &target, const Vec3 &down);      // orig 0x45B5B0
    void LookAtNode(Node *target);                          // orig 0x45B7C0
    int AttachTo(Node *p);
    int Detach();
    void SetSceneTree(Node *first, Node *s);
    void SetTarget(Node *t);
    void DrawAxes(Device *dev, float len);
    void DrawPivotAxes(Device *dev, float len);
};

// The reciprocal square roots by the top mantissa bits (f = 0.5 .. 2.0): the bits of 1 / sqrt(f), cut to the top 12
// mantissa bits (rounded up from three quarters), without the exponent. Nothing in ar.bin reads the table; the driver
// has its own
int g_unused_data_5BDA18;           // 0x5BDA18 nothing refers to it
unsigned int g_isqrt[0x2000];       // 0x5BDA1C

struct InvSqrtTable {
    InvSqrtTable();
    int unused;             // 4 bytes in the original's .bss
};

// orig 0x45B180
String::String()
{
    str = 0;
}

// orig 0x45B190
String::~String()
{
    delete str;
}

// orig 0x45B1A0: the old text is freed first, so assigning a string its own text reads freed memory
void String::operator=(const char *s)
{
    delete str;
    str = new char[strlen(s) + 1];
    strcpy(str, s);
}

// orig 0x45B1F0: an empty string reads "NULL"
const char *String::c_str() const
{
    if (!str) return "NULL";
    return str;
}

// orig 0x45B200: a copy of another string's text (the old text is not freed; an empty string, str 0, would crash it).
// The text pointer is read once (without /Oa VC6 reloads s.str after the store otherwise).
void String::Copy(const String &s)
{
    const char *t = s.str;
    str = new char[strlen(t) + 1];
    strcpy(str, t);
}

// orig 0x45B250: e.g. "3DGE: File '%s' not found": the message on cout, then exit(1). Original quirk kept: an
// overlong message overflows the 256-byte buffer.
void Fatal3DGE(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    cout << buf << endl << flush;
    exit(1);
}

// orig 0x45B2B0 (its initialiser) and 0x45B2C0 (the constructor call): both are tail calls (jmp)
InvSqrtTable g_make_isqrt;          // 0x5C5A1C
// .bss nothing refers to (the original's; their names put them in its order)
int g_unused_quad_5C5AAC[4];        // 0x5C5AAC
int g_unused_obj_5C5B40[2];         // 0x5C5B40
int g_unused_5C5BB8[2] = {0};       // 0x5C5BB8 (zero-initialised: after the rest)

// orig 0x45B2D0: two float variables punned through their addresses (each its own slot; an unsigned bit
// pattern shared the result's slot); i is set before the pointer. Entry 0x1000 (f = 1.0, which rounds to 0 here)
// is set afterwards.
InvSqrtTable::InvSqrtTable()
{
    int i;
    unsigned int *t;
    for (i = 0, t = g_isqrt; i < 0x2000; i++) {
        float f, r;
        *(unsigned int *)&f = (i | 0x7E000) << 11;
        r = (float)(1.0 / sqrt(f));
        *t++ = (*(unsigned int *)&r + 0x200) & 0x7FF800;
    }
    g_isqrt[0x1000] = 0x7FF800;
}

// orig 0x45B330: the matrices to identity through a scale(1, 1, 1) temporary. The extent (the inline constructor
// of the member) and the vectors are zeroed through Vec3::Zero: with plain member stores VC6 hoists the flags load
// and the call's pushes above them.
Node::Node()
{
    pos.Zero();
    pivot.Zero();
    rot = ScaleMatrix(1.0f, 1.0f, 1.0f);
    world = ScaleMatrix(1.0f, 1.0f, 1.0f);
    view = ScaleMatrix(1.0f, 1.0f, 1.0f);
    type = 0;
    scene = 0;
    next = 0;
    prev = 0;
    parent = 0;
    child = 0;
    target = 0;
    debug_draw = 0;
    flags = 0;
    render_mode = 2;
    light_mask = -1;
}

// orig 0x45B460 (its scalar deleting destructor is orig 0x45B440): out of the parent's children, the name freed.
// Original bug, kept: its own children aren't detached, so their parent pointers dangle and their later Detach reads
// freed memory (GameMain's delete scene2)
Node::~Node()
{
    Detach();
}

// orig 0x45B480: this node as the first child of p (out of its old place first)
int Node::AttachTo(Node *p)
{
    if (!p) return 0;
    if (parent || prev || next || scene) Detach();
    if (p->child) p->child->prev = this;
    next = p->child;
    p->child = this;
    parent = p;
    prev = 0;
    scene = p->scene;
    SetSceneTree(child, scene);
    return 1;
}

// orig 0x45B4F0: out of the parent's children; 0 when there is no parent
int Node::Detach()
{
    if (!parent) return 0;
    SetSceneTree(child, 0);
    scene = 0;
    if (this == parent->child) {
        parent->child = next;
    } else if (!next) {
        prev->next = 0;
    } else {
        prev->next = next;
        next->prev = prev;
    }
    parent = 0;
    prev = 0;
    next = 0;
    return 1;
}

// orig 0x45B570: the scene of first, its siblings and all their descendants
void Node::SetSceneTree(Node *first, Node *s)
{
    for (Node *n = first; n; n = n->next) {
        n->scene = s;
        SetSceneTree(n->child, s);
    }
}

// orig 0x45B5A0: the look-at target
void Node::SetTarget(Node *t)
{
    target = t;
}

// An inline identity: Node::LookAt's stand-in for the original's operand order (see there)
template <class T> inline T Same(T x) { return x; }

// orig 0x45B5B0: the forward row towards the target, then right = forward x down and up = forward x right (down: the
// parameter; the caller passes (0, -1, 0)), each normalised (a zero vector or one longer than 2 after normalising is
// zeroed). Original bug kept: a zero right vector resets forward instead; and the axes are the world's but go into the
// local rotation, right only while the parent isn't rotated. The differences go through locals and the zero checks
// compare a float. The squared length in a local (len2), fwd.y through a reference from the cross product on and fwd.z
// through another in right.x; these load fwd first in every product, as the original. right.x in u.y still goes through
// an inline identity.
void Node::LookAt(const Vec3 &target, const Vec3 &down)
{
    Vec3 &right = rot[0].v;
    Vec3 &u = rot[1].v;
    Vec3 &fwd = rot[2].v;
    float dx = target.x - world[3].v.x;
    float dy = target.y - world[3].v.y;
    float dz = target.z - world[3].v.z;
    fwd.x = dx;
    fwd.y = dy;
    fwd.z = dz;
    float len2 = dx * dx + dy * dy + dz * dz;
    if ((float)sqrt(len2) == 0) {
        fwd.x = 1.0f;
        fwd.y = 0;
        fwd.z = 0;
    }
    float l = fwd.Length();
    if (l == 0) {
        fwd.x = fwd.y = fwd.z = 0;
    } else {
        fwd.Set(fwd * (1.0f / l));
        if (fwd.Length() <= 0) fwd.x = fwd.y = fwd.z = 0;
        if (fwd.Length() > 2) fwd.x = fwd.y = fwd.z = 0;
    }
    float &fy = fwd.y;
    const float &fz = fwd.z;
    right.x = down.z * fy - down.y * fz;
    right.y = down.x * fwd.z - down.z * fwd.x;
    right.z = down.y * fwd.x - down.x * fy;
    if ((float)sqrt(right.x * right.x + right.y * right.y + right.z * right.z) == 0) {
        fwd.x = 1.0f;
        fy = 0;
        fwd.z = 0;
    }
    l = right.Length();
    if (l == 0) {
        right.x = right.y = right.z = 0;
    } else {
        right *= 1.0f / l;
        if (right.Length() <= 0) right.x = right.y = right.z = 0;
        if (right.Length() > 2) right.x = right.y = right.z = 0;
    }
    u.x = right.z * fy - fwd.z * right.y;
    u.y = fwd.z * Same(right.x) - right.z * fwd.x;
    u.z = fwd.x * right.y - right.x * fy;
    u.Normalize();
}

// orig 0x45B7C0: towards another node's world position; the down vector is a static (its atexit destructor, orig
// 0x45B820, is empty)
void Node::LookAtNode(Node *target)
{
    static Vec3 axis(0, -1.0f, 0);
    LookAt(target->world[3].v, axis);
}

// orig 0x45B830: this = this * b on the 3x3 part, through a local (the copy back as plain moves)
void NodeMatrix::Mul3(const NodeMatrix &b)
{
    NodeMatrix r;
    r.m[0][0] = m[0][0] * b.m[0][0] + m[0][1] * b.m[1][0] + m[0][2] * b.m[2][0];
    r.m[0][1] = m[0][0] * b.m[0][1] + m[0][1] * b.m[1][1] + m[0][2] * b.m[2][1];
    r.m[0][2] = m[0][0] * b.m[0][2] + m[0][1] * b.m[1][2] + m[0][2] * b.m[2][2];
    r.m[1][0] = m[1][0] * b.m[0][0] + m[1][1] * b.m[1][0] + m[1][2] * b.m[2][0];
    r.m[1][1] = m[1][0] * b.m[0][1] + m[1][1] * b.m[1][1] + m[1][2] * b.m[2][1];
    r.m[1][2] = m[1][0] * b.m[0][2] + m[1][1] * b.m[1][2] + m[1][2] * b.m[2][2];
    r.m[2][0] = m[2][0] * b.m[0][0] + m[2][1] * b.m[1][0] + m[2][2] * b.m[2][0];
    r.m[2][1] = m[2][0] * b.m[0][1] + m[2][1] * b.m[1][1] + m[2][2] * b.m[2][1];
    r.m[2][2] = m[2][0] * b.m[0][2] + m[2][1] * b.m[1][2] + m[2][2] * b.m[2][2];
    m[0][0] = r.m[0][0];
    m[0][1] = r.m[0][1];
    m[0][2] = r.m[0][2];
    m[1][0] = r.m[1][0];
    m[1][1] = r.m[1][1];
    m[1][2] = r.m[1][2];
    m[2][0] = r.m[2][0];
    m[2][1] = r.m[2][1];
    m[2][2] = r.m[2][2];
}

// orig 0x45B960: nothing to prepare
int Node::Prepare()
{
    return 0;
}

// orig 0x45B970: a plain node draws nothing
int Node::Render(Device *dev, Node *camera)
{
    return 0;
}

// orig 0x45B980: the x, y and z axes (red, green, blue) of length len from the origin; the material and the two
// vertices are statics (their atexit destructors are orig 0x45BB90 and 0x45BB60)
void Node::DrawAxes(Device *dev, float len)
{
    if (!dev)
        return;
    else {
        static Material mat;
        dev->SetMaterial(&mat);
        static GVertex v[2];
        v[1].pos.x = len;
        v[0].pos.z = 0;
        v[0].pos.y = 0;
        v[0].pos.x = 0;
        v[0].c.r = 1.0f;
        v[0].c.g = 0;
        v[0].c.b = 0;
        v[1].c.r = 1.0f;
        v[1].c.g = 0;
        v[1].c.b = 0;
        v[1].pos.y = 0;
        v[1].pos.z = 0;
        dev->DrawLines(v, 2);
        v[0].c.r = 0;
        v[0].c.g = 1.0f;
        v[0].c.b = 0;
        v[1].c.r = 0;
        v[1].c.g = 1.0f;
        v[1].c.b = 0;
        v[1].pos.x = 0;
        v[1].pos.y = len;
        v[1].pos.z = 0;
        dev->DrawLines(v, 2);
        v[0].c.r = 0;
        v[0].c.g = 0;
        v[0].c.b = 1.0f;
        v[1].c.r = 0;
        v[1].c.g = 0;
        v[1].c.b = 1.0f;
        v[1].pos.x = 0;
        v[1].pos.y = 0;
        v[1].pos.z = len;
        dev->DrawLines(v, 2);
    }
}

// orig 0x45BBA0: the same axes from the pivot; their statics' atexit destructors are orig 0x45BDE0 and 0x45BE10.
// The x and y end points go through Vec3::Set, the z one through operator+ (the same local, reused).
void Node::DrawPivotAxes(Device *dev, float len)
{
    if (!dev) {
        return;
    }
    static Material line_mat;
    dev->SetMaterial(&line_mat);
    static GVertex v[2];
    const Vec3 &p = pivot;
    Vec3 t;
    v[0].pos = p;
    v[0].c.r = 1.0f;
    v[0].c.g = 0;
    v[0].c.b = 0;
    v[1].c.r = 1.0f;
    v[1].c.g = 0;
    v[1].c.b = 0;
    t.Set(len + p.x, p.y, p.z);
    v[1].pos = t;
    dev->DrawLines(v, 2);
    v[0].c.r = 0;
    v[0].c.g = 1.0f;
    v[0].c.b = 0;
    v[1].c.r = 0;
    v[1].c.g = 1.0f;
    v[1].c.b = 0;
    t.Set(p.x, len + p.y, p.z);
    v[1].pos = t;
    dev->DrawLines(v, 2);
    v[0].c.r = 0;
    v[0].c.g = 0;
    v[0].c.b = 1.0f;
    v[1].c.r = 0;
    v[1].c.g = 0;
    v[1].c.b = 1.0f;
    t.x = 0;
    t.y = 0;
    t.z = len;
    v[1].pos.Set(p + t);
    dev->DrawLines(v, 2);
}
