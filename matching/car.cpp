// Matching decompilation: the car code, one object in the original (car code: /Ox /Oa /GX, default CPU tuning;
// orig 0x401D30-0x40930F and its inline tail from 0x409310): the car object nodes, the wheel's control helpers, the
// wheels, the car body and its debug overlay, the physics and the car models, in the original's function order. Visual
// C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
// - Vec3's +, - and * are inline and never expanded (they return a Vec3, which has a destructor): VC6 counts them
//   as throwing until their out-of-line copy is compiled after their first user, so BlendByHeight's and
//   ProjectOut's calls store EH states and the later functions' don't. The copies are discarded at the link
//   (the vector operators linked are the ones at 0x401C60).
// - Set (0x409390) is defined here after ScaledDir, in a code section of its own: its copy sits in this object's
//   inline tail (after the wheel's copies, before the car's), and only ScaledDir, above the definition, calls it
//   as throwing. No inline Set does that (VC6 expands every one), and intro.cpp's code starts at 0x409490.
// - Stand-ins where one declaration can't give the original's code, each the same function under a second name
//   (symbols.tsv maps both): MulMayThrow (ScaledDir's last v * s, throwing), Scale and Cross (operator*=(float)
//   and SetCross as the functions after PhysicsStep call them, not throwing). MulAssign and NormalizeScaled are the
//   car models' inline *= and normalise (the file's operator*=(float) is the out-of-line 0x409560).
// - The inline tail (0x409310-0x40948F) is ostream<<, flush, ??_GWheel, WheelMark(), ~WheelMark(), Set, ??_GCar,
//   ~GVertex, GVertex(), and the folded empty constructor and destructor. WheelMark's are defined after the wheel's
//   constructor for that order. MathMatrix's constructor inline with 100 empty statements (see MathMatrix), so
//   PhysicsStep calls it and its copy follows GVertex's constructor. The original's PhysicsStep calls the empty
//   constructor once (0x40457A, MathMatrix xform here) and the empty destructor at every temporary, so VC6 would emit
//   the pair's copies with PhysicsStep's needs, right after GVertex's constructor (DebugVector's), if it had left an
//   inline constructor as a call there. Written inline in MathMatrix with none to two `do { } while (0);`, PhysicsStep
//   expands it and loses the call.
// - Frame slots that tie are ordered by VC6's running symbol numbers, so declarations added before a function can
//   flip them (CloneSkinned's `new` temporaries did in one build of this merge).

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <iostream.h>
#include "texcache.h"

struct Matrix;
struct Vec3;
struct DVec;
float LenSq(const Vec3 &v) throw();                         // orig 0x401CF0, cdecl

struct Vec3 {
    float x, y, z;
    Vec3() {}
    ~Vec3() {}
    Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    Vec3(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    Vec3(const DVec &v);                            // orig 0x4094B0 (intro.cpp; see DVec)
    void operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    void Set(const Vec3 &v);                        // orig 0x409390, defined after ScaledDir
    void SetCross(const Vec3 &a, const Vec3 &b);    // orig 0x409600
    void Cross(const Vec3 &a, const Vec3 &b) throw();       // orig 0x409600 (the same function, folded)

    void Assign(float ax, float ay, float az);      // orig 0x409A40
    Vec3 &Set(float ax, float ay, float az) throw();    // orig 0x409490, out of line
    Vec3 operator+(const Vec3 &b) const { return Vec3(x + b.x, y + b.y, z + b.z); }   // orig 0x401C60
    Vec3 operator-(const Vec3 &b) const { return Vec3(x - b.x, y - b.y, z - b.z); }   // orig 0x401C90
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }               // orig 0x401CC0
    Vec3 MulMayThrow(float s) const;                // orig 0x401CC0 too: operator*(float) as ScaledDir calls it
    Vec3 operator*(const Matrix &m) const;          // orig 0x4099D0
    // PhysicsStep stores EH states around *=(float) and SetCross, ProbeGround and GroundSlide none: in the original's
    // file they were throwing for the first and non-throwing for the later functions. Here a second, throw()
    // declaration of each (the same function; symbols.tsv maps both names) for ProbeGround and GroundSlide.
    void operator*=(float s);                       // orig 0x409560
    void Scale(float s) throw();                    // orig 0x409560 (the same function, folded)
    Vec3 operator-() const;                         // orig 0x4094D0
    void operator+=(const Vec3 &b);                 // orig 0x409500
    void operator-=(const Vec3 &b);                 // orig 0x409530
    void operator*=(const Matrix &m);               // orig 0x409590 (point times matrix)
    float Dot(const Vec3 &b) const { return x * b.x + y * b.y + z * b.z; }
    float LenXZ() const { return (float)sqrt(x * x + z * z); }
    float Length() const { return (float)sqrt(LenSq(*this)); }
    void Lerp(const Vec3 &a, const Vec3 &b, float t)
    {
        x = (b.x - a.x) * t + a.x;
        y = (b.y - a.y) * t + a.y;
        z = (b.z - a.z) * t + a.z;
    }
    void Normalize()
    {
        float l = Length();
        if (l == 0) {
            x = y = z = 0;
        } else {
            Set(*this * (1.0f / l));
            if (Length() <= 0) x = y = z = 0;
            if (Length() > 2) x = y = z = 0;
        }
    }
    void SetLerp(const Vec3 &a, const Vec3 &b, float t)
    {
        x = (b.x - a.x) * t + a.x;
        y = (b.y - a.y) * t + a.y;
        z = (b.z - a.z) * t + a.z;
    }
    void Blend(const Vec3 &b, float t)
    {
        x = (b.x - x) * t + x;
        y = (b.y - y) * t + y;
        z = (b.z - z) * t + z;
    }
    // An inline *= and normalise under other names, as this file's operator*=(float) is the out-of-line 0x409560 (the
    // inline *= takes &o->pos as this with mov/add, not lea)
    void MulAssign(float s) { *this = *this * s; }
    void NormalizeScaled()
    {
        float l = Length();
        if (l == 0) {
            x = y = z = 0;
        } else {
            Scale(1.0f / l);
            if (Length() <= 0) x = y = z = 0;
            if (Length() > 2) x = y = z = 0;
        }
    }
};
Vec3 Cross(const Vec3 &a, const Vec3 &b);           // orig 0x409640
Vec3 Normalized(const Vec3 &v);                     // orig 0x409690
struct MathMatrix;

struct Matrix {
    float m[4][4];      // rows 0-2: right, up, forward; row 3: translation
    Matrix &operator=(const Matrix &a)
    {
        for (int i = 0; i < 4; i++) {
            m[i][0] = a.m[i][0];
            m[i][1] = a.m[i][1];
            m[i][2] = a.m[i][2];
            m[i][3] = a.m[i][3];
        }
        return *this;
    }
    Vec3 &Row(int i) { return *(Vec3 *)m[i]; }
    void SetScale(float sx, float sy, float sz);    // orig 0x409830
    void Set(const Matrix &s);                      // orig 0x409700 (the out-of-line copy)
    MathMatrix operator*(const Matrix &b) const;    // orig 0x409740
};
#include "eulermatrix.h"
// The math module's matrix values (an empty constructor and destructor, the folded 0x409470/0x409480). The constructor
// is inline but too heavy to expand: 100 empty statements (PhysicsStep expands it with none to two, and some numbers,
// as 10, 200, 350 or 500, move CloneSkinned's tied slots through the file's label counter). PhysicsStep then calls it
// (0x40457A, as the original) and VC6 emits its copy with PhysicsStep's needs, after GVertex's constructor; the linker
// keeps that copy of the folded empty constructor, not CarHullPoint's (emitted with Car's constructor before ~GVertex),
// so the object's inline tail is at the original addresses (0x4093D0-0x40948F). The destructor's local: see PhysicsStep
#define EMPTY10 do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); \
                do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
#define EMPTY100 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10
struct MathMatrix : Matrix {
    MathMatrix() { EMPTY100 }
    ~MathMatrix() { Vec3 t; }
};
MathMatrix TranslationMatrix(const Vec3 &t);                // orig 0x4098E0
EulerMatrix FromEuler(float x, float y, float z);           // orig 0x45E0E0
Matrix ScaleMatrix(float sx, float sy, float sz) throw();   // orig 0x409890
Matrix FromAxisAngle(const Vec3 &axis, float angle);     // orig 0x45E220

struct Device;
#include "string3dge.h"
#include "extent.h"
#include "node.h"
// ALIBI's textures, the engine's meshes and object nodes (only what is used here)
#include "image.h"
#include "texture.h"
#include "color3.h"
#include "material.h"
#include "meshface.h"
#include "meshvertex.h"
#include "mesh.h"
#include "objectnode.h"
// A global of this file with an empty inline constructor and destructor: its start-up code comes first (orig
// 0x401D30-0x401D6F). Nothing in the code refers to it, so its type is unknown (any class with an empty inline
// constructor and destructor compiles to these bytes); one byte at 0x489969, by which it is named; it lies right after
// the debug circle's guard (0x489968).
struct Unknown401D30 {
    Unknown401D30() {}
    ~Unknown401D30() {}
};
Unknown401D30 g_object_489969;

int g_steer_flags = 1;                                   // orig 0x47B0C0: bit 0 the front wheels steer, bit 1 the rear counter-steer
char g_not_body[2][16] = {"UNDER", "SPOILER"};      // 0x47B0C4 "UNDER", "SPOILER"

// orig 0x401D70 (cdecl): a new object node instancing src (the same mesh), at src's place
ObjectNode *CloneShared(const ObjectNode *src)
{
    ObjectNode *o = new ObjectNode;
    if (!o) return 0;
    o->Instance(src);
    o->pos = src->pos;
    o->rot = src->rot;
    return o;
}

// orig 0x401E40 (cdecl): 1 if the material has a texture whose name contains neither "UNDER" nor "SPOILER" (a
// body panel to re-skin)
int IsBodyMaterial(const Material *m)
{
    if (!m) return 0;
    const Texture *t = m->texture;
    if (!t) return 0;
    for (int i = 0; i < 2; i++)
        if (strstr(t->name.c_str(), g_not_body[i])) return 0;
    return 1;
}

// orig 0x401E90 (cdecl): as CloneShared, with a private copy of src's mesh
ObjectNode *CloneMesh(const ObjectNode *src)
{
    ObjectNode *o = new ObjectNode;
    if (!o) return 0;
    o->Instance(src);
    o->pos = src->pos;
    o->rot = src->rot;
    Mesh *m = new Mesh;
    o->mesh = m;
    m->CopyFrom(src->mesh);
    return o;
}

// orig 0x401FA0 (cdecl): as CloneMesh, and each body material is replaced, in every face using it, by a private copy;
// with texname the copy gets that texture (loaded through the cache, converted to format 0x10). Faces match a material
// by its name's c_str pointer. Original bug, kept: the list from ListMaterials is never freed.
ObjectNode *CloneSkinned(const ObjectNode *src, TexCache *cache, const char *texname)
{
    ObjectNode *o = new ObjectNode;
    if (!o) return 0;
    o->Instance(src);
    o->pos = src->pos;
    o->rot = src->rot;
    Mesh *m = new Mesh;
    o->mesh = m;
    m->CopyFrom(src->mesh);
    Texture *tex = 0;
    if (texname) {
        tex = cache->Load(texname, 3);
        if (tex && !tex->IsError()) {
            tex->Convert(0x10);
        } else {
            // Not reached when the file can't be loaded: Texture's constructor ends the program then (Fatal3DGE). Only a
            // texture that ran out of memory while it was resized gets here, and it is used below all the same
            cout << "cloning failed" << endl;
        }
    }
    if (m->nfaces) {
        Material **list = m->ListMaterials();
        for (Material *mat; (mat = *list) != 0; list++) {
            if (!IsBodyMaterial(mat)) continue;
            Material *nm = new Material;
            if (!nm) return 0;
            nm->Copy(*mat);
            int n = m->nfaces;
            MeshFace *f = m->faces;
            if (n > 0) {
                for (; n; n--, f++)
                    if (f->material->name.c_str() == mat->name.c_str()) f->material = nm;
            }
            if (tex && nm->texture) nm->texture = tex;
        }
    }
    return o;
}

// A value's distance from a centre, damped and clamped to +-max. Never used (Apply has no caller), so what it was for
// is a guess; the names are ours
struct CarLimiter {
    float max;          // +0x00
    float center;       // +0x04
    float damping;      // +0x08 0..1
    float unk0c;        // +0x0C
    CarLimiter();
    ~CarLimiter();
    float Apply(float v);
};

// orig 0x402200
CarLimiter::CarLimiter()
{
    max = 0;
    center = 0;
    damping = 1.0f;
    unk0c = 0;
}

// orig 0x402220
CarLimiter::~CarLimiter() {}

// orig 0x402230 (not called anywhere): damping is clamped to 0..1 first (a NaN damping becomes 0)
float CarLimiter::Apply(float v)
{
    if (damping < 0) damping = 0;
    if (damping > 1.0f) damping = 1.0f;
    float r = (v - center) * (1.0f - damping);
    if (r > max) r = max;
    if (r < -max) r = -max;
    return r;
}

