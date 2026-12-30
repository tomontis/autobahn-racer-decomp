// Matching decompilation: the 3DGE's scene (3D engine, /O2 /G6; orig 0x45EA40-0x45F3C7: the scene root, its fog, the
// per-frame world-matrix update, target tracking, culling into the render lists and the render pass). Visual C++ 6.0
// SP4, compared with ar.bin by tools/matching/cmpfn.py.

#include <math.h>
#include "color3.h"
struct Vec3 {
    float x, y, z;
    Vec3() {}
    Vec3(float ax, float ay, float az);                     // out of line (orig 0x409490, folded with Vec3::Set)
    Vec3(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    void Zero() { x = y = z = 0; }
    void operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    Vec3 operator-(const Vec3 &b) const { Vec3 r; r.x = x - b.x; r.y = y - b.y; r.z = z - b.z; return r; }
    Vec3 Minus(const Vec3 &b) const { return Vec3(x - b.x, y - b.y, z - b.z); }
    Vec3 operator-() const { return Vec3(-x, -y, -z); }
    Vec3 Neg() const;                                       // orig 0x4094D0 (intro.cpp's operator-())
    int IsZero() const { return x == 0 && y == 0 && z == 0; }    // expanded inline
};
// A 4x4 matrix as four rows (matrix3dge.cpp): the node's matrices, without a destructor
struct MathMatrix;
struct Matrix {
    Vec3 x; float xw;
    Vec3 y; float yw;
    Vec3 z; float zw;
    Vec3 t; float tw;
    Matrix() {}
    // the matrix as rows of four floats: the copy and the product read and write through it (with pointer locals
    // instead, VC6 keeps one more address register in the root branch's last copy of UpdateWorld and spills the node)
    float (*M())[4] { return (float (*)[4])this; }
    const float (*M() const)[4] { return (const float (*)[4])this; }
    Matrix(const Matrix &a);
    // orig 0x409700 out of line: row by row
    void operator=(const Matrix &a)
    {
        for (int i = 0; i < 4; i++) {
            M()[i][0] = a.M()[i][0];
            M()[i][1] = a.M()[i][1];
            M()[i][2] = a.M()[i][2];
            M()[i][3] = a.M()[i][3];
        }
    }
    void operator=(const MathMatrix &a);                    // orig 0x409700 (intro.cpp's out-of-line copy)
    MathMatrix operator*(const Matrix &b) const;            // orig 0x409740 (intro.cpp)
};
// The math module's matrix values (destroyed by a call)
struct MathMatrix : Matrix {
    MathMatrix();                                           // orig 0x409470 (empty; folded)
    ~MathMatrix();                                          // orig 0x409480 (empty; folded)
};
// The product as the engine's header has it inline (a math value copied out into the node's type). The sum's terms
// are canonicalised by VC6; which of them is loaded first follows the operands' symbols (see UpdateWorld)
inline Matrix Product(const Matrix &a, const Matrix &b)
{
    MathMatrix r;
    float (*d)[4] = (float (*)[4])&r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += b.M()[k][j] * a.M()[i][k];
            d[i][j] = s;
        }
    return r;
}
MathMatrix TranslationMatrix(float tx, float ty, float tz);    // orig 0x409910 (intro.cpp)
// orig 0x4098E0 out of line
inline MathMatrix TranslationMatrix(const Vec3 &t) { return TranslationMatrix(t.x, t.y, t.z); }
#include "extent.h"
#include "string3dge.h"
struct Fog;
#include "device.h"
#include "node.h"
#include "fog.h"
#include "camera.h"
#include "light.h"
#include "vecfuncs.h"
inline float Len(const Vec3 &v) { return (float)sqrt(LenSq(v)); }
inline float Dot(const Vec3 &a, const Vec3 &b) { return a.z * b.z + a.y * b.y + a.x * b.x; }
inline float Length(const Vec3 &v) { return (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
void UpdateWorld(Node *first);                              // orig 0x45EB20
void UpdateTargets(Node *first);

#include "scene.h"

Node *g_update_scene = 0;                                   // orig 0x5D4154 (zero-initialised: after the others in .bss); nothing reads it
Camera *g_cull_camera;                                      // orig 0x5D4150
float g_cull_maxr;                                          // orig 0x5D414C the largest radius in the render list

// orig 0x45EA40: the fog's defaults (grey, off, from depth 0.5 to 1 in the depth buffer's units)
Fog::Fog()
{
    r = 0.5f;
    g = 0.5f;
    b = 0.5f;
    mode = 0;
    start = 0.5f;
    end = 1.0f;
    density = 0.005f;
}

// orig 0x45EA70: named "scene", its own root, ambient light 0.1
Scene::Scene()
{
    type = 1;
    scene = this;
    name = "scene";
    ambient.r = 0.1f;
    ambient.g = 0.1f;
    ambient.b = 0.1f;
    debug_mask = 0xFFFF;
}

// orig 0x45EAF0 (the scalar deleting destructor before it, 0x45EAD0, comes with the vtable)
Scene::~Scene()
{
}

// orig 0x45EB00: the frame's world matrices, twice: the first pass aims the nodes with a target after their own matrices
// are made, the second uses the new rotations
int Scene::Update()
{
    g_update_scene = this;
    UpdateWorld(this);
    UpdateTargets(this);
    return 1;
}

// orig 0x45EB20: the world matrices of first, its siblings and their subtrees: a root turns about its pivot (its
// position is not used), a child is then placed at its position in its parent's frame. Nodes with a target are re-aimed
// after their own matrix and before their children's. The root's products and copies are expanded (VC6's inline
// allowance) and their results are never destroyed, while the math values are (the translations, the product's local):
// hence two matrix types and Product() returning the node's; the child branch's products, negation, translations and
// copies are calls (operator=(const MathMatrix &) and Neg() are declarations of intro.cpp's 0x409700 and 0x4094D0).
// What placed each part:
// - the loop walks the parameter, with the node a copy: the original loads first straight into ebp;
// - the root's last copy and the products go through Matrix::M() (pointer locals cost a register there, and the
//   node is spilled; that also cost the tail merge of the root's last destructor call with the child branch's);
// - the first product reads tn through a reference: the sum's operand loaded first follows the operands' symbols
//   (tn itself, declared after n, puts n->rot first);
// - the child branch takes a reference to the parent's world before the pivot test (the original computes its
//   address once, in edi, for both cases);
// - the third translation is a temporary in the expression (called between the pushes of the products' operands),
//   the other two named locals computed first;
// - two dead copies before t0 end the inline allowance where the original's ends (the zero-pivot child's copy and
//   the translations are calls).
void UpdateWorld(Node *first)
{
    for (; first; first = first->next) {
        Node *n = first;
        if (!n->parent) {
            if (n->pivot.IsZero())
                n->world = n->rot;
            else {
                MathMatrix tn = TranslationMatrix(-n->pivot);
                MathMatrix tp = TranslationMatrix(n->pivot);
                const Matrix &t = tn;
                n->world = Product(Product(t, n->rot), tp);
            }
        } else {
            const Matrix &pw = n->parent->world;
            if (n->pivot.x == 0 && n->pivot.y == 0 && n->pivot.z == 0)
                n->world = n->rot * TranslationMatrix(n->pos) * pw;
            else {
                // never run: they end the inline allowance where the original's ends
                if (0) n->world = n->rot;
                if (0) n->world = n->rot;
                MathMatrix t0 = TranslationMatrix(n->pivot.Neg());
                MathMatrix t1 = TranslationMatrix(n->pivot);
                n->world = t0 * n->rot * t1 * TranslationMatrix(n->pos) * pw;
            }
        }
        if (n->target) n->LookAtNode(n->target);
        UpdateWorld(n->child);
    }
}

// orig 0x45EF30: the matrix copy constructor's out-of-line copy (row by row), after the world update that calls it
Matrix::Matrix(const Matrix &a) : x(a.x), xw(a.xw), y(a.y), yw(a.yw), z(a.z), zw(a.zw), t(a.t), tw(a.tw)
{
}

// orig 0x45EFA0: turns first and its siblings that have a target towards it, and computes the world matrices of
// everything below each of them again: LookAtNode changes only rot, after the first pass has already used it
void UpdateTargets(Node *first)
{
    for (Node *n = first; n; n = n->next) {
        if (n->target) n->LookAtNode(n->target);
        UpdateWorld(n->child);
    }
}

// orig 0x45EFD0: the visible nodes of first, its siblings and their subtrees pushed onto the scene's lists: cameras,
// objects and type 7 unless hidden (with ext.flags bit 1 culled by their sphere against the camera's, behind the camera
// and beyond its far plane), lights, sprites unless hidden, type 6; the largest radius of the render list is kept in
// g_cull_maxr. Children of nodes with flags bit 1 are skipped. The depth is kept negated (the original negates it in
// place for the far-plane test, before loading the far distance); the flag bits are read through inline getters (the
// not/test form) and the cases are in the original's layout order.
void Scene::CullTree(Node *first)
{
    for (Node *n = first; n; n = n->next) {
        switch (n->type) {
        case 6:
            n->render_next = list6;
            list6 = n;
            break;
        case 3:
            n->render_next = light_list;
            light_list = n;
            break;
        case 5:
            if (!n->Visible()) break;
            if (n->ext.radius > g_cull_maxr) g_cull_maxr = n->ext.radius;
            n->render_next = render_list;
            render_list = n;
            break;
        case 2:
        case 4:
        case 7:
            if (!n->Visible()) break;
            if (n->ext.flags & 2) {
                Vec3 d = n->world.t.Minus(g_cull_camera->world.t);
                if (Len(d) > g_cull_camera->ext.radius + n->ext.radius) break;
                float behind = -Dot(d, g_cull_camera->world.z);
                if (behind > n->ext.radius) break;
                if (!(-behind <= g_cull_camera->zfar + n->ext.radius)) break;
            }
            if (n->ext.radius > g_cull_maxr) g_cull_maxr = n->ext.radius;
            n->render_next = render_list;
            render_list = n;
            break;
        }
        if (n->ChildrenVisible()) CullTree(n->child);
    }
}

// The length as Scene::Cull needs it. The multiplies by one are stand-ins that VC6 folds after it has chosen the
// operand order: the double one leaves z in a stack slot, the two on y square it first and keep y on the x87 stack
inline float LengthVz(const Vec3 &v)
{
    float x = v.x, y = v.y, z = (float)((double)v.z * 1.0);
    return (float)sqrt((y * 1.0f) * (y * 1.0f) + z * z + x * x);
}

// orig 0x45F1B0: the render, light and type-6 lists rebuilt for the camera; then the directional lights, and of the
// others those whose sphere reaches within twice the largest object radius plus the camera's, are kept (a temporary
// light node is the kept list's head). The original keeps the difference's z in a stack slot and multiplies it from
// there, after y*y. Through LengthVz's folded multiplies by one.
int Scene::Cull(Camera *cam)
{
    g_cull_camera = cam;
    g_cull_maxr = 0;
    render_list = 0;
    light_list = 0;
    list6 = 0;
    CullTree(this);
    float lim = g_cull_maxr + g_cull_maxr + cam->ext.radius;
    Light head;
    head.render_next = 0;
    Node *l = light_list;
    while (l) {
        Node *next = l->render_next;
        if (!(l->ext.flags & 2)
            || LengthVz(cam->world.t - l->world.t) < lim + l->ext.radius) {
            l->render_next = head.render_next;
            head.render_next = l;
        }
        l = next;
    }
    light_list = head.render_next;
    return 1;
}

// orig 0x45F2B0: the frame's render pass, for a camera of this scene: fog, ambient, the camera matrix and
// projection, then every node of the render list draws itself
int Scene::Draw(Device *dev, Camera *cam)
{
    if (!dev || !cam || cam->scene != this) return 0;
    dev->SetFog(&fog);
    dev->ambient = ambient;
    dev->SetCameraMatrix(&cam->world);
    if (cam->perspective)
        dev->SetPerspective(cam->GetZoom(), 1.0f, cam->GetNear(), cam->GetFar());
    else
        dev->SetOrtho(cam->GetLeft(), cam->GetTop(), cam->GetRight(), cam->GetBottom(), cam->GetNear(), cam->GetFar());
    drawn = 0;
    for (Node *n = render_list; n; n = n->render_next)
        n->Render(dev, cam);
    return 1;
}

// orig 0x45F3C0: a scene draws nothing itself
int Scene::Render(Device *dev, Node *camera)
{
    return 1;
}