// A ratio. Never used (Scale has no caller); that it is a gear is a guess
struct CarGear {
    float ratio;        // +0x00
    float unk04;        // +0x04
    CarGear();
    ~CarGear();
    float Scale(int n);
    Vec3 BlendByHeight(Vec3 a, Vec3 b);
};

// orig 0x4022A0
CarGear::CarGear()
{
    ratio = 1.0f;
    unk04 = 0;
}

// orig 0x4022B0
CarGear::~CarGear() {}

// orig 0x4022C0 (not called anywhere)
float CarGear::Scale(int n)
{
    return n * ratio;
}

// The two tests of each weight (below zero, then equal to zero) with the return block falling through after them:
// `w < 0 || w == 0` written in the if itself puts the return blocks at the function's end, and `w <= 0` makes one
// test. As a value (this helper, a ternary or an int flag) it gives the original's layout.
inline int NotPositive(float f) { return f < 0 || f == 0; }

// orig 0x4022D0 (no callers; a member here by its position and its thiscall return): a weighted by b's -y, b by b's
// horizontal length less that. Matches with v written (v * 1.0f) in the subtraction (a stand-in): the original
// subtracts as `fld v; fsubr h`, and VC6 gave `fld h; fsub v` for two variables; the multiply by one, folded only after
// the operand order is chosen, makes v a temporary. Tried before without effect: -=, -v + h, h + -v, casts to double, a
// new variable, an inline Diff(h, v), declaration orders, -b.y as a common subexpression, a const v.
Vec3 CarGear::BlendByHeight(Vec3 a, Vec3 b)
{
    float h = (float)sqrt(b.x * b.x + b.z * b.z);
    float v = -b.y;
    if (NotPositive(v)) return b;
    h = h - (v * 1.0f);
    if (NotPositive(h)) return a;
    float s = v + h;
    a = a * (v / s);
    b = b * (h / s);
    return a + b;
}

// A wheel's brake: an amount 0..1 and its scale
struct CarBrake {
    float scale;        // +0x00
    float unused04;     // +0x04
    float amount;       // +0x08
    CarBrake();
    ~CarBrake();
    float Set(float a);
    float Get();
};

// orig 0x402450
CarBrake::CarBrake()
{
    scale = 1.0f;
    unused04 = 0;
    amount = 0;
}

// orig 0x402470
CarBrake::~CarBrake() {}

// orig 0x402480: the amount clamped to 0..1 (a NaN amount becomes 0), times the scale
float CarBrake::Set(float a)
{
    amount = a;
    if (a > 1.0f) amount = 1.0f;
    if (amount < 0) amount = 0;
    return scale * amount;
}

// orig 0x4024C0
float CarBrake::Get()
{
    return amount * scale;
}

// Four points and a flag (0x34 bytes), an array of them in each wheel; nothing uses them. Skid marks are a guess
struct WheelMark {
    Vec3 v[4];          // +0x00
    int used;           // +0x30
    WheelMark();                                            // inline, out of line at orig 0x409360 (for the marks' iterator)
    ~WheelMark();                                           // inline, out of line at orig 0x409380
};
struct ObjectNode;

// A wheel: a node with its physics state (0x1BAC bytes, vtable 0x475200)
struct SVec : Vec3 {
    SVec(const Vec3 &v);                            // orig 0x4094B0 (intro.cpp; see DVec)
};
struct Wheel : Node {
    Vec3 ppos;              // +0x134 position in the space of the car's parent (the track); in the car's own it is pos
    Vec3 pprev;             // +0x140 the same one step before
    CarLimiter limiter;     // +0x14C
    CarGear gear;           // +0x15C
    CarBrake brake;   // +0x164
    float diameter;         // +0x170
    float unused174;        // +0x174
    float spin;             // +0x178
    float width;            // +0x17C
    float unused180;        // +0x180
    Vec3 dbg;               // +0x184 Car::DebugDraw's colour (a class: the destructor's EH state before the
                            // marks counts it)
    int contact;            // +0x190 touching the ground (1 or 0)
    Vec3 dir;               // +0x194 rolling direction
    float unused1a0;        // +0x1A0
    WheelMark marks[128];   // +0x1A4
    ObjectNode *tire;       // +0x1BA4
    int driven;             // +0x1BA8
    Wheel();
    virtual ~Wheel();
    int GetDriven();
    void SetDriven(int v);
    Vec3 ScaledDir(SVec vel, float extra);
    void SetSlip(float g);                                  // orig 0x402960 (empty)
};
// Zero-initialised: VC6 lays these out after the uninitialised data, in definition order (the original's
// 0x489A60-0x489A87; the two 8-byte gaps are variables nothing refers to)
int g_unused_489A60[2] = {0};        // 0x489A60
int g_car_489a68 = 0;                // 0x489A68 (only cleared, in CarModel_Prepare and CarSpec_Build)
int g_unused_489A6C[2] = {0};        // 0x489A6C
Device *g_dbg_state_device = 0;      // 0x489A74: SetState around the drawing; never set, so the drawing would crash
int g_dbg_draw = 0;                  // 0x489A78: the physics overlay; nothing switches it on
int g_ground_probe = 0;              // 0x489A7C
int g_phys_wheel = 0;                // 0x489A80: the wheel of the force computation; nothing reads it
int g_wheel_dir_flip = 0;            // 0x489A84, set by the physics step
#include "gameconfig.h"
GameConfig *GetGameConfig();                                // orig 0x428260
void DebugCircle(int idx);                             // orig 0x402B20
// The physics step's three out-of-line vector copies (two debug positions, the wheel's velocity) call intro.cpp's
// 0x4094B0, and this object has no copy of the copy constructor (its inline tail ends with GVertex's constructor and
// the empty pair). The copy constructor is expanded everywhere else here, so those three copies were of another type,
// whose constructor the original declared: DVec for the debug positions (a Vec3 built from it calls the declared
// constructor; the third position, force - vel, is built in the argument), SVec for ScaledDir's parameter (the velocity
// is built by operator- as a Vec3). With an inline copy instead VC6 leaves the three calls to an out-of-line copy in
// this object's tail, 0x20 bytes the original does not have.
// DVec also has a converting constructor that calls Set: locals built with it (`DVec c(centre);` rather than `Vec3 c;
// c.Set(centre);`) count as constructed only after the Set call, which puts their EH state stores where the original
// has them (PhysicsStep's vn and drift_h, GroundSlide's and ProbeGround's c and p).
struct DVec : Vec3 { DVec() {} DVec(const Vec3 &v) { Set(v); } };
void DebugVector(int idx, Vec3 pos, Vec3 colour);         // orig 0x402D80

// orig 0x4024D0
Wheel::Wheel()
{
    driven = 0;
    diameter = 100.0f;
    unused174 = 15.0f;
    spin = 0;
    tire = 0;
    dir.x = 0;
    dir.y = 0;
    dir.z = 1.0f;
    for (int i = 0; i < 128; i++) marks[i].used = 0;
    unused1a0 = 0;
}

// The marks' constructor and destructor, inline, defined after the wheel's constructor that takes their addresses:
// VC6 then emits their copies after the wheel's vtable and scalar deleting destructor, as the original's inline
// tail has them (defined in the class, they come first).
inline WheelMark::WheelMark() {}
inline WheelMark::~WheelMark() {}

// orig 0x4025B0. The EH state before the marks is 7: Node, ppos, pprev, the three helpers, dbg and dir come first.
Wheel::~Wheel() {}

// orig 0x402640
int Wheel::GetDriven()
{
    return driven;
}

// orig 0x402650
void Wheel::SetDriven(int v)
{
    driven = v;
}

// orig 0x402660 (cdecl, not called anywhere): v without its component along n. The Vec3 operators are not throw() in
// this file: the temporary n * d keeps its EH state across operator-.
Vec3 ProjectOut(const Vec3 &n, const Vec3 &v)
{
    float d = n.Dot(v);
    return v - n * d;
}

// orig 0x4026E0 (the physics step's per-wheel force): the rolling direction in the space of the car's parent,
// normalised (negated while g_wheel_dir_flip is set), times (1 - brake) * |vel|, for a driven wheel (1 - brake) *
// (|vel| + 0.9 * extra); zero off the ground.
// - vel is a Vec3 by value: its destructor is EH state 0, v's is 1.
// - The speed lives in vel.x: the original keeps it in that slot, which a separate local doesn't get (vel stays
//   alive to the end). It also decides the sum's order (z, y, x).
// - The transform goes through the inline 3-float constructor, whose arguments are evaluated last to first.
Vec3 Wheel::ScaledDir(SVec vel, float extra)
{
    Vec3 v(dir);
    if (parent) {
        const Matrix &m = parent->rot;
        v.Set(Vec3(v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0] + m.m[3][0],
                   v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1] + m.m[3][1],
                   v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2] + m.m[3][2]));
    }
    v.Normalize();
    float &speed = vel.x;
    speed = (float)sqrt(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z);
    if (g_wheel_dir_flip) v = v * -1.0f;
    if (driven) speed = extra * 0.9f + speed;
    speed = (1.0f - brake.Get()) * speed;
    if (contact == 0) return Vec3(0, 0, 0);
    return v.MulMayThrow(speed);
}

// orig 0x409390: Set's copy sits in this object's inline tail (after the wheel's, before the car's copies):
// a code section of its own, opened here
#pragma code_seg(".text")
void Vec3::Set(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
#pragma code_seg()

// The car's member at +0x6FE4, whose functions do nothing; what it was is unknown
struct CarPart6FE4 {
    CarPart6FE4();
    ~CarPart6FE4();
    float Value(int v);
};

// orig 0x402960: Wheel::SetSlip, empty. Defined under another class's name: with the definition in sight VC6 keeps no
// exception state around PhysicsStep's call, and the original does. symbols.tsv maps the call to this one
struct WheelDefinition { void SetSlip(float g); };
void WheelDefinition::SetSlip(float g) {}

// orig 0x402970
CarPart6FE4::CarPart6FE4() {}

// orig 0x402980
CarPart6FE4::~CarPart6FE4() {}

// orig 0x402990 (not called anywhere)
float CarPart6FE4::Value(int v)
{
    return 0.1f;
}

// A point of the car's hull (0x20 bytes; its empty constructor and destructor are the folded 0x409470/0x409480)
struct CarHullPoint {
    Vec3 pos;               // +0x00
    float unused0c;         // +0x0C CarSpec 0.5
    float unused10;         // +0x10 CarSpec 1.0
    Vec3 dbg;               // +0x14 Car::DebugDraw's colour: (1, 1, 0) clear of the ground, (1, 0, 0) touching it
};

// The car's physics body (0x7290 bytes, vtable 0x475218)
struct Car : Node {
    Wheel wheels[4];        // +0x0134 front right, front left, rear right, rear left
    CarPart6FE4 part6fe4;   // +0x6FE4
    Vec3 unused6fe8;        // +0x6FE8 (a class: the EH states count it; the constructor's unwind destroys +0x6FE8)
    float unused6ff4;       // +0x6FF4
    float unused6ff8;       // +0x6FF8
    Vec3 centre;            // +0x6FFC
    Vec3 drift;             // +0x7008 smoothed velocity
    CarHullPoint hull[12];  // +0x7014
    Vec3 prev_pos;          // +0x7194
    Vec3 last_move;         // +0x71A0
    Vec3 ground_normal;     // +0x71AC
    Vec3 normal_hist[7];    // +0x71B8
    Matrix ground_rot;      // +0x720C
    Vec3 ground_push;       // +0x724C
    int unused7258;         // +0x7258
    Vec3 front_mid;         // +0x725C
    Vec3 rear_mid;          // +0x7268
    Vec3 front_mid_prev;    // +0x7274
    Vec3 rear_mid_prev;     // +0x7280
    int reverse;            // +0x728C
    Car();
    virtual ~Car();
    int GroundSlide(const Vec3 &move, const Matrix &xf);
    int ProbeGround(const Vec3 &move, const Matrix &xf);
    void DebugDraw(struct Device *dev, struct CameraNode *cam, const Matrix *obj);
    void PhysicsStep(float steer, float push, float brake, int reverse);
};

// orig 0x4029A0. The vector is assigned a constructed one: member stores let the vtable store sink below them. The
// vector is the member at +0x6FE8 (500, 500, 0), then two floats: the same stores, and the unwind funclet now destroys
// +0x6FE8 as the original's does.
Car::Car()
{
    unused6fe8 = Vec3(500.0f, 500.0f, 0);
    unused6ff4 = 0;
    unused6ff8 = 0;
}

// orig 0x402A70
Car::~Car() {}

// The physics step's debug overlay (0x402B20-0x402F1F)
#include "color.h"
#include "vec2.h"
#include "gvertex.h"
inline GVertex::GVertex() {}
inline GVertex::~GVertex() {}
#include "device.h"
Device *g_dbg_target;                                // orig 0x48996C: Begin / Vertex; never set
int g_dbg_anchor_x[4] = {480, 570, 480, 570};                         // orig 0x47B0E4: 480, 570, 480, 570 (one per wheel)
int g_dbg_anchor_y[4] = {280, 280, 420, 420};                         // orig 0x47B0F4: 280, 280, 420, 420

// A point of a debug circle: the conversions of the centre are evaluated first (as an inline call's arguments)
inline void SetCircle(Vec3 &p, float cx, float cy, float a, float r)
{
    p.x = (float)sin(a) * r + cx;
    p.y = (float)cos(a) * r + cy;
    p.z = 0.1f;
}

// orig 0x402B20 (cdecl): two circles around wheel idx's screen anchor, radius 20 in grey and 40 in white, as line
// strips of 21 points. Each circle is its own loop (the loop-body Vec3s get EH states 3 and 4); a for loop keeps
// the angle on the FPU stack for its test.
void DebugCircle(int idx)
{
    g_dbg_state_device->SetState(2, 0);
    static GVertex gv;
    g_dbg_target->Begin(3);
    float a;
    for (a = 0; a < 6.5973444f; a += 0.31415927f) {
        Vec3 p;
        SetCircle(p, g_dbg_anchor_x[idx], g_dbg_anchor_y[idx], a, 20.0f);
        gv.pos = p;
        gv.c.r = 0.7f;
        gv.c.g = 0.7f;
        gv.c.b = 0.7f;
        g_dbg_target->Vertex(&gv);
    }
    g_dbg_target->Vertex(0);
    g_dbg_target->Begin(3);
    for (a = 0; a < 6.5973444f; a += 0.31415927f) {
        Vec3 p;
        SetCircle(p, g_dbg_anchor_x[idx], g_dbg_anchor_y[idx], a, 40.0f);
        gv.pos = p;
        gv.c.r = 1.0f;
        gv.c.g = 1.0f;
        gv.c.b = 1.0f;
        g_dbg_target->Vertex(&gv);
    }
    g_dbg_target->Vertex(0);
    g_dbg_state_device->SetState(2, 1);
}

// orig 0x402D80 (cdecl): a line from wheel idx's screen anchor along (pos.x, pos.z) * 20, in colour. pos and colour are
// Vec3s by value (EH states 0 and 1), p is state 2. P's constructor stores z (x and y are forwarded to ends[0].pos and
// then overwritten), and p's EH transition (c2's 0x1a0 node, placed where the construction completes) holds every later
// memory access, so p.z = 0.1f goes first and the colour copies wait for the first anchor store, as in the original.
void DebugVector(int idx, Vec3 pos, Vec3 colour)
{
    g_dbg_state_device->SetState(2, 0);
    static GVertex ends[2];
    g_dbg_target->Begin(2);
    Vec3 p(g_dbg_anchor_x[idx], g_dbg_anchor_y[idx], 0.1f);
    ends[0].pos = p;
    ends[0].c.r = colour.x;
    ends[0].c.g = colour.y;
    ends[0].c.b = colour.z;
    p.x += pos.x * 20.0f;
    p.y += pos.z * 20.0f;
    ends[1].pos = p;
    ends[1].c.r = colour.x;
    ends[1].c.g = colour.y;
    ends[1].c.b = colour.z;
    g_dbg_target->Vertex(&ends[0]);
    g_dbg_target->Vertex(&ends[1]);
    g_dbg_target->Vertex(0);
    g_dbg_state_device->SetState(2, 1);
}

// A camera node: the view comes from its world matrix
struct CameraNode {
    char pad000[0x18];
    CameraNode *parent;     // +0x18
    char pad01c[0xB0 - 0x1C];
    Matrix world;           // +0xB0
    char padF0[0x138 - 0xF0];
    float znear;            // +0x138
    float zfar;             // +0x13C
    char pad140[0x154 - 0x140];
    float zoom;             // +0x154 1/tan(fov/2)
};
// The perspective through an inline helper
inline void Perspective(Device *d, float zoom, float aspect, float n, float f) { d->SetPerspective(zoom, aspect, n, f); }

float GroundHeight(float x, float z);                     // orig 0x4101B0 (game.cpp)

// UNIT with the non-throwing declaration of *=(float) (for the functions after PhysicsStep in the original)
#define UNITN(v) \
    { \
        float l_ = (v).Length(); \
        if (l_ == 0) { \
            (v).x = (v).y = (v).z = 0; \
        } else { \
            (v).Scale(1.0f / l_); \
            if ((v).Length() <= 0) (v).x = (v).y = (v).z = 0; \
            if ((v).Length() > 2) (v).x = (v).y = (v).z = 0; \
        } \
    }
#define UNIT(v) \
    { \
        float l_ = (v).Length(); \
        if (l_ == 0) { \
            (v).x = (v).y = (v).z = 0; \
        } else { \
            (v) *= 1.0f / l_; \
            if ((v).Length() <= 0) (v).x = (v).y = (v).z = 0; \
            if ((v).Length() > 2) (v).x = (v).y = (v).z = 0; \
        } \
    }

// A front or rear wheel's yaw and its rolling direction (+z through the new rotation). All products read the direction
// through d and the rotation through r
#define STEER(w, yaw) \
    { \
        (w).rot = FromEuler(0, yaw, 0); \
        (w).dir = Vec3(0, 0, 1.0f); \
        Matrix &r = (w).rot; \
        Vec3 &d = (w).dir; \
        Vec3 t; \
        t.Set(d.x * r.m[0][0] + d.y * r.m[1][0] + d.z * r.m[2][0] + r.m[3][0], \
              d.x * r.m[0][1] + d.y * r.m[1][1] + d.z * r.m[2][1] + r.m[3][1], \
              d.x * r.m[0][2] + d.y * r.m[1][2] + d.z * r.m[2][2] + r.m[3][2]); \
        d.Set(t); \
    }

// orig 0x402F20: one physics step of the car: the drift, the wheels' yaw, the car's frame from the wheel points, each
// wheel's tyre force, slip and spin, the axles kept at the set-up wheelbase and track, the wheel rotations, gravity and
// the ground. What it took:
// - The EH state stores are the original's sequence: *=(float) and SetCross may throw here (ProbeGround and
//   GroundSlide call them through throw() declarations), and the zero vector o lives in a block of its own.
// - The wheels' direction reset is `dir = Vec3(0, 0, 1)`: written as member stores, VC6 folds the product of the
//   last zero it stored (each row loses a term).
// - The transform reads through references (`Matrix &r = w.rot; Vec3 &d = w.dir;`): the loop's pointer then sits in
//   the rotation (wheel + 0x88) as in the original, not on the direction.
// - The wheel positions are written out (`wheels[1].ppos`): references declared up front are loaded at once and
//   spilled. `parent->world` is bound to a reference after the test (its address is computed there).
// - The slip's soft limits are separate statements: `(g - 0.2f) * 0.2f + 0.2f` in one expression is factored by VC6
//   into `(g - 0.2f + 1) * 0.2f`; likewise the radius times pi is written `pi * (d * 0.5f)` (otherwise 0.5 * pi is
//   folded). The slip is a double expression (its partial lengths are reloaded, not used from memory) less the
//   absolute difference rounded through float, `(double)(float)fabs(...)` (the original pops the last length at
//   once; as (float) alone the steer loops' x rows flip their first product).
// - FromEuler's result has an inline empty destructor (EH state 26 around the out-of-line copy of the rear wheels'
//   rotation); the front ones copy it inline.
// - By-value Vec3 arguments copied from locals call intro.cpp's 0x4094B0 (VC6 doesn't inline a copy constructor
//   there): the debug positions are DVec, ScaledDir's parameter an SVec (see DVec).
// vn and drift_h are built by DVec's converting constructor (for vn's state store and the order of the lea and the
// store at drift_h's Set). The wheel rate's `(dist * 180.0f)` in parentheses, and the slip's fabs without its own
// parentheses (with the new marker those flipped the steer loops' x rows: one grouping each way). MathMatrix's
// destructor has a local of a class with a destructor: VC6 then counts a call to it as one that may throw.
// PhysicsStep's inline allowance is used up by its nine calls (PhysWeight below), so they stay calls to its copy (the
// folded empty 0x409480, as the original); 0x4048F0 expands it after VC6 has decided its EH frame, which leaves the
// frame with four null actions.
// Weight only (no code): two expansions of 300 empty statements use up PhysicsStep's inline allowance before its
// matrix part, so the destructor calls there stay calls (one call of 400+, or 200 x 5, leaves a call or expands them).
inline void PhysWeight() { EMPTY100 EMPTY100 EMPTY100 }

void Car::PhysicsStep(float steer, float push, float brake, int reverse)
{
    if (reverse) this->reverse = 1;
    else this->reverse = 0;
    g_wheel_dir_flip = this->reverse;
    drift.Blend(pos - prev_pos, 0.03f);
    drift.Blend(Vec3(0, 0, 0), 0.03f);
    int i;
    if (g_steer_flags & 1) {
        for (i = 0; i < 2; i++) STEER(wheels[i], steer)
    } else {
        for (i = 0; i < 2; i++) STEER(wheels[i], 0)
    }
    if (g_steer_flags & 2) {
        for (i = 2; i < 4; i++) STEER(wheels[i], -steer)
    } else {
        for (i = 2; i < 4; i++) STEER(wheels[i], 0)
    }
    rot.SetScale(1.0f, 1.0f, 1.0f);
    rot.Row(2) = Normalized(wheels[0].ppos - wheels[2].ppos);
    Vec3 up;
    up.SetCross(wheels[2].ppos - wheels[0].ppos, wheels[1].ppos - wheels[0].ppos);
    UNIT(up)
    rot.Row(1) = up;
    rot.Row(0) = Cross(rot.Row(1), rot.Row(2));
    Vec3 mid[2], prev_mid[2];
    mid[0] = (wheels[0].ppos + wheels[1].ppos) * 0.5f;
    mid[1] = (wheels[2].ppos + wheels[3].ppos) * 0.5f;
    prev_mid[0] = mid[0];
    prev_mid[1] = mid[1];
    DVec drift_h(drift);
    drift_h.y = 0;
    for (i = 0; i < 4; i++) {
        Wheel &w = wheels[i];
        Vec3 force(0, 0, 0);
        Vec3 vel = w.ppos - w.pprev;
        g_phys_wheel = i;
        w.brake.Set(brake);
        force = w.ScaledDir(vel, push);
        w.pprev = w.ppos;
        if (g_dbg_draw) DebugCircle(i);
        double s = (force - vel).Length() - (double)(float)fabs(force.Length() - vel.Length());
        float slip = (float)s;
        if (slip > 0.2f) {
            slip = (slip - 0.2f) * 0.2f;
            slip += 0.2f;
        }
        if (slip > 0.4f) {
            slip = (slip - 0.4f) * 0.4f;
            slip += 0.4f;
        }
        float raw = slip;
        if (slip < 0) slip = 0;
        if (GetGameConfig()->Value3() < slip) slip = GetGameConfig()->Value3();
        if (slip > 0.99f) slip = 0.99f;
        if (g_dbg_draw) {
            DVec fn;
            fn.Set(force);
            DVec vn(vel);
            UNIT(fn)
            UNIT(vn)
            float k = 1.0f;
            if (raw < 0) k = raw + 1.0f;
            float s = k + slip;
            fn.Set(fn * s);
            vn.Set(vn * s);
            DebugVector(i, fn, Vec3(1.0f, 1.0f, 0));
            DebugVector(i, vn, Vec3(0, 1.0f, 1.0f));
            DebugVector(i, force - vel, Vec3(1.0f, 0, 1.0f));
        }
        Vec3 l;
        if (w.contact) {
            l.SetLerp(force * 0.5f, drift_h, slip);
            w.SetSlip(slip);
        } else {
            l = drift_h;
            w.SetSlip(0);
        }
        Vec3 &axle = mid[i >> 1];
        axle.Set(axle + l);
        float dist = l.Length();
        if (this->reverse) dist *= -1.0f;
        // original bug, kept: not turned round in reverse too, so a car that starts backwards has its driven wheels
        // turn forwards (only drawn: nothing else reads spin)
        if (w.GetDriven()) dist += push;
        float rate = (dist * 180.0f) / (3.1415927f * (w.diameter * 0.5f)) * 0.017453292f;
        w.spin += (1.0f - w.brake.Set(brake)) * rate;
    }
    Vec3 a = mid[0] - prev_mid[0] - drift_h;
    Vec3 b = mid[1] - prev_mid[1] - drift_h;
    wheels[0].ppos.Set(wheels[0].ppos + a);
    wheels[1].ppos.Set(wheels[1].ppos + a);
    wheels[2].ppos.Set(wheels[2].ppos + b);
    wheels[3].ppos.Set(wheels[3].ppos + b);
    float lf = (prev_mid[0] - mid[0]).Length();
    float lr = (prev_mid[1] - mid[1]).Length();
    if (lf != 0 || lr != 0) {
        float wb = (wheels[2].pos - wheels[0].pos).Length();
        Vec3 axis = mid[0] - mid[1];
        float stretch = axis.Length() - wb;
        if (stretch != 0) {
            UNIT(axis)
            float sum = lr + lf;
            Vec3 l1 = axis * (stretch * lr / sum);
            Vec3 l2 = axis * (stretch * lf / sum);
            wheels[0].ppos.Set(wheels[0].ppos - l1);
            wheels[1].ppos.Set(wheels[1].ppos - l1);
            wheels[2].ppos.Set(wheels[2].ppos + l2);
            wheels[3].ppos.Set(wheels[3].ppos + l2);
        }
        Vec3 half = Normalized(mid[1] - mid[0]) * wb * 0.5f;
        Vec3 side;
        side.SetCross(wheels[2].ppos - wheels[0].ppos, wheels[1].ppos - wheels[0].ppos);
        { Vec3 o(0, 0, 0); side.SetCross(half - o, side - o); }
        UNIT(side)
        float hf = (wheels[1].pos - wheels[0].pos).Length() * 0.5f;
        float hr = (wheels[3].pos - wheels[2].pos).Length() * 0.5f;
        Vec3 c = (wheels[0].ppos + wheels[1].ppos + wheels[2].ppos + wheels[3].ppos) * 0.25f;
        wheels[0].ppos = c - half + side * hf;
        wheels[1].ppos = c - half - side * hf;
        wheels[2].ppos = c + half + side * hr;
        wheels[3].ppos = c + half - side * hr;
    }
    for (i = 0; i < 2; i++) {
        float yaw = 0;
        if (g_steer_flags & 1) yaw = steer;
        wheels[i].rot = FromEuler(wheels[i].spin, yaw, 0);
    }
    for (i = 2; i < 4; i++) {
        float yaw = 0;
        if (g_steer_flags & 2) yaw = -steer;
        wheels[i].rot.Set(FromEuler(wheels[i].spin, yaw, 0));
    }
    drift.y -= 0.09f;
    wheels[0].ppos += drift;
    wheels[1].ppos += drift;
    wheels[2].ppos += drift;
    wheels[3].ppos += drift;
    PhysWeight(); PhysWeight();
    Vec3 move = (pos - prev_pos) * 2.0f;
    MathMatrix xform;
    if (!parent) return;
    const Matrix &pw = parent->world;
    MathMatrix tn = TranslationMatrix(-pivot);
    MathMatrix tp = TranslationMatrix(pivot);
    xform.Set(tn * rot * tp * TranslationMatrix(pos) * pw);
    if (ProbeGround(move, xform)) {
        GroundSlide(move, xform);
        for (i = 0; i < 4; i++) {
            wheels[i].ppos += ground_push;
            wheels[i].ppos -= pos;
            wheels[i].ppos *= ground_rot;
            wheels[i].ppos += pos;
        }
    }
    prev_pos.Set(pos);
    pos.Set((wheels[0].ppos + wheels[1].ppos + wheels[2].ppos + wheels[3].ppos) * 0.25f);
}

// Defined here, after the physics step (0x489978, among this file's statics): its start-up code is orig
// 0x4048B0-0x4048EF. Its use is unknown.
Material g_cars_material;

// Two empty methods of an unknown class after the physics step (orig 0x4048F0, 0x404920; not called anywhere). The
// first has an EH frame around an empty body: its function info lists four chained states (0 -> -1, 1 -> 0, 2 -> 1, 3
// -> 2) with no unwind actions, no try blocks (the 12-byte record, no saved esp), and the epilogue's load of the saved
// handler is scheduled before the prologue stores it (mov ecx,[esp-0xC] ahead of push -1). What keeps the frame is a
// call that may throw when VC6 decides it and is expanded to nothing afterwards: an inline function with a
// destructor-bearing local that an earlier function declined to expand (a call to it stayed there), here MathMatrix's
// destructor, which PhysicsStep calls nine times. The four objects sit in a dead block, so their states have no actions
// (the parameters are two floats, 8 bytes as the original's), and VC6 schedules the handler load before the pushes as
// the original does.
struct Unknown4048F0 {
    void TakeTwoFloats(float u, float v);
    void TakeTwo(int a, int b);
};

// orig 0x4048F0 (not called). That the 8 bytes of parameters are two floats is a guess, and so is the class
void Unknown4048F0::TakeTwoFloats(float u, float v)
{
    ((MathMatrix *)this)->~MathMatrix();     // a call that may throw until VC6 expands it (see PhysicsStep)
    if (0) {
        Vec2 a, b, c, d;
        cout << endl;
    }
}

// orig 0x404920
void Unknown4048F0::TakeTwo(int a, int b)
{
}

// orig 0x404930: the hull points and wheels against the track height: contact flags and colours, a contact force summed
// and blended with the six previous frames, turned into the ground rotation and the deepest penetration. About the EH
// states: a local gets a state only if something that may throw runs while it lives, so the wheel's lerp inputs are
// temporaries of an inline Lerp, the zero vector lives in a block of its own, and *=(float) and the cross product here
// are throw() (the cross product through a second declaration of the folded 0x409600: PhysicsStep stores states around
// SetCross). The part after the zero-normal test is a block (if (acc.Length() != 0) { ... return 1; } with the zero
// path after it), which gives the frame. A dead counter: the dead counter is hits, read only by a loop over the wheels'
// contact flags whose increments are dead too. VC6 removes dead code in one pass, so the hull loop's increments stay
// (the later loop still read hits then) and the emptied loop stays as a bare pointer loop: the original's instructions
// for both. hits = 0 before the history loop, as the original stores it: that ranks this above the wheel loop's i + 1
// (this in ebp, i + 1 in ebx, the original's pair). The wheel's hit colour through a reference (dbg): the loop's
// pointer walks &dbg.z as the original (direct stores walk &diameter). The shorter of the two lengths as lo with a swap
// through l2: the original keeps it on the x87 stack through the compare. The early outs go to the weight's 0 store
// through a goto: VC6 then shares that store as the original does.
int Car::ProbeGround(const Vec3 &move, const Matrix &xf)
{
    float best = -9999.9f;
    DVec c(centre);
    // products in redundant parentheses here and in the hull loop row 0 as nested groups ((y m10) + z m20) + x m00 +
    // m30
    { Vec3 t; float cy = c.y;
      t.Set(((c.y * xf.m[1][0]) + c.z * xf.m[2][0]) + c.x * xf.m[0][0] + xf.m[3][0],
                  (c.y * xf.m[1][1]) + c.x * xf.m[0][1] + c.z * xf.m[2][1] + xf.m[3][1],
                  c.z * xf.m[2][2] + c.y * xf.m[1][2] + c.x * xf.m[0][2] + xf.m[3][2]); c.Set(t); }
    // acc constructed after the centre's transform: its EH transition is a scheduling barrier, so declared before the
    // block it held the transform's loads behind c's EH state store
    Vec3 acc;
    acc.z = acc.y = acc.x = 0;
    int i;
    int hits = 0;
    Vec3 *nh = normal_hist;     // for the weighted sum below
    for (i = 0; i < 6; i++) normal_hist[i] = normal_hist[i + 1];
    g_ground_probe = 0;
    for (i = 0; i < 12; i++) {
        DVec p(hull[i].pos);
        { Vec3 t; float px = p.x, py = p.y, pz = p.z;
          t.Set((p.z * xf.m[2][0]) + p.x * xf.m[0][0] + p.y * xf.m[1][0] + xf.m[3][0],
                      ((p.x * xf.m[0][1]) + p.z * xf.m[2][1]) + p.y * xf.m[1][1] + xf.m[3][1],
                      (pz * xf.m[2][2]) + p.y * xf.m[1][2] + px * xf.m[0][2] + xf.m[3][2]); p.Set(t); }
        if (GroundHeight(p.x, p.z) > p.y) {
            hull[i].dbg.y = 0;
            hull[i].dbg.z = 0;
            hull[i].dbg.x = 1.0f;
            Vec3 n = c + move - p;
            if (GroundHeight(p.x, p.z) - p.y > best) best = GroundHeight(p.x, p.z) - p.y;
            UNITN(n)
            float w = (GroundHeight(p.x, p.z) - p.y) * 8.0f;
            w = (move.Length() * 2.5f + 0.2f) * w;
            n.Set(n * w);
            acc.Set(acc + n);
            hits++;
        } else {
            hull[i].dbg.z = 0;
            hull[i].dbg.x = 1.0f;
            hull[i].dbg.y = 1.0f;
        }
    }
    // dead, and so is hits; VC6 keeps the hull loop's increments and this loop's pointer steps (see above)
    for (i = 0; i < 4; i++) if (wheels[i].contact) hits++;
    for (i = 0; i < 4; i++) {
        g_ground_probe = i + 1;
        DVec p(wheels[i].pos);
        { Vec3 t; float px = p.x, py = p.y, pz = p.z;
          t.Set((p.z * xf.m[2][0]) + p.x * xf.m[0][0] + p.y * xf.m[1][0] + xf.m[3][0],
                      ((p.x * xf.m[0][1]) + p.z * xf.m[2][1]) + p.y * xf.m[1][1] + xf.m[3][1],
                      (pz * xf.m[2][2]) + p.y * xf.m[1][2] + px * xf.m[0][2] + xf.m[3][2]); p.Set(t); }
        if (wheels[i].diameter * 0.5f + GroundHeight(p.x, p.z) > p.y) {
            Vec3 &dbg = wheels[i].dbg;
            dbg.x = 1.0f;
            dbg.y = 0;
            dbg.z = 1.0f;
            wheels[i].contact = 1;
            Vec3 dir = wheels[i].dir * rot;
            Vec3 ndir = dir * -1.0f;
            Vec3 v = move - last_move;
            v.y = 0;
            float weight, l;
            // the early outs as gotos into the 0 arm: the label keeps VC6's branch inversion from hoisting an arm's
            // store above the compare (see the note above the function)
            if (v.Length() <= 1e-6f) goto zero;
            if (v.Length() >= 10000.0f) goto zero;
            {
                UNITN(v)
                l = (v - dir).Length();
                float lo, t;
                lo = (v - ndir).Length();
                if (lo > l) {
                    float l2 = lo;
                    lo = l;
                    l = l2;
                }
                t = lo - 0.1f;
                if (t < 0) t = 0;
                // original bug, kept: two directions of length 1, so t / l is 0.93 at most (at a right angle) and the
                // weight always 0: whether the change of the car's movement (v) is along the wheel or across it makes
                // no difference, and the Lerp's second vector is never used
                if (t / l < 0.95f) {
            zero:
                    weight = 0;
                } else {
                    weight = 1.0f;
                }
            }
            Vec3 n;
            n.Lerp(c + move - last_move - p, c + move - p, weight);
            float h = wheels[i].diameter * 0.5f;
            if (GroundHeight(p.x, p.z) - p.y + h > best) best = GroundHeight(p.x, p.z) - p.y + h;
            UNITN(n)
            float w = (GroundHeight(p.x, p.z) - p.y + h) * 8.0f;
            w = (move.Length() * 1.5f + 0.1f) * w;
            n.Set(n * w);
            acc.Set(acc + n);
        } else {
            wheels[i].contact = 0;
            wheels[i].dbg.x = 0;
            wheels[i].dbg.y = 0;
            wheels[i].dbg.z = 1.0f;
        }
    }
    g_ground_probe = 0;
    if (acc.Length() != 0) UNITN(acc)
    ground_normal = acc;
    normal_hist[6] = acc;
    // i from 0 with the weight's i + 1 (VC6 reuses that sum as the step: lea edi,[eax+1] ... mov eax,edi), as the
    // original; from 1 to 6 it counted with inc/jle
    for (i = 0; i < 6; i++) acc.Set(acc + nh[i] * ((i + 1) * (1.0f / 7)));
    UNITN(acc)
    normal_hist[6] = acc;
    if (acc.Length() != 0) {
        Vec3 up(0, 1.0f, 0);
        // a lerp toward up (up's zeros propagated: fchs, then the product; -acc.x * 0.99f + acc.x folds into one
        // product with a constant of its own, which the original's .rdata lacks)
        acc.x = (up.x - acc.x) * 0.99f + acc.x;
        acc.y = (up.y - acc.y) * 0.99f + acc.y;
        acc.z = (up.z - acc.z) * 0.99f + acc.z;
        Vec3 axis;
        { Vec3 zero(0, 0, 0); axis.Cross(acc - zero, up - zero); }
        UNITN(axis)
        // Original bug, kept: acc isn't normalised again after the lerp, so the angle is about ten times the lerped
        // normal's (a tenth of the slope's instead of a hundredth)
        float angle = (float)acos(up.z * acc.z + up.y * acc.y + up.x * acc.x);
        ground_rot.Set(FromAxisAngle(axis, angle));
        // Original bug, kept: a car in the air gets here too, because the old normals still give a sum (and the blend is
        // written back to the history). best is then its start value, -9999.9, which GroundSlide replaces by 0, and
        // PhysicsStep goes on turning the wheel points by ground_rot. The path below needs an all-zero history
        ground_push.x = 0;
        ground_push.y = best;
        ground_push.z = 0;
        last_move.Set(move);
        return 1;
    }
    // Set(0, 0, 0)'s returned reference passed on, as the original (push eax); its temporary then shares the slot of
    // three lerp temporaries as the original's frame does (with a named t set first: ndir's slot)
    ground_push.Set(Vec3().Set(0, 0, 0));
    ground_rot.SetScale(1.0f, 1.0f, 1.0f);
    ground_normal.Assign(0, 0, 0);
    last_move.Set(move);
    return 0;
}

// orig 0x405610: the hull points and wheels again through the ground matrix and xf; then the lowest ground in 32
// directions at radius 2 around the centre gives a slide added to the push (2,036 bytes). Each transform builds its
// vector with Set(x, y, z) (arguments pushed, z first) and copies it in with Set; the rows' sums are written in the
// order that gives the original's products.
// What the code's order needs:
// - The frame (0x6c): the part after the contact count is a block (`if (contacts) { ... return 1; }`, the zeroing
//   after it). A Vec3 declared at function scope keeps a slot of its own for the whole function and the dead
//   parameter slots stay unused; in the block, slide shares p's slot, contacts and lo take xf's, angle move's.
// - The probe's coordinates are float locals (z = ca * 2 + c.z after the cosine, x after the sine): the original
//   stores each to a slot and pushes it through a register.
// - ground_push through a reference (edi) except the doubling of y, which goes through this; the zeroing for no contact
//   as two assignments of Vec3(0, 0, 0) (chained, x = y = z = 0, it gives other code); the slide applied in an if
//   (Length() != 0) block (the shared return 1).
// - Each contact branch writes the debug colour through a reference (Vec3 &dbg = hull[i].dbg), x, y, z before d:
//   the wheel loop then walks &wheels[i].dbg.z as the original (with wheels[i].dbg.x it walked &diameter).
// The hull rows' two grouping markers made the loop's first scheduling window two entries too long; the empty
// goto/label pairs before the xf transform move the next window to the original's start.
int Car::GroundSlide(const Vec3 &move, const Matrix &xf)
{
    float best = -9999.9f;
    DVec c(centre);
    const Matrix &g = ground_rot;
    const Matrix &gg = ground_rot;
    const Vec3 &cc = c;
    const Matrix &xx = xf;
    { Vec3 t; /*b0*/ t.Set((c.y * gg.m[1][0] + c.z * g.m[2][0]) + c.x * g.m[0][0] + g.m[3][0],
                 c.y * g.m[1][1] + c.x * g.m[0][1] + c.z * g.m[2][1] + g.m[3][1],
                 c.y * g.m[1][2] + c.x * g.m[0][2] + c.z * g.m[2][2] + g.m[3][2]); c.Set(t); }
    { Vec3 t; /*b1*/ t.Set(((c.y * xf.m[1][0] + c.x * xf.m[0][0]) + c.z * xf.m[2][0]) + xf.m[3][0],
                 (c.y * xf.m[1][1] + c.x * xx.m[0][1]) + c.z * xx.m[2][1] + xf.m[3][1],
                 c.y * xf.m[1][2] + c.x * xf.m[0][2] + cc.z * xf.m[2][2] + xf.m[3][2]); c.Set(t); }
    int contacts = 0;
    int wheels_on = 0;
    g_ground_probe = 0;
    int i;
    for (i = 0; i < 12; i++) {
        DVec p(hull[i].pos);
        const Vec3 &pp = p;
        { Vec3 t; /*b2*/ t.Set(p.x * g.m[0][0] + p.y * g.m[1][0] + p.z * g.m[2][0] + g.m[3][0],
                     p.x * gg.m[0][1] + p.y * gg.m[1][1] + p.z * g.m[2][1] + gg.m[3][1],
                     p.y * gg.m[1][2] + p.x * g.m[0][2] + p.z * g.m[2][2] + g.m[3][2]); p.Set(t); }
        // no code: 78 labels fill VC6's 0x51-entry scheduling window, so the next one starts where the original's does
        goto H1; H1: goto H2; H2: goto H3; H3: goto H4; H4: goto H5; H5: goto H6; H6: goto H7; H7: goto H8; H8:
        goto H9; H9: goto H10; H10: goto H11; H11: goto H12; H12: goto H13; H13: goto H14; H14: goto H15; H15: goto H16; H16:
        goto H17; H17: goto H18; H18: goto H19; H19: goto H20; H20: goto H21; H21: goto H22; H22: goto H23; H23: goto H24; H24:
        goto H25; H25: goto H26; H26: goto H27; H27: goto H28; H28: goto H29; H29: goto H30; H30: goto H31; H31: goto H32; H32:
        goto H33; H33: goto H34; H34: goto H35; H35: goto H36; H36: goto H37; H37: goto H38; H38: goto H39; H39: goto H40; H40:
        goto H41; H41: goto H42; H42: goto H43; H43: goto H44; H44: goto H45; H45: goto H46; H46: goto H47; H47: goto H48; H48:
        goto H49; H49: goto H50; H50: goto H51; H51: goto H52; H52: goto H53; H53: goto H54; H54: goto H55; H55: goto H56; H56:
        goto H57; H57: goto H58; H58: goto H59; H59: goto H60; H60: goto H61; H61: goto H62; H62: goto H63; H63: goto H64; H64:
        goto H65; H65: goto H66; H66: goto H67; H67: goto H68; H68: goto H69; H69: goto H70; H70: goto H71; H71: goto H72; H72:
        goto H73; H73: goto H74; H74: goto H75; H75: goto H76; H76: goto H77; H77: goto H78; H78:;
        { Vec3 t; /*b3*/ t.Set((p.x * xf.m[0][0]) + p.z * xf.m[2][0] + p.y * xf.m[1][0] + xf.m[3][0],
                     p.z * xf.m[2][1] + pp.y * xf.m[1][1] + p.x * xf.m[0][1] + xf.m[3][1],
                     (p.x * xf.m[0][2] + p.z * xf.m[2][2]) + p.y * xf.m[1][2] + xf.m[3][2]); p.Set(t); }
        if (GroundHeight(p.x, p.z) > p.y) {
            Vec3 &dbg = hull[i].dbg;
            dbg.x = 1.0f;
            dbg.y = 0;
            dbg.z = 0;
            Vec3 d = c + move - p;
            if (GroundHeight(p.x, p.z) - p.y > best) best = GroundHeight(p.x, p.z) - p.y;
            contacts++;
        } else {
            hull[i].dbg.z = 0;
            hull[i].dbg.x = 1.0f;
            hull[i].dbg.y = 1.0f;
        }
    }
    for (i = 0; i < 4; i++) {
        g_ground_probe = i + 1;
        DVec p(wheels[i].pos);
        const Vec3 &pw = p;
        { Vec3 t; /*b4*/ t.Set(p.z * g.m[2][0] + p.x * g.m[0][0] + p.y * g.m[1][0] + g.m[3][0],
                     ((p.x * g.m[0][1] + p.z * g.m[2][1]) + (p.y * g.m[1][1])) + g.m[3][1],
                     (pw.x * g.m[0][2] + p.y * gg.m[1][2]) + p.z * g.m[2][2] + g.m[3][2]); p.Set(t); }
        { Vec3 t; /*b5*/ t.Set(((p.x * xf.m[0][0])) + p.z * xf.m[2][0] + p.y * xf.m[1][0] + xf.m[3][0],
                     p.z * xf.m[2][1] + p.x * xf.m[0][1] + p.y * xf.m[1][1] + xf.m[3][1],
                     ((p.x * xf.m[0][2] + p.z * xf.m[2][2]) + (p.y * xf.m[1][2])) + xf.m[3][2]); p.Set(t); }
        if (wheels[i].diameter * 0.5f + GroundHeight(p.x, p.z) > p.y) {
            Vec3 &dbg = wheels[i].dbg;
            dbg.x = 1.0f;
            dbg.y = 0;
            dbg.z = 1.0f;
            Vec3 d = c + move - p;
            float half = wheels[i].diameter * 0.5f;
            if (GroundHeight(p.x, p.z) - p.y + half > best) best = GroundHeight(p.x, p.z) - p.y + half;
            contacts++;
            wheels_on++;
        } else {
            wheels[i].dbg.z = 1.0f;
            wheels[i].dbg.x = 0;
            wheels[i].dbg.y = 0;
        }
    }
    g_ground_probe = 0;
    if (contacts) {
        Vec3 &gp = ground_push;
        gp.x = 0;
        gp.y = best;
        gp.z = 0;
        float s_lo = 0, c_lo = 0;
        float lo = GroundHeight(c.x, c.z) - 0.1f;
        float lo33 = lo * 33.0f;
        float angle = 0;
        do {
            float ca = (float)cos(angle);
            float z = ca * 2 + c.z;
            float sa = (float)sin(angle);
            float x = sa * 2 + c.x;
            float h = GroundHeight(x, z);
            if (h < lo) {
                lo = h;
                s_lo = sa;
                c_lo = ca;
            }
            angle += 0.19634955f;
        } while (angle < 6.2831855f);
        float k = lo33 * (1.0f / 33) - lo;
        if (wheels_on < 3) wheels_on = 1;
        k = k / wheels_on - 0.22f;
        if (k < 0) k = 0;
        Vec3 slide;
        slide.y = 0;
        slide.x = k * s_lo;
        slide.z = k * c_lo;
        if (slide.Length() != 0) {
            gp.Set(gp + slide);
            ground_push.y = ground_push.y + ground_push.y;
            float l = gp.Length();
            if (l == 0) {
                gp.x = gp.y = gp.z = 0;
            } else {
                gp.Scale(1.0f / l);
                if (gp.Length() <= 0) gp.x = gp.y = gp.z = 0;
                if (gp.Length() > 2) gp.x = gp.y = gp.z = 0;
            }
            gp.Set(gp * best);
        }
        return 1;
    }
    ground_push = Vec3(0, 0, 0);
    ground_normal = Vec3(0, 0, 0);
    return 0;
}

// orig 0x405E10 (not called anywhere): the hull outline in its points' colours, a cyan cross at the centre, each
// wheel's two rims as 20 segments and the ground normal (x 4) in green under the camera's parent's matrix. The two
// vertices are a local static (destroyed at exit by orig 0x406760).
// The rim loop:
// - The centre is a copy of the wheel's position with the half width taken off x (`p0 = w.pos; p0.x -= h;`), the
//   second point a copy of the first.
// - The second point's angle is written `a + step` and the angle advances at the end of the body. With `a += step`
//   before the second point, VC6 sees that the next round's first point is this round's second, computes the first
//   round's point before the loop and enters the loop in the middle.
// - The sines and cosines are cast to float: their products take the float 0.5 (fmul DWORD).
void Car::DebugDraw(Device *dev, CameraNode *cam, const Matrix *obj)
{
    dev->SetCameraMatrix(&cam->world);
    Perspective(dev, cam->zoom, 1.0f, cam->znear, cam->zfar);
    dev->SetObjectMatrix(obj);
    static GVertex p[2];
    int i;
    for (i = 0; i < 5; i++) {
        p[0].pos = hull[i].pos;
        p[1].pos = hull[i + 1].pos;
        p[0].c.r = hull[i].dbg.x;
        p[0].c.g = hull[i].dbg.y;
        p[0].c.b = hull[i].dbg.z;
        p[1].c.r = hull[i + 1].dbg.x;
        p[1].c.g = hull[i + 1].dbg.y;
        p[1].c.b = hull[i + 1].dbg.z;
        dev->Begin(2);
        dev->Vertex(&p[0]);
        dev->Vertex(&p[1]);
        dev->Vertex(0);
    }
    for (i = 6; i < 11; i++) {
        p[0].pos = hull[i].pos;
        p[1].pos = hull[i + 1].pos;
        p[0].c.r = hull[i].dbg.x;
        p[0].c.g = hull[i].dbg.y;
        p[0].c.b = hull[i].dbg.z;
        p[1].c.r = hull[i + 1].dbg.x;
        p[1].c.g = hull[i + 1].dbg.y;
        p[1].c.b = hull[i + 1].dbg.z;
        dev->Begin(2);
        dev->Vertex(&p[0]);
        dev->Vertex(&p[1]);
        dev->Vertex(0);
    }
    for (i = 0; i < 6; i++) {
        p[0].pos = hull[i].pos;
        p[1].pos = hull[i + 6].pos;
        p[0].c.r = hull[i].dbg.x;
        p[0].c.g = hull[i].dbg.y;
        p[0].c.b = hull[i].dbg.z;
        p[1].c.r = hull[i + 6].dbg.x;
        p[1].c.g = hull[i + 6].dbg.y;
        p[1].c.b = hull[i + 6].dbg.z;
        dev->Begin(2);
        dev->Vertex(&p[0]);
        dev->Vertex(&p[1]);
        dev->Vertex(0);
    }
    p[0].pos = hull[0].pos;
    p[1].pos = hull[5].pos;
    p[0].c.r = hull[0].dbg.x;
    p[0].c.g = hull[0].dbg.y;
    p[0].c.b = hull[0].dbg.z;
    p[1].c.r = hull[5].dbg.x;
    p[1].c.g = hull[5].dbg.y;
    p[1].c.b = hull[5].dbg.z;
    dev->Begin(2);
    dev->Vertex(&p[0]);
    dev->Vertex(&p[1]);
    dev->Vertex(0);
    p[0].pos = hull[6].pos;
    p[1].pos = hull[11].pos;
    p[0].c.r = hull[6].dbg.x;
    p[0].c.g = hull[6].dbg.y;
    p[0].c.b = hull[6].dbg.z;
    p[1].c.r = hull[11].dbg.x;
    p[1].c.g = hull[11].dbg.y;
    p[1].c.b = hull[11].dbg.z;
    dev->Begin(2);
    dev->Vertex(&p[0]);
    dev->Vertex(&p[1]);
    dev->Vertex(0);
    p[0].pos = centre - Vec3(0, 0, 0.5f);
    p[1].pos = centre + Vec3(0, 0, 0.5f);
    p[0].c.r = 0;
    p[0].c.g = 0.9f;
    p[0].c.b = 1.0f;
    p[1].c.r = 0;
    p[1].c.g = 0.9f;
    p[1].c.b = 1.0f;
    dev->Begin(2);
    dev->Vertex(&p[0]);
    dev->Vertex(&p[1]);
    dev->Vertex(0);
    p[0].pos = centre - Vec3(0.5f, 0, 0);
    p[1].pos = centre + Vec3(0.5f, 0, 0);
    p[0].c.r = 0;
    p[0].c.g = 0.9f;
    p[0].c.b = 1.0f;
    p[1].c.r = 0;
    p[1].c.g = 0.9f;
    p[1].c.b = 1.0f;
    dev->Begin(2);
    dev->Vertex(&p[0]);
    dev->Vertex(&p[1]);
    dev->Vertex(0);
    for (i = 0; i < 4; i++) {
        Wheel &w = wheels[i];
        float a = 0;
        float h = w.width * 0.5f;
        do {
            Vec3 p0 = w.pos;
            p0.x -= h;
            Vec3 p1 = p0;
            p0.y += (float)sin(a) * w.diameter * 0.5f;
            p0.z += (float)cos(a) * w.diameter * 0.5f;
            p1.y += (float)sin(a + 0.31415927f) * w.diameter * 0.5f;
            p1.z += (float)cos(a + 0.31415927f) * w.diameter * 0.5f;
            p[0].pos = p0;
            p[1].pos = p1;
            p[0].c.r = w.dbg.x;
            p[0].c.g = w.dbg.y;
            p[0].c.b = w.dbg.z;
            p[1].c.r = w.dbg.x;
            p[1].c.g = w.dbg.y;
            p[1].c.b = w.dbg.z;
            dev->Begin(2);
            dev->Vertex(&p[0]);
            dev->Vertex(&p[1]);
            dev->Vertex(0);
            p[0].pos.x += w.width;
            p[1].pos.x += w.width;
            dev->Begin(2);
            dev->Vertex(&p[0]);
            dev->Vertex(&p[1]);
            dev->Vertex(0);
            a += 0.31415927f;
        } while (a < 6.2831855f);
    }
    dev->SetObjectMatrix(&cam->parent->world);
    p[0].pos = centre + pos;
    p[1].pos = centre + pos + ground_normal * 4.0f;
    p[0].c.r = 0;
    p[0].c.g = 1.0f;
    p[0].c.b = 0;
    p[1].c.r = 0;
    p[1].c.g = 1.0f;
    p[1].c.b = 0;
    dev->Begin(2);
    dev->Vertex(&p[0]);
    dev->Vertex(&p[1]);
    dev->Vertex(0);
}

// A car model's physics body and its lights (0x72B8 bytes); one subclass per model, each constructor (orig
// 0x406780-0x408169) filling in the model's hull, centre and wheel sizes and, but for CarVan2, placeholder wheel
// positions: CarSpec_Build sets those from the model and makes the lights. The explicit destructors (8 bytes each, not
// folded) match.
// - No EH frame: every call after the Car member's construction is non-throwing (SetDriven is defined above,
//   ScaleMatrix is declared throw()).
// - The loops' pointers sit on the last component of a vector assignment (`dbg = Vec3(1, 1, 0)`), which makes the
//   hull points' colour a Vec3.
// - The rotation's destination is named before the call (`Matrix &r = car.rot;`): the original computes its address
//   into edi before ScaleMatrix and keeps it across the call. Assigned directly, the address comes after the call, edi
//   stays free for a constant, and the scheduler interleaves all the position stores before it differently.
struct Scene;
struct SpriteElem;
struct Sprites;
struct CarSpec {
    Scene *scene;           // +0x00 the body's scene
    ObjectNode *body;       // +0x04 the re-skinned body
    int envmap;             // +0x08 1 while the body has the environment map as its second texture (Car_SetEnvMap, GameMain)
    SpriteElem *glow_proto[3];  // +0x0C light glow sprite prototypes: front, rear, indicator
    Sprites *rear_lights;      // +0x18
    Sprites *front_lights;     // +0x1C
    Sprites *indicator_left;   // +0x20
    Sprites *indicator_right;  // +0x24
    Car car;                // +0x28
};
struct CarCoach : CarSpec {
    CarCoach();
    ~CarCoach();
};
// orig 0x406780
CarCoach::CarCoach()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 5.5f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 5.5f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.wheels[0].pos = Vec3(4.0f, -1.0f, 7.0f);
    car.wheels[1].pos = Vec3(-4.0f, -1.0f, 7.0f);
    car.wheels[2].pos = Vec3(4.0f, -1.0f, -6.0f);
    car.wheels[3].pos = Vec3(-4.0f, -1.0f, -6.0f);
    car.hull[0].pos = Vec3(-5.5f, 0, -22.0f);
    car.hull[1].pos = Vec3(-5.5f, 11.0f, -22.0f);
    car.hull[2].pos = Vec3(-3.0f, 12.0f, -10.0f);
    car.hull[3].pos = Vec3(-3.0f, 12.0f, 10.0f);
    car.hull[4].pos = Vec3(-5.5f, 11.0f, 22.0f);
    car.hull[5].pos = Vec3(-5.5f, 0, 22.0f);
    car.hull[6].pos = Vec3(5.5f, 0, -22.0f);
    car.hull[7].pos = Vec3(5.5f, 11.0f, -22.0f);
    car.hull[8].pos = Vec3(3.0f, 12.0f, -10.0f);
    car.hull[9].pos = Vec3(3.0f, 12.0f, 10.0f);
    car.hull[10].pos = Vec3(5.5f, 11.0f, 22.0f);
    car.hull[11].pos = Vec3(5.5f, 0, 22.0f);
    car.centre = Vec3(0, 8.0f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x406A60
CarCoach::~CarCoach() {}

struct CarSaloon1 : CarSpec {
    CarSaloon1();
    ~CarSaloon1();
};
// orig 0x406A70
CarSaloon1::CarSaloon1()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.wheels[0].pos = Vec3(4.0f, -1.0f, 7.0f);
    car.wheels[1].pos = Vec3(-4.0f, -1.0f, 7.0f);
    car.wheels[2].pos = Vec3(4.0f, -1.0f, -6.0f);
    car.wheels[3].pos = Vec3(-4.0f, -1.0f, -6.0f);
    car.hull[0].pos = Vec3(-5.0f, 0, -13.0f);
    car.hull[1].pos = Vec3(-4.8f, 3.0f, -13.0f);
    car.hull[2].pos = Vec3(-4.0f, 6.0f, -7.0f);
    car.hull[3].pos = Vec3(-4.0f, 6.0f, 2.0f);
    car.hull[4].pos = Vec3(-4.8f, 3.0f, 13.0f);
    car.hull[5].pos = Vec3(-5.0f, 0, 13.0f);
    car.hull[6].pos = Vec3(5.0f, 0, -13.0f);
    car.hull[7].pos = Vec3(4.8f, 3.0f, -13.0f);
    car.hull[8].pos = Vec3(4.0f, 6.0f, -7.0f);
    car.hull[9].pos = Vec3(4.0f, 6.0f, 2.0f);
    car.hull[10].pos = Vec3(4.8f, 3.0f, 13.0f);
    car.hull[11].pos = Vec3(5.0f, 0, 13.0f);
    car.centre = Vec3(0, 2.8f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x406D50
CarSaloon1::~CarSaloon1() {}

struct CarSaloon2 : CarSpec {
    CarSaloon2();
    ~CarSaloon2();
};
// orig 0x406D60
CarSaloon2::CarSaloon2()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.wheels[0].pos = Vec3(4.0f, -1.0f, 7.0f);
    car.wheels[1].pos = Vec3(-4.0f, -1.0f, 7.0f);
    car.wheels[2].pos = Vec3(4.0f, -1.0f, -6.0f);
    car.wheels[3].pos = Vec3(-4.0f, -1.0f, -6.0f);
    car.hull[0].pos = Vec3(-5.0f, 0, -12.0f);
    car.hull[1].pos = Vec3(-4.8f, 3.0f, -12.0f);
    car.hull[2].pos = Vec3(-4.0f, 6.0f, -5.0f);
    car.hull[3].pos = Vec3(-4.0f, 6.0f, 1.0f);
    car.hull[4].pos = Vec3(-4.8f, 2.0f, 12.0f);
    car.hull[5].pos = Vec3(-5.0f, 0, 12.0f);
    car.hull[6].pos = Vec3(5.0f, 0, -12.0f);
    car.hull[7].pos = Vec3(4.8f, 3.0f, -12.0f);
    car.hull[8].pos = Vec3(4.0f, 6.0f, -5.0f);
    car.hull[9].pos = Vec3(4.0f, 6.0f, 1.0f);
    car.hull[10].pos = Vec3(4.8f, 2.0f, 12.0f);
    car.hull[11].pos = Vec3(5.0f, 0, 12.0f);
    car.centre = Vec3(0, 2.8f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x407040
CarSaloon2::~CarSaloon2() {}

struct CarHatch1 : CarSpec {
    CarHatch1();
    ~CarHatch1();
};
// orig 0x407050
CarHatch1::CarHatch1()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.wheels[0].pos = Vec3(4.0f, -1.0f, 7.0f);
    car.wheels[1].pos = Vec3(-4.0f, -1.0f, 7.0f);
    car.wheels[2].pos = Vec3(4.0f, -1.0f, -6.0f);
    car.wheels[3].pos = Vec3(-4.0f, -1.0f, -6.0f);
    car.hull[0].pos = Vec3(-5.0f, 0, -10.0f);
    car.hull[1].pos = Vec3(-4.8f, 3.0f, -10.0f);
    car.hull[2].pos = Vec3(-4.0f, 6.0f, -7.0f);
    car.hull[3].pos = Vec3(-4.0f, 6.0f, 1.0f);
    car.hull[4].pos = Vec3(-4.8f, 2.0f, 10.0f);
    car.hull[5].pos = Vec3(-5.0f, 0, 10.0f);
    car.hull[6].pos = Vec3(5.0f, 0, -10.0f);
    car.hull[7].pos = Vec3(4.8f, 3.0f, -10.0f);
    car.hull[8].pos = Vec3(4.0f, 6.0f, -7.0f);
    car.hull[9].pos = Vec3(4.0f, 6.0f, 1.0f);
    car.hull[10].pos = Vec3(4.8f, 2.0f, 10.0f);
    car.hull[11].pos = Vec3(5.0f, 0, 10.0f);
    car.centre = Vec3(0, 2.8f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x407320
CarHatch1::~CarHatch1() {}

struct CarPorsche : CarSpec {
    CarPorsche();
    ~CarPorsche();
};
// orig 0x407330
CarPorsche::CarPorsche()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.wheels[0].pos = Vec3(4.0f, -1.0f, 7.0f);
    car.wheels[1].pos = Vec3(-4.0f, -1.0f, 7.0f);
    car.wheels[2].pos = Vec3(4.0f, -1.0f, -6.0f);
    car.wheels[3].pos = Vec3(-4.0f, -1.0f, -6.0f);
    car.hull[0].pos = Vec3(-5.0f, 0, -10.0f);
    car.hull[1].pos = Vec3(-4.8f, 3.0f, -10.0f);
    car.hull[2].pos = Vec3(-4.0f, 6.0f, -7.0f);
    car.hull[3].pos = Vec3(-4.0f, 6.0f, 1.0f);
    car.hull[4].pos = Vec3(-4.8f, 2.0f, 10.0f);
    car.hull[5].pos = Vec3(-5.0f, 0, 10.0f);
    car.hull[6].pos = Vec3(5.0f, 0, -10.0f);
    car.hull[7].pos = Vec3(4.8f, 3.0f, -10.0f);
    car.hull[8].pos = Vec3(4.0f, 6.0f, -7.0f);
    car.hull[9].pos = Vec3(4.0f, 6.0f, 1.0f);
    car.hull[10].pos = Vec3(4.8f, 2.0f, 10.0f);
    car.hull[11].pos = Vec3(5.0f, 0, 10.0f);
    car.centre = Vec3(0, 3.0f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x407610
CarPorsche::~CarPorsche() {}

struct CarCoupe : CarSpec {
    CarCoupe();
    ~CarCoupe();
};
// orig 0x407620
CarCoupe::CarCoupe()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.wheels[0].pos = Vec3(4.0f, -1.0f, 7.0f);
    car.wheels[1].pos = Vec3(-4.0f, -1.0f, 7.0f);
    car.wheels[2].pos = Vec3(4.0f, -1.0f, -6.0f);
    car.wheels[3].pos = Vec3(-4.0f, -1.0f, -6.0f);
    car.hull[0].pos = Vec3(-5.0f, 0, -11.0f);
    car.hull[1].pos = Vec3(-4.8f, 3.0f, -11.0f);
    car.hull[2].pos = Vec3(-4.0f, 6.0f, -7.0f);
    car.hull[3].pos = Vec3(-4.0f, 6.0f, 1.0f);
    car.hull[4].pos = Vec3(-4.8f, 2.0f, 10.0f);
    car.hull[5].pos = Vec3(-5.0f, 0, 10.0f);
    car.hull[6].pos = Vec3(5.0f, 0, -11.0f);
    car.hull[7].pos = Vec3(4.8f, 3.0f, -11.0f);
    car.hull[8].pos = Vec3(4.0f, 6.0f, -7.0f);
    car.hull[9].pos = Vec3(4.0f, 6.0f, 1.0f);
    car.hull[10].pos = Vec3(4.8f, 2.0f, 10.0f);
    car.hull[11].pos = Vec3(5.0f, 0, 10.0f);
    car.centre = Vec3(0, 3.2f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x4078F0
CarCoupe::~CarCoupe() {}

struct CarHatch2 : CarSpec {
    CarHatch2();
    ~CarHatch2();
};
// orig 0x407900
CarHatch2::CarHatch2()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.wheels[0].pos = Vec3(4.0f, -1.0f, 7.0f);
    car.wheels[1].pos = Vec3(-4.0f, -1.0f, 7.0f);
    car.wheels[2].pos = Vec3(4.0f, -1.0f, -6.0f);
    car.wheels[3].pos = Vec3(-4.0f, -1.0f, -6.0f);
    car.hull[0].pos = Vec3(-5.0f, 0, -12.0f);
    car.hull[1].pos = Vec3(-4.8f, 3.0f, -12.0f);
    car.hull[2].pos = Vec3(-4.0f, 6.0f, -6.0f);
    car.hull[3].pos = Vec3(-4.0f, 6.0f, 1.0f);
    car.hull[4].pos = Vec3(-4.8f, 3.0f, 12.0f);
    car.hull[5].pos = Vec3(-5.0f, 0, 12.0f);
    car.hull[6].pos = Vec3(5.0f, 0, -12.0f);
    car.hull[7].pos = Vec3(4.8f, 3.0f, -12.0f);
    car.hull[8].pos = Vec3(4.0f, 6.0f, -6.0f);
    car.hull[9].pos = Vec3(4.0f, 6.0f, 1.0f);
    car.hull[10].pos = Vec3(4.8f, 3.0f, 12.0f);
    car.hull[11].pos = Vec3(5.0f, 0, 12.0f);
    car.centre = Vec3(0, 2.6f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x407BE0
CarHatch2::~CarHatch2() {}

struct CarVan1 : CarSpec {
    CarVan1();
    ~CarVan1();
};
// orig 0x407BF0
CarVan1::CarVan1()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.wheels[0].pos = Vec3(4.0f, -1.0f, 7.0f);
    car.wheels[1].pos = Vec3(-4.0f, -1.0f, 7.0f);
    car.wheels[2].pos = Vec3(4.0f, -1.0f, -6.0f);
    car.wheels[3].pos = Vec3(-4.0f, -1.0f, -6.0f);
    car.hull[0].pos = Vec3(-5.0f, 0, -10.5f);
    car.hull[1].pos = Vec3(-4.8f, 9.0f, -10.5f);
    car.hull[2].pos = Vec3(-4.5f, 9.7f, -10.3f);
    car.hull[3].pos = Vec3(-4.5f, 9.7f, 8.0f);
    car.hull[4].pos = Vec3(-4.8f, 5.0f, 10.5f);
    car.hull[5].pos = Vec3(-5.0f, 0, 10.5f);
    car.hull[6].pos = Vec3(5.0f, 0, -10.5f);
    car.hull[7].pos = Vec3(4.8f, 9.0f, -10.5f);
    car.hull[8].pos = Vec3(4.5f, 9.7f, -10.3f);
    car.hull[9].pos = Vec3(4.5f, 9.7f, 8.0f);
    car.hull[10].pos = Vec3(4.8f, 5.0f, 10.5f);
    car.hull[11].pos = Vec3(5.0f, 0, 10.5f);
    car.centre = Vec3(0, 3.2f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x407ED0
CarVan1::~CarVan1() {}

struct CarVan2 : CarSpec {
    CarVan2();
    ~CarVan2();
};
// orig 0x407EE0
CarVan2::CarVan2()
{
    envmap = 0;
    scene = 0;
    body = 0;
    car.wheels[0].SetDriven(0);
    car.wheels[1].SetDriven(0);
    car.wheels[2].SetDriven(1);
    car.wheels[3].SetDriven(1);
    int i;
    for (i = 0; i < 12; i++) {
        car.hull[i].unused0c = 0.5f;
        car.hull[i].unused10 = 1.0f;
        car.hull[i].dbg = Vec3(1.0f, 1.0f, 0);
    }
    for (i = 0; i < 2; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 2; i < 4; i++) {
        car.wheels[i].dbg = Vec3(0, 0, 1.0f);
        car.wheels[i].unused180 = 0;
        car.wheels[i].width = 1.5f;
        car.wheels[i].diameter = 4.0f;
        car.wheels[i].contact = 0;
    }
    for (i = 0; i < 7; i++) car.normal_hist[i] = Vec3(0, 0, 0);
    car.hull[0].pos = Vec3(-5.0f, 0, -11.5f);
    car.hull[1].pos = Vec3(-4.8f, 9.0f, -11.5f);
    car.hull[2].pos = Vec3(-4.5f, 9.5f, -10.3f);
    car.hull[3].pos = Vec3(-4.5f, 9.5f, 6.0f);
    car.hull[4].pos = Vec3(-4.8f, 3.0f, 11.5f);
    car.hull[5].pos = Vec3(-5.0f, 0, 11.5f);
    car.hull[6].pos = Vec3(5.0f, 0, -11.5f);
    car.hull[7].pos = Vec3(4.8f, 9.0f, -11.5f);
    car.hull[8].pos = Vec3(4.5f, 9.5f, -10.3f);
    car.hull[9].pos = Vec3(4.5f, 9.5f, 6.0f);
    car.hull[10].pos = Vec3(4.8f, 3.0f, 11.5f);
    car.hull[11].pos = Vec3(5.0f, 0, 11.5f);
    car.centre = Vec3(0, 3.2f, 0);
    Matrix &r = car.rot;
    r = ScaleMatrix(1.0f, 1.0f, 1.0f);
}

// orig 0x408170
CarVan2::~CarVan2() {}

// A loaded scene (the 3DS loader's base)
struct SceneLoader {
    int ObjectCount();                                      // orig 0x461620
    ObjectNode *GetObject(int i);                           // orig 0x461630
    ObjectNode *FindObject(const char *name);               // orig 0x461660
};
#include "fog.h"
#include "scene.h"
#include "sprites.h"

// A light's position on its car: not Vec3, which has constructors here (the original holds the table as static data); a struct array,
// 8-aligned in .data as in the original (a float[][3] is only 4-aligned)
struct LightPos {
    float x, y, z;
};
LightPos g_car_light_pos[72] = {    // 0x47B108, [model][front, rear, left or right indicator][which] as model*8 + kind*2 + which
    {6.0f, 1.7f, 18.0f},
    {-6.0f, 1.7f, 18.0f},
    {7.0f, 5.1f, -17.0f},
    {-7.0f, 5.1f, -17.0f},
    {-7.0f, 1.5f, 18.0f},
    {-7.0f, 1.5f, -17.0f},
    {7.0f, 1.5f, -17.0f},
    {7.0f, 1.5f, 18.0f},
    {6.0f, 1.7f, 18.0f},
    {-6.0f, 1.7f, 18.0f},
    {7.0f, 5.1f, -18.0f},
    {-7.0f, 5.1f, -18.0f},
    {-7.0f, 1.5f, 18.0f},
    {-7.0f, 1.5f, -18.0f},
    {7.0f, 1.5f, -18.0f},
    {7.0f, 1.5f, 18.0f},
    {6.0f, 2.0f, 18.0f},
    {-6.0f, 2.0f, 18.0f},
    {5.8f, 2.2f, -16.0f},
    {-5.8f, 2.2f, -16.0f},
    {-7.0f, 2.0f, 18.0f},
    {-7.0f, 2.0f, -18.0f},
    {7.0f, 2.0f, -18.0f},
    {7.0f, 2.0f, 18.0f},
    {6.0f, 2.0f, 18.0f},
    {-6.0f, 2.0f, 18.0f},
    {6.0f, 2.2f, -16.0f},
    {-6.0f, 2.2f, -16.0f},
    {-7.0f, 2.0f, 18.0f},
    {-7.0f, 2.0f, -16.0f},
    {7.0f, 2.0f, -16.0f},
    {7.0f, 2.0f, 18.0f},
    {6.0f, 2.0f, 18.0f},
    {-6.0f, 2.0f, 18.0f},
    {6.0f, 2.0f, -19.0f},
    {-6.0f, 2.0f, -19.0f},
    {-7.0f, 2.0f, 18.0f},
    {-7.0f, 2.0f, -19.0f},
    {7.0f, 2.0f, -18.0f},
    {7.0f, 2.0f, 18.0f},
    {6.0f, 2.0f, 18.0f},
    {-6.0f, 2.0f, 18.0f},
    {6.0f, 2.0f, -19.0f},
    {-6.0f, 2.0f, -19.0f},
    {-7.0f, 2.0f, 18.0f},
    {-7.0f, 2.0f, -19.0f},
    {7.0f, 2.0f, -19.0f},
    {7.0f, 2.0f, 18.0f},
    {8.0f, 8.5f, 35.0f},
    {-8.0f, 8.5f, 35.0f},
    {7.5f, 8.5f, -35.0f},
    {-7.5f, 8.5f, -35.0f},
    {-8.0f, 9.5f, 35.0f},
    {-8.0f, 9.5f, -35.0f},
    {8.0f, 9.5f, -35.0f},
    {8.0f, 9.5f, 35.0f},
    {6.0f, 1.2f, 17.0f},
    {-6.0f, 1.2f, 17.0f},
    {5.0f, 1.5f, -16.0f},
    {-5.0f, 1.5f, -16.0f},
    {-6.0f, 0.5f, 17.0f},
    {-6.0f, 0.5f, -16.0f},
    {6.0f, 0.5f, -16.0f},
    {6.0f, 0.5f, 17.0f},
    {6.0f, 0.5f, 18.0f},
    {-6.0f, 0.5f, 18.0f},
    {5.0f, 2.7f, -19.0f},
    {-5.0f, 2.7f, -19.0f},
    {-7.0f, 0.5f, 18.0f},
    {-7.0f, 0.5f, -18.0f},
    {7.0f, 0.5f, -18.0f},
    {7.0f, 0.5f, 18.0f},
};
#include "fesettings.h"

// orig 0x408180: where a light sits on its car (before the scale of 2.06); 2% further out along the car on the Glide driver. v is constructed first (EH state 0 before the
// copy) and filled member by member (the table's base is folded into each load).
Vec3 CarLightPos(int model, int kind, int which)
{
    Vec3 v;
    int i = which + (kind + model * 4) * 2;
    v.x = g_car_light_pos[i].x;
    v.y = g_car_light_pos[i].y;
    v.z = g_car_light_pos[i].z;
    if (Fe_GetDriver() == 1) v.z *= 1.02f;
    return v;
}

// orig 0x408210: switches the environment map (every textured material's second texture). Original bugs, kept: the
// material list is never freed, and materials the cars of a model share (all but the body's own) change for all of
// them. Nothing when it is already in that state; 0 only for no model. One return after the if/else: VC6 copies it into
// both branches, and the 1 stored there does not share a register with it.
int Car_SetEnvMap(int on, CarSpec *spec, Texture *tex)
{
    if (!spec) return 0;
    if (spec->envmap == on) return 1;
    Material **list = spec->body->mesh->ListMaterials();
    if (tex && on) {
        for (; *list; list++)
            if ((*list)->texture) {
                (*list)->texture2 = tex;
                (*list)->tex2_mode = 2;
            }
        spec->envmap = 1;
    } else {
        for (; *list; list++)
            if ((*list)->texture2) (*list)->texture2 = 0;
        spec->envmap = 0;
    }
    return 1;
}

// Half a turn about the vertical axis, before the tyres are looked up (x and z negated)
inline void HalfTurn(Mesh *m)
{
    for (int j = 0; j < m->nverts; j++) {
        m->verts[j].pos.x = -m->verts[j].pos.x;
        m->verts[j].pos.z = -m->verts[j].pos.z;
    }
}

// orig 0x4082B0: a loaded car model's set-up: every object scaled by 12.363 (mesh, position, pivot), the body and
// the four tyres looked up, the tyres unshaded, then the model's fix-ups by flags (0x10 half a turn before the lookup,
// 8 half a turn after it, 4 the front and rear tyres' places swapped and their heights negated, 1 the tyres
// rotated, 2 their places turned by half a turn), the welds, the body's environment map and every object's normals. 0
// also for a missing tyre.
// - The vertex loops are indexed (VC6 steps a pointer and counts down; the pointer is loaded after the count test).
// - Values read before the stores that overwrite them are float locals (kept on the FPU stack, read in declaration
//   order); a member read in the assignment itself would be read after the earlier stores (/Oa). The mirror after
//   the lookup copies y through such a local, read after x's store.
// - The sixth parameter is unused too: game main passes the model's index (0..8).
int CarModel_Prepare(ObjectNode **parts, SceneLoader *loader, int unused, Texture *envtex, unsigned int flags,
                     int model)
{
    int i;
    for (i = 0; i < loader->ObjectCount(); i++) {
        loader->GetObject(i)->mesh->Scale(12.363f);
        loader->GetObject(i)->pos.MulAssign(12.363f);
        loader->GetObject(i)->pivot.MulAssign(12.363f);
        if (flags & 0x10) HalfTurn(loader->GetObject(i)->mesh);
    }
    parts[0] = loader->FindObject("Body");
    {
        char names[4][8] = { "TireRF", "TireLF", "TireRB", "TireLB" };
        ObjectNode *tire[4];
        int k;
        for (k = 0; k < 4; k++) {
            tire[k] = loader->FindObject(names[k]);
            if (!tire[k]) {
                cout << "Could not find wheel " << k << endl;
                return 0;
            }
            parts[k + 1] = tire[k];
            for (Material **m = tire[k]->mesh->ListMaterials(); *m; m++) (*m)->SetShade(0);
        }
        if (flags & 8) {
            for (i = 0; i < loader->ObjectCount(); i++) {
                Mesh *m = loader->GetObject(i)->mesh;
                for (int j = 0; j < m->nverts; j++) {
                    m->verts[j].pos.x = -m->verts[j].pos.x;
                    float y = m->verts[j].pos.y;
                    m->verts[j].pos.y = y;
                    m->verts[j].pos.z = -m->verts[j].pos.z;
                }
            }
        }
        if (flags & 4) {
            Vec3 t = tire[0]->pos;
            tire[0]->pos = tire[2]->pos;
            tire[2]->pos = t;
            t = tire[1]->pos;
            tire[1]->pos = tire[3]->pos;
            tire[3]->pos = t;
            tire[0]->pos.y *= -1.0f;
            tire[1]->pos.y *= -1.0f;
            tire[2]->pos.y *= -1.0f;
            tire[3]->pos.y *= -1.0f;
        }
        for (k = 0; k < 4; k++) {
            if (flags & 1) {
                float x = tire[k]->pos.x, z = tire[k]->pos.z, y = tire[k]->pos.y;
                tire[k]->pos.x = y;
                tire[k]->pos.y = -z;
                tire[k]->pos.z = -x;
                Mesh *m = tire[k]->mesh;
                for (int j = 0; j < m->nverts; j++) {
                    MeshVertex *v = &m->verts[j];
                    float x = v->pos.x, y = v->pos.y;
                    v->pos.x = y;
                    v->pos.y = -v->pos.z;
                    v->pos.z = -x;
                }
            }
            if (flags & 2) {
                float z = tire[k]->pos.z, x = tire[k]->pos.x;
                tire[k]->pos.x = -x;
                tire[k]->pos.z = -z;
            }
            tire[k]->mesh->Weld(0.001f);
        }
    }
    Mesh *body = parts[0]->mesh;
    body->Weld(0.001f);
    g_car_489a68 = 0;
    if (envtex) {
        for (Material **m = body->ListMaterials(); *m; m++)
            if ((*m)->texture) {
                (*m)->texture2 = envtex;
                (*m)->tex2_mode = 2;
                (*m)->flags &= ~2;
            }
    }
    for (i = 0; i < loader->ObjectCount(); i++) {
        loader->GetObject(i)->mesh->CalcNormals();
        loader->GetObject(i)->Prepare();
    }
    return 0;
}

Vec3 CarLightPos(int model, int kind, int which);

// orig 0x408700: a car of a prepared model (parts: the body and the four tyres) into spec: a new scene with the
// re-skinned body, per wheel a shared clone of its tyre on the wheel's node (the wheel at the tyre's position raised by
// the body's height), the three glow prototypes' materials (additive, alpha 0.85, 0.85, 0.65; the game passes one
// sprite for the front lights and the indicators, so both end at 0.65) and four glow nodes (front and rear lights on
// the car unless no_lights, the indicators), then the wheels, hull and centre scaled by 3.17. Returns 0. Six EH states
// as in the original (the scene's and the four lights' new, the wheel offset).
// - parts[0] is read where used (VC6 hoists it out of the wheel loop and keeps it for the body clone; a local copy
//   before the loop is loaded differently), the tyre after the offset is built.
// - The body clone and the lights are used through spec's members (a local for the clone, or an inline helper for
//   the glows, schedules or reloads differently).
int CarSpec_Build(TexCache *cache, CarSpec *spec, ObjectNode **parts, int no_lights, SpriteElem *m5,
                  SpriteElem *m6, SpriteElem *m7, int model, const char *skin)
{
    spec->scene = new Scene;
    int k;
    for (k = 0; k < 4; k++) {
        Wheel *w = &spec->car.wheels[k];
        Vec3 off = parts[0]->pos;
        off.x = 0;
        off.z = 0;
        w->pos = parts[1 + k]->pos + off;
        w->tire = CloneShared(parts[1 + k]);
        w->tire->AttachTo(w);
        w->tire->pos.x = 0;
        w->tire->pos.y = 0;
        w->tire->pos.z = 0;
        w->tire->pivot.x = 0;
        w->tire->pivot.y = 0;
        w->tire->pivot.z = 0;
        w->AttachTo(&spec->car);
        w->ppos = w->pos;
        w->pprev = w->pos;
    }
    spec->body = CloneSkinned(parts[0], cache, skin);
    spec->body->pos.x = 0;
    spec->body->pos.z = 0;
    spec->body->AttachTo(spec->scene);
    spec->scene->AttachTo(&spec->car);
    spec->scene->pos = Vec3(0, 0, 0);
    spec->glow_proto[0] = m5;
    spec->glow_proto[1] = m6;
    spec->glow_proto[2] = m7;
    m5->material->SetBlend(4, 1);
    m6->material->SetBlend(4, 1);
    m7->material->SetBlend(4, 1);
    m5->material->alpha = 0.85f;
    m6->material->alpha = 0.85f;
    m7->material->alpha = 0.65f;
    m5->material->SetAlphaMode(1);
    m6->material->SetAlphaMode(1);
    m7->material->SetAlphaMode(1);
    spec->front_lights = new Sprites(2, m5);
    if (!no_lights) spec->front_lights->AttachTo(&spec->car);
    spec->front_lights->elems[0].pos = CarLightPos(model, 0, 0) * 2.0605f;
    spec->front_lights->elems[1].pos = CarLightPos(model, 0, 1) * 2.0605f;
    spec->front_lights->elems[0].size = 10.0f;
    spec->front_lights->elems[1].size = 10.0f;
    spec->front_lights->SetDepthBias(0.02f);
    spec->rear_lights = new Sprites(2, m6);
    if (!no_lights) spec->rear_lights->AttachTo(&spec->car);
    spec->rear_lights->elems[0].pos = CarLightPos(model, 1, 0) * 2.0605f;
    spec->rear_lights->elems[1].pos = CarLightPos(model, 1, 1) * 2.0605f;
    spec->rear_lights->elems[0].size = 10.0f;
    spec->rear_lights->elems[1].size = 10.0f;
    spec->rear_lights->SetDepthBias(0.05f);
    spec->indicator_left = new Sprites(2, m7);
    spec->indicator_left->elems[0].pos = CarLightPos(model, 2, 0) * 2.0605f;
    spec->indicator_left->elems[1].pos = CarLightPos(model, 2, 1) * 2.0605f;
    spec->indicator_left->elems[0].size = 10.0f;
    spec->indicator_left->elems[1].size = 10.0f;
    spec->indicator_left->SetDepthBias(0.03f);
    spec->indicator_right = new Sprites(2, m7);
    spec->indicator_right->elems[0].pos = CarLightPos(model, 3, 0) * 2.0605f;
    spec->indicator_right->elems[1].pos = CarLightPos(model, 3, 1) * 2.0605f;
    spec->indicator_right->elems[0].size = 10.0f;
    spec->indicator_right->elems[1].size = 10.0f;
    spec->indicator_right->SetDepthBias(0.03f);
    g_car_489a68 = 0;
    for (k = 0; k < 4; k++) {
        spec->car.wheels[k].width *= 3.17f;
        spec->car.wheels[k].diameter *= 3.17f;
    }
    for (int i = 0; i < 12; i++) spec->car.hull[i].pos = spec->car.hull[i].pos * 3.17f;
    spec->car.centre = spec->car.centre * 3.17f;
    return 0;
}

#include "shadowmat.h"

// orig 0x408D20
ShadowMat::ShadowMat(TexCache *cache)
{
    material = 0;
    texture = 0;
    material = new Material;
    if (!material) return;
    texture = cache->Load("ar.dat/shadow.tga", 3);
    if (!texture || !texture->IsOk()) return;
    texture->Convert(0x11);
    material->texture = texture;
    material->SetShade(0);
    material->SetAlphaMode(1);
    material->SetBlend(4, 5);
    material->diffuse.r = 1.0f;
    material->diffuse.g = 1.0f;
    material->diffuse.b = 1.0f;
    material->flags |= 2;
}

// orig 0x408E00. Original bug, kept: the texture stays in the cache's list as a freed pointer (harmless in the game: the
// one ShadowMat goes at the end, when the cache isn't used any more)
ShadowMat::~ShadowMat()
{
    if (texture) delete texture;
    if (material) delete material;
}

// orig 0x408E30: the shadow quad under the car: 124 by 56 around the car's position along its forward direction (the
// normalised sum of its rotation's rows 2 and 3), each corner on the ground plus 0.2, textured with the shadow and
// drawn in the car's parent's frame. 0 without a texture, a car or a parent.
// - Four EH states as in the original (the corners, f, side, the vertices): the operators that may throw are only
//   operator* and the ground height, so the temporaries get none.
// - The rows' sum goes into a named t in its own block: it is passed by address (an out-of-line constructor's result
//   would be passed as the returned eax), and as nothing that may throw happens while it lives it gets no EH state.
// - f and side through the inline constructor (its stores come before the next call's pushes; side's values go
//   through the FPU).
int ShadowMat::Draw(Device *dev, CarSpec *spec, int unused, CameraNode *cam)
{
    if (!texture || !spec) return 0;
    Node *parent = spec->car.parent;
    if (!parent) return 0;
    dev->SetCameraMatrix(&cam->world);
    Perspective(dev, cam->zoom, 1.0f, cam->znear, cam->zfar);
    dev->SetObjectMatrix(&parent->world);
    Vec3 c[4];
    Vec3 f(0, 0, 1.0f);
    const Matrix &r = spec->car.rot;
    {
        Vec3 t;
        t.Set(r.m[3][0] + r.m[2][0], r.m[3][1] + r.m[2][1], r.m[3][2] + r.m[2][2]);
        f.Set(t);
    }
    f.NormalizeScaled();
    Vec3 side(f.z, f.y, -f.x);
    f.Set(f * 62.0f);
    side.Set(side * 28.0f);
    c[0] = spec->car.pos + f * 1.0f + side;
    c[1] = spec->car.pos + f * 1.0f - side;
    c[2] = spec->car.pos - f * 1.0f - side;
    c[3] = spec->car.pos - f * 1.0f + side;
    c[0].y = GroundHeight(c[0].x, c[0].z) + 0.2f;
    c[1].y = GroundHeight(c[1].x, c[1].z) + 0.2f;
    c[2].y = GroundHeight(c[2].x, c[2].z) + 0.2f;
    c[3].y = GroundHeight(c[3].x, c[3].z) + 0.2f;
    GVertex v[4];
    for (int i = 0; i < 4; i++) {
        v[i].pos = c[i];
        v[i].c.r = 1.0f;
        v[i].c.g = 1.0f;
        v[i].c.b = 1.0f;
    }
    v[0].uv[0].u = 0;
    v[0].uv[0].v = 0;
    v[1].uv[0].u = 1.0f;
    v[1].uv[0].v = 0;
    v[2].uv[0].u = 1.0f;
    v[2].uv[0].v = 1.0f;
    v[3].uv[0].u = 0;
    v[3].uv[0].v = 1.0f;
    dev->SetMaterial(material);
    dev->DrawPolygon(v, 4);
    return 1;
}

// Fold-order stand-ins (no code in the program: unreferenced, the link drops them). LINK sorts every function section
// with an unstable qsort before folding identical functions, so the survivor of a fold group depends on the whole set
// of sections (analysis/link6_layout.md, "the linker's folding"). MathMatrix's inline destructor added one section and
// flipped the runtime's unwind filter (ehvecdtr's copy at 0x466D00 lost to frame.obj's: everything after it 0x20 off).
// Eleven sections give every one of the 32 groups the original's survivor; of 0 to 23, only 19 do so too (three, for
// one, leave LIBC a_map's _strncnt kept instead of the copy at 0x471A43). Any change to the number of functions in the
// program can change these numbers.
template <int N> struct FoldPad { void Pad() {} };
template struct FoldPad<1>;
template struct FoldPad<2>;
template struct FoldPad<3>;
template struct FoldPad<4>;
template struct FoldPad<5>;
template struct FoldPad<6>;
template struct FoldPad<7>;
template struct FoldPad<8>;
template struct FoldPad<9>;
template struct FoldPad<10>;
template struct FoldPad<11>;
