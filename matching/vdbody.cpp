// Matching decompilation: d3d.vd's body, one translation unit (the object at orig 0x100011F0; Visual C++ 6.0 SP4
// /O2 /G6, compared with d3d.vd by tools/matching/cmpfn.py).
//
// Why one file: the original's data says so (analysis/link6_layout.md, "d3d.vd's data: one object"). Its .bss after
// vdexports' is one block in which the guards and statics of the drawing functions interleave with the globals of the
// start-up, device, state and frame code, and its .data holds those files' globals before their string literals. The
// linker's pull order needs the body as a library member after vdexports.
//
// The parts, in the original's order; each keeps its own notes:
//   vdprim     0x100011F0  the clip-plane sets, the vertex pool and the alpha list (their start-up code)
//   vdfrustum  0x100015B0  the frustum and viewport planes, the shared Vec3 helpers
//   vdclip     0x100019F0  ClipPolygon, the pool's Grow, ClipLine
//   vdstartup  0x10002010  the device lists, GetIDevices' body, the cleanup
//   vdutil     0x10002440  the texture surface helpers, the dummy and child windows, the texture format callback
//   vdenum     0x10002BF0  the device enumeration at load time
//   vddevice   0x10004150  opening the driver and the device, the Device's constructor and stubs, the texture manager
//   vdstate    0x100063F0  the device's state, open and close, lock, clear colour, fog, clear
//   vdframe    0x100071C0  frame, viewport, projection, the camera matrix, the lights
//   vddraw     0x10008820  the triangle batch, blending, FillRect, DrawMesh, lines and fans, SetObjectMatrix
//   vdrstate   0x10009F80  the default material, SetMaterial, the alpha and depth tests
//   vdimmed    0x1000A760  immediate mode: points, lines, strips, triangles, fans, polygons
//   vdsprite   0x1000CF20  DrawSprite, the pool's Rewind, the alpha list's Draw and Sort
//
// The shared declarations come first, as the original's header would have them. Where the files had declared a type
// differently, one declaration had to serve all: Vec2's empty constructor and destructor are inline (the original's
// static vertices in ClipLine and DrawPoints construct nothing; where its out-of-line copy ends up is the linker's fold
// survivor, 0x1000B390 in the original: matched last), the vertex has vdclip's layout, the pool has vdprim's members
// and vdclip's Grow and Alloc, PlaneSet declares the engine's constructor and destructor. The Windows and DirectX
// headers come first; the device and driver records are vdenum's (the others had padded views of them), String has
// every member any file declared. The device is vddevice's class (DeviceBase with the game's device interface; its
// member function Vertex is why later parts write ::Vertex). The depth comparison is vdenum's DepthsMatch, through the
// record's FindMode (vddevice's own inline copy compiled the same). A class-type global must not be declared extern
// after its definition: VC6 then emits a second set of its start-up stubs. DeviceBase and Device are vdstate's (they
// add the window, statistics and material fields and its helpers); the device part names the surfaces through vdstate's
// g_surface array, as the original's code reads them. The matrix globals (camera, object, projection) and the
// viewport's corners have no start-up code in the original, so their types construct nothing: Matrix is plain and the
// frame part's computed values are MatrixV (with the constructors) and the types derived from it; the corners are a
// plain Point2 (Point2C constructs one; Vec2 is the texture pair). The vertex's colour is a Vec3 (the drawing part's
// layout) and the texture pair has a hand-written operator=. Vec3's operator+ is out of line, defined after
// DrawTriangles (0x1000B8A0): inline, VC6 expands it in DrawTriangles' flat colour and spends the inline budget
// otherwise; DrawMesh writes its sum out. DrawSprite expands what the other parts call (the pool's growth, the alpha
// list's Add, whose __asm gives it the ebp frame) and calls what they expand (the pool's Rewind; the vertex constructor
// for each new vertex): its twins AllocS, GrowS, AddBlockS and AddS stand in for that, VertexPool::Rewind is a plain
// function after DrawSprite (0x1000D540) and the frame part writes its statements out. The face colour and normal are
// Vec3 globals without start-up code in the original: Vec3 has no constructor.
#pragma comment(lib, "vd3dge")
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "fog.h"

// Direct3D's GUIDs, defined here as `#define INITGUID` before DirectX 7's d3d.h defines them (orig 0x10017148-0x100172F7,
// this object's .rdata before its constants; values from d3d.vd). VC6's d3d.h names where it has the GUID, else its
// address (DirectX 6 and 7's own; nothing refers to them). The driver linked no dxguid.lib member (its Rich header
// counts no unmarked object).
extern "C" const GUID IID_IDirect3D = { 0x3BBA0080, 0x2421, 0x11CF, { 0xA3, 0x1A, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };
extern "C" const GUID IID_IDirect3D2 = { 0x6AAE1EC1, 0x662A, 0x11D0, { 0x88, 0x9D, 0x00, 0xAA, 0x00, 0xBB, 0xB7, 0x6A } };
extern "C" const GUID g_guid_10017168 = { 0xBB223240, 0xE72B, 0x11D0, { 0xA9, 0xB4, 0x00, 0xAA, 0x00, 0xC0, 0x99, 0x3E } };  // not in VC6's d3d.h
extern "C" const GUID g_guid_10017178 = { 0xF5049E77, 0x4861, 0x11D2, { 0xA4, 0x07, 0x00, 0xA0, 0xC9, 0x06, 0x29, 0xA8 } };  // not in VC6's d3d.h
extern "C" const GUID IID_IDirect3DRampDevice = { 0xF2086B20, 0x259F, 0x11CF, { 0xA3, 0x1A, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };
extern "C" const GUID IID_IDirect3DRGBDevice = { 0xA4665C60, 0x2673, 0x11CF, { 0xA3, 0x1A, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };
extern "C" const GUID IID_IDirect3DHALDevice = { 0x84E63DE0, 0x46AA, 0x11CF, { 0x81, 0x6F, 0x00, 0x00, 0xC0, 0x20, 0x15, 0x6E } };
extern "C" const GUID IID_IDirect3DMMXDevice = { 0x881949A1, 0xD6F3, 0x11D0, { 0x89, 0xAB, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };
extern "C" const GUID g_guid_100171C8 = { 0x50936643, 0x13E9, 0x11D1, { 0x89, 0xAA, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };  // not in VC6's d3d.h
extern "C" const GUID g_guid_100171D8 = { 0x8767DF22, 0xBACC, 0x11D1, { 0x89, 0x69, 0x00, 0xA0, 0xC9, 0x06, 0x29, 0xA8 } };  // not in VC6's d3d.h
extern "C" const GUID g_guid_100171E8 = { 0xF5049E78, 0x4861, 0x11D2, { 0xA4, 0x07, 0x00, 0xA0, 0xC9, 0x06, 0x29, 0xA8 } };  // not in VC6's d3d.h
extern "C" const GUID IID_IDirect3DDevice = { 0x64108800, 0x957D, 0x11D0, { 0x89, 0xAB, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };
extern "C" const GUID IID_IDirect3DDevice2 = { 0x93281501, 0x8CF8, 0x11D0, { 0x89, 0xAB, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };
extern "C" const GUID g_guid_10017218 = { 0xB0AB3B60, 0x33D7, 0x11D1, { 0xA9, 0x81, 0x00, 0xC0, 0x4F, 0xD7, 0xB1, 0x74 } };  // not in VC6's d3d.h
extern "C" const GUID g_guid_10017228 = { 0xF5049E79, 0x4861, 0x11D2, { 0xA4, 0x07, 0x00, 0xA0, 0xC9, 0x06, 0x29, 0xA8 } };  // not in VC6's d3d.h
extern "C" const GUID IID_IDirect3DTexture = { 0x2CDCD9E0, 0x25A0, 0x11CF, { 0xA3, 0x1A, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };
extern "C" const GUID IID_IDirect3DTexture2 = { 0x93281502, 0x8CF8, 0x11D0, { 0x89, 0xAB, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };
extern "C" const GUID IID_IDirect3DLight = { 0x4417C142, 0x33AD, 0x11CF, { 0x81, 0x6F, 0x00, 0x00, 0xC0, 0x20, 0x15, 0x6E } };
extern "C" const GUID IID_IDirect3DMaterial = { 0x4417C144, 0x33AD, 0x11CF, { 0x81, 0x6F, 0x00, 0x00, 0xC0, 0x20, 0x15, 0x6E } };
extern "C" const GUID IID_IDirect3DMaterial2 = { 0x93281503, 0x8CF8, 0x11D0, { 0x89, 0xAB, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };
extern "C" const GUID g_guid_10017288 = { 0xCA9C46F4, 0xD3C5, 0x11D1, { 0xB7, 0x5A, 0x00, 0x60, 0x08, 0x52, 0xB3, 0x12 } };  // not in VC6's d3d.h
extern "C" const GUID IID_IDirect3DExecuteBuffer = { 0x4417C145, 0x33AD, 0x11CF, { 0x81, 0x6F, 0x00, 0x00, 0xC0, 0x20, 0x15, 0x6E } };
extern "C" const GUID IID_IDirect3DViewport = { 0x4417C146, 0x33AD, 0x11CF, { 0x81, 0x6F, 0x00, 0x00, 0xC0, 0x20, 0x15, 0x6E } };
extern "C" const GUID IID_IDirect3DViewport2 = { 0x93281500, 0x8CF8, 0x11D0, { 0x89, 0xAB, 0x00, 0xA0, 0xC9, 0x05, 0x41, 0x29 } };
extern "C" const GUID g_guid_100172C8 = { 0xB0AB3B61, 0x33D7, 0x11D1, { 0xA9, 0x81, 0x00, 0xC0, 0x4F, 0xD7, 0xB1, 0x74 } };  // not in VC6's d3d.h
extern "C" const GUID g_guid_100172D8 = { 0x7A503555, 0x4A83, 0x11D1, { 0xA5, 0xDB, 0x00, 0xA0, 0xC9, 0x03, 0x67, 0xF8 } };  // not in VC6's d3d.h
extern "C" const GUID g_guid_100172E8 = { 0xF5049E7D, 0x4861, 0x11D2, { 0xA4, 0x07, 0x00, 0xA0, 0xC9, 0x06, 0x29, 0xA8 } };  // not in VC6's d3d.h

struct Vec3;
float LenSq(const Vec3 &v);

struct Vec3V;
// The engine's vector. Plain: the face colour and normal are globals without start-up code in the original, so the
// type constructs nothing; the values the code builds are Vec3V (below), which adds the constructors
struct Vec3 {
    float x, y, z;
    // Hand-written: Scale's temporary keeps x on the FPU until the end
    void operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    void Copy(const Vec3 &v);                       // name unknown
    Vec3 &Set(float ax, float ay, float az);
    Vec3V operator-(const Vec3 &b) const;               // orig 0x10007B70 (vdframe part)
    Vec3V operator+(const Vec3 &b) const;               // orig 0x1000B8A0 (vdimmed part, after DrawTriangles)
    Vec3V operator*(float s) const;                     // orig 0x10009820 (vddraw part)
    Vec3V operator*(const Vec3 &b) const;               // orig 0x10009850 (vddraw part)
    // Multiplied by b component by component (inline; out of line 0x1000C100)
    void MulBy(const Vec3 &b);
    void operator*=(float s);
    // Each component above 1 made 1, compared as bits (lights only add, so all are positive; out of line 0x1000B910).
    // The float stores: on the global face colour VC6 stores y and z as immediates (the original)
    void Clamp1();
    float Dot(const Vec3 &v) const;
    float Length() const { return (float)sqrt(x * x + y * y + z * z); }
    void Normalize();
    void Scale(float s);                            // name unknown
    // Normalize's inline twin through LenSq and Scale, expanded in SetViewportPlanes (names unknown). Its helpers
    // matter: their expansions use up that function's inline budget, so its array's destructor loop stays a call
    // of the vector destructor iterator (written out, or with the twin alone, VC6 expands the loop)
    void Zero() { x = y = z = 0; }
    float Len() const { return (float)sqrt(LenSq(*this)); }
    void Unit()
    {
        float len = Len();
        if (len == 0) {
            Zero();
            return;
        }
        Scale(1.0f / len);
        if (Len() <= 0)
            Zero();
        if (Len() > 2.0f)
            Zero();
    }
};
// A vector the code builds: empty constructor and destructor, the three-float constructor
struct Vec3V : Vec3 {
    Vec3V() {}
    Vec3V(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    // Empty and inline: it vanishes on single objects; a local array's destructor loop calls the vector destructor
    // iterator with its out-of-line copy once the function's inline budget has run out (the linker folds the copy
    // with the driver's other empty functions at 0x10002000)
    ~Vec3V() {}
    // Hand-written, both: an implicit copy assignment would call the base's (one inline level more)
    void operator=(const Vec3V &v) { x = v.x; y = v.y; z = v.z; }
    void operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
};
inline void Vec3::operator*=(float s) { *this = Vec3V(s * x, s * y, s * z); }

// A clip plane: the normal points in, a point p is inside when n.Dot(p) >= d (0x18 bytes)
struct Plane {
    Vec3V n;                     // +0x00
    float d;                    // +0x0C
    int unused10;               // +0x10 1 from the constructor (through SetUnused10); nothing reads it
    int unused14;               // +0x14 0 from the constructor (through SetUnused14); nothing reads it
};
// A set of clip planes (two arrays of n planes; 0x10 bytes)
struct PlaneSet {
    int count;                  // +0x00
    Plane *planes;       // +0x04
    Plane *planes2;      // +0x08 (never freed)
    int unused0C;               // +0x0C
    PlaneSet(int n);                                        // orig 0x10015400
    ~PlaneSet();                                            // orig 0x10015470
};

// A texture coordinate pair: empty inline constructor and destructor (ClipLine's static vertex calls neither; their
// out-of-line copies, 0x1000B390 and the shared empty 0x10002000, are what the vector iterators get)
#include "vec2.h"
inline void Vec3::MulBy(const Vec3 &b) { *this = Vec3V(b.x * x, b.y * y, b.z * z); }
// A transformed vertex (0x38 bytes)
struct Vertex {
    float x, y;                 // +0x00
    Vertex *next;               // +0x08 the polygon's next vertex
    Vec3 color;                 // +0x0C 0..255
    unsigned clip;              // +0x18 outcode
    float a;                    // +0x1C 0..255
    float z;                    // +0x20
    float w;                    // +0x24
    Vec2 uv[2];                 // +0x28
    // A copy but for next and clip (inline; out of line 0x1000C1C0, after DrawTriStrip)
    void CopyData(const Vertex &o);
};

// A growable array of the pool's blocks (name unknown). An object of its own inside the pool: its inline Add is what
// gives the original's registers in the pool's AddBlock (written into the pool, VC6 allocates them otherwise)
struct BlockList {
    Vertex **data;              // +0x00
    int grow;                   // +0x04 data grows by this many entries
    int capacity;               // +0x08 entries in data
    int count;                  // +0x0C
    void Add(Vertex *b)
    {
        if (count == capacity) {
            Vertex **nb = new Vertex *[grow + capacity];
            memcpy(nb, data, capacity * 4);
            delete data;
            data = nb;
            capacity += grow;
        }
        data[count++] = b;
    }
};

// The pool of transformed vertices: blocks of vertices, a new one twice the size when the current runs out.
// Original bug, kept: every caller but DrawSprite takes the chain's start (mark) before Alloc; when Alloc starts a new
// block, the polygon's vertices go there and the chain drawn still starts in the old one
struct VertexPool {
    BlockList blocks;           // +0x00
    int block_size;             // +0x10 vertices in the newest block
    int left;                   // +0x14 free in the current block
    int used;                   // +0x18
    Vertex *newest;             // +0x1C the last block made
    Vertex *next;               // +0x20 the next free vertex
    Vertex *mark;               // +0x24
    // orig 0x10001300 (inline, in the initialiser's constructor call). The new block goes into newest first and
    // AddBlock takes it from there
    VertexPool()
    {
        blocks.data = new Vertex *[0x40];
        blocks.grow = 0x40;
        blocks.capacity = 0x40;
        blocks.count = 0;
        block_size = 0x8000;
        newest = new Vertex[0x8000];
        AddBlock();
    }
    // orig 0x10001420 (inline). Original bug kept: right with one block only; with more it deletes the first block's
    // second, third ... vertex instead of the other blocks
    ~VertexPool()
    {
        Vertex *b = *blocks.data;
        for (int i = 0; i < blocks.count; i++)
            delete[] b++;
        delete blocks.data;
    }
    // Starts using the newest block (also inline in VertexPool::Grow)
    void AddBlock()
    {
        blocks.Add(newest);
        mark = next = newest;     // next first
        left = block_size;
        used = 0;
    }
    void Grow();
    // Grow's inline twin (DrawSprite's allocation expands it; the other parts call Grow)
    void GrowS();
    void AddBlockS()
    {
        blocks.Add(newest);
        Rewind();
    }
    void Rewind();                                          // orig 0x1000D540 (vdsprite part, after DrawSprite)
    // Back to the mark (the last polygon held back) (inline; vdimmed part)
    void Reset()
    {
        next = mark;
        left += used;
        used = 0;
    }
    // n vertices chained from there. The pointer read is the one advanced; the first vertex is a copy made before the
    // loop (the registers follow it). prev's equal-arm ?: gives it two defs, so VC6 keeps the last store (prev[-1]) in
    // the register of prev as the original does instead of folding it into v's (DrawPolygon; the constant counts of
    // DrawTriFan etc. compile the same either way)
    Vertex *Alloc(int n)
    {
        Vertex *v = next;
        if (n > left) {
            Grow();
            v = next;
        }
        left -= n;
        used = n;
        Vertex *prev = v ? v : v, *first = v;
        for (int k = n; k > 0; k--) { v++; prev->next = v; prev = v; }
        prev[-1].next = 0;
        next = v;
        return first;
    }
    // The pointer read is the one advanced (it stays in eax, as in the original); the first vertex is a copy made after
    // the stores, as in Alloc (before, the copy had to come before the stores for left's and the count's registers, one
    // store early)
    Vertex *AllocS(int n)
    {
        Vertex *e = next;
        if (left < n) {
            GrowS();
            e = next;
        }
        left -= n;
        used = n;
        Vertex *prev = e, *v = e;
        for (int k = n; k > 0; k--) { e++; prev->next = e; prev = e; }
        prev[-1].next = 0;
        next = e;
        return v;
    }
    // Keeps the vertices given out (a polygon held back: the mark moves past them)
    void Keep() { mark = next; used = 0; }
    // Original bug, kept: a vertex that uses up the block is counted in the new one, so left is one too high after Reset;
    // and when Alloc(n) has used up a block exactly (left 0), this one goes on past its end
    Vertex *Alloc()
    {
        Vertex *v = next;
        next++;
        if (--left == 0)
            Grow();
        used++;
        return v;
    }
};
struct Device;
struct Material;
// A polygon held back until the next Frame(1) or Frame(2) (0x10 bytes)
struct AlphaEntry {
    int kind;                   // +0x00 0: four vertices in a row (two triangles); 1, 2: a chain (fan)
    Vertex *verts;              // +0x04
    const Material *material;   // +0x08
    int key;                    // +0x0C the depth key
};
// The polygons held back: drawn sorted by depth in Frame(1) and Frame(2)
struct AlphaList {
    int capacity;               // +0x00
    AlphaEntry *begin;          // +0x04
    AlphaEntry *end;            // +0x08
    AlphaEntry *limit;          // +0x0C
    AlphaEntry **order;         // +0x10 capacity entries, then sorted's
    AlphaEntry **sorted;        // +0x14 = order + capacity
    // orig 0x100014C0 (inline)
    AlphaList()
    {
        capacity = 0;
        begin = end = limit = 0;
        order = sorted = 0;
        Grow();
        end = begin;
    }
    // orig 0x10001590 (inline)
    ~AlphaList()
    {
        delete begin;
        delete order;
    }
    void Draw(Device *dev);                                 // orig 0x1000D560
    void Add(Vertex *verts, int kind, const Material *material);   // orig 0x10009880 (vddraw part)
    // Add's inline twin (DrawSprite expands it, the __asm giving its ebp frame)
    void AddS(Vertex *verts, int kind, const Material *material)
    {
        if (end == limit) Grow();
        end->verts = verts;
        end->kind = kind;
        end->material = material;
        float w = 1e7f;
        for (Vertex *v = verts; v; v = v->next)
            if (w > v->w) w = v->w;
        float r = 10.0f / w;
        int key;
        __asm fld r
        __asm fistp key
        end->key = key & 0xFFFF;
        end++;
    }
    void Sort();                                            // orig 0x1000D650 (vdsprite part)
    void Clear() { end = begin; }
    // Room for 0x1000 more entries: the entries copied to a new array; new order and sorted arrays (the old leak).
    // Inline here (orig 0x100014C0, in the constructor); sorted from the old capacity before it grows (the other
    // order stores capacity before order)
    void Grow()
    {
        int n = end - begin;
        AlphaEntry *old = begin;
        begin = new AlphaEntry[capacity + 0x1000];
        memcpy(begin, old, capacity * sizeof(AlphaEntry));
        delete old;
        end = begin + n;
        order = new AlphaEntry *[(capacity + 0x1000) * 2];
        sorted = order + capacity + 0x1000;
        capacity += 0x1000;
        limit = begin + capacity;
    }
};
#include "vdnode.h"

#include "vdlist.h"

// A display mode (0x1C bytes, vtable 0x1001730C)
struct Mode : Node {
    int width;                  // +0x0C
    int height;                 // +0x10
    int bpp;                    // +0x14
    int back_count;             // +0x18 nothing reads it
};

// Direct3D 6's device description (0xFC bytes; the compiler's DirectX 5 header has 0xCC)
struct DeviceDesc6 : D3DDEVICEDESC {
    char dx6[0xFC - sizeof(D3DDEVICEDESC)];
};
extern char g_empty[];                  // 0x1002BF68 an empty string in .bss (what it was is unknown)
int SameDepth(int a, int b);            // orig 0x10003760
// SameDepth's comparison as an inline function: AddMode (and CreateDevice) expand it where EnumModesCallback calls
// SameDepth, which /O2 doesn't expand
inline int DepthsMatch(int a, int b)
{
    if (a == b)
        return 1;
    if (a == 15 && b == 16)
        return 1;
    if (a == 16 && b == 15)
        return 1;
    return 0;
}
struct DrvRec;
// A 3D device of a driver at one colour depth (0x268 bytes, vtable 0x10017318); modes of other depths go to a copy
// chained at variant
struct DevRec : Node {
    char name[0x100];           // +0x00C the device description
    DrvRec *driver;             // +0x10C
    List<Mode> modes;           // +0x110
    GUID guid;                  // +0x11C
    GUID *pguid;                // +0x12C = &guid
    DeviceDesc6 desc;           // +0x130 the HAL or HEL description it was taken from
    unsigned src_blend_caps;    // +0x22C
    unsigned dst_blend_caps;    // +0x230
    int hardware;               // +0x234
    int mmx;                    // +0x238 a software device that is the MMX rasteriser
    int vertex_fog;             // +0x23C always 0
    HWND window;                // +0x240 a windowed device's window (0 from Open; not set by the constructor)
    int subpixel;               // +0x244 nothing reads it
    int subpixel_x;             // +0x248 nor it
    int no_blend;               // +0x24C hardware that has none of the source factors ZERO, ONE, SRCCOLOR, INVSRCCOLOR: stippling or the
                                // colour key instead of blending (SetBlend)
    int no_stipple;             // +0x250 ... and without stippled alpha
    DevRec *variant;            // +0x254 the same device at another colour depth
    unsigned tex_formats;       // +0x258
    int mipmap;                 // +0x25C -1 with a mip filter
    int depth_class;            // +0x260 1 hicolor (15/16), 2 truecolor (24/32); stays 1 for a record whose first mode is 24/32 (original bug)
    int bpp;                    // +0x264 the depth of its modes, 0 none yet
    DevRec()
    {
        tex_formats = 0;
        mipmap = 0;
        no_stipple = 0;
        no_blend = 0;
        hardware = 0;
        mmx = 0;
        src_blend_caps = 0;
        dst_blend_caps = 0;
        strcpy(name, g_empty);
        variant = 0;
        depth_class = 1;
        bpp = 0;
        subpixel = 0;
        subpixel_x = 0;
    }
    // The delete loop written here, not as the list's inline DeleteAll: the head read as this object's member lets VC6
    // load it before the vtable store, as the original does (~DrvRec the same)
    virtual ~DevRec()
    {
        Mode *n = modes.head;
        while (n) {
            Mode *next = (Mode *)n->next;
            modes.Remove(n);
            delete n;
            n = next;
        }
        if (variant) {
            delete variant;
            variant = 0;
        }
    }
    // the mode of w x h in a depth that counts as d, 0 if there is none. Find calls SameDepth: its arguments are copied
    // for the call (EnumModesCallback); FindMode expands the comparison and reads them where they are (AddMode)
    Mode *Find(int w, int h, int d)
    {
        for (Mode *e = modes.head; e; e = (Mode *)e->next)
            if (e->width == w && e->height == h && SameDepth(e->bpp, d))
                return e;
        return 0;
    }
    Mode *FindMode(int w, int h, int d)
    {
        for (Mode *e = modes.head; e; e = (Mode *)e->next)
            if (e->width == w && e->height == h && DepthsMatch(e->bpp, d))
                return e;
        return 0;
    }
    void AddMode(Mode *m);                                  // orig 0x100037A0
};
// A DirectDraw driver (0x12C bytes, vtable 0x10017314)
struct DrvRec : Node {
    char name[0x100];           // +0x00C "<description> (<name>)"
    List<DevRec> devices;       // +0x10C
    GUID guid;                  // +0x118
    GUID *pguid;                // +0x128 &guid; 0 for the primary display driver and, original bug, kept, for one without 3D hardware (then opened as the primary)
    ~DrvRec()
    {
        DevRec *n = devices.head;
        while (n) {
            DevRec *next = (DevRec *)n->next;
            devices.Remove(n);
            delete n;
            n = next;
        }
    }
};

// DirectDraw 6's DDCAPS (0x17C bytes; the compiler's DirectX 5 header has 0x16C)
struct DDCAPS6 {
    DWORD dwSize;
    DWORD dwCaps;               // +0x04
    char pad08[0x40 - 0x08];
    DWORD dwVidMemFree;         // +0x40
    char rest[0x17C - 0x44];
};
typedef HRESULT (WINAPI *DirectDrawCreate_t)(GUID *, LPDIRECTDRAW *, IUnknown *);

struct Device;
// A texture's surfaces on the device (vtable 0x100173F0)
struct TexRec : Node {
    D3DTEXTUREHANDLE sys_handle;    // +0x0C the system-memory copy's handle (hardware devices), else 0
    D3DTEXTUREHANDLE handle;        // +0x10
    IDirectDrawSurface *sys;        // +0x14 the system-memory copy (hardware devices)
    IDirectDrawSurface *surface;    // +0x18
    TexRec() { sys_handle = 0; handle = 0; sys = 0; surface = 0; }
};
struct Texture;
#include "vdtexmgr.h"
#include "image.h"
#include "string3dge.h"
#include "texture.h"

struct TexMgr;

struct Material;
struct Matrix;
// The game's immediate-mode vertex (gvertex.h; here with the colour and its alpha apart)
struct GVertex {
    Vec3 pos;                   // +0x00
    Vec3 normal;                // +0x0C
    Vec3 color;                 // +0x18
    float a;                    // +0x24
    Vec2 uv[2];                 // +0x28
};
struct Light;
#include "vddevice.h"
int DDCheck(HRESULT hr);                // orig 0x10004C00: nonzero (and the error kept) for a failure
HWND AppWindow();                       // orig 0x1000DD90: the application window, made when there is none; 0 only when that fails
void SetAppWindowMode(int mode);        // orig 0x1000DCB0
HWND CreateDummyWindow();               // orig 0x10002730
LRESULT CALLBACK DummyWndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK ChildWndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp);
typedef HRESULT (WINAPI *DirectDrawEnumerateA_t)(LPDDENUMCALLBACKA, LPVOID);
extern DDCAPS6 g_caps_device_info, g_draw_caps_software_info;  // 0x1002BB68, 0x1002BCF8

struct Texture;
extern int g_homogeneous_on;                   // 0x100274FC
extern Texture *g_material_tex;                  // 0x1002B964 the material's textures
extern Texture *g_material_second_tex;                 // 0x1002B968

// The zero-initialised globals: VC6 lays them out after the uninitialised ones in definition order (the
// original's from 0x1002BEDC: the device's objects in the order they are created). Each = 0;
// the four "unused" ones fill the run's gaps.
HMODULE g_ddraw_dll = 0;                // 0x1002BEDC ddraw.dll, loaded by Enumerate, freed by CloseDriver
HWND g_coop_hwnd = 0;                   // 0x1002BEE0 the cooperative-level window, 0 while none is set
int g_unused_2BEE4 = 0;                 // 0x1002BEE4 nothing refers to it
IDirectDraw *g_dd = 0;                  // 0x1002BEE8 the open driver's DirectDraw object
IDirectDrawSurface *g_surface[2] = {0}; // 0x1002BEEC the primary surface and the back buffer
IDirectDrawSurface *g_zbuf = 0;         // 0x1002BEF4
IDirectDrawClipper *g_clipper = 0;      // 0x1002BEF8
IDirect3D *g_d3d = 0;                   // 0x1002BEFC
IDirect3D2 *g_d3d2 = 0;                 // 0x1002BF00
IDirect3DDevice *g_dev1 = 0;            // 0x1002BF04
IDirect3DDevice2 *g_dev2 = 0;           // 0x1002BF08
IDirect3DViewport2 *g_viewport = 0;     // 0x1002BF0C
LONG g_pitch = 0;                       // 0x1002BF10 the primary surface's pitch
int g_writeonly = 0;                    // 0x1002BF14 the primary is write-only (never cleared)
int g_wireframe = 0;                    // 0x1002BF18 state 0x20
int g_draw_off = 0;                     // 0x1002BF1C Clear and the drawing do nothing while set; nothing sets it
int g_open_count = 0;                   // 0x1002BF20 OpenDriver's count
int g_blending = 0;                     // 0x1002BF24 blending on (not ONE, ZERO)
int g_cur_filter = 0;                   // 0x1002BF28 the texture flags' bit 0 (also on a software device)
int g_shade_none = 0;                   // 0x1002BF2C the material's shade 0; nothing reads it
Texture *g_cur_tex = 0;                 // 0x1002BF30
int g_unused_2BF34 = 0;                 // 0x1002BF34 nothing refers to it
int g_batch_count = 0;                  // 0x1002BF38 the triangles waiting in g_tris
Mode *g_cur_mode = 0;                   // 0x1002BF3C the open mode
DevRec *g_cur_rec = 0;                  // 0x1002BF40 the open device's record
DrvRec *g_cur_drv = 0;                  // 0x1002BF44 the open device's driver
TexMgr *g_texmgr = 0;                   // 0x1002BF48 the one of the device constructed last

int CopyToSurface(IDirectDrawSurface *s, int w, int h, int format, const unsigned char *pixels, int bytes_pp);    // orig 0x10002440
int TexPixelFormat(int format, DDSURFACEDESC *sd);     // orig 0x10002560
// A device's texture manager (0x28 bytes, vtable 0x1001731C): the textures' surfaces
struct TexMgr : TexMgrBase {
    List<TexRec> textures;      // +0x14
    int disabled;               // +0x20
    Device *device;             // +0x24
    TexMgr(Device *d) { disabled = 0; device = d; }
    ~TexMgr() { DeleteBindings(); ReleaseTextures(); }
    // every record's surfaces released, the records deleted (ReleaseAll and the destructor)
    void ReleaseTextures()
    {
        TexRec *n = textures.head;
        while (n) {
            TexRec *next = (TexRec *)n->next;
            textures.Remove(n);
            if (n->sys)
                n->sys->Release();
            if (n->surface)
                n->surface->Release();
            n->sys = 0;
            n->surface = 0;
            delete n;
            n = next;
        }
    }
    // The methods in the class: VC6 emits their copies with this vtable after Device's constructor (which needs it
    // first), before the deleting destructors of TexMgr, TexMgrBase and Device, the original's order (written out of
    // the class, VC6 places them after those; the class after Device's and before Device's constructor)

    // orig 0x100055E0: free video memory in bytes; 0 without an open device
    unsigned FreeMemory()
    {
        DDCAPS6 caps;
        if (!g_cur_rec || !g_dd)
            return 0;
        caps.dwSize = sizeof caps;
        if (g_dd->GetCaps((LPDDCAPS)&caps, 0) != DD_OK)
            return 0;
        return caps.dwVidMemFree;
    }

    // orig 0x10005630: the format the game should convert a texture to: its own if the device has it, else the device's best
    // match in a fixed order per format; 0 without an open device or for other formats. Format 9 takes the first of 9, 16, 14,
    // 15, 17 the device has, and with 24, 32 or 8 present goes on to RGB555's order (kept). Each order is an else-if chain
    // assigning the result (VC6 turns them into returns and shares their tails); the cases in the original's order
    int PreferredFormat(const Texture *t)
    {
        DevRec *rec = g_cur_rec;
        if (!rec) return 0;
        int f = 0;
        switch (t->format) {
        case 9:
            if (rec->tex_formats & 0x01) f = 9;
            else if (rec->tex_formats & 0x10) f = 16;
            else if (rec->tex_formats & 0x80) f = 14;
            else if (rec->tex_formats & 0x02) f = 15;
            else if (rec->tex_formats & 0x04) f = 17;
            if (rec->tex_formats & 0x20) f = 24;
            else if (rec->tex_formats & 0x08) f = 32;
            else if (rec->tex_formats & 0x40) f = 8;
            else break;
        case 14:
            if (rec->tex_formats & 0x80) f = 14;
            else if (rec->tex_formats & 0x10) f = 16;
            else if (rec->tex_formats & 0x20) f = 24;
            else if (rec->tex_formats & 0x02) f = 15;
            else if (rec->tex_formats & 0x04) f = 17;
            else if (rec->tex_formats & 0x08) f = 32;
            else if (rec->tex_formats & 0x40) f = 8;
            else if (rec->tex_formats & 0x01) f = 9;
            break;
        case 15:
            if (rec->tex_formats & 0x02) f = 15;
            else if (rec->tex_formats & 0x08) f = 32;
            else if (rec->tex_formats & 0x04) f = 17;
            else if (rec->tex_formats & 0x80) f = 14;
            else if (rec->tex_formats & 0x10) f = 16;
            else if (rec->tex_formats & 0x20) f = 24;
            else if (rec->tex_formats & 0x40) f = 8;
            else if (rec->tex_formats & 0x01) f = 9;
            break;
        case 17:
            if (rec->tex_formats & 0x04) f = 17;
            else if (rec->tex_formats & 0x08) f = 32;
            else if (rec->tex_formats & 0x02) f = 15;
            else if (rec->tex_formats & 0x20) f = 24;
            else if (rec->tex_formats & 0x10) f = 16;
            else if (rec->tex_formats & 0x80) f = 14;
            else if (rec->tex_formats & 0x40) f = 8;
            else if (rec->tex_formats & 0x01) f = 9;
            break;
        case 32:
            if (rec->tex_formats & 0x08) f = 32;
            else if (rec->tex_formats & 0x04) f = 17;
            else if (rec->tex_formats & 0x02) f = 15;
            else if (rec->tex_formats & 0x20) f = 24;
            else if (rec->tex_formats & 0x10) f = 16;
            else if (rec->tex_formats & 0x80) f = 14;
            else if (rec->tex_formats & 0x40) f = 8;
            else if (rec->tex_formats & 0x01) f = 9;
            break;
        case 16:
            if (rec->tex_formats & 0x10) f = 16;
            else if (rec->tex_formats & 0x80) f = 14;
            else if (rec->tex_formats & 0x20) f = 24;
            else if (rec->tex_formats & 0x02) f = 15;
            else if (rec->tex_formats & 0x04) f = 17;
            else if (rec->tex_formats & 0x08) f = 32;
            else if (rec->tex_formats & 0x40) f = 8;
            else if (rec->tex_formats & 0x01) f = 9;
            break;
        case 24:
            if (rec->tex_formats & 0x20) f = 24;
            else if (rec->tex_formats & 0x10) f = 16;
            else if (rec->tex_formats & 0x80) f = 14;
            else if (rec->tex_formats & 0x08) f = 32;
            else if (rec->tex_formats & 0x04) f = 17;
            else if (rec->tex_formats & 0x02) f = 15;
            else if (rec->tex_formats & 0x40) f = 8;
            else if (rec->tex_formats & 0x01) f = 9;
            break;
        case 8:
            if (rec->tex_formats & 0x40) f = 8;
            else if (rec->tex_formats & 0x10) f = 16;
            else if (rec->tex_formats & 0x80) f = 14;
            else if (rec->tex_formats & 0x02) f = 15;
            else if (rec->tex_formats & 0x04) f = 17;
            else if (rec->tex_formats & 0x20) f = 24;
            else if (rec->tex_formats & 0x08) f = 32;
            else if (rec->tex_formats & 0x01) f = 9;
            break;
        }
        return f;
    }

    // orig 0x100059B0: makes a texture's surfaces in its (converted) format: the system-memory copy, the texture
    // surface (video memory on a hardware device), a palette for format 8, and on a device with mip filtering the mip
    // levels (at most 5 in all, the top one included) when the texture has them; then its record and binding. 1 = made;
    // a failed binding allocation crashes, as compiled. Original bug, kept: the palette object is never released, nor
    // are the texture interfaces after a later failure. The first check and the early failures go to ret0, the fail
    // block's return (GetSurfaceDesc's could as well return itself), and the palette failure has its own cleanup. The
    // fail block then falls into the shared return-0 epilogue, so VC6's tail merge (one pair per label, only into a
    // label no code falls into) never pairs the QueryInterface and CreateSurface failures; GetSurfaceDesc's failure and
    // the palette cleanup cross-jump into the fail block (no size limit when the jump's target label follows the same
    // instructions), and the palette branch hoists the copy's first two loads (its target label has one reference)
    int Create(Texture *t)
    {
        IDirectDrawSurface *sys, *surface;
        IDirect3DTexture2 *sys_tex, *tex2;
        IDirectDrawPalette *pal;
        D3DTEXTUREHANDLE sys_handle, handle;
        DDSURFACEDESC sd;
        PALETTEENTRY entries[256];
        if (!t || disabled || !g_dd || !g_dev2 || !g_cur_rec) goto ret0;
        int levels, w;
        levels = 0;
        for (w = t->width >> 1; !(w & 1) && levels < 32; w >>= 1) levels++;
        if (levels >= 32) levels = 0;
        if (!g_cur_rec->mipmap) levels = 0;
        memset(&sd, 0, sizeof sd);
        sd.dwSize = sizeof sd;
        sd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
        sd.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY | DDSCAPS_TEXTURE;
        if ((t->flags & 2) && levels > 0) {
            int n = levels;
            if (n > 5) n = 5;
            sd.dwFlags |= DDSD_MIPMAPCOUNT;
            sd.ddsCaps.dwCaps |= DDSCAPS_MIPMAP | DDSCAPS_COMPLEX;
            sd.dwMipMapCount = n;
        }
        sd.dwWidth = t->width;
        sd.dwHeight = t->height;
        if (!TexPixelFormat(t->format, &sd)) return 0;
        if (DDCheck(g_dd->CreateSurface(&sd, &sys, 0))) return 0;
        sys_tex = 0;
        if (DDCheck(sys->QueryInterface(IID_IDirect3DTexture2, (void **)&sys_tex))) {
            sys->Release();
            goto ret0;
        }
        memset(&sd, 0, sizeof sd);
        sd.dwSize = sizeof sd;
        if (DDCheck(sys->GetSurfaceDesc(&sd))) {
            sys->Release();
            goto ret0;
        }
        sd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
        sd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_ALLOCONLOAD;
        if ((t->flags & 2) && levels > 0) {
            int n = levels;
            if (n > 5) n = 5;
            sd.dwFlags |= DDSD_MIPMAPCOUNT;
            sd.ddsCaps.dwCaps |= DDSCAPS_MIPMAP | DDSCAPS_COMPLEX;
            sd.dwMipMapCount = n;
        }
        sd.dwWidth = t->width;
        sd.dwHeight = t->height;
        if (!g_cur_rec->hardware) sd.ddsCaps.dwCaps |= DDSCAPS_SYSTEMMEMORY;
        if (DDCheck(g_dd->CreateSurface(&sd, &surface, 0))) {
            sys->Release();
            goto ret0;
        }
        if (t->format == 8 && t->palette) {
            const unsigned char *rgb = t->palette;
            for (int i = 0; i < 256; i++) {
                *(DWORD *)&entries[i] = ((((0xFF << 8) + rgb[2]) << 8) + rgb[1] << 8) + rgb[0];
                rgb += 3;
            }
            if (DDCheck(g_dd->CreatePalette(DDPCAPS_8BIT | DDPCAPS_ALLOW256, entries, &pal, 0))) {
                sys->Release();
                surface->Release();
                goto ret0;
            }
            if (DDCheck(sys->SetPalette(pal))) goto fail;
            if (DDCheck(surface->SetPalette(pal))) goto fail;
        }
        tex2 = 0;
        if (DDCheck(surface->QueryInterface(IID_IDirect3DTexture2, (void **)&tex2))) goto fail;
        sys_handle = 0;
        if (DDCheck(tex2->GetHandle(g_dev2, &handle))) goto fail;
        if (g_cur_rec->hardware) {
            if (DDCheck(sys_tex->GetHandle(g_dev2, &sys_handle))) goto fail;
        } else {
            sys->Release();
            sys = 0;
        }
        sys_tex->Release();
        tex2->Release();
        {
            TexRec *rec = new TexRec;
            if (!rec) return 0;
            rec->sys_handle = sys_handle;
            rec->handle = handle;
            rec->sys = sys;
            rec->surface = surface;
            textures.AddHead(rec);
            bindings.AddHead(new Binding(t, device, rec));
        }
        return 1;
    fail:
        sys->Release();
        surface->Release();
    ret0:
        return 0;

    }

    // orig 0x10005E90: writes a texture's pixels (and the mip levels that follow them) to its surfaces; 1 = written.
    // Original bugs, kept: the levels got from GetAttachedSurface are never released, nor are `from` and `to` when a
    // later step fails. The surface is first assigned (0) before the record: after the mip loop VC6 reloads the two in
    // that order, as the original
    int Upload(const Texture *t)
    {
        IDirectDrawSurface *dst = 0;
        if (!t || !t->driver) return 0;
        TexRec *rec = t->driver->rec;
        if (!rec) return 0;
        dst = rec->sys;
        if (!dst) {
            dst = rec->surface;
            if (!dst) return 0;
        }
        DDSURFACEDESC sd;
        memset(&sd, 0, sizeof sd);
        sd.dwSize = sizeof sd;
        sd.dwFlags = DDSD_MIPMAPCOUNT;
        dst->GetSurfaceDesc(&sd);
        int levels = sd.dwMipMapCount;
        int bytes_pp = TexPixelFormat(t->format, &sd);
        if (!bytes_pp) return 0;
        if (!g_cur_rec->mipmap) levels = 0;
        if ((t->flags & 2) && levels > 0) {
            IDirectDrawSurface *level = dst;
            DDSCAPS caps;
            caps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_MIPMAP;
            const unsigned char *pixels = t->pixels;
            int w = t->width, h = t->height;
            for (int i = 0; i <= levels; i++) {
                if (!CopyToSurface(level, w, h, t->format, pixels, bytes_pp)) return 0;
                HRESULT hr = level->GetAttachedSurface(&caps, &level);
                if (hr == DDERR_NOTFOUND) break;
                if (DDCheck(hr)) return 0;
                pixels += t->bytes_pp * h * w;
                w >>= 1;
                h >>= 1;
            }
        } else if (!CopyToSurface(dst, t->width, t->height, t->format, t->pixels, bytes_pp)) {
            return 0;
        }
        if (rec->sys_handle) {
            IDirectDrawSurface *surface = rec->surface;
            IDirect3DTexture2 *from = 0;
            if (DDCheck(dst->QueryInterface(IID_IDirect3DTexture2, (void **)&from))) return 0;
            IDirect3DTexture2 *to = 0;
            if (DDCheck(surface->QueryInterface(IID_IDirect3DTexture2, (void **)&to))) return 0;
            if (DDCheck(to->Load(from))) return 0;
            from->Release();
            to->Release();
        }
        return 1;
    }

    // orig 0x100060C0: releases a texture's surfaces. Its binding stays and points at the deleted record, so the texture
    // must not be bound, uploaded or released again (the game never calls this)
    int Release(Texture *tex)
    {
        if (tex) {
            TexRec *rec = tex->driver->rec;
            textures.Remove(rec);
            if (rec->sys)
                rec->sys->Release();
            if (rec->surface)
                rec->surface->Release();
            delete rec;
        }
        return 1;
    }

    // orig 0x10006150: releases every texture's surfaces (when the device closes); the bindings stay, as
    // with Release
    int ReleaseAll()
    {
        ReleaseTextures();
        return 1;
    }
};

int g_window_shown = 0;                 // 0x1002BF4C SetState made the device window topmost
int g_fog_on = 0;                       // 0x1002BF50
float g_fog_start = 0;                  // 0x1002BF54
int g_unused_2BF58 = 0;                 // 0x1002BF58 nothing refers to it
int g_clamp_u = 0;                      // 0x1002BF5C TEXTUREADDRESSU clamp
int g_clamp_v = 0;                      // 0x1002BF60 TEXTUREADDRESSV clamp
int g_unused_2BF64 = 0;                 // 0x1002BF64 nothing refers to it
char g_empty[1] = "";                   // 0x1002BF68 an empty string (vdenum's driver names, vdwindow's window title)
Vertex *g_fan[201] = {0};               // 0x1002BF6C AlphaList::Draw's chain as an array (no limit)

// ---- vdprim (orig 0x100011F0)
PlaneSet g_frustum_plane_set(6);   // 0x100278A0 the view frustum's six planes (initialiser orig 0x100011F0)
PlaneSet g_edge_planes(6);    // 0x100278B0 the screen edges' (initialiser orig 0x10001230)

// Two objects whose constructor and destructor are empty and inline: nothing refers to them, so their type and
// names are unknown (any such class compiles to these bytes)
struct Unknown10001270 {
    Unknown10001270() {}
    ~Unknown10001270() {}
};
Unknown10001270 g_unreferenced_10027568;     // at 0x1002756C (the gap it fills begins at 0x10027568); initialiser orig 0x10001270
Unknown10001270 g_dummy_27624;     // initialiser orig 0x100012B0

// File-static: VC6 keeps a static global the file never takes the address of like a local memory variable (its value in
// a register of its own, copied to a callee-saved one across a call that could change it); an extern one's value is
// propagated. DrawSprite matched with this one static (the inlined GrowS doubles block_size in eax and copies it to ebx
// for new[]'s count), with AllocS's first-vertex copy back after the stores.
static VertexPool g_vtx_pool_obj;       // 0x1002BA58 (initialiser orig 0x100012F0)
AlphaList g_trans_store;         // 0x100277A0 (initialiser orig 0x100014B0)

// ---- vdfrustum (orig 0x100015B0)

// orig 0x100015B0: the view frustum for the driver's projection: four sides through the eye at 45 degrees, the near
// plane at znear and the far plane at zfar; each plane's d from a point on it.
// The angle comes before the planes pointer: VC6 then gives the dead parameter's slot to the -s temporary (the other
// way round it gets the angle). The normals and points through the inline constructor, each plane with its point: those
// expansions use up the inline budget, so the array's destructor loop stays a call of the vector destructor iterator
// (member stores expand it)
void SetFrustumPlanes(PlaneSet *set, float znear, float zfar)
{
    float a = (float)atan(1.0);
    float s = (float)sin(a);
    float c = (float)cos(a);
    Plane *p = set->planes;
    Vec3V at[6];
    p[0].n = Vec3V(s, 0, c);
    at[0] = Vec3V(0, 0, 0);
    p[1].n = Vec3V(-s, 0, c);
    at[1] = Vec3V(0, 0, 0);
    p[2].n = Vec3V(0, s, c);
    at[2] = Vec3V(0, 0, 0);
    p[3].n = Vec3V(0, -s, c);
    at[3] = Vec3V(0, 0, 0);
    p[4].n = Vec3V(0, 0, 1.0f);
    at[4] = Vec3V(0, 0, znear);
    p[5].n = Vec3V(0, 0, -1.0f);
    at[5].Copy(Vec3V(0, 0, zfar));
    for (int i = 0; i < 6; i++) {
        p[i].n.Normalize();
        p[i].d = at[i].Dot(p[i].n);
    }
}

// orig 0x100016D0
void Vec3::Copy(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }

// orig 0x100016F0: a unit vector, or zero when the length is 0, the result's length not positive, or over 2
void Vec3::Normalize()
{
    float len = Length();
    if (len == 0) {
        x = y = z = 0;
        return;
    }
    float inv = 1.0f / len;
    Vec3V t;
    t.Set(inv * x, inv * y, inv * z);
    *this = t;
    if (Length() <= 0)
        x = y = z = 0;
    if (Length() > 2.0f)
        x = y = z = 0;
}

// orig 0x100017E0
Vec3 &Vec3::Set(float ax, float ay, float az) { x = ax; y = ay; z = az; return *this; }

// orig 0x10001800
float Vec3::Dot(const Vec3 &v) const { return v.z * z + v.y * y + v.x * x; }

// orig 0x10001820: the viewport's four edges (x, x + w, y, y + h; vp = x, y, w, h), normals pointing in; each plane's
// d from a point on it. The same shape as SetFrustumPlanes (each plane with its point, through the inline
// constructor), the normals made unit by the inline twin
void SetViewportPlanes(PlaneSet *set, const int *vp)
{
    Plane *p = set->planes;
    Vec3V at[4];
    p[0].n = Vec3V(1.0f, 0, 0);
    at[0] = Vec3V((float)vp[0], 0, 0);
    p[1].n = Vec3V(-1.0f, 0, 0);
    at[1] = Vec3V((float)(vp[0] + vp[2]), 0, 0);
    p[2].n = Vec3V(0, 1.0f, 0);
    at[2] = Vec3V(0, (float)vp[1], 0);
    p[3].n = Vec3V(0, -1.0f, 0);
    at[3] = Vec3V(0, (float)(vp[1] + vp[3]), 0);
    for (int i = 0; i < 4; i++) {
        p[i].n.Unit();
        p[i].d = at[i].Dot(p[i].n);
    }
}

// orig 0x10001970
void Vec3::Scale(float s) { *this = Vec3V(s * x, s * y, s * z); }

// orig 0x100019B0 (cdecl; the same code as ar.bin's 0x401CF0)
float LenSq(const Vec3 &v) { return v.x * v.x + v.y * v.y + v.z * v.z; }

// orig 0x100019E0 (doesn't use `this`)
void Device::SetProject(int on) { g_homogeneous_on = on; }

// ---- vdclip (orig 0x100019F0)
// An object nothing refers to, with empty inline constructor and destructor
struct Unknown100019F0 {
    int unknown;                // four bytes: the original's object fills the gap before AddTriangle's `to`
    Unknown100019F0() {}
    ~Unknown100019F0() {}
};
Unknown100019F0 g_unused2BE7C;     // initialiser orig 0x100019F0

inline float Lerp(float a, float b, float t) { return (b - a) * t + a; }

// orig 0x10001A30: clips the polygon *poly against the planes of codes, one after the other, the vertices where an
// edge crosses a plane taken from the pool; *poly becomes the clipped chain. 0 when fewer than 3 vertices are left
// after a plane, else 1
// The head vertex lives in a block that ends before the count test (the original destroys it there, once) and is a
// one-element array: VC6 then constructs its uv pair by calling the vector constructor iterator, as the original does.
// Its type has a destructor of its own, empty and not inline (the original calls one, folded with the other empty
// functions at 0x10002000; Vertex's implicit one would destroy the uv pair with the vector destructor iterator). So the
// head has Vertex's layout with texture coordinates that have a constructor but no destructor: its destructor is then
// empty, as the original's; the names are ours. count is zeroed twice, at its declaration and before `if (a)`: VC6
// keeps only the second store (where the original has it), and the first keeps both plane distances' operand order
// (with only the late one they turn).
struct ClipUV {
    float u, v;
    ClipUV();
};
struct ClipHead {
    float x, y;
    Vertex *next;
    Vec3 color;
    unsigned clip;
    float a, z, w;
    ClipUV uv[2];
    ~ClipHead();
};
int ClipPolygon(Vertex **poly, unsigned codes)
{
    PlaneSet *set = g_homogeneous_on ? &g_frustum_plane_set : &g_edge_planes;
    unsigned bit = 1;
    for (int i = 0; i < 6; i++, bit *= 2) {
        if (!(codes & bit))
            continue;
        int count = 0;
        {
            Plane *pl = &set->planes[i];
            Vertex *a = *poly;
            ClipHead heads[1];
            ClipHead &head = heads[0];
            Vertex *tail = (Vertex *)&head;
            float da = a->w * pl->n.z + a->y * pl->n.y + pl->n.x * a->x;
            int in_a = da >= pl->d;
            count = 0;          // again (the original's): only this store is kept, and the first keeps the operand order
            if (a) {
                do {
                    Vertex *next = a->next;
                    Vertex *b = next ? next : *poly;
                    if (in_a) {
                        count++;
                        tail->next = a;
                        tail = a;
                    }
                    float db = pl->n.x * b->x + b->y * pl->n.y + b->w * pl->n.z;
                    int in_b = db >= pl->d;
                    if (in_a != in_b) {
                        float t = (pl->d - da) / (db - da);
                        Vertex *v = g_vtx_pool_obj.Alloc();
                        v->next = v + 1;
                        v->x = Lerp(a->x, b->x, t);
                        v->y = Lerp(a->y, b->y, t);
                        v->z = Lerp(a->z, b->z, t);
                        v->w = Lerp(a->w, b->w, t);
                        v->color.x = (b->color.x - a->color.x) * t + a->color.x;
                        v->color.y = (b->color.y - a->color.y) * t + a->color.y;
                        v->color.z = (b->color.z - a->color.z) * t + a->color.z;
                        if (a->a == b->a)
                            v->a = a->a;
                        else
                            v->a = Lerp(a->a, b->a, t);
                        if (g_material_tex) {
                            v->uv[0].u = Lerp(a->uv[0].u, b->uv[0].u, t);
                            v->uv[0].v = Lerp(a->uv[0].v, b->uv[0].v, t);
                        }
                        if (g_material_second_tex) {
                            v->uv[1].u = Lerp(a->uv[1].u, b->uv[1].u, t);
                            v->uv[1].v = Lerp(a->uv[1].v, b->uv[1].v, t);
                        }
                        count++;
                        tail->next = v;
                        tail = v;
                    }
                    a = next;
                    da = db;
                    in_a = in_b;
                } while (a);
            }
            tail->next = 0;
            *poly = head.next;
        }

        if (count < 3)
            return 0;
    }
    return 1;
}

// orig 0x10001D10: a block twice the size of the newest (not expanded where it is called)
void VertexPool::Grow()
{
    block_size <<= 1;
    newest = new Vertex[block_size];
    AddBlock();
}

// orig 0x10001DF0: clips the line seg[0]-seg[1] against the planes of codes: a point outside is moved onto the plane
// (its position, colour and alpha; the texture coordinates stay). 0 when both points are outside a plane, else 1. A
// do-while stepping in its condition (a for loop puts return 1 before return 0 and tests with jl) and the distance's
// point read through a reference (a pointer gives the same code, seg[k].x and so on another)
// One plane of ClipLine (inline, expanded there): 0 when both points are outside, else 1 (an outside point moved
// onto the plane). Its statics are the original's commons (0x10042C20: an inline function's local statics, the
// point's destructor registered as the folded empty function, an inline copy)
int ClipLine(Vertex *seg, unsigned codes);
// Not in d3d.vd: a function nothing called, dropped by the linker (name and body unknown). The runtime's exception
// helpers (exsup, exsup3) follow onexit and come before purevirt in the original's runtime order, and the original's
// hint/name table has exsup's RtlUnwind right after dllcrt0's imports: a reference to the SEH names between this file's
// _atexit and __purecall. This stand-in has only that reference (a __try block).
static int g_seh_standin;
void UnreferencedSeh()
{
    __try {
        g_seh_standin = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_seh_standin = 1;
    }
}

inline int ClipLinePlane(Vertex *seg, const Plane *pl)
{
    static float dist[2];
    static int in[2];
    for (int k = 0; k < 2; k++) {
        const Vertex &s = seg[k];
        dist[k] = s.w * pl->n.z + s.x * pl->n.x + s.y * pl->n.y;
        in[k] = dist[k] >= pl->d;
    }
    if (in[0] == in[1]) {
        if (in[0] == 1)
            return 1;
        if (in[0] == 0)
            return 0;
    }
    float t = (pl->d - dist[0]) / (dist[1] - dist[0]);
    static Vertex nv;
    nv.x = Lerp(seg[0].x, seg[1].x, t);
    nv.y = Lerp(seg[0].y, seg[1].y, t);
    nv.z = Lerp(seg[0].z, seg[1].z, t);
    nv.w = Lerp(seg[0].w, seg[1].w, t);
    nv.color.x = (seg[1].color.x - seg[0].color.x) * t + seg[0].color.x;
    nv.color.y = (seg[1].color.y - seg[0].color.y) * t + seg[0].color.y;
    nv.color.z = (seg[1].color.z - seg[0].color.z) * t + seg[0].color.z;
    nv.a = Lerp(seg[0].a, seg[1].a, t);
    Vertex *o = in[0] ? &seg[1] : &seg[0];
    o->x = nv.x;
    o->y = nv.y;
    o->z = nv.z;
    o->w = nv.w;
    o->color.x = nv.color.x;
    o->color.y = nv.color.y;
    o->color.z = nv.color.z;
    o->a = nv.a;
    return 1;
}
int ClipLine(Vertex *seg, unsigned codes)
{
    PlaneSet *set = g_homogeneous_on ? &g_frustum_plane_set : &g_edge_planes;
    unsigned bit = 1;
    int i = 0;
    do {
        if (!(codes & bit))
            continue;
        if (!ClipLinePlane(seg, &set->planes[i]))
            return 0;
    } while (bit *= 2, ++i < 6);
    return 1;
}

// ClipPolygon's head vertex's destructor (empty; defined after ClipLine, so its section comes last of the clipper's)
ClipHead::~ClipHead() {}

// Stand-in: dropped by the link (nothing calls it). The original's Rich header counts four engine objects whose code
// the link dropped; a library member is pulled only by a reference, and where that reference sits in this object's
// symbol table decides its place in the pull order (so in .bss and .rdata). The original's code that referred to them
// is unknown; this reference, before vdstartup's first (the Mode list's), has the linker pull vddropped1.cpp's member
// before vdstring (analysis/link6_layout.md, "d3d.vd's dropped engine members")
void Dropped_1002C634();
void UnusedRef_1002C634()
{
    Dropped_1002C634();
}

// ---- vdstartup (orig 0x10002010)
List<DrvRec> g_listed_drvs;        // 0x1002B970 the enumerated DirectDraw drivers (initialiser orig 0x10002010)
List<Device> g_enum_device_list;     // 0x100274F0 every enumerated device (initialiser orig 0x10002090)
List<Device> g_idev_matches;        // 0x1002BA80 GetIDevices' result (initialiser orig 0x10002110)
Mode g_wnd_mode_info;             // 0x1002BB48 the mode of a windowed device (initialiser orig 0x10002190)

// orig 0x100021E0: GetIDevices' body. Deletes the previous result and fills g_idev_matches with copies of the enumerated
// devices: flags 8 the hardware ones, 4 the software ones, 0x20 marks them windowed
List<Device> *GetDeviceList(unsigned flags)
{
    g_idev_matches.DeleteAll();
    for (Device *s = g_enum_device_list.head; s; s = (Device *)s->next) {
        if ((flags & 8) && (s->caps & 2) || (flags & 4) && !(s->caps & 2)) {
            Device *d = new Device;
            if (d) {
                d->error = s->error;
                d->rec = s->rec;
                d->depth_class = s->depth_class;
                d->caps = s->caps;
                d->unused5c = s->unused5c;
                d->unused60 = s->unused60;
                d->name = s->name;
                d->desc = s->desc;
                d->modes = s->modes;
                d->next = 0;
                d->prev = 0;
                if (flags & 0x20)
                    d->caps |= 8;
                g_idev_matches.AddHead(d);
            }
        }
    }
    return &g_idev_matches;
}

// orig 0x10002360: deletes GetIDevices' list and the enumerated devices
void DeleteDevices()
{
    g_idev_matches.DeleteAll();
    g_enum_device_list.DeleteAll();
}

// ---- vdutil (orig 0x10002440)
// orig 0x10002440: writes an image level to a surface: format 24 (3 bytes a pixel) is widened to 32 bits, anything else
// copied as (w / 4) * bytes_pp dwords a row. 1 = written. Each branch takes its own copy of src before its loops (the
// parameter itself: the load moves after the height test)
int CopyToSurface(IDirectDrawSurface *s, int w, int h, int format, const unsigned char *src, int bytes_pp)
{
    DDSURFACEDESC sd;
    memset(&sd, 0, sizeof sd);
    sd.dwSize = sizeof sd;
    if (DDCheck(s->Lock(NULL, &sd, 0, NULL)))
        return 0;
    if (format == 24) {
        const unsigned char *p = src;
        for (int y = 0; y < h; y++) {
            unsigned *dst = (unsigned *)((char *)sd.lpSurface + sd.lPitch * y);
            for (int x = 0; x < w; x++) {
                *dst++ = p[0] | p[1] << 8 | p[2] << 16;
                p += 3;
            }
        }
    } else {
        const unsigned *q = (const unsigned *)src;
        for (int y = 0; y < h; y++) {
            unsigned *dst = (unsigned *)((char *)sd.lpSurface + sd.lPitch * y);
            for (int i = 0; i < (w >> 2) * bytes_pp; i++)
                *dst++ = *q++;
        }
    }
    s->Unlock(NULL);
    return 1;
}

// orig 0x10002560: a texture surface's pixel format for an image format; its bytes per pixel, 0 for 9 and anything
// unknown. The cases in the original's order (the formats without alpha first)
int TexPixelFormat(int format, DDSURFACEDESC *sd)
{
    switch (format) {
    case 8:
        sd->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
        sd->ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
        sd->ddpfPixelFormat.dwRGBBitCount = 8;
        return 1;
    case 14:
        sd->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
        sd->ddpfPixelFormat.dwFlags = DDPF_RGB;
        sd->ddpfPixelFormat.dwRGBBitCount = 16;
        sd->ddpfPixelFormat.dwRBitMask = 0x7C00;
        sd->ddpfPixelFormat.dwGBitMask = 0x3E0;
        sd->ddpfPixelFormat.dwBBitMask = 0x1F;
        return 2;
    case 16:
        sd->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
        sd->ddpfPixelFormat.dwFlags = DDPF_RGB;
        sd->ddpfPixelFormat.dwRGBBitCount = 16;
        sd->ddpfPixelFormat.dwRBitMask = 0xF800;
        sd->ddpfPixelFormat.dwGBitMask = 0x7E0;
        sd->ddpfPixelFormat.dwBBitMask = 0x1F;
        return 2;
    case 24:
        sd->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
        sd->ddpfPixelFormat.dwFlags = DDPF_RGB;
        sd->ddpfPixelFormat.dwRGBBitCount = 32;
        sd->ddpfPixelFormat.dwRBitMask = 0xFF0000;
        sd->ddpfPixelFormat.dwGBitMask = 0xFF00;
        sd->ddpfPixelFormat.dwBBitMask = 0xFF;
        sd->ddpfPixelFormat.dwRGBAlphaBitMask = 0;
        return 4;
    case 15:
        sd->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
        sd->ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
        sd->ddpfPixelFormat.dwRGBBitCount = 16;
        sd->ddpfPixelFormat.dwRBitMask = 0x7C00;
        sd->ddpfPixelFormat.dwGBitMask = 0x3E0;
        sd->ddpfPixelFormat.dwBBitMask = 0x1F;
        sd->ddpfPixelFormat.dwRGBAlphaBitMask = 0x8000;
        return 2;
    case 17:
        sd->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
        sd->ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
        sd->ddpfPixelFormat.dwRGBBitCount = 16;
        sd->ddpfPixelFormat.dwRBitMask = 0xF00;
        sd->ddpfPixelFormat.dwGBitMask = 0xF0;
        sd->ddpfPixelFormat.dwBBitMask = 0xF;
        sd->ddpfPixelFormat.dwRGBAlphaBitMask = 0xF000;
        return 2;
    case 32:
        sd->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
        sd->ddpfPixelFormat.dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
        sd->ddpfPixelFormat.dwRGBBitCount = 32;
        sd->ddpfPixelFormat.dwRBitMask = 0xFF0000;
        sd->ddpfPixelFormat.dwGBitMask = 0xFF00;
        sd->ddpfPixelFormat.dwBBitMask = 0xFF;
        sd->ddpfPixelFormat.dwRGBAlphaBitMask = 0xFF000000;
        return 4;
    case 9:                     // a case of its own in the jump table (sharing the final return)
        return 0;
    }
    return 0;
}

// Stand-in: dropped by the link (nothing calls it). A reference to the engine's texture member before the device base's
// (vddevice) in this object's symbol table, so the linker pulls it before vdbase, where the original keeps its table
// (vdtexture.cpp; analysis/link6_layout.md, "d3d.vd's dropped engine members"). The original's code here that used the
// engine's textures is unknown.
int MipChainPixels(int log2size);
int UnusedRef_MipChainPixels(int log2size)
{
    return MipChainPixels(log2size);
}

// orig 0x10002730: the window for SetCooperativeLevel when a full-screen device opens (and in the enumeration, had it
// no application window): the application window or, should that not exist and can't be made, a hidden topmost popup of
// the class "__aD3DxClass"
HWND CreateDummyWindow()
{
    HWND w = AppWindow();
    if (w)
        return w;
    WNDCLASS wc;
    wc.style = 0;
    wc.lpfnWndProc = DummyWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = 0;
    wc.hIcon = 0;
    wc.hCursor = 0;
    wc.hbrBackground = 0;
    wc.lpszMenuName = 0;
    wc.lpszClassName = "__aD3DxClass";
    RegisterClass(&wc);
    return CreateWindowEx(WS_EX_TOPMOST, "__aD3DxClass", 0, WS_POPUP, 0xC62, 0xC62, 0x28, 0x28, 0, 0, 0, 0);
}

// orig 0x100027B0: the "__aD3DxClass" window's procedure; mouse messages (not double clicks) also go to the open
// device's window
LRESULT CALLBACK DummyWndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_ACTIVATEAPP:
        if (wp)
            ShowWindow(w, SW_RESTORE);
    case WM_CREATE:
        SetAppWindowMode(0);
        break;
    case WM_DESTROY:
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
        if (g_cur_rec)
            SendMessage(g_cur_rec->window, msg, wp, lp);
        break;
    }
    return DefWindowProc(w, msg, wp, lp);
}

// orig 0x10002870: a child window over the parent's client area (class "__aaD3DxClass"), for a device rendering into
// an application's window
HWND CreateChildWindow(HWND parent)
{
    SetAppWindowMode(0);
    WNDCLASS wc;
    wc.style = 0;
    wc.lpfnWndProc = ChildWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = 0;
    wc.hIcon = 0;
    wc.hCursor = 0;
    wc.hbrBackground = 0;
    wc.lpszMenuName = 0;
    wc.lpszClassName = "__aaD3DxClass";
    RegisterClass(&wc);
    RECT rc;
    GetClientRect(parent, &rc);
    HWND w = CreateWindowEx(0, "__aaD3DxClass", 0, WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, rc.left, rc.top,
                            rc.right - rc.left, rc.bottom - rc.top, parent, 0, 0, 0);
    SetAppWindowMode(0);
    return w;
}

// orig 0x10002910: the child window's procedure: paints black, hides the application window when created or
// (de)activated
LRESULT CALLBACK ChildWndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
    case WM_ACTIVATEAPP:
        SetAppWindowMode(0);
        return 0;
    case WM_DESTROY:
        return 0;
    case WM_ERASEBKGND: {
        HDC dc = (HDC)wp;
        RECT rc;
        GetClientRect(w, &rc);
        HBRUSH b = CreateSolidBrush(RGB(0, 0, 0));
        HGDIOBJ old = SelectObject(dc, b);
        FillRect(dc, &rc, b);
        SelectObject(dc, old);
        DeleteObject(b);
        return 1;
    }
    }
    return DefWindowProc(w, msg, wp, lp);
}

// orig 0x100029E0: the length of the lowest run of set bits in mask (0 for 0; the count is unsigned)
int CountBits(unsigned mask)
{
    if (!mask)
        return 0;
    unsigned n = 0;
    unsigned v = mask;
    while (!(v & 1))
        v >>= 1;
    while (v & 1) {
        n++;
        v >>= 1;
        if (n > 32)
            return mask;
    }
    return n;
}

// orig 0x10002A20: the EnumTextureFormats callback (context: the device's record): sets tex_formats bits for the RGB
// formats the driver uses: 2 = 1555, 4 = 4444, 8 = 8888 (with alpha); 0x40 = 8-bit palettised, 0x80 = 555, 0x10 = 565,
// 0x20 = 888. The alpha and opaque cases as if/else with the one return at the end. With a return inside the alpha
// branch VC6 saves ebp at the entry and the early returns share the final block; without it, VC6 saves ebp only before
// the CountBits calls (the only register first used there) and each early return gets its own epilogue without ebp, as
// in the original
HRESULT WINAPI TexFormatCallback(LPDDSURFACEDESC d, LPVOID ctx)
{
    DevRec *r = (DevRec *)ctx;
    if (!r)
        return D3DENUMRET_CANCEL;
    if (!d)
        return D3DENUMRET_OK;
    DDPIXELFORMAT pf = d->ddpfPixelFormat;
    if (pf.dwFlags & (DDPF_ALPHA | DDPF_FOURCC | DDPF_YUV | DDPF_ZBUFFER | DDPF_ZPIXELS))
        return D3DENUMRET_OK;
    if (!(pf.dwFlags & DDPF_RGB))
        return D3DENUMRET_OK;
    if (pf.dwFlags & (DDPF_PALETTEINDEXED4 | DDPF_PALETTEINDEXED1 | DDPF_PALETTEINDEXED2))
        return D3DENUMRET_OK;
    if (pf.dwRGBBitCount < 8)
        return D3DENUMRET_OK;
    int rb = CountBits(pf.dwRBitMask);
    int gb = CountBits(pf.dwGBitMask);
    int bb = CountBits(pf.dwBBitMask);
    int ab = CountBits(pf.dwRGBAlphaBitMask);
    if (pf.dwFlags & DDPF_ALPHAPIXELS) {
        if (rb == 5) {
            if (gb == 5 && bb == 5 && ab == 1)
                r->tex_formats |= 2;
        } else if (rb == 4) {
            if (gb == 4 && bb == 4 && ab == 4)
                r->tex_formats |= 4;
        } else if (rb == 8) {
            if (gb == 8 && bb == 8 && ab == 8)
                r->tex_formats |= 8;
        }
    } else {
        if (pf.dwRGBBitCount == 8 && (pf.dwFlags & DDPF_PALETTEINDEXED8))
            r->tex_formats |= 0x40;
        if (rb == 5) {
            if (gb == 5) {
                if (bb == 5)
                    r->tex_formats |= 0x80;
            } else if (gb == 6 && bb == 5)
                r->tex_formats |= 0x10;
        } else if (rb == 8 && gb == 8 && bb == 8)
            r->tex_formats |= 0x20;
    }
    return D3DENUMRET_OK;
}

// ---- vdenum (orig 0x10002BF0)
// orig 0x10002BF0: the DirectDrawEnumerateA callback: a driver record per driver whose DirectDraw object can be
// created and asked for its capabilities; only a driver other than the primary display that has 3D hardware keeps
// its GUID. Each dwSize is set right after its memset (together, VC6 takes other registers)
BOOL WINAPI DDEnumCallback(GUID *guid, LPSTR desc, LPSTR name, LPVOID ctx)
{
    LPDIRECTDRAW dd = 0;
    DirectDrawCreate_t create = (DirectDrawCreate_t)GetProcAddress(g_ddraw_dll, "DirectDrawCreate");
    if (!create)
        return FALSE;
    if (DDCheck(create(guid, &dd, 0))) {
        if (dd)
            dd->Release();
        return TRUE;
    }
    DDCAPS6 hal, hel;
    memset(&hal, 0, sizeof hal);
    hal.dwSize = sizeof hal;
    memset(&hel, 0, sizeof hel);
    hel.dwSize = sizeof hel;
    if (DDCheck(dd->GetCaps((LPDDCAPS)&hal, (LPDDCAPS)&hel))) {
        if (dd)
            dd->Release();
        return TRUE;
    }
    DrvRec *drv = new DrvRec;
    if (!drv)
        return FALSE;           // the DirectDraw object is leaked
    strcpy(drv->name, g_empty);
    if (guid && (hal.dwCaps & DDCAPS_3D)) {
        drv->guid = *guid;
        drv->pguid = &drv->guid;
    } else {
        memset(&drv->guid, 0, sizeof drv->guid);
        drv->pguid = 0;
    }
    lstrcpy(drv->name, desc);
    lstrcat(drv->name, " (");
    lstrcat(drv->name, name);
    lstrcat(drv->name, ")");
    g_listed_drvs.AddHead(drv);
    dd->Release();
    return TRUE;
}

// orig 0x10002EC0: the IDirect3D::EnumDevices callback (context: the driver record): a hardware device that does RGB
// and has a z-buffer depth and a texture memory cap, else a software device that does RGB. As compiled: the caps tests
// joined with `|`, an if/else that stores 0 either way (its test stays), the mip filter test bit by bit (VC6 keeps the
// branches), and each branch with its own name copy and list insert (VC6 merges them)
HRESULT WINAPI EnumDevicesCallback(GUID *guid, LPSTR desc, LPSTR name, LPD3DDEVICEDESC hw, LPD3DDEVICEDESC sw, LPVOID ctx)
{
    DrvRec *drv = (DrvRec *)ctx;
    if (!drv)
        return D3DENUMRET_CANCEL;
    if (hw && (hw->dcmColorModel & D3DCOLOR_RGB)) {
        if (!(hw->dwFlags & D3DDD_DEVICEZBUFFERBITDEPTH) | !hw->dwDeviceZBufferBitDepth)
            return D3DENUMRET_OK;
        if (!(hw->dwDevCaps & (D3DDEVCAPS_TEXTURESYSTEMMEMORY | D3DDEVCAPS_TEXTUREVIDEOMEMORY | D3DDEVCAPS_TEXTURENONLOCALVIDMEM)) |
            !(hw->dwFlags & D3DDD_DEVCAPS))
            return D3DENUMRET_OK;
        DevRec *r = new DevRec;
        if (!r)
            return D3DENUMRET_CANCEL;
        memcpy(&r->desc, hw, sizeof r->desc);
        r->guid = *guid;
        r->pguid = &r->guid;
        r->hardware = 1;
        r->driver = drv;
        if (hw->dpcTriCaps.dwRasterCaps & D3DPRASTERCAPS_FOGTABLE)
            r->vertex_fog = 0;
        else
            r->vertex_fog = 0;
        r->src_blend_caps = hw->dpcTriCaps.dwSrcBlendCaps;
        r->dst_blend_caps = hw->dpcTriCaps.dwDestBlendCaps;
        if (hw->dpcTriCaps.dwTextureFilterCaps & D3DPTFILTERCAPS_MIPNEAREST ||
            hw->dpcTriCaps.dwTextureFilterCaps & D3DPTFILTERCAPS_MIPLINEAR ||
            hw->dpcTriCaps.dwTextureFilterCaps & D3DPTFILTERCAPS_LINEARMIPNEAREST ||
            hw->dpcTriCaps.dwTextureFilterCaps & D3DPTFILTERCAPS_LINEARMIPLINEAR)
            r->mipmap = -1;
        else
            r->mipmap = 0;
        if (hw->dpcTriCaps.dwRasterCaps & D3DPRASTERCAPS_SUBPIXELX) {
            r->subpixel = 0;
            r->subpixel_x = 1;
        }
        if (hw->dpcTriCaps.dwRasterCaps & D3DPRASTERCAPS_SUBPIXEL) {
            r->subpixel = 1;
            r->subpixel_x = 0;
        }
        if (!(r->src_blend_caps & (D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCCOLOR | D3DPBLENDCAPS_INVSRCCOLOR))) {
            r->no_blend = 1;
            r->no_stipple = !(hw->dpcTriCaps.dwShadeCaps & (D3DPSHADECAPS_ALPHAFLATSTIPPLED | D3DPSHADECAPS_ALPHAGOURAUDSTIPPLED));
        } else
            r->no_blend = 0;
        strcpy(r->name, desc);
        drv->devices.AddHead(r);
        return D3DENUMRET_OK;
    } else if (sw && (sw->dcmColorModel & D3DCOLOR_RGB)) {
        DevRec *r = new DevRec;
        if (!r)
            return D3DENUMRET_CANCEL;
        if (!memcmp(guid, &IID_IDirect3DMMXDevice, sizeof *guid))
            r->mmx = 1;
        memcpy(&r->desc, sw, sizeof r->desc);
        r->guid = *guid;
        r->pguid = &r->guid;
        r->hardware = 0;
        r->driver = drv;
        r->vertex_fog = 0;
        r->src_blend_caps = sw->dpcTriCaps.dwSrcBlendCaps;
        r->dst_blend_caps = sw->dpcTriCaps.dwDestBlendCaps;
        strcpy(r->name, desc);
        drv->devices.AddHead(r);
        return D3DENUMRET_OK;
    }
    return D3DENUMRET_OK;
}

// orig 0x10003340: the EnumDisplayModes callback (context: the device record): keeps the modes of a depth the device
// renders in. The first sets the record's depth; other depths go down the record chain. A new depth's record is a copy
// of this one but for the subpixel, blend and mipmap flags (its GUID pointer still this one's), written out here and
// in AddMode (each statement through r->variant); the two tails are separate returns
HRESULT WINAPI EnumModesCallback(LPDDSURFACEDESC d, LPVOID ctx)
{
    DevRec *r = (DevRec *)ctx;
    if (!r)
        return DDENUMRET_CANCEL;
    if (!d)
        return DDENUMRET_OK;
    DWORD need;
    switch (d->ddpfPixelFormat.dwRGBBitCount) {
    case 15:
    case 16:
        need = DDBD_16;
        break;
    case 24:
        need = DDBD_24;
        break;
    case 32:
        need = DDBD_32;
        break;
    default:
        return DDENUMRET_OK;
    }
    if (!(r->desc.dwDeviceRenderBitDepth & need))
        return DDENUMRET_OK;
    Mode *m = new Mode;
    if (!m)
        return DDENUMRET_CANCEL;
    m->width = d->dwWidth;
    m->height = d->dwHeight;
    m->bpp = d->ddpfPixelFormat.dwRGBBitCount;
    if (m->bpp == 16 && d->ddpfPixelFormat.dwRBitMask < 0x8000 && d->ddpfPixelFormat.dwRBitMask > 0)
        m->bpp = 15;
    m->back_count = d->dwBackBufferCount;
    if (!r->bpp)
        r->bpp = m->bpp;
    if (m->bpp != r->bpp) {
        if (r->variant) {
            r->variant->AddMode(m);
            return DDENUMRET_OK;
        }
        r->variant = new DevRec;
        if (!r->variant)
            return DDENUMRET_OK;
        strcpy(r->variant->name, r->name);
        r->variant->driver = r->driver;
        r->variant->guid = r->guid;
        r->variant->pguid = r->pguid;
        r->variant->desc = r->desc;
        r->variant->src_blend_caps = r->src_blend_caps;
        r->variant->dst_blend_caps = r->dst_blend_caps;
        r->variant->hardware = r->hardware;
        r->variant->mmx = r->mmx;
        r->variant->vertex_fog = r->vertex_fog;
        r->variant->tex_formats = r->tex_formats;
        r->variant->bpp = m->bpp;
        if (m->bpp == 15 || m->bpp == 16)
            r->variant->depth_class = 1;
        else if (m->bpp == 24 || m->bpp == 32)
            r->variant->depth_class = 2;
        r->variant->modes.AddHead(m);
        return DDENUMRET_OK;
    } else {
        if (!r->Find(m->width, m->height, r->bpp))
            r->modes.AddHead(m);
        return DDENUMRET_OK;
    }
}

// orig 0x10003760: whether two mode depths count as the same (15 and 16 do). A plain function: EnumModesCallback calls
// it, AddMode expands DepthsMatch
int SameDepth(int a, int b)
{
    if (a == b)
        return 1;
    if (a == 15 && b == 16)
        return 1;
    if (a == 16 && b == 15)
        return 1;
    return 0;
}

// orig 0x100037A0: adds m to the record of its depth down the chain from this one, a new record for a new depth. A
// duplicate is dropped (and leaked)
void DevRec::AddMode(Mode *m)
{
    DevRec *r = this;
    while (m->bpp != r->bpp) {
        if (!r->variant) {
            r->variant = new DevRec;
            if (!r->variant)
                return;
            strcpy(r->variant->name, r->name);
            r->variant->driver = r->driver;
            r->variant->guid = r->guid;
            r->variant->pguid = r->pguid;
            r->variant->desc = r->desc;
            r->variant->src_blend_caps = r->src_blend_caps;
            r->variant->dst_blend_caps = r->dst_blend_caps;
            r->variant->hardware = r->hardware;
            r->variant->mmx = r->mmx;
            r->variant->vertex_fog = r->vertex_fog;
            r->variant->tex_formats = r->tex_formats;
            r->variant->bpp = m->bpp;
            if (m->bpp == 15 || m->bpp == 16)
                r->variant->depth_class = 1;
            else if (m->bpp == 24 || m->bpp == 32)
                r->variant->depth_class = 2;
            r->variant->modes.AddHead(m);
            return;
        }
        r = r->variant;
    }
    if (!r->FindMode(m->width, m->height, r->bpp))
        r->modes.AddHead(m);
}

// orig 0x10003AE0: after the texture surface was lost: restores it and loads it again from the system-memory copy; 0
// without a copy. Original bug, kept: when a later step fails, `from` and `to` are never released (Restore's result
// isn't looked at, so with the surface still lost this happens each time the texture is bound). sys taken into a local
// first; each texture pointer declared (and zeroed) where it is first used
int TexRec_Reload(TexRec *rec)
{
    if (!rec)
        return 0;
    IDirectDrawSurface *sys = rec->sys;
    if (!sys)
        return 0;
    IDirectDrawSurface *surface = rec->surface;
    surface->Restore();
    IDirect3DTexture2 *from = 0;
    if (DDCheck(sys->QueryInterface(IID_IDirect3DTexture2, (void **)&from)))
        return 0;
    IDirect3DTexture2 *to = 0;
    if (DDCheck(surface->QueryInterface(IID_IDirect3DTexture2, (void **)&to)))
        return 0;
    if (DDCheck(to->Load(from)))
        return 0;
    from->Release();
    to->Release();
    return 1;
}

// orig 0x10003BA0: enumerates the drivers, their devices and the devices' modes, drops what ends up empty, and makes a
// Device for every record (and depth): "<driver or Primary> (<Hardware|Software> [Hicolor|Truecolor])". 0 if DirectDraw
// is missing or nothing was found. The application window (moved off screen, mode 2 while enumerating) is the
// cooperative-level window. Shapes that matter: both driver loops as do-whiles after one head test (a for repeats
// the test), each caps size set right after its own memset, drop declared before next, and the description's
// Hardware/Software as an if/else of two strcat calls (VC6 merges them; a ?: argument computes the string first).
int Enumerate()
{
    char name[0x100];
    g_ddraw_dll = LoadLibrary("DDRAW.DLL");
    if (!g_ddraw_dll)
        return 0;
    DirectDrawCreate_t create = (DirectDrawCreate_t)GetProcAddress(g_ddraw_dll, "DirectDrawCreate");
    DirectDrawEnumerateA_t enumerate = (DirectDrawEnumerateA_t)GetProcAddress(g_ddraw_dll, "DirectDrawEnumerateA");
    if (!create || !enumerate)
        return 0;
    if (DDCheck(enumerate(DDEnumCallback, 0)))
        return 0;
    DrvRec *drv = g_listed_drvs.head;
    if (!drv)
        return 0;
    HWND w = AppWindow();
    if (!w) {
        w = CreateDummyWindow();
        if (!w)
            return 0;
    } else {
        MoveWindow(w, 0xC62, 0xC62, 0x28, 0x28, FALSE);
        SetAppWindowMode(2);
        MoveWindow(w, 0xC62, 0xC62, 0x28, 0x28, FALSE);
        ShowWindow(w, SW_SHOW);
    }
    do {
        int drop = 1;
        DrvRec *next = (DrvRec *)drv->next;
        // original bug, kept: when this fails g_dd is still used below
        if (!DDCheck(create(drv->pguid, &g_dd, 0))) {
            memset(&g_caps_device_info, 0, sizeof g_caps_device_info);
            g_caps_device_info.dwSize = sizeof g_caps_device_info;
            memset(&g_draw_caps_software_info, 0, sizeof g_draw_caps_software_info);
            g_draw_caps_software_info.dwSize = sizeof g_draw_caps_software_info;
            if (!DDCheck(g_dd->GetCaps((LPDDCAPS)&g_caps_device_info, (LPDDCAPS)&g_draw_caps_software_info)) &&
                !DDCheck(g_dd->QueryInterface(IID_IDirect3D, (void **)&g_d3d)) &&
                !DDCheck(g_dd->QueryInterface(IID_IDirect3D2, (void **)&g_d3d2)) &&
                !DDCheck(g_d3d->EnumDevices(EnumDevicesCallback, drv))) {
                DevRec *r = drv->devices.head;
                if (r && !DDCheck(g_dd->SetCooperativeLevel(w, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN))) {
                    do {
                        DevRec *rnext = (DevRec *)r->next;
                        if (DDCheck(g_dd->EnumDisplayModes(0, 0, r, EnumModesCallback)) || !r->modes.head) {
                            drv->devices.Remove(r);
                            delete r;
                        }
                        r = rnext;
                    } while (r);
                    if (drv->devices.head)
                        drop = 0;
                }
            }
        }
        g_dd->SetCooperativeLevel(w, DDSCL_NORMAL);
        if (g_d3d2) {
            g_d3d2->Release();
            g_d3d2 = 0;
        }
        if (g_d3d) {
            g_d3d->Release();
            g_d3d = 0;
        }
        if (g_dd) {
            g_dd->Release();
            g_dd = 0;
        }
        if (drop) {
            g_listed_drvs.Remove(drv);
            delete drv;
        }
        drv = next;
    } while (drv);
    if (!AppWindow())
        DestroyWindow(w);
    else {
        SetAppWindowMode(0);
        SetWindowPos(AppWindow(), 0, 0xC62, 0xC62, 0x28, 0x28, 0);
        ShowWindow(AppWindow(), SW_HIDE);
    }

    if (!g_listed_drvs.head)
        return 0;
    drv = g_listed_drvs.head;
    do {
        DevRec *rnext;
        for (DevRec *r = drv->devices.head; r; r = rnext) {
            rnext = (DevRec *)r->next;
            for (DevRec *v = r; v; v = v->variant) {
                Device *d = new Device;
                if (!d)
                    continue;
                d->rec = v;
                d->caps = 1;
                if (v->hardware)
                    d->caps = 3;
                if (!drv->pguid)
                    strcpy(name, "Primary");
                else
                    strcpy(name, drv->name);
                if (v->hardware)
                    strcat(name, " (Hardware ");
                else
                    strcat(name, " (Software ");
                if (v->depth_class == 1)
                    strcat(name, "Hicolor");
                else if (v->depth_class == 2)
                    strcat(name, "Truecolor");
                strcat(name, ")");
                d->depth_class = v->depth_class;
                d->name = name;
                d->desc = "This device is functioning properly.";
                d->modes = v->modes.head;
                g_enum_device_list.AddHead(d);
            }
        }
        drv = (DrvRec *)drv->next;
    } while (drv);
    return 1;
}

// ---- vddevice (orig 0x10004150)

DDCAPS6 g_caps_device_info, g_draw_caps_software_info;  // 0x1002BB68, 0x1002BCF8 the open driver's capabilities

int TexPixelFormat(int format, DDSURFACEDESC *sd);     // orig 0x10002560
int CopyToSurface(IDirectDrawSurface *s, int w, int h, int format, const unsigned char *pixels, int bytes_pp);    // orig 0x10002440

// orig 0x10004150: opens the DirectDraw driver drv (DirectDraw, Direct3D and Direct3D2 objects). Counted: only the
// first open does the work. 1 = open. Original bug, kept: an open that fails stays counted. Each dwSize set right after
// its memset (together, VC6 takes other registers)
int OpenDriver(DrvRec *drv)
{
    if (!g_ddraw_dll)
        return 0;
    g_coop_hwnd = 0;
    if (++g_open_count > 1)
        return 1;
    if (!g_listed_drvs.head || !drv)
        return 0;
    DirectDrawCreate_t create = (DirectDrawCreate_t)GetProcAddress(g_ddraw_dll, "DirectDrawCreate");
    if (!create)
        return 0;
    if (DDCheck(create(drv->pguid, &g_dd, 0)))
        return 0;
    memset(&g_caps_device_info, 0, sizeof g_caps_device_info);
    g_caps_device_info.dwSize = sizeof g_caps_device_info;
    memset(&g_draw_caps_software_info, 0, sizeof g_draw_caps_software_info);
    g_draw_caps_software_info.dwSize = sizeof g_draw_caps_software_info;
    if (DDCheck(g_dd->GetCaps((LPDDCAPS)&g_caps_device_info, (LPDDCAPS)&g_draw_caps_software_info)))
        return 0;
    if (DDCheck(g_dd->QueryInterface(IID_IDirect3D, (void **)&g_d3d)))
        return 0;
    return !DDCheck(g_dd->QueryInterface(IID_IDirect3D2, (void **)&g_d3d2));
}

// orig 0x10004270: the last close of the driver restores the display mode, releases the objects, hides the application
// window (or, had that not been made, destroys the driver's own) and frees DDRAW.DLL. Original bugs, kept: a windowed
// device's child window is never destroyed (the game opens none); only Enumerate loads the DLL, so no device opens
// again until d3d.vd itself is loaded anew
int CloseDriver()
{
    if (--g_open_count > 0)
        return 1;
    if (g_open_count < 0) {
        g_open_count = 0;
        return 0;
    }
    if (g_dd && g_coop_hwnd) {
        g_dd->RestoreDisplayMode();
        g_dd->SetCooperativeLevel(g_coop_hwnd, DDSCL_NORMAL);
    }
    if (g_dd) {
        if (g_d3d2) {
            g_d3d2->Release();
            g_d3d2 = 0;
        }
        if (g_d3d) {
            g_d3d->Release();
            g_d3d = 0;
        }
        if (!g_coop_hwnd)
            g_dd->RestoreDisplayMode();
        g_dd->Release();
        g_dd = 0;
    }
    if (g_coop_hwnd) {
        if (AppWindow())
            SetAppWindowMode(0);
        else
            DestroyWindow(g_coop_hwnd);
        g_coop_hwnd = 0;
    }
    if (g_ddraw_dll) {
        FreeLibrary(g_ddraw_dll);
        g_ddraw_dll = 0;
    }
    return 1;
}

extern IDirectDrawSurface *g_surface[2];   // 0x1002BEEC the primary surface and the back buffer

IDirect3DMaterial *g_backdrop_material;    // 0x10027898 the background material
HWND CreateDummyWindow();               // orig 0x10002730
HWND CreateChildWindow(HWND parent);    // orig 0x10002870
HRESULT WINAPI TexFormatCallback(LPDDSURFACEDESC d, LPVOID ctx);    // orig 0x10002A20

// orig 0x10004370: makes the open driver's surfaces and Direct3D device for rec at w x h x bpp, and sets the default
// render states. 1 = done. The z-buffer depth written out (its stores put the surface description's slot below the
// viewport's), each caps choice whole (the constants fold), the display depth in a local, the windowed mode's
// pointer set before its fields
int CreateDevice(DevRec *rec, int w, int h, int bpp)
{
    DDSCAPS caps;
    DDSURFACEDESC sd;
    D3DVIEWPORT2 vp;
    DDBLTFX fx;
    if (!rec || !g_cur_drv || !g_dd || !g_d3d)
        return 0;
    if (!rec->window) {
        if (!g_coop_hwnd) {
            g_coop_hwnd = CreateDummyWindow();
            if (!g_coop_hwnd)
                return 0;
        }
        g_cur_mode = rec->FindMode(w, h, bpp);
        if (!g_cur_mode)
            return 0;
        if (AppWindow())
            SetAppWindowMode(1);
        ShowWindow(g_coop_hwnd, SW_SHOW);
        SetForegroundWindow(g_coop_hwnd);
        SetWindowPos(g_coop_hwnd, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 0);
        SetCursor(0);
        if (DDCheck(g_dd->SetCooperativeLevel(g_coop_hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_NOWINDOWCHANGES)))
            return 0;
        int depth = bpp;
        if (bpp == 15)
            depth = 16;
        if (DDCheck(g_dd->SetDisplayMode(w, h, depth)))
            return 0;
        SetCursor(0);
    } else {
        if (!g_coop_hwnd) {
            g_coop_hwnd = CreateChildWindow(rec->window);
            if (!g_coop_hwnd)
                return 0;
        }
        ShowWindow(g_coop_hwnd, SW_SHOW);
        g_cur_mode = &g_wnd_mode_info;
        g_wnd_mode_info.width = w;
        g_wnd_mode_info.height = h;
        g_wnd_mode_info.bpp = bpp;
        g_wnd_mode_info.back_count = 2;
        if (DDCheck(g_dd->SetCooperativeLevel(g_coop_hwnd, DDSCL_NORMAL)))
            return 0;
    }

    memset(&sd, 0, sizeof sd);
    sd.dwSize = sizeof sd;
    if (!rec->window) {
        // a flip chain with one back buffer
        sd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        sd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE;
        if (!rec->hardware)
            sd.ddsCaps.dwCaps |= DDSCAPS_SYSTEMMEMORY;
        sd.dwBackBufferCount = 1;
        if (DDCheck(g_dd->CreateSurface(&sd, &g_surface[0], 0)))
            return 0;
        caps.dwCaps = DDSCAPS_BACKBUFFER;
        if (DDCheck(g_surface[0]->GetAttachedSurface(&caps, &g_surface[1])))
            return 0;
        g_clipper = 0;
    } else {
        // the primary, clipped to the window, and an off-screen back buffer
        sd.dwFlags = DDSD_CAPS;
        sd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
        if (DDCheck(g_dd->CreateSurface(&sd, &g_surface[0], 0)))
            return 0;
        sd.dwHeight = h;
        sd.ddsCaps.dwCaps = rec->hardware ? DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY
                                          : DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_SYSTEMMEMORY;
        sd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
        sd.dwWidth = w;
        if (DDCheck(g_dd->CreateSurface(&sd, &g_surface[1], 0)))
            return 0;
        if (DDCheck(g_dd->CreateClipper(0, &g_clipper, 0)))
            return 0;
        if (DDCheck(g_clipper->SetHWnd(0, g_coop_hwnd)))
            return 0;
        if (DDCheck(g_surface[0]->SetClipper(g_clipper)))
            return 0;
    }

    memset(&sd, 0, sizeof sd);
    sd.dwSize = sizeof sd;
    sd.dwFlags = DDSD_CAPS | DDSD_PITCH;
    if (DDCheck(g_surface[0]->GetSurfaceDesc(&sd)))
        return 0;
    g_pitch = sd.lPitch;
    if (sd.ddsCaps.dwCaps & DDSCAPS_WRITEONLY)
        g_writeonly = 1;
    fx.dwSize = sizeof fx;
    fx.dwFillColor = 0;
    g_surface[0]->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fx);
    g_surface[1]->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fx);

    memset(&sd, 0, sizeof sd);
    sd.ddsCaps.dwCaps = rec->hardware ? DDSCAPS_ZBUFFER | DDSCAPS_VIDEOMEMORY : DDSCAPS_ZBUFFER | DDSCAPS_SYSTEMMEMORY;
    sd.dwSize = sizeof sd;
    sd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_ZBUFFERBITDEPTH;
    sd.dwWidth = w;
    sd.dwHeight = h;
    // the first of 16, 24, 32 bits the device has, else 8 if it can, else 16
    if (rec->desc.dwFlags & D3DDD_DEVICEZBUFFERBITDEPTH && !(rec->desc.dwDeviceZBufferBitDepth & DDBD_16)) {
        if (rec->desc.dwDeviceZBufferBitDepth & DDBD_24)
            sd.dwZBufferBitDepth = 24;
        else if (rec->desc.dwDeviceZBufferBitDepth & DDBD_32)
            sd.dwZBufferBitDepth = 32;
        else
            sd.dwZBufferBitDepth = rec->desc.dwDeviceZBufferBitDepth & DDBD_8 ? 8 : 16;
    } else
        sd.dwZBufferBitDepth = 16;
    if (DDCheck(g_dd->CreateSurface(&sd, &g_zbuf, 0)))
        return 0;
    if (DDCheck(g_surface[1]->AddAttachedSurface(g_zbuf)))
        return 0;
    if (DDCheck(g_d3d2->CreateDevice(*rec->pguid, g_surface[1], &g_dev2)))
        return 0;
    if (DDCheck(g_dev2->QueryInterface(IID_IDirect3DDevice, (void **)&g_dev1)))
        return 0;
    g_dev2->EnumTextureFormats(TexFormatCallback, rec);
    if (DDCheck(g_d3d2->CreateViewport(&g_viewport, 0)))
        return 0;
    if (DDCheck(g_dev2->AddViewport(g_viewport)))
        return 0;
    memset(&vp, 0, sizeof vp);
    vp.dvClipWidth = (float)w;
    vp.dvClipHeight = (float)h;
    vp.dwSize = sizeof vp;
    vp.dwY = 0;
    vp.dwX = 0;
    vp.dwWidth = w;
    vp.dwHeight = h;
    vp.dvClipX = 0;
    vp.dvClipY = 0;
    vp.dvMinZ = 0;
    vp.dvMaxZ = 1.0f;
    if (DDCheck(g_viewport->SetViewport2(&vp)))
        return 0;
    if (DDCheck(g_dev2->SetCurrentViewport(g_viewport)))
        return 0;
    if (DDCheck(g_d3d->CreateMaterial(&g_backdrop_material, 0)))
        return 0;
    g_dev2->SetRenderState(D3DRENDERSTATE_SUBPIXEL, TRUE);
    g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREPERSPECTIVE, TRUE);
    g_dev2->SetRenderState(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
    g_dev2->SetRenderState(D3DRENDERSTATE_SHADEMODE, D3DSHADE_GOURAUD);
    g_dev2->SetRenderState(D3DRENDERSTATE_ZENABLE, TRUE);
    g_dev2->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_NEAREST);
    g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_MIPNEAREST);
    g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATE);
    g_dev2->SetRenderState(D3DRENDERSTATE_DITHERENABLE, TRUE);
    return 1;
}

// orig 0x10004AF0: clears both surfaces to black and releases the device's DirectDraw and Direct3D objects (not the
// background material); hides the application window. The DDBLTFX has only its size and fill colour set
int ReleaseSurfaces()
{
    if (g_dd) {
        if (g_surface[0]) {
            DDBLTFX fx;
            fx.dwSize = sizeof fx;
            fx.dwFillColor = 0;
            g_surface[0]->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fx);
            g_surface[1]->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fx);
        }
        if (g_clipper) {
            g_clipper->Release();
            g_clipper = 0;
        }
        if (g_viewport) {
            g_viewport->Release();
            g_viewport = 0;
        }
        if (g_dev2) {
            g_dev2->Release();
            g_dev2 = 0;
        }
        if (g_dev1) {
            g_dev1->Release();
            g_dev1 = 0;
        }
        if (g_zbuf) {
            g_zbuf->Release();
            g_zbuf = 0;
        }
        if (g_surface[1]) {
            g_surface[1]->Release();
            g_surface[1] = 0;
        }
        if (g_surface[0]) {
            g_surface[0]->Release();
            g_surface[0] = 0;
        }
    }
    if (AppWindow())
        SetAppWindowMode(0);
    return 1;
}

char g_errtext[256] = "No errors have occured.";               // 0x100220C8 the driver's error text (DirectDraw errors are written here)

// orig 0x10004C00: the DirectDraw/Direct3D result check: DD_OK gives 0; anything else is written to the error text as
// "DirectDraw: <message>" and returned (codes without a message of their own as "Unknown error: <decimal> ($<hex>)"). A
// sparse switch: VC6 compares and jumps through tables, but lays the case bodies out in source order, so the cases
// stand in the original's body order (default and DD_OK near the end, the last case falling into the copy; only the
// first few, compared one by one, could change places)
int DDCheck(HRESULT hr)
{
    char unknown[0x100];
    const char *msg;
    switch (hr) {
    case DDERR_OUTOFMEMORY:
        msg = "DirectDraw does not have enough memory to perform the operation.";
        break;
    case DDERR_GENERIC:
        msg = "There is an undefined error condition.";
        break;
    case DDERR_UNSUPPORTED:
        msg = "The operation is not supported.";
        break;
    case DDERR_INVALIDPARAMS:
        msg = "One or more of the parameters passed to the method are incorrect.";
        break;
    case DDERR_CANNOTATTACHSURFACE:
        msg = "A surface cannot be attached to another requested surface.";
        break;
    case DDERR_ALREADYINITIALIZED:
        msg = "The object has already been initialized.";
        break;
    case DDERR_CANNOTDETACHSURFACE:
        msg = "A surface cannot be detached from another requested surface.";
        break;
    case DDERR_CURRENTLYNOTAVAIL:
        msg = "No support is currently available.";
        break;
    case DDERR_EXCEPTION:
        msg = "An exception was encountered while performing the requested operation.";
        break;
    case DDERR_HEIGHTALIGN:
        msg = "The height of the provided rectangle is not a multiple of the required alignment.";
        break;
    case DDERR_INCOMPATIBLEPRIMARY:
        msg = "The primary surface creation request does not match with the existing primary surface.";
        break;
    case DDERR_INVALIDCAPS:
        msg = "One or more of the capability bits passed to the callback function are incorrect.";
        break;
    case DDERR_INVALIDCLIPLIST:
        msg = "DirectDraw does not support the provided clip list.";
        break;
    case DDERR_INVALIDMODE:
        msg = "DirectDraw does not support the requested mode.";
        break;
    case DDERR_INVALIDOBJECT:
        msg = "DirectDraw received a pointer that was an invalid DirectDraw object.";
        break;
    case DDERR_INVALIDPIXELFORMAT:
        msg = "The pixel format was invalid as specified.";
        break;
    case DDERR_INVALIDRECT:
        msg = "The provided rectangle was invalid.";
        break;
    case DDERR_LOCKEDSURFACES:
        msg = "One or more surfaces are locked, causing the failure of the requested operation.";
        break;
    case DDERR_NO3D:
        msg = "No 3D hardware or emulation is present.";
        break;
    case DDERR_NOALPHAHW:
        msg = "No alpha acceleration hardware is present or available, causing the failure of the requested operation.";
        break;
    case DDERR_NOCLIPLIST:
        msg = "No clip list is available.";
        break;
    case DDERR_NOCOLORCONVHW:
        msg = "The operation cannot be carried out because no color-conversion hardware is present or available.";
        break;
    case DDERR_NOCOLORKEY:
        msg = "The surface does not currently have a color key.";
        break;
    case DDERR_NOCOLORKEYHW:
        msg = "The operation cannot be carried out because there is no hardware support for the destination color key.";
        break;
    case DDERR_NOCOOPERATIVELEVELSET:
        msg = "A create function is called without the IDirectDraw2::SetCooperativeLevel method being called.";
        break;
    case DDERR_NODIRECTDRAWSUPPORT:
        msg = "DirectDraw support is not possible with the current display driver.";
        break;
    case DDERR_COLORKEYNOTSET:
        msg = "No source color key is specified for this operation.";
        break;
    case DDERR_NOEXCLUSIVEMODE:
        msg = "The operation requires the application to have exclusive mode, but the application does not have exclusive mode.";
        break;
    case DDERR_NOFLIPHW:
        msg = "Flipping visible surfaces is not supported.";
        break;
    case DDERR_NOGDI:
        msg = "No GDI is present.";
        break;
    case DDERR_NOMIRRORHW:
        msg = "The operation cannot be carried out because no mirroring hardware is present or available.";
        break;
    case DDERR_NOOVERLAYHW:
        msg = "The operation cannot be carried out because no overlay hardware is present or available.";
        break;
    case DDERR_NORASTEROPHW:
        msg = "The operation cannot be carried out because no appropriate raster operation hardware is present or available.";
        break;
    case DDERR_NOROTATIONHW:
        msg = "The operation cannot be carried out because no rotation hardware is present or available.";
        break;
    case DDERR_NOSTRETCHHW:
        msg = "The operation cannot be carried out because there is no hardware support for stretching.";
        break;
    case DDERR_NOT4BITCOLOR:
        msg = "The DirectDrawSurface object is not using a 4-bit color palette and the requested operation requires a 4-bit color palette.";
        break;
    case DDERR_NOT4BITCOLORINDEX:
        msg = "The DirectDrawSurface object is not using a 4-bit color index palette and the requested operation requires a 4-bit color index palette.";
        break;
    case DDERR_NOT8BITCOLOR:
        msg = "The DirectDrawSurface object is not using an 8-bit color palette and the requested operation requires an 8-bit color palette.";
        break;
    case DDERR_NOTEXTUREHW:
        msg = "The operation cannot be carried out because no texture-mapping hardware is present or available.";
        break;
    case DDERR_NOTFOUND:
        msg = "The requested item was not found.";
        break;
    case DDERR_NOVSYNCHW:
        msg = "The operation cannot be carried out because there is no hardware support for vertical blank synchronized operations.";
        break;
    case DDERR_NOZBUFFERHW:
        msg = "The operation to create a z-buffer in display memory or to perform a blit using a z-buffer cannot be carried out because there is no hardware support for z-buffers.";
        break;
    case DDERR_NOZOVERLAYHW:
        msg = "The overlay surfaces cannot be z-layered based on the z-order because the hardware does not support z-ordering of overlays.";
        break;
    case DDERR_OUTOFCAPS:
        msg = "The hardware needed for the requested operation has already been allocated.";
        break;
    case DDERR_OUTOFVIDEOMEMORY:
        msg = "DirectDraw does not have enough display memory to perform the operation.";
        break;
    case DDERR_OVERLAYCANTCLIP:
        msg = "The hardware does not support clipped overlays.";
        break;
    case DDERR_OVERLAYCOLORKEYONLYONEACTIVE:
        msg = "An attempt was made to have more than one color key active on an overlay.";
        break;
    case DDERR_PALETTEBUSY:
        msg = "Access to this palette is refused because the palette is locked by another thread.";
        break;
    case DDERR_SURFACEALREADYATTACHED:
        msg = "An attempt was made to attach a surface to another surface to which it is already attached.";
        break;
    case DDERR_SURFACEALREADYDEPENDENT:
        msg = "An attempt was made to make a surface a dependency of another surface to which it is already dependent.";
        break;
    case DDERR_SURFACEBUSY:
        msg = "Access to the surface is refused because the surface is locked by another thread.";
        break;
    case DDERR_CANTLOCKSURFACE:
        msg = "Access to this surface is refused because an attempt was made to lock the primary surface without DCI support.";
        break;
    case DDERR_CLIPPERISUSINGHWND:
        msg = "An attempt was made to set a clip list for a DirectDrawClipper object that is already monitoring a window handle.";
        break;
    case DDERR_DIRECTDRAWALREADYCREATED:
        msg = "A DirectDraw object representing this driver has already been created for this process.";
        break;
    case DDERR_HWNDALREADYSET:
        msg = "The DirectDraw cooperative level window handle has already been set. It cannot be reset while the process has surfaces or palettes created.";
        break;
    case DDERR_HWNDSUBCLASSED:
        msg = "DirectDraw is prevented from restoring state because the DirectDraw cooperative level window handle has been subclassed.";
        break;
    case DDERR_INVALIDDIRECTDRAWGUID:
        msg = "The globally unique identifier (GUID) passed to the DirectDrawCreate function is not a valid DirectDraw driver identifier.";
        break;
    case DDERR_NOCLIPPERATTACHED:
        msg = "No DirectDrawClipper object is attached to the surface object.";
        break;
    case DDERR_NODIRECTDRAWHW:
        msg = "Hardware-only DirectDraw object creation is not possible; the driver does not support any hardware.";
        break;
    case DDERR_NOEMULATION:
        msg = "Software emulation is not available.";
        break;
    case DDERR_NOHWND:
        msg = "Clipper notification requires a window handle, or no window handle has been previously set as the cooperative level window handle.";
        break;
    case DDERR_NOPALETTEATTACHED:
        msg = "No palette object is attached to this surface.";
        break;
    case DDERR_PRIMARYSURFACEALREADYEXISTS:
        msg = "This process has already created a primary surface.";
        break;
    case DDERR_REGIONTOOSMALL:
        msg = "The region passed to the IDirectDrawClipper::GetClipList method is too small.";
        break;
    case DDERR_SURFACEISOBSCURED:
        msg = "Access to the surface is refused because the surface is obscured.";
        break;
    case DDERR_SURFACELOST:
        msg = "Access to the surface is refused because the surface memory is gone. The DirectDrawSurface object representing this surface should have the IDirectDrawSurface2::Restore method called on it.";
        break;
    case DDERR_SURFACENOTATTACHED:
        msg = "The requested surface is not attached.";
        break;
    case DDERR_TOOBIGHEIGHT:
        msg = "The height requested by DirectDraw is too large.";
        break;
    case DDERR_TOOBIGSIZE:
        msg = "The size requested by DirectDraw is too large. However, the individual height and width are OK.";
        break;
    case DDERR_TOOBIGWIDTH:
        msg = "The width requested by DirectDraw is too large.";
        break;
    case DDERR_UNSUPPORTEDFORMAT:
        msg = "The FourCC format requested is not supported by DirectDraw.";
        break;
    case DDERR_UNSUPPORTEDMASK:
        msg = "The bitmask in the pixel format requested is not supported by DirectDraw.";
        break;
    case DDERR_VERTICALBLANKINPROGRESS:
        msg = "A vertical blank is in progress.";
        break;
    case DDERR_WASSTILLDRAWING:
        msg = "The previous blit operation that is transferring information to or from this surface is incomplete.";
        break;
    case DDERR_XALIGN:
        msg = "The provided rectangle was not horizontally aligned on a required boundary.";
        break;
    case DDERR_NOPALETTEHW:
        msg = "There is no hardware support for 16- or 256-color palettes.";
        break;
    case DDERR_BLTFASTCANTCLIP:
        msg = "A DirectDrawClipper object is attached to a source surface that has passed into a call to the IDirectDrawSurface2::BltFast method.";
        break;
    case DDERR_CANTCREATEDC:
        msg = "Windows cannot create any more device contexts (DCs).";
        break;
    case DDERR_CANTDUPLICATE:
        msg = "Primary and 3D surfaces, or surfaces that are implicitly created, cannot be duplicated.";
        break;
    case DDERR_DCALREADYCREATED:
        msg = "A device context (DC) has already been returned for this surface. Only one DC can be retrieved for each surface.";
        break;
    case DDERR_EXCLUSIVEMODEALREADYSET:
        msg = "An attempt was made to set the cooperative level when it was already set to exclusive.";
        break;
    case DDERR_IMPLICITLYCREATED:
        msg = "The surface cannot be restored because it is an implicitly created surface.";
        break;
    case DDERR_INVALIDPOSITION:
        msg = "The position of the overlay on the destination is no longer legal.";
        break;
    case DDERR_INVALIDSURFACETYPE:
        msg = "The requested operation could not be performed because the surface was of the wrong type.";
        break;
    case DDERR_NOBLTHW:
        msg = "No blitter hardware is present.";
        break;
    case DDERR_NODC:
        msg = "No DC has ever been created for this surface.";
        break;
    case DDERR_NODDROPSHW:
        msg = "No DirectDraw raster operation (ROP) hardware is available.";
        break;
    case DDERR_NOMIPMAPHW:
        msg = "The operation cannot be carried out because no mipmap texture mapping hardware is present or available.";
        break;
    case DDERR_NOOVERLAYDEST:
        msg = "The IDirectDrawSurface2::GetOverlayPosition method is called on an overlay that the IDirectDrawSurface2::UpdateOverlay method has not been called on to establish a destination.";
        break;
    case DDERR_NOTAOVERLAYSURFACE:
        msg = "An overlay component is called for a non-overlay surface.";
        break;
    case DDERR_NOTFLIPPABLE:
        msg = "An attempt has been made to flip a surface that cannot be flipped.";
        break;
    case DDERR_NOTLOCKED:
        msg = "An attempt is made to unlock a surface that was not locked.";
        break;
    case DDERR_NOTPALETTIZED:
        msg = "The surface being used is not a palette-based surface.";
        break;
    case DDERR_OVERLAYNOTVISIBLE:
        msg = "The IDirectDrawSurface2::GetOverlayPosition method is called on a hidden overlay.";
        break;
    case DDERR_UNSUPPORTEDMODE:
        msg = "The display is currently in an unsupported mode.";
        break;
    case DDERR_WRONGMODE:
        msg = "This surface cannot be restored because it was created in a different mode.";
        break;
    case DDERR_CANTPAGELOCK:
        msg = "An attempt to page lock a surface failed. Page lock will not work on a display-memory surface or an emulated primary surface.";
        break;
    default:
        wsprintf(unknown, "Unknown error: %d ($%x)", hr, hr);
        msg = unknown;
        break;
    case DD_OK:
        return 0;
    case DDERR_NOTPAGELOCKED:
        msg = "An attempt is made to page unlock a surface with no outstanding page locks.";
        break;
    case DDERR_CANTPAGEUNLOCK:
        msg = "An attempt to page unlock a surface failed. Page unlock will not work on a display-memory surface or an emulated primary surface.";
    }
    strcpy(g_errtext, "DirectDraw: ");
    strcat(g_errtext, msg);
    return hr;
}

// orig 0x10005530: error 1 until its texture manager exists. closed starts at 0, although nothing is open yet
Device::Device()
{
    error = 1;
    image = 0;
    caps = 0;
    modes = 0;
    rec = 0;
    unused60 = 0;
    closed = 0;
    unused5c = 0x7B;
    texmgr = new TexMgr(this);
    if (texmgr) {
        g_texmgr = texmgr;
        error = 0;
    }
}

// orig 0x10006340: a device that isn't closed releases its textures and is closed. Original bug, kept: closed is 0 for
// a device that was never opened too, so deleting one closes the shared driver state; and the texture manager is never
// deleted
Device::~Device()
{
    if (!closed) {
        if (texmgr)
            texmgr->ReleaseAll();
        if (texmgr == g_texmgr)
            g_texmgr = 0;
        texmgr = 0;
        Close();
    }
}

extern "C" const GUID IID_IDirect3DTexture2;

// ---- vdstate (orig 0x100063F0)
extern DrvRec *g_cur_drv;               // 0x1002BF44 its driver
extern IDirectDraw *g_dd;               // 0x1002BEE8 the open driver's DirectDraw object
extern LONG g_pitch;                    // 0x1002BF10 the primary surface's pitch
extern int g_writeonly;                 // 0x1002BF14 the primary is write-only (never cleared)
extern IDirect3DDevice2 *g_dev2;        // 0x1002BF08
extern IDirect3DDevice *g_dev1;         // 0x1002BF04
extern IDirect3DViewport2 *g_viewport;  // 0x1002BF0C
extern Mode *g_cur_mode;                // 0x1002BF3C the open mode
extern IDirect3DMaterial *g_backdrop_material; // 0x10027898 the background material
// The drawing state's initialised globals, defined together in the original's .data order (0x100221C8-0x1002221B,
// right after g_errtext; VC6 lays out .data in definition order). The render states as last set (vddraw, vdrstate,
// vdframe below) come first, with a second set of the same defaults nothing refers to (dropped code's), then the
// background and fog state, then the alpha and depth compare states
int g_src_blend = 2;                 // 0x100221C8 SRCBLEND as last set
int g_dst_blend = 1;                 // 0x100221CC DESTBLEND
int g_shademode = 2;                 // 0x100221D0 SHADEMODE (not reset when a device opens)
int g_unused_src_blend = 2;          // 0x100221D4 unreferenced: D3DBLEND_ONE,
int g_unused_dst_blend = 1;          // 0x100221D8 D3DBLEND_ZERO,
int g_unused_shademode = 2;          // 0x100221DC D3DSHADE_GOURAUD,
float g_unused_alpha_ref = 1.0f;     // 0x100221E0 and an alpha reference of 1
int g_zwrite = -1;                    // 0x100221E4 ZWRITEENABLE as last set by SetZWrite or ResetStates (SetState(8) changes it unseen)
float g_clear_color[3] = {317.0f, 317.0f, 317.0f};          // 0x100221E8 the background colour last set
int g_fog_mode = 317;                  // 0x100221F4
float g_fog_seen[3] = {317.0f, 317.0f, 317.0f};             // 0x100221F8 SetFog compares the colour with it (never written)
float g_fog_end = 1.0f;                 // 0x10022204
float g_fog_density = 1.0f;             // 0x10022208
float g_fog_scale = 1.0f;               // 0x1002220C 1 / (end - start)
float g_alpha_ref = 1.0f;               // 0x10022210 0..1
int g_alpha_func = -1;                // 0x10022214 the game's compare code
int g_depth_func = -1;                // 0x10022218
int OpenDriver(DrvRec *drv);            // orig 0x10004150
int CloseDriver();                      // orig 0x10004270
int CreateDevice(DevRec *rec, int w, int h, int bpp);   // orig 0x10004370
int ReleaseSurfaces();                  // orig 0x10004AF0
int DDCheck(HRESULT hr);                // orig 0x10004C00
D3DTLVERTEX g_reserved2A958[128];   // 0x1002A958 4 KB nothing refers to (an unused vertex buffer?)
D3DTLVERTEX g_tris[384];           // 0x100278C8 screen-space triangles waiting to be drawn

// Draws the triangles held back (inline everywhere it is used)
inline void FlushBatch()
{
    if (g_batch_count) {
        g_dev2->DrawPrimitive(D3DPT_TRIANGLELIST, D3DVT_TLVERTEX, g_tris, g_batch_count * 3, 0x1C);
        g_batch_count = 0;
    }
}

// orig 0x100063F0 (vtable slot 0x4C): sets or clears a state flag and applies it: shading (1) and back-face culling (4)
// through the material (original bug, kept, also for flag 8: by the second SetMaterial, material is already the default
// one, so the current material is lost, and when it was the default one nothing is applied; a change of 1 or 4 takes
// effect with the next material set), the driver's own projection (2), z writes (8; original bug, kept: g_zwrite isn't
// told), 0x10 (set: the window hidden; cleared: shown, topmost and with the mouse captured; original bug, kept: nothing
// ever gives hwnd a value, so this works on whatever the memory held), wireframe (0x20). 1 for flags 1, 2 and 4, else
// the flag's new state. An unknown or combined flag changes nothing and gives those bits of `state` as they are (no
// constructor sets `state`; ResetStates sets the eight known flags). The batch is drawn first, so each case's own flush
// finds it empty (as in the original)
unsigned Device::SetState(unsigned flag, int on)
{
    FlushBatch();
    switch (flag) {
    case 1:
    case 4:
        FlushBatch();
        SetBit(flag, on);
        SetMaterial(0);
        SetMaterial(material);
        return 1;
    case 2:
        FlushBatch();
        SetBit(flag, on);
        SetProject(on);
        return 1;
    case 8:
        if (on) {
            if (!(state & flag)) {
                FlushBatch();
                state |= flag;
                if (g_dev2) g_dev2->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
            }
        } else if (state & flag) {
            FlushBatch();
            state &= ~flag;
            if (g_dev2) g_dev2->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 0);
        }
        SetMaterial(0);
        SetMaterial(material);
        return state & flag;
    case 16:
        if (on) {
            if (hwnd && g_window_shown) {
                ReleaseCapture();
                ShowWindow(hwnd, SW_HIDE);
            }
            state |= flag;
        } else {
            if (hwnd) {
                SetCapture(hwnd);
                SetCursor(0);
                ShowWindow(hwnd, SW_SHOW);
                SetForegroundWindow(hwnd);
                SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 0);
                g_window_shown = 1;
            }
            state &= ~flag;
        }
        break;
    case 32:
        if (on) {
            FlushBatch();
            g_wireframe = 1;
            state |= flag;
        } else {
            FlushBatch();
            g_wireframe = 0;
            state &= ~flag;
        }
        break;
    case 64:
    case 128:
        SetBit(flag, on);
        break;
    }
    return state & flag;
}

// orig 0x10006780 (vtable slot 0x08): opens the device fullscreen at w x h (640 x 480 if either is 0); not a device listed
// as windowed
int Device::Open(int w, int h)
{
    if (error || (caps & 8))
        return 0;
    g_cur_rec = rec;
    g_cur_drv = g_cur_rec->driver;
    if (!g_cur_drv)
        return 0;
    if (!g_dd && !OpenDriver(g_cur_drv)) {
        error = 2;
        return 0;
    }
    if (texmgr->device != this)
        texmgr->device = this;
    g_cur_rec->window = 0;
    if (w && h)
        return OpenSurfaces(w, h);
    return OpenSurfaces(640, 480);
}

// orig 0x10006820 (vtable slot 0x04): opens the device in window w, at its client size
void Device::OpenWindow(HWND w)
{
    RECT rc;
    g_cur_rec = rec;
    g_cur_drv = g_cur_rec->driver;
    g_cur_rec->window = w;
    GetClientRect(w, &rc);
    if (!g_dd && !OpenDriver(g_cur_drv)) {
        error = 2;
        return;
    }
    if (texmgr->device != this)
        texmgr->device = this;
    OpenSurfaces(rc.right - rc.left, rc.bottom - rc.top);
}

// orig 0x100068B0: (re)makes the frame buffer image and the device's surfaces at w x h, at the open record's mode depth
int Device::OpenSurfaces(int w, int h)
{
    if (error)
        return 0;
    if (!g_cur_rec)
        return 0;
    int bpp = g_cur_rec->modes.head->bpp;
    ReleaseSurfaces();
    if (image)
        delete image;
    image = new Image;
    if (!image)
        return 0;
    image->width = w;
    image->height = h;
    image->pitch = 0;
    image->pixel_count = w * h;
    image->format = bpp;
    image->bytes_pp = (unsigned)(bpp + 1) >> 3;
    image->pixels = 0;
    image->palette = 0;
    SetViewportRect(0, 0, w, h);
    int r = CreateDevice(g_cur_rec, w, h, bpp);
    closed = 0;
    ResetStates();
    return r;
}

// orig 0x100069B0: remakes the frame buffer image at w x h, the surfaces left alone (Frame, when a windowed device's
// window has another size)
int Device::ResetImage(int w, int h)
{
    if (error)
        return 0;
    if (!g_cur_rec)
        return 0;
    int bpp = g_cur_rec->modes.head->bpp;
    if (image)
        delete image;
    image = new Image;
    if (!image)
        return 0;
    image->width = w;
    image->height = h;
    image->pitch = 0;
    image->pixel_count = w * h;
    image->format = bpp;
    image->bytes_pp = (unsigned)(bpp + 1) >> 3;
    image->pixels = 0;
    image->palette = 0;
    SetViewportRect(0, 0, w, h);
    closed = 0;
    return 1;
}

// orig 0x10006AA0 (vtable slot 0x0C)
int Device::Close()
{
    closed = 1;
    ReleaseSurfaces();
    if (image)
        delete image;
    image = 0;
    CloseDriver();
    return 1;
}

// orig 0x10006AE0 (vtable slot 0x10): locks the back buffer (flags bit 0: the primary surface) and returns the frame
// buffer image with its pixels and the primary's pitch (not the locked surface's own, sd.lPitch; the game never calls
// this). When the primary is write-only, neither can be locked unless flags bit 1 is set. A lost surface is restored
// and the lock retried, as is a busy one. `while (1)`: VC6 rotates a `for (;;)` (the Lock call repeated at the bottom)
void *Device::Lock(int flags)
{
    if (error || !image)
        return 0;
    int i = 1;
    if (flags & 1)
        i = 0;
    if (!(flags & 2) && g_writeonly)
        return 0;
    locked = image;
    DDSURFACEDESC sd;
    sd.dwSize = sizeof sd;
    while (1) {
        HRESULT hr = g_surface[i]->Lock(0, &sd, 0, 0);
        if (hr == DD_OK)
            break;
        if (hr == DDERR_SURFACELOST) {
            if (DDCheck(g_surface[i]->Restore())) {
                Unlock();
                return 0;
            }
        } else if (hr != DDERR_WASSTILLDRAWING) {
            DDCheck(hr);
            Unlock();
            return 0;
        }
    }
    locked->pitch = g_pitch;
    locked->pixels = (unsigned char *)sd.lpSurface;
    return locked;
}

// orig 0x10006BC0 (vtable slot 0x14): unlocks both surfaces. The test of the surface array's address is always true.
// Original bug, kept: the image keeps the surface's memory as its pixels, which ~Image later deletes (the game never
// calls Lock)
int Device::Unlock()
{
    if (locked && image) {
        if (g_surface) {
            g_surface[0]->Unlock(0);
            g_surface[1]->Unlock(0);
            return 1;
        }
        locked = 0;
    }
    return 0;
}

// orig 0x10006C10 (vtable slot 0x18): the background colour (r, g, b), as the background material's diffuse colour.
// An unchanged colour is skipped. 1 = done (or no background material). One `return 1` at the end (separate early
// returns get their own epilogues); dwRampSize set right after dwSize (the order of the material's stores)
int Device::SetClearColor(const float *rgb)
{
    if (error || !g_cur_rec || !g_cur_mode || !image)
        return 0;
    if (g_backdrop_material) {
        if (rgb[0] != g_clear_color[0] || rgb[1] != g_clear_color[1] || rgb[2] != g_clear_color[2]) {
            g_clear_color[0] = rgb[0];
            g_clear_color[1] = rgb[1];
            g_clear_color[2] = rgb[2];
            D3DMATERIAL m;
            memset(&m, 0, sizeof m);
            m.dwSize = sizeof m;
            m.dwRampSize = 1;
            m.diffuse.r = rgb[0];
            m.diffuse.g = rgb[1];
            m.diffuse.b = rgb[2];
            m.ambient.r = 0;
            m.ambient.g = 0;
            m.ambient.b = 0;
            m.hTexture = 0;
            if (DDCheck(g_backdrop_material->SetMaterial(&m)))
                return 0;
            D3DMATERIALHANDLE h;
            if (DDCheck(g_backdrop_material->GetHandle(g_dev1, &h)))
                return 0;
            if (DDCheck(g_viewport->SetBackground(h)))
                return 0;
        }
    }
    return 1;
}

Fog g_haze_params;                              // 0x10027778 SetFog's last settings (initialiser orig 0x10006D70)

// orig 0x10006DB0 (vtable slot 0x50): fog. The settings are kept for Clear even when they cannot be applied (no device,
// or a mode other than 0-2: 0). Written as in the original: the table mode set twice (linear last for mode 1, exponential
// for mode 2), the start and end scaled and then stored raw (table fog), the colour compared with g_fog_seen (never
// written), rounded with fistp. The colour copied into an array first, the table mode an else-if chain with the vertex
// fog case first: the other shapes tried take other stack slots or registers
int Device::SetFog(const Fog *fog)
{
    g_haze_params.r = fog->r;
    g_haze_params.g = fog->g;
    g_haze_params.b = fog->b;
    g_haze_params.mode = fog->mode;
    g_haze_params.start = fog->start;
    g_haze_params.end = fog->end;
    g_haze_params.density = fog->density;
    if (!g_dev2 || error)
        return 0;
    int mode;
    switch (fog->mode) {
    case 0:
        mode = 0;
        break;
    case 1:
        mode = 1;
        break;
    case 2:
        mode = 2;
        break;
    default:
        return 0;
    }
    if (mode != g_fog_mode) {
        g_fog_mode = mode;
        if (mode) {
            g_fog_on = 1;
            g_dev2->SetRenderState(D3DRENDERSTATE_FOGENABLE, 1);
            if (g_cur_rec->vertex_fog)
                g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_NONE);
            else if (mode == 1) {
                g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_EXP);
                g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_LINEAR);
            } else {
                g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_LINEAR);
                g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_EXP);
            }
        } else {
            g_fog_on = 0;
            g_dev2->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
            g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_NONE);
        }
    }
    if (g_fog_on) {
        if (g_fog_seen[0] != fog->r || g_fog_seen[1] != fog->g || g_fog_seen[2] != fog->b) {
            float c[3];
            c[0] = fog->r;
            c[1] = fog->g;
            c[2] = fog->b;
            float t;
            int ir, ig, ib;
            t = c[0] * 255.0f;
            __asm fld t
            __asm fistp ir
            t = c[1] * 255.0f;
            __asm fld t
            __asm fistp ig
            t = c[2] * 255.0f;
            __asm fld t
            __asm fistp ib
            g_dev2->SetRenderState(D3DRENDERSTATE_FOGCOLOR, RGBA_SETALPHA(RGB_MAKE(ir, ig, ib), 0));
            DevRec *rec = g_cur_rec;
            if (!rec->vertex_fog) {
                g_fog_start = fog->start * 0.001f + 0.999f;
                g_fog_end = fog->end * 0.001f + 0.999f;
                g_fog_start = fog->start;
                g_fog_end = fog->end;
            } else {
                g_fog_start = fog->start * 0.03f + 0.97f;
                g_fog_end = fog->end * 0.03f + 0.97f;
                g_fog_start = fog->start * 0.001f + 0.999f;
                g_fog_end = fog->end * 0.001f + 0.999f;
            }
            g_fog_density = 0.002f;     // fixed: the Fog's own density is ignored (original)
            if (!rec->vertex_fog) {
                g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD *)&g_fog_start);
                g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD *)&g_fog_end);
                g_dev2->SetRenderState(D3DRENDERSTATE_FOGTABLEDENSITY, *(DWORD *)&g_fog_density);
            }
            if (g_fog_end != g_fog_start)
                g_fog_scale = 1.0f / (g_fog_end - g_fog_start);
            else
                g_fog_scale = 1.0f;
        }
    }
    return 1;
}

// orig 0x100070C0 (vtable slot 0x28): clears the viewport: bit 0 the colour, bit 1 the depth. Fog is turned off for the
// clear and set again from the kept settings
int Device::Clear(unsigned what)
{
    if (g_draw_off)
        return 1;
    if (!image || error || !g_cur_rec || !g_cur_mode)
        return 0;
    if (g_backdrop_material) {
        if (g_fog_on) {
            g_dev2->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
            g_fog_mode = 0;
        }
        D3DRECT r;
        r.x1 = viewport.v[0];
        r.y1 = viewport.v[1];
        r.x2 = viewport.v[0] + viewport.v[2];
        r.y2 = viewport.v[1] + viewport.v[3];
        DWORD flags = 0;
        if (what & 1)
            flags = D3DCLEAR_TARGET;
        if (what & 2)
            flags |= D3DCLEAR_ZBUFFER;
        if (DDCheck(g_viewport->Clear(1, &r, flags)))
            return 0;
        if (g_fog_on)
            SetFog(&g_haze_params);
    }
    return 1;
}

// ---- vdframe (orig 0x100071C0)
// An empty global's start-up stubs, the Device's ResetStates, Frame, SetViewport, Project, the camera matrix, the
// perspective and orthographic projections, the lights and SetClearDepth, with the matrix helpers they call out of
// line. The original has two kinds of matrix result, as the game's 3DGE: ones destroyed through the out-of-line empty
// destructor (0x10002000: Inverse3, Diagonal, operator*, CameraInObject) and ones never destroyed (Ortho's result; the
// matrix operator= fills before an expanded row copy); and it copies results three ways (operator= calls, Vec3::Copy
// plus moves, expanded row copies).
// An object nothing refers to, with empty inline constructor and destructor
struct Unknown100071C0 {
    Unknown100071C0() {}
    ~Unknown100071C0() {}
};
Unknown100071C0 g_unknown_10027794;     // initialiser orig 0x100071C0

// A 4x4 matrix, row-major (the translation in row 3). Plain: the camera, object and projection matrices are globals
// without start-up code in the original. Copy, operator= and SetRotation are plain functions defined in this part where
// the original has them (every call of operator= and SetRotation here is a call); where the original expands a row
// copy, the source uses Set, Copy's inline twin (VC6's inline budget kept the original's calls; these stand in for the
// inline demand the original's source had)
struct MathMatrix;
struct Matrix {
    float m[4][4];
    // Row i as a Vec3 (the engine's matrices are rows of a vector and a fourth element)
    Vec3 &Row(int i) { return *(Vec3 *)m[i]; }
    const Vec3 &Row(int i) const { return *(const Vec3 *)m[i]; }
    void Copy(const Matrix &a);                         // orig 0x10007BA0
    // Copy's twin, inline (expanded where the original copies a named matrix)
    void Set(const Matrix &a)
    {
        for (int i = 0; i < 4; i++) {
            m[i][0] = a.m[i][0];
            m[i][1] = a.m[i][1];
            m[i][2] = a.m[i][2];
            m[i][3] = a.m[i][3];
        }
    }
    Matrix &operator=(const Matrix &a);                 // orig 0x10007BE0
    MathMatrix operator*(const Matrix &b) const;        // orig 0x10007C50
    void SetInverse3(const Matrix &a);                  // orig 0x10015C00: a with its 3x3 part inverted
    void MulRotation(const Matrix &w);                  // orig 0x100086E0
    void SetRotation(const Matrix &a);                  // orig 0x10007F60
};
// A computed matrix: empty inline constructor and destructor (results the original never destroys)
struct MatrixV : Matrix {
    MatrixV() {}
    ~MatrixV() {}
    // diag(a, b, c, 1), row by row
    MatrixV(float a, float b, float c)
    {
        Row(0) = Vec3V(a, 0, 0);
        m[0][3] = 0;
        Row(1) = Vec3V(0, b, 0);
        m[1][3] = 0;
        Row(2) = Vec3V(0, 0, c);
        m[2][3] = 0;
        Row(3) = Vec3V(0, 0, 0);
        m[3][3] = 1.0f;
    }
    // Row by row, each row's vector as a Vec3 and then its fourth element (with the 16 elements one by one VC6 pops edi
    // and esi in operator*'s copy-out nine instructions early)
    MatrixV(const float a[4][4])
    {
        Row(0) = *(const Vec3 *)a[0]; m[0][3] = a[0][3];
        Row(1) = *(const Vec3 *)a[1]; m[1][3] = a[1][3];
        Row(2) = *(const Vec3 *)a[2]; m[2][3] = a[2][3];
        Row(3) = *(const Vec3 *)a[3]; m[3][3] = a[3][3];
    }
    // Through operator= (a call: operator= is a plain function)
    MatrixV(const MatrixV &a) { Matrix::operator=(a); }
};
// The matrix results the original destroys through the out-of-line empty destructor (as the game's 3DGE MathMatrix)
struct MathMatrix : MatrixV {
    MathMatrix() {}
    MathMatrix(float a, float b, float c) : MatrixV(a, b, c) {}
    MathMatrix(const float a[4][4]) : MatrixV(a) {}
    ~MathMatrix();                                      // out of line, empty (folded at 0x10002000)
};
// A matrix whose constructor the original calls (the empty one at 0x1000B390, a budget casualty there)
struct MathMatrixC : MathMatrix {
    MathMatrixC();
};
// Ortho's result, never destroyed: its copy calls Vec3::Copy for the first row and moves the rest (as the game's 3DGE
// matrix copy; the fourth row as a Vec3)
struct RowMatrix : MatrixV {
    RowMatrix() {}
    RowMatrix(const RowMatrix &a)
    {
        Row(0).Copy(a.Row(0));
        m[0][3] = a.m[0][3];
        m[1][0] = a.m[1][0]; m[1][1] = a.m[1][1]; m[1][2] = a.m[1][2]; m[1][3] = a.m[1][3];
        m[2][0] = a.m[2][0]; m[2][1] = a.m[2][1]; m[2][2] = a.m[2][2]; m[2][3] = a.m[2][3];
        Row(3) = a.Row(3);
        m[3][3] = a.m[3][3];
    }
};
RowMatrix Ortho(float left, float top, float right, float bottom, float znear, float zfar);     // orig 0x100083D0
MathMatrix Inverse3(const Matrix &m);       // orig 0x10015D30: m with its 3x3 part inverted
MathMatrix Diagonal(float a, float b, float c);     // orig 0x100081C0
// g_zwrite (0x100221E4): defined with the drawing state's other initialised globals (vdstate above)
float g_unused_floats[3];         // 0x10027800 written by ResetStates only (floats: as ints VC6 keeps 0 in a register)

// orig 0x10007200 (vtable slot 0x44): the default state: culling, projection, z writes, shading and flag 0x80 on; the
// window topmost (see SetState), no wireframe; a black background, depth 1; the default material; alpha function
// always, depth test less-or-equal; no lights, ambient 0.1
void Device::ResetStates()
{
    SetState(4, 1);
    SetState(2, 1);
    SetState(0x10, 0);
    SetState(8, 1);
    SetState(1, 1);
    SetState(0x20, 0);
    SetState(0x40, 0);
    SetState(0x80, 1);
    float black[3];
    black[0] = 0;
    black[1] = 0;
    black[2] = 0;
    SetClearColor(black);
    SetClearDepth(1.0f);
    SetMaterial(0);
    SetAlphaFunc(7, 1.0f);
    SetDepthFunc(2);
    g_unused_floats[0] = 0;
    g_unused_floats[1] = 0;
    g_unused_floats[2] = 0;
    if (g_zwrite != 1) {
        if (g_dev2) {
            FlushBatch();
            g_dev2->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
        }
        g_zwrite = 1;
    }
    ClearLights();
    ambient.x = 0.1f;
    ambient.y = 0.1f;
    ambient.z = 0.1f;
}

// A point on the screen (the viewport's corners; plain: they are globals without start-up code). The hand-written
// operator= keeps x and y on the FPU
struct Point2 {
    float x, y;
    void operator=(const Point2 &v) { x = v.x; y = v.y; }
};
struct Point2C : Point2 {
    Point2C(float ax, float ay) { x = ax; y = ay; }
};
float g_view_centre_xy[2];            // 0x10027798
float g_viewport_half[2];             // 0x1002BED0
Point2 g_window_upper;                 // 0x100278C0 the viewport's right and bottom edges
Point2 g_window_min;                 // 0x1002A8D0 its left and top edges
struct Rect4 { int x, y, w, h; };

// The frame's vertices and held-back polygons start again
inline void Rewind()
{
    g_vtx_pool_obj.mark = g_vtx_pool_obj.next = g_vtx_pool_obj.newest;
    g_vtx_pool_obj.left = g_vtx_pool_obj.block_size;
    g_vtx_pool_obj.used = 0;
    g_trans_store.Clear();
}

// orig 0x10007340 (vtable slot 0x48): 0 begins a scene (a windowed device first follows its window's size), 1 draws what
// is held back, 2 also ends the scene and shows it. Lost surfaces are restored.
// Original bug, kept: after a Flip or Blt a Restore that fails isn't noticed, so while the surfaces can't be restored this
// doesn't return; in a window the back buffer isn't restored at all, so if that is lost it never does
int Device::Frame(int phase)
{
    if (error)
        return 0;
    if (phase == 0 && g_cur_rec->window) {
        RECT rc;
        GetClientRect(g_cur_rec->window, &rc);
        int w = rc.right - rc.left;
        if (g_wnd_mode_info.width != w || g_wnd_mode_info.height != rc.bottom - rc.top) {
            g_wnd_mode_info.width = w;
            g_wnd_mode_info.height = rc.bottom - rc.top;
            MoveWindow(g_coop_hwnd, 0, 0, w, rc.bottom - rc.top, FALSE);
            if (ResetImage(rc.right - rc.left, rc.bottom - rc.top)) {
                // the colour again, past SetClearColor's cache
                Vec3V c(g_clear_color[0], g_clear_color[1], g_clear_color[2]);
                g_clear_color[0] = 317.0f;
                SetClearColor(&c.x);
            } else {
                error = 1;
                return 0;
            }
        }
    }
    switch (phase) {
    case 0:
        ClearStats();
        Rewind();
        // again, in another order (the counters' names are unknown)
        stats[1] = 0;
        stats[0] = 0;
        stats[3] = 0;
        stats[2] = 0;
        stats[4] = 0;
        stats[5] = 0;
        stats[6] = 0;
        g_batch_count = 0;
        if (g_surface[0]->IsLost())
            g_surface[0]->Restore();
        if (g_zbuf->IsLost())
            g_zbuf->Restore();
        if (g_surface[1]->IsLost())
            g_surface[0]->Restore();     // right in full screen: the back buffer belongs to the primary's flip chain and is restored with it (it can't be on its own); original bug, kept, in a window, where it is a surface of its own
        if (DDCheck(g_dev2->BeginScene()))
            return 0;
        SetMaterial(0);
        ResetStates();
        return 1;
    case 1:
        g_trans_store.Draw(this);
        FlushBatch();
        Rewind();
        FlushBatch();
        SetMaterial(0);
        return 1;
    case 2:
        g_trans_store.Draw(this);
        FlushBatch();
        Rewind();
        FlushBatch();
        if (DDCheck(g_dev2->EndScene()))
            return 0;
        if (g_cur_rec->window) {
            RECT src;
            GetClientRect(g_coop_hwnd, &src);
            POINT at;
            at.x = at.y = 0;
            ClientToScreen(g_coop_hwnd, &at);
            RECT dst = src;
            dst.left += at.x;
            dst.right += at.x;
            dst.top += at.y;
            dst.bottom += at.y;
            while (1) {
                HRESULT hr = g_surface[0]->Blt(&dst, g_surface[1], &src, DDBLT_WAIT, 0);
                if (hr == DD_OK)
                    return 1;
                if (hr != DDERR_SURFACELOST)
                    return 0;
                g_surface[0]->Restore();
                g_zbuf->Restore();
            }
        }
        while (1) {
            HRESULT hr = g_surface[0]->Flip(0, DDFLIP_WAIT);
            if (hr == DD_OK)
                break;
            if (hr != DDERR_SURFACELOST)
                return 0;
            g_surface[0]->Restore();
            g_zbuf->Restore();
        }
        SetCursor(0);
        return 1;
    }
    return 1;
}

// orig 0x100077A0 (vtable slot 0x58): the viewport (x, y, w, h) and the screen mapping. The planes that polygons on the
// screen are cut at (g_edge_planes) keep the old viewport until the next SetPerspective or SetOrtho (an original bug,
// kept). 1
int Device::SetViewport(const int *xywh)
{
    *(Rect4 *)viewport.v = *(const Rect4 *)xywh;
    g_view_centre_xy[0] = ((float)xywh[0] * 2 + xywh[2]) * 0.5f;
    g_view_centre_xy[1] = ((float)xywh[1] * 2 + xywh[3]) * 0.5f;
    g_viewport_half[0] = (xywh[2] - 0.5f) * 0.5f;
    g_viewport_half[1] = (xywh[3] - 0.5f) * -0.5f;
    g_window_min = Point2C((float)xywh[0], (float)xywh[1]);
    g_window_upper = Point2C((float)(xywh[0] + xywh[2]), (float)(xywh[1] + xywh[3]));
    return 1;
}

Matrix g_object_to_screen;                     // 0x10027858 object -> clip space (object -> view times the projection), not yet divided by w
float g_magnify;                    // 0x1002789C Project's depth scale

// orig 0x10007870 (vtable slot 0x70): a point in the object's space to screen x, y and the view depth. The products as
// inv * (p * scale). VC6 orders the terms of the sums itself (0, 1, 2, 3 gives the same code, but the full reverse
// doesn't)
void Device::Project(float *out, const float *in)
{
    float p[4];
    p[0] = g_object_to_screen.m[1][0] * in[1] + g_object_to_screen.m[0][0] * in[0] + g_object_to_screen.m[2][0] * in[2] + g_object_to_screen.m[3][0];
    p[1] = g_object_to_screen.m[1][1] * in[1] + g_object_to_screen.m[0][1] * in[0] + g_object_to_screen.m[2][1] * in[2] + g_object_to_screen.m[3][1];
    p[3] = g_object_to_screen.m[1][3] * in[1] + g_object_to_screen.m[0][3] * in[0] + g_object_to_screen.m[2][3] * in[2] + g_object_to_screen.m[3][3];
    float inv = 1.0f / p[3];
    p[0] = inv * (p[0] * g_viewport_half[0]) + g_view_centre_xy[0];
    p[1] = inv * (p[1] * g_viewport_half[1]) + g_view_centre_xy[1];
    p[2] = g_magnify * p[3];
    *(Vec3 *)out = *(Vec3 *)p;
}

Matrix g_world_mat;                 // 0x10027810 the object's matrix (object -> world)
Matrix g_camera_world_frame;                 // 0x1002BE90 the camera in the world
Matrix g_object_view_tm;                   // 0x1002BA90 object -> view
Matrix g_projection_xform;                    // 0x100277C0
Matrix g_viewer_to_object;              // 0x10027570 the camera in the object's space
MathMatrix CameraInObject(const Matrix &cam, const Matrix &obj);   // orig 0x10007D30
void UpdateMatrices();

// The product written out (UpdateMatrices, SetPerspective and SetOrtho), on the type of its local: UpdateMatrices calls
// the local's constructor and destroys it (MathMatrixC), SetOrtho only destroys it (MathMatrix), SetPerspective does
// neither (MatrixV). The result isn't destroyed
template <class Q> struct Product {
    static MatrixV Of(const Matrix &a, const Matrix &b)
    {
        Q q;
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++) {
                float s = 0;
                for (int k = 0; k < 4; k++)
                    s += a.m[i][k] * b.m[k][j];
                q.m[i][j] = s;
            }
        return q;
    }
};
inline MatrixV Times(const Matrix &a, const Matrix &b) { return Product<MathMatrixC>::Of(a, b); }

// orig 0x10007950 (vtable slot 0x64)
void Device::SetCameraMatrix(const Matrix *m)
{
    g_camera_world_frame.Set(*m);
    UpdateMatrices();
}

// orig 0x100079A0: after a new object or camera matrix: object -> view (the object's matrix with the camera's position
// taken off, times the inverse of the camera's rotation), its product with the projection, the camera in the object's
// space. The product with the inverse a named local in a block (copied from its slot, destroyed after the copy); the
// projection product through Times into a plain matrix (filled by operator=, never destroyed)
void UpdateMatrices()
{
    g_object_view_tm.Set(g_world_mat);
    *(Vec3 *)g_object_view_tm.m[3] = *(Vec3 *)g_object_view_tm.m[3] - *(Vec3 *)g_camera_world_frame.m[3];
    MathMatrix r;
    r.SetInverse3(g_camera_world_frame);
    ((Vec3 *)r.m[3])->Zero();
    {
        MathMatrix p = g_object_view_tm * r;
        g_object_view_tm.Copy(p);
    }
    g_object_to_screen.Set(Times(g_object_view_tm, g_projection_xform));
    g_viewer_to_object.Copy(CameraInObject(g_camera_world_frame, g_world_mat));
}

// orig 0x10007B70 (before Matrix::Copy, as the original's order)
Vec3V Vec3::operator-(const Vec3 &b) const { return Vec3V(x - b.x, y - b.y, z - b.z); }

// orig 0x10007BA0: row by row
void Matrix::Copy(const Matrix &a)
{
    for (int i = 0; i < 4; i++) {
        m[i][0] = a.m[i][0];
        m[i][1] = a.m[i][1];
        m[i][2] = a.m[i][2];
        m[i][3] = a.m[i][3];
    }
}

// orig 0x10007BE0: element by element
Matrix &Matrix::operator=(const Matrix &a)
{
    m[0][0] = a.m[0][0]; m[0][1] = a.m[0][1]; m[0][2] = a.m[0][2]; m[0][3] = a.m[0][3];
    m[1][0] = a.m[1][0]; m[1][1] = a.m[1][1]; m[1][2] = a.m[1][2]; m[1][3] = a.m[1][3];
    m[2][0] = a.m[2][0]; m[2][1] = a.m[2][1]; m[2][2] = a.m[2][2]; m[2][3] = a.m[2][3];
    m[3][0] = a.m[3][0]; m[3][1] = a.m[3][1]; m[3][2] = a.m[3][2]; m[3][3] = a.m[3][3];
    return *this;
}

// orig 0x10007C50: self * b
MathMatrix Matrix::operator*(const Matrix &b) const
{
    float t[4][4];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            float s = 0;
            for (int k = 0; k < 4; k++) {
                s += b.m[k][j] * m[i][k];
            }
            t[i][j] = s;
        }
    return MathMatrix(t);
}

// orig 0x10007D30: the camera in the object's space: rotation inverse(object) * camera (the wrong order for row
// vectors, as in InObject, but only the position is ever read), position (camera - object) * inverse(object). The 3x3
// product written out through a reference to the inverse (term orders). N[0][1]'s last two products read the inverse by
// its own name (see there), rows 1 and 2 of column 1 grouped
MathMatrix CameraInObject(const Matrix &cam, const Matrix &obj)
{
    Vec3V v(cam.m[3][0] - obj.m[3][0], cam.m[3][1] - obj.m[3][1], cam.m[3][2] - obj.m[3][2]);
    MathMatrix inv = Inverse3(obj);
    ((Vec3 *)inv.m[3])->Zero();
    v = Vec3V(inv.m[0][0] * v.x + inv.m[1][0] * v.y + inv.m[2][0] * v.z,
             inv.m[0][1] * v.x + inv.m[1][1] * v.y + inv.m[2][1] * v.z,
             v.x * inv.m[0][2] + v.y * inv.m[1][2] + v.z * inv.m[2][2]);
    {
        MathMatrixC n;
        const Matrix &a = inv;
        n.m[0][0] = a.m[0][0] * cam.m[0][0] + a.m[0][1] * cam.m[1][0] + a.m[0][2] * cam.m[2][0];
        // VC6 sorts a sum's products by the ids of their loads: inv by name for the last two gives the original's order
        // here (the first product first) with no group marker (a marker there takes one of the 81 entries of the
        // scheduler's first window, and its last fmul then moves to the next). The new ids also reorder column 1 in
        // rows 1 and 2, where the original adds the last two products first: grouped there
        n.m[0][1] = a.m[0][0] * cam.m[0][1] + inv.m[0][1] * cam.m[1][1] + inv.m[0][2] * cam.m[2][1];
        n.m[0][2] = a.m[0][0] * cam.m[0][2] + a.m[0][1] * cam.m[1][2] + a.m[0][2] * cam.m[2][2];
        n.m[1][0] = a.m[1][0] * cam.m[0][0] + a.m[1][1] * cam.m[1][0] + a.m[1][2] * cam.m[2][0];
        n.m[1][1] = a.m[1][0] * cam.m[0][1] + (a.m[1][1] * cam.m[1][1] + a.m[1][2] * cam.m[2][1]);
        n.m[1][2] = a.m[1][0] * cam.m[0][2] + a.m[1][1] * cam.m[1][2] + a.m[1][2] * cam.m[2][2];
        n.m[2][0] = a.m[2][0] * cam.m[0][0] + a.m[2][1] * cam.m[1][0] + a.m[2][2] * cam.m[2][0];
        n.m[2][1] = a.m[2][0] * cam.m[0][1] + (a.m[2][1] * cam.m[1][1] + a.m[2][2] * cam.m[2][1]);
        n.m[2][2] = a.m[2][0] * cam.m[0][2] + a.m[2][1] * cam.m[1][2] + a.m[2][2] * cam.m[2][2];
        inv.SetRotation(n);
    }
    ((Vec3 *)inv.m[3])->Copy(v);
    return inv;
}

// orig 0x10007F60: the 3x3 rotation part
void Matrix::SetRotation(const Matrix &a)
{
    m[0][0] = a.m[0][0]; m[0][1] = a.m[0][1]; m[0][2] = a.m[0][2];
    m[1][0] = a.m[1][0]; m[1][1] = a.m[1][1]; m[1][2] = a.m[1][2];
    m[2][0] = a.m[2][0]; m[2][1] = a.m[2][1]; m[2][2] = a.m[2][2];
}

float g_clip_near_z_plane;               // 0x1002BB40
float g_clip_max_z;                // 0x1002A914
int g_perspective_proj;               // 0x1002BE74 1 after SetPerspective, 0 after SetOrtho
float g_depth_coef_f;                  // 0x1002B980

// orig 0x10007FA0 (vtable slot 0x68): the projection for a zoom (1 / the tangent of half the view angle), the
// viewport's aspect times aspect, and the depth range; the clip planes, then the fog again. The depth is 0 at z = zoom,
// not at znear, which only clips (nearer points get depths below 0). The viewport through a pointer (VC6 keeps it in
// ebp, this in a slot); 1 / zoom written twice (VC6 keeps a second copy for g_depth_coef_f); the last three stores in
// this order
void Device::SetPerspective(float zoom, float aspect, float znear, float zfar)
{
    float q = 1.0f - zoom / zfar;
    float r = 1.0f / zoom;
    g_projection_xform.Copy(Diagonal(1.0f, 1.0f, 1.0f));
    const int *vp = viewport.v;
    g_projection_xform.m[0][0] = 1.0f / ((float)vp[2] / vp[3] * aspect);
    g_projection_xform.m[2][3] = r;
    g_projection_xform.m[3][3] = 0;
    g_projection_xform.m[2][2] = 1.0f / (q * zoom);
    g_projection_xform.m[3][2] = -1.0f / q;
    g_object_to_screen.Set(Product<MatrixV>::Of(g_object_view_tm, g_projection_xform));
    g_clip_max_z = r * zfar;
    g_clip_near_z_plane = r * znear;
    SetFrustumPlanes(&g_frustum_plane_set, g_clip_near_z_plane, g_clip_max_z);
    SetViewportPlanes(&g_edge_planes, vp);
    if (!(g_clip_max_z > 0.0))
        g_clip_max_z = 1e-6f;
    if (g_clip_near_z_plane > g_clip_max_z) {
        float t = g_clip_max_z;
        g_clip_max_z = g_clip_near_z_plane;
        g_clip_near_z_plane = t;
    }
    g_perspective_proj = 1;
    g_magnify = zoom;
    g_depth_coef_f = 1.0f / zoom;
    SetFog(&g_haze_params);
}

// orig 0x100081C0: diag(a, b, c, 1)
MathMatrix Diagonal(float a, float b, float c) { return MathMatrix(a, b, c); }

// orig 0x10008210 (vtable slot 0x6C): an orthographic projection (Ortho); the clip planes, then the fog again. Original
// bug, kept: the drawing code compares near and far with a vertex's w, which this projection makes 1 for all of them,
// so the depth range clips everything or nothing. The game never uses it. Near before far (VC6 stores them in the other
// order); the swap's temporary is far (kept on the x87 stack)
void Device::SetOrtho(float l, float t, float r, float b, float znear, float zfar)
{
    g_projection_xform.Set(Ortho(l, t, r, b, znear, zfar));
    g_object_to_screen.Set(Product<MathMatrix>::Of(g_object_view_tm, g_projection_xform));
    SetFrustumPlanes(&g_frustum_plane_set, znear, zfar);
    SetViewportPlanes(&g_edge_planes, viewport.v);
    g_clip_near_z_plane = znear;
    g_clip_max_z = zfar;
    if (!(g_clip_max_z > 0.0))
        g_clip_max_z = 1e-6f;
    if (g_clip_near_z_plane > g_clip_max_z) {
        float t = g_clip_max_z;
        g_clip_max_z = g_clip_near_z_plane;
        g_clip_near_z_plane = t;
    }
    SetFog(&g_haze_params);
}

// orig 0x100083D0: x from left..right and y from bottom..top to -1..1, z = -(2 z + near + far) / (far - near). The
// differences written out where they are used (VC6 keeps the first two on the x87 stack, the third in a slot) and the
// flag set last. The translation's terms negated before the division, -(l + r) / (r - l), without parentheses around
// the quotient: each parenthesised x87 group leaves VC6 a grouping marker in the instruction list (no code), and its
// scheduler reorders within regions of at most 0x51 entries; three markers fewer put the region edge where the
// original's is (row 2's stores before row 3's copy-out). The scale and translation as plain Vec3 locals filled member
// by member and the matrix element by element here: VC6's scheduler gives a field's store-to-reload edge latency 1 only
// when the struct is never used as a whole (a constructor's this or a reference argument makes c2 flag every field, and
// such reads get latency 0), and with latency 1 the two x87 pops go before the copies' stores, as in the original
RowMatrix Ortho(float left, float top, float right, float bottom, float znear, float zfar)
{
    Vec3 s, t;
    s.x = 2.0f / (right - left); s.y = 2.0f / (top - bottom); s.z = -2.0f / (zfar - znear);
    t.x = -(left + right) / (right - left); t.y = -(top + bottom) / (top - bottom); t.z = -(znear + zfar) / (zfar - znear);
    RowMatrix o;
    o.m[0][0] = s.x; o.m[0][1] = 0; o.m[0][2] = 0; o.m[0][3] = 0;
    o.m[1][0] = 0; o.m[1][1] = s.y; o.m[1][2] = 0; o.m[1][3] = 0;
    o.m[2][0] = 0; o.m[2][1] = 0; o.m[2][2] = s.z; o.m[2][3] = 0;
    o.m[3][0] = t.x; o.m[3][1] = t.y; o.m[3][2] = t.z;
    o.m[3][3] = 1.0f;
    g_perspective_proj = 0;
    return o;
}

// orig 0x10008550 (vtable slot 0x74)
void Device::ClearLights() { lights = 0; }

#include "vdlight.h"
// The light in the object's space: rotation inverse(object) * world, position (light - object) * inverse(object).
// Original bug, kept: for row vectors the rotation's factors stand in the wrong order, so directional lights shine from
// a wrong direction on turned objects (besides their reversed sign, see Light::Apply). The x terms through v, the y and
// z terms through a reference to it (VC6's operand orders)
inline MatrixV InObject(const Matrix &world)
{
    Vec3V v;
    v.Set(world.m[3][0] - g_world_mat.m[3][0], world.m[3][1] - g_world_mat.m[3][1], world.m[3][2] - g_world_mat.m[3][2]);
    MathMatrix inv = Inverse3(g_world_mat);
    ((Vec3 *)inv.m[3])->Zero();
    Vec3V w;
    const Vec3 &p = v;
    w.Set(v.x * inv.m[0][0] + inv.m[1][0] * p.y + inv.m[2][0] * p.z,
          v.x * inv.m[0][1] + inv.m[1][1] * p.y + inv.m[2][1] * p.z,
          v.x * inv.m[0][2] + inv.m[1][2] * p.y + inv.m[2][2] * p.z);
    v.Copy(w);
    inv.MulRotation(world);
    ((Vec3 *)inv.m[3])->Copy(v);
    return inv;
}

// orig 0x10008560 (vtable slot 0x78): puts a light at the front of the list with its view in the object's space
void Device::AddLight(void *l)
{
    Light *light = (Light *)l;
    if (!light)
        return;
    light->next = lights;
    lights = light;
    light->view.Set(InObject(light->world));
}

// orig 0x100086E0: this = this * w on the 3x3 part, through a local (as the game's 3DGE Matrix::Mul3; a float array: a
// Matrix local would call the out-of-line destructor)
void Matrix::MulRotation(const Matrix &w)
{
    float t[4][4];
    t[0][0] = m[0][0] * w.m[0][0] + m[0][1] * w.m[1][0] + m[0][2] * w.m[2][0];
    t[0][1] = m[0][0] * w.m[0][1] + m[0][1] * w.m[1][1] + m[0][2] * w.m[2][1];
    t[0][2] = m[0][0] * w.m[0][2] + m[0][1] * w.m[1][2] + m[0][2] * w.m[2][2];
    t[1][0] = m[1][0] * w.m[0][0] + m[1][1] * w.m[1][0] + m[1][2] * w.m[2][0];
    t[1][1] = m[1][0] * w.m[0][1] + m[1][1] * w.m[1][1] + m[1][2] * w.m[2][1];
    t[1][2] = m[1][0] * w.m[0][2] + m[1][1] * w.m[1][2] + m[1][2] * w.m[2][2];
    t[2][0] = m[2][0] * w.m[0][0] + m[2][1] * w.m[1][0] + m[2][2] * w.m[2][0];
    t[2][1] = m[2][0] * w.m[0][1] + m[2][1] * w.m[1][1] + m[2][2] * w.m[2][1];
    t[2][2] = m[2][0] * w.m[0][2] + m[2][1] * w.m[1][2] + m[2][2] * w.m[2][2];
    m[0][0] = t[0][0]; m[0][1] = t[0][1]; m[0][2] = t[0][2];
    m[1][0] = t[1][0]; m[1][1] = t[1][1]; m[1][2] = t[1][2];
    m[2][0] = t[2][0]; m[2][1] = t[2][1]; m[2][2] = t[2][2];
}

// orig 0x10008810 (vtable slot 0x1C): not implemented (nor are the slots +0xAC, +0xB0 and +0xB4, which hold this
// address too: StubAC, StubB0 and StubB4 have no body here, objalias.py points them at this one)
int Device::SetClearDepth(float z) { return 0; }

// ---- vddraw (orig 0x10008820)
// An object nothing refers to, with empty inline constructor and destructor
struct Unknown10008820 {
    Unknown10008820() {}
    ~Unknown10008820() {}
};
Unknown10008820 g_dummy_277BC;     // initialiser orig 0x10008820

// FillRect's colour times 255 (inline; name unknown)
inline Vec3V Scaled(const Vec3 &v, float s) { return Vec3V(v.x * s, v.y * s, v.z * s); }
// The 3DGE's material (vdmaterial.cpp)
struct Material {
    int shade;              // +0x00
    int alpha_mode;         // +0x04
    int src_blend;          // +0x08
    int dst_blend;          // +0x0C
    String name;            // +0x10
    Texture *texture;       // +0x14
    Texture *texture2;      // +0x18
    int tex2_mode;          // +0x1C
    Vec3 diffuse;           // +0x20
    float alpha;            // +0x2C
    Vec3 emissive;          // +0x30
    int flags;              // +0x3C bit 0: blended (held back), bit 1: two-sided
    Material();                                             // orig 0x10015FF0 (vdmaterial.cpp)
    ~Material();                                            // orig 0x10016050
};

#include "meshvertex.h"
#include "meshface.h"
#include "extent.h"
#include "mesh.h"
// Globals of the drawing code (g_src_blend and g_dst_blend are with the drawing state's initialised globals above)
int g_homogeneous_on;              // 0x100274FC state bit 2 (SetState): vertices stay homogeneous and this driver divides by w itself
int g_tex_mode;                  // 0x10027620 3: both textures
Texture *g_material_tex;                  // 0x1002B964
Texture *g_material_second_tex;                 // 0x1002B968
int g_texture2_mode;                 // 0x1002A8C8

int g_drop_back_faces_on;            // 0x1002B99C state bit 4 (SetState) and the material not two-sided
int g_effective_shading;             // 0x10027850 the material's shade, 0 (white) without state bit 1 (SetState): 1 flat, 2 smooth
Vec3 g_this_face_colour;                      // 0x1002B990 a flat-shaded face's lit colour (plain: no start-up code)
unsigned g_cull_either_mask;              // 0x100277B8 the outcodes of any vertex of the polygon
unsigned g_clip_both;             // 0x1002A910 ... and of every vertex
// File-static: VC6 keeps a static global the file never takes the address of like a local memory variable (its value in
// a register of its own, copied to a callee-saved one across a call that could change it); an extern one's value is
// propagated. DrawTriFan matched with g_work_v static (the pivot copy reads g_work_v in eax for x, y, z, then mov
// esi,eax before the colour's operator=); DrawMesh reached the original's size with g_current_chain static.
static Vertex *g_current_chain;          // 0x1002B958 the polygon being drawn (a pool chain)
static Vertex *g_work_v;            // 0x1002B960 the vertex being filled
int g_alpha_type;                // 0x1002B95C the material's alpha_mode (DrawMesh, DrawSprite, DrawPolygon's held-back colours). Original bug, kept: with 0, DrawMesh leaves
                                 // a vertex's alpha as the pool had it; it shows only where a blended material has no
                                 // texture, or one without alpha (else MODULATE takes the texture's)
int g_defer_alpha;                 // 0x1002B984 blended with state bit 8 (SetState): held back until Frame(1) or Frame(2)

void ProjectVertex(Vertex *v);
void DrawLine(const Vertex *a, const Vertex *b);
void DrawFan(Vertex *first);

// orig 0x10008860: a projected triangle into the batch (drawn 0x80 at a time); 1 while drawing is off, nothing
// wireframe. The batch pointers are indexed apart (one base pointer gives other code); the colour is packed from
// unclamped _ftol results; with vertex fog the specular alpha is the fog factor
int AddTriangle(const Vertex *a, const Vertex *b, const Vertex *c)
{
    static D3DTLVERTEX *to[3];
    static const Vertex *tri_in[3];
    if (g_draw_off) return 1;
    if (g_wireframe) return 0;
    to[0] = &g_tris[g_batch_count * 3];
    to[1] = &g_tris[g_batch_count * 3 + 1];
    to[2] = &g_tris[g_batch_count * 3 + 2];
    tri_in[0] = a;
    tri_in[1] = b;
    tri_in[2] = c;
    for (int i = 0; i < 3; i++) {
        to[i]->sx = tri_in[i]->x;
        to[i]->sy = tri_in[i]->y;
        to[i]->sz = tri_in[i]->z;
        if (to[i]->sz < 1e-4f) to[i]->sz = 1e-4f;
        if (to[i]->sz > 1.0f) to[i]->sz = 1.0f;
        to[i]->rhw = tri_in[i]->w;
        to[i]->color = (((long)tri_in[i]->a << 8 | (long)tri_in[i]->color.x) << 8 | (long)tri_in[i]->color.y) << 8 | (long)tri_in[i]->color.z;
        to[i]->specular = 0;
        to[i]->tu = tri_in[i]->uv[0].u;
        to[i]->tv = tri_in[i]->uv[0].v;
        if (g_fog_on && g_cur_rec->vertex_fog) {
            if (to[i]->sz < g_fog_start) {
                to[i]->specular |= 0xFF000000;
            } else if (to[i]->sz < g_fog_end) {
                float f = (1.0 - (to[i]->sz - g_fog_start) * g_fog_scale) * 255.0;
                if (f > 255.0f) f = 255.0f;
                else if (f < 0.0f) f = 0.0f;
                to[i]->specular |= (long)f << 24;
            }
        }
    }
    if (++g_batch_count >= 0x80) FlushBatch();
    return 0;
}

// orig 0x10008AB0: the game's blend factor code as D3DBLEND (0 for an unknown one)
int BlendFactor(int code)
{
    switch (code) {
    case 0: return D3DBLEND_ZERO;
    case 1: return D3DBLEND_ONE;
    case 2: return D3DBLEND_SRCCOLOR;
    case 3: return D3DBLEND_INVSRCCOLOR;
    case 4: return D3DBLEND_SRCALPHA;
    case 5: return D3DBLEND_INVSRCALPHA;
    case 6: return D3DBLEND_DESTCOLOR;
    case 7: return D3DBLEND_INVDESTCOLOR;
    case 8: return D3DBLEND_DESTALPHA;
    case 9: return D3DBLEND_INVDESTALPHA;
    }
    return 0;
}

// orig 0x10008B30: the blend factors, replaced by ones the device can do, then blending on unless they are ONE and ZERO
// (stippled alpha or colour key without alpha blending). The render states are set only when they change. Original bug,
// kept: the factors (numbers from 1 to 13) are tested against the capability words as if they were bit masks, so the
// test means nothing
void SetBlend(int src, int dst)
{
    int s = BlendFactor(src);
    int d = BlendFactor(dst);
    if (!(s & g_cur_rec->src_blend_caps) || !(d & g_cur_rec->dst_blend_caps)) {
        if (g_cur_rec->src_blend_caps & D3DBLEND_BOTHSRCALPHA) {
            s = D3DBLEND_BOTHSRCALPHA;
        } else if ((g_cur_rec->src_blend_caps & D3DBLEND_SRCALPHA) && (g_cur_rec->dst_blend_caps & D3DBLEND_INVSRCALPHA)) {
            s = D3DBLEND_SRCALPHA;
            d = D3DBLEND_INVSRCALPHA;
        } else {
            s = (g_cur_rec->src_blend_caps & D3DBLEND_SRCALPHA) ? D3DBLEND_SRCALPHA : D3DBLEND_ONE;
            if (g_cur_rec->dst_blend_caps & D3DBLEND_ONE) d = D3DBLEND_ONE;
            else d = (g_cur_rec->dst_blend_caps & D3DBLEND_INVSRCALPHA) ? D3DBLEND_INVSRCALPHA : D3DBLEND_ZERO;
        }
    }
    if (s != g_src_blend) {
        FlushBatch();
        g_dev2->SetRenderState(D3DRENDERSTATE_SRCBLEND, s);
    }
    if (d != g_dst_blend) {
        FlushBatch();
        g_dev2->SetRenderState(D3DRENDERSTATE_DESTBLEND, d);
    }
    int on = 0;
    g_src_blend = s;
    g_dst_blend = d;
    if (s != D3DBLEND_ONE || d != D3DBLEND_ZERO) on = 1;
    if (on != g_blending) {
        FlushBatch();
        if (on) {
            if (g_cur_rec->no_blend) {
                if (g_cur_rec->no_stipple) g_dev2->SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, 1);
                else g_dev2->SetRenderState(D3DRENDERSTATE_STIPPLEDALPHA, 1);
            } else {
                g_dev2->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
            }
        } else {
            if (g_cur_rec->no_blend) {
                if (g_cur_rec->no_stipple) g_dev2->SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, 0);
                else g_dev2->SetRenderState(D3DRENDERSTATE_STIPPLEDALPHA, 0);
            } else {
                g_dev2->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
            }
        }
        g_blending = on;
    }
}

// The pool's new vertices (GrowS) and DrawTriStrip's two kept ones: a vertex with an empty constructor out of line (orig
// 0x1000B390, folded with the other empty constructors)
struct SegVertex : Vertex {
    SegVertex();
};
// DrawLineStrip's static segment ends: the same with the empty constructor inline. VC6 expands it and calls Vertex's
// implicit constructor, whose copy it emits with DrawLineStrip's needs, before the statics' destructor stubs (_$E87,
// _$E86): the place of the original's one empty constructor, 0x1000B390. The pool's growth and DrawTriStrip keep
// SegVertex (inline, both change). The name keeps the static's .bss bucket (720)
struct StaticEndVertex : Vertex {
    StaticEndVertex() {}
};
// Defined here, before FillRect: its new T[n] takes a number of the file's $E/$S counter, which gives
// the local statics' guards from FillRect on the original's buckets (tools/matching/bssnames.py).
// Grow's inline twin (DrawSprite's allocation expands it; the other parts call Grow); the new vertices constructed by
// calls of SegVertex's constructor (the original calls 0x1000B390 for each)
inline void VertexPool::GrowS()
{
    block_size <<= 1;
    newest = new SegVertex[block_size];
    AddBlockS();
}

// orig 0x10008D60: the screen rectangle in the material's colour, as two triangles of four static corners. The rectangle
// is two Point2s (an array or plain floats reuse the parameters' slots); the four depths set in one chain (stored last
// first)
void Device::FillRect(int x, int y, int w, int h)
{
    if (!image || error) {
        return;
    }
    Point2 pos, size;
    pos.x = x;
    pos.y = y;
    size.x = w;
    size.y = h;
    static ::Vertex pts[4];
    float z = g_clip_near_z_plane / g_clip_max_z;
    pts[0].x = pos.x; pts[0].y = pos.y; pts[0].w = 1.0f - z;
    pts[1].x = pos.x + size.x; pts[1].y = pos.y; pts[1].w = 1.0f - z;
    pts[2].x = pos.x + size.x; pts[2].y = pos.y + size.y; pts[2].w = 1.0f - z;
    pts[3].x = pos.x; pts[3].y = pos.y + size.y; pts[3].w = 1.0f - z;
    pts[0].z = pts[1].z = pts[2].z = pts[3].z = z;
    for (int i = 0; i < 4; i++) {
        pts[i].color = Scaled(material->diffuse, 255.0f);
        pts[i].a = material->alpha * 255.0f;
    }
    AddTriangle(&pts[0], &pts[1], &pts[2]);
    AddTriangle(&pts[0], &pts[2], &pts[3]);
}

// The vertex transformed by g_object_to_screen (to clip space), with the outcode (inline here; out of line 0x1000AA80). VC6 orders the terms of each
// sum by its operand ranks: as plain sums of three products x's term always comes first or last. Grouped this way
// they come out as the original's (each row's order found by search)
inline void Transform(Vertex *o, const Vec3 &p)
{
    unsigned c;
    if (g_homogeneous_on) {
        o->x = g_object_to_screen.m[2][0] * p.z + (g_object_to_screen.m[1][0] * p.y + g_object_to_screen.m[0][0] * p.x) + g_object_to_screen.m[3][0];
        o->y = g_object_to_screen.m[1][1] * p.y + (g_object_to_screen.m[0][1] * p.x + g_object_to_screen.m[2][1] * p.z) + g_object_to_screen.m[3][1];
        o->w = g_object_to_screen.m[1][3] * p.y + (g_object_to_screen.m[0][3] * p.x + g_object_to_screen.m[2][3] * p.z) + g_object_to_screen.m[3][3];
        o->z = g_object_to_screen.m[1][2] * p.y + (g_object_to_screen.m[0][2] * p.x + g_object_to_screen.m[2][2] * p.z) + g_object_to_screen.m[3][2];
        c = 0;
        if (o->w < g_clip_near_z_plane) {
            c = 0x10;
            if (-o->w > o->x) c |= 1;
            if (o->x > o->w) c |= 2;
            if (-o->w > o->y) c |= 4;
            if (o->y > o->w) c |= 8;
        } else {
            if (o->w > g_clip_max_z) c = 0x20;
            if (-o->w > o->x) c |= 1;
            else if (o->x > o->w) c |= 2;
            if (-o->w > o->y) c |= 4;
            else if (o->y > o->w) c |= 8;
        }
    } else {
        o->x = p.x;
        o->y = p.y;
        o->z = g_depth_coef_f * p.z;
        o->w = g_depth_coef_f * p.z;
        c = 0;
        if (o->x < g_window_min.x) c = 1;
        else if (o->x > g_window_upper.x) c = 2;
        if (o->y < g_window_min.y) c |= 4;
        else if (o->y > g_window_upper.y) c |= 8;
    }
    o->clip = c;
}

// To the screen (ProjectVertex and, expanded in place, the wireframe's and the lines' ends). The divisions written apart:
// one would be hoisted. The operand order of the scale and centre terms comes out per caller (VC6's ranks)
inline void ToScreen(Vertex *v)
{
    if (g_homogeneous_on) {
        float w = v->w;
        float inv = 1.0f / w;
        v->x = g_viewport_half[0] * v->x;
        v->y = g_viewport_half[1] * v->y;
        v->x = inv * v->x;
        v->y = inv * v->y;
        v->z = inv * v->z;
        v->w = inv;
        v->x = v->x + g_view_centre_xy[0];
        v->y = v->y + g_view_centre_xy[1];
    } else {
        v->z = 1.0f - 1.0f / v->w;
        v->w = 1.0f;
    }
}

// orig 0x10008F30: each face as a polygon of pool vertices with its material; back faces culled; each mesh vertex
// transformed and lit once per call and copied for its other faces (with smooth shading the material's emissive colour
// is left out, unlike in the DrawPolygon family; with a texture its diffuse colour too); wireframe, the edges as lines
// (original bug, kept: only the first edge is clipped). Without perspective the back-face test looks at the normal's z
// in the object's own space, which is right for unturned objects only.
// The back-face test needs the empty then-branch (or a goto): the original jumps past the continue. The pool's pointer
// read before the growth test and again after Grow is the one advanced, the face's first vertex a copy after the stores
// (as in DrawSprite); the lit colour copied by Vec3's operator= (memcpy adds a pointer copy)
void Device::DrawMesh(const void *m)
{
    const Mesh *mesh = (const Mesh *)m;
    MeshVertex *mv0 = mesh->verts;
    for (int i = 0; i < mesh->nverts; i++, mv0++)
        mv0->valid = 0;
    const Material *cur = 0;
    MeshFace *f = mesh->faces;
    for (int fi = 0; fi < mesh->nfaces; fi++, f++) {
        stats[0]++;
        MeshVertex **vp = f->v;
        const Material *mat = f->material;
        if (mat != cur) {
            SetMaterial(mat);
            cur = mat;
        }
        if (g_drop_back_faces_on) {
            const Vec3 &p = vp[0]->pos;
            const Vec3 &n = f->normal;
            if (g_perspective_proj) {
                float d = g_viewer_to_object.m[3][0] * n.x + g_viewer_to_object.m[3][1] * n.y + g_viewer_to_object.m[3][2] * n.z;
                if (p.Dot(n) < d) {
                } else {
                    continue;
                }
            } else if (n.z <= 0) {
                continue;
            }
        }
        switch (g_effective_shading) {
        case 1: {
            g_this_face_colour = Vec3V(ambient.x + mat->emissive.x, ambient.y + mat->emissive.y, ambient.z + mat->emissive.z);
            for (Light *l = lights; l; l = l->next)
                l->Apply(vp[0]->pos, f->normal, g_this_face_colour);
            g_this_face_colour.Clamp1();
            Vec3V t;
            t.Set(g_this_face_colour.x * 255.0f, g_this_face_colour.y * 255.0f, g_this_face_colour.z * 255.0f);
            g_this_face_colour.Copy(t);
            break;
        }
        }
        g_cull_either_mask = 0;
        g_clip_both = 0xFFFFFFFF;
        g_vtx_pool_obj.next = g_vtx_pool_obj.mark;
        g_vtx_pool_obj.left += g_vtx_pool_obj.used;
        g_vtx_pool_obj.used = 0;
        // Equal-arm ?: forms. prev = e ? e : e gives prev two defs, so VC6 keeps prev[-1]'s store in e's register (edx)
        // as the original does; with prev = e it folds into eax. That ?: adds a value-numbering temp and moves the
        // inline Transform's pos loads to another hash slot (fmul operands swap); the three other ?: forms add three
        // more, which puts them back in the original's slot.
        g_current_chain = g_vtx_pool_obj.mark ? g_vtx_pool_obj.mark : g_vtx_pool_obj.mark;
        int n = f->n;
        ::Vertex *e = g_vtx_pool_obj.next;
        if (n > g_vtx_pool_obj.left) {
            g_vtx_pool_obj.Grow();
            e = g_vtx_pool_obj.next;
        }
        g_vtx_pool_obj.left -= n;
        g_vtx_pool_obj.used = n ? n : n;
        ::Vertex *prev = e ? e : e;
        ::Vertex *q = e;
        for (; n > 0; n--) { e++; prev->next = e; prev = e; }
        prev[-1].next = 0;
        g_vtx_pool_obj.next = e;
        g_work_v = q ? q : q;
        // g_work_v steps in the for between j and vp (as the body's last statement the store came first)
        for (int j = 0; j < f->n; j++, g_work_v++, vp++) {
            MeshVertex *mv = *vp;
            if (mv->valid) {
                g_work_v->x = mv->sx;
                g_work_v->y = mv->sy;
                g_work_v->z = mv->sz;
                g_work_v->w = mv->w;
                g_work_v->color = mv->lit;
                g_work_v->clip = mv->clip;
                g_cull_either_mask |= g_work_v->clip;
                g_clip_both &= g_work_v->clip;
            } else {
                Transform(g_work_v, mv->pos);
                g_cull_either_mask |= g_work_v->clip;
                g_clip_both &= g_work_v->clip;
                mv->sx = g_work_v->x;
                mv->sy = g_work_v->y;
                mv->sz = g_work_v->z;
                mv->w = g_work_v->w;
                mv->clip = g_work_v->clip;
                Vec3V t;
                // b read through a pointer (through the pointer VC6 adds it)
                const float *pb = &mv->b;
                t.Set(mv->r + ambient.x, mv->g + ambient.y, *pb + ambient.z);
                mv->lit = t;
                for (Light *l = lights; l; l = l->next)
                    l->Apply(mv->pos, mv->normal, mv->lit);
                mv->lit.Clamp1();
                mv->lit.Copy(mv->lit * 255.0f);
                mv->valid = 1;
            }
            switch (g_effective_shading) {
            case 0: g_work_v->color = Vec3V(255.0f, 255.0f, 255.0f); break;
            case 1: g_work_v->color = g_this_face_colour; break;
            case 2: g_work_v->color = mv->lit; break;
            }
            switch (g_alpha_type) {
            case 1: g_work_v->a = mat->alpha * 255.0f; break;
            case 2: g_work_v->a = mv->a * 255.0f; break;
            }
            if (g_tex_mode) {
                g_work_v->uv[0] = f->uv[0][j];
                g_work_v->uv[1] = f->uv[1][j];
            } else {
                Vec3 &c = g_work_v->color;
                c.Copy(c * mat->diffuse);
            }
        }
        if (g_cull_either_mask) stats[5]++;
        if (g_wireframe) {
            if (g_clip_both) continue;
            if (g_cull_either_mask && !ClipLine(g_current_chain, g_cull_either_mask)) continue;
            ::Vertex *v = g_current_chain;
            if (!v) continue;
            ToScreen(v);
            do {
                if (v->next) {
                    ToScreen(v->next);
                    DrawLine(v, v->next);
                } else {
                    DrawLine(g_current_chain, v);
                }
                v = v->next;
            } while (v);
        } else {
            if (g_clip_both) continue;
            if (g_cull_either_mask && !ClipPolygon(&g_current_chain, g_cull_either_mask)) continue;
            ::Vertex *v = g_current_chain;
            do {
                ProjectVertex(v);
                v = v->next;
            } while (v);
            stats[2]++;
            if (g_defer_alpha) {
                g_vtx_pool_obj.mark = g_vtx_pool_obj.next;
                g_vtx_pool_obj.used = 0;
                g_trans_store.Add(g_current_chain, 2, mat);
            } else {
                DrawFan(g_current_chain);
            }
        }
    }
}

// orig 0x10009820, 0x10009850 (defined after DrawMesh: it calls them; z is computed first)
Vec3V Vec3::operator*(float s) const { return Vec3V(s * x, s * y, s * z); }

Vec3V Vec3::operator*(const Vec3 &b) const { return Vec3V(b.x * x, b.y * y, b.z * z); }

// orig 0x10009880: holds a polygon back with its depth key, 10 over its smallest 1/w (original bug, kept: always 10 for
// polygons placed on the screen, whose w is 1, so distant smoke is drawn after nearer glass) (rounded by fistp: the
// __asm gives the ebp frame; the locals reuse the parameters' slots)
void AlphaList::Add(Vertex *verts, int kind, const Material *material)
{
    if (end == limit) Grow();
    end->verts = verts;
    end->kind = kind;
    end->material = material;
    float w = 1e7f;
    for (Vertex *v = verts; v; v = v->next)
        if (w > v->w) w = v->w;
    float r = 10.0f / w;
    int key;
    __asm fld r
    __asm fistp key
    end->key = key & 0xFFFF;
    end++;
}

// orig 0x10009980: to the screen
void ProjectVertex(Vertex *v)
{
    ToScreen(v);
}

// orig 0x10009A10: a line between two projected vertices, drawn at once. Original slip kept: the first end's z is stored
// twice
void DrawLine(const Vertex *a, const Vertex *b)
{
    static D3DTLVERTEX line[2];
    if (g_draw_off) return;
    line[0].sx = a->x;
    line[0].sy = a->y;
    line[0].sz = a->z;
    line[0].sz = a->z;
    if (line[0].sz < 1e-4f) line[0].sz = 1e-4f;
    else if (line[0].sz > 1.0f) line[0].sz = 1.0f;
    line[0].rhw = a->w;
    line[0].color = (((long)a->a << 8 | (long)a->color.x) << 8 | (long)a->color.y) << 8 | (long)a->color.z;
    line[0].specular = 0;
    if (g_fog_on && g_cur_rec->vertex_fog) {
        if (line[0].sz < g_fog_start) {
            line[0].specular |= 0xFF000000;
        } else if (line[0].sz < g_fog_end) {
            float f = (1.0 - (line[0].sz - g_fog_start) * g_fog_scale) * 255.0;
            if (f > 255.0f) f = 255.0f;
            else if (f < 0.0f) f = 0.0f;
            line[0].specular |= (long)f << 24;
        }
    }
    line[0].tu = 0;
    line[0].tv = 0;
    line[1].sx = b->x;
    line[1].sy = b->y;
    line[1].sz = b->z;
    if (line[1].sz < 1e-4f) line[1].sz = 1e-4f;
    else if (line[1].sz > 1.0f) line[1].sz = 1.0f;
    line[1].rhw = b->w;
    line[1].color = (((long)b->a << 8 | (long)b->color.x) << 8 | (long)b->color.y) << 8 | (long)b->color.z;
    line[1].specular = 0;
    if (g_fog_on && g_cur_rec->vertex_fog) {
        if (line[1].sz < g_fog_start) {
            line[1].specular |= 0xFF000000;
        } else if (line[1].sz < g_fog_end) {
            float f = (1.0 - (line[1].sz - g_fog_start) * g_fog_scale) * 255.0;
            if (f > 255.0f) f = 255.0f;
            else if (f < 0.0f) f = 0.0f;
            line[1].specular |= (long)f << 24;
        }
    }
    line[1].tu = 0;
    line[1].tv = 0;
    g_dev2->DrawPrimitive(D3DPT_LINELIST, D3DVT_TLVERTEX, line, 2, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS);
}

// Binds a texture: the batch drawn first; none for NULL or while drawing wireframe (a lost surface restored first).
// Original bug, kept: a texture that TexMgr::Create failed for has no driver record, and is used all the same (nobody
// looks at Upload's result). Inline with a reference parameter: the global is reread after each call
inline void BindTexture(Texture *const &t)
{
    FlushBatch();
    if (t && !g_wireframe) {
        if (t->driver->rec->surface->IsLost()) TexRec_Reload(t->driver->rec);
        g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, t->driver->rec->handle);
        g_cur_tex = t;
    } else {
        g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, 0);
        g_cur_tex = 0;
    }
}

// orig 0x10009D10: a polygon as a fan into the batch; with two textures drawn twice, the second texture's coordinates
// copied over the first
void DrawFan(Vertex *first)
{
    if (g_tex_mode == 3) {
        SetBlend(1, 0);
        if (g_material_tex != g_cur_tex) BindTexture(g_material_tex);
    }
    Vertex *a = first->next, *b = a->next;
    do {
        AddTriangle(first, a, b);
        a = b;
        b = b->next;
    } while (b);
    if (g_tex_mode != 3) return;
    switch (g_texture2_mode) {
    case 1: SetBlend(5, 5); break;
    case 2: SetBlend(1, 1); break;
    case 3: SetBlend(2, 6); break;
    }
    if (g_material_second_tex != g_cur_tex) BindTexture(g_material_second_tex);
    first->uv[0] = first->uv[1];
    a = first->next;
    b = a->next;
    do {
        a->uv[0] = a->uv[1];
        b->uv[0] = b->uv[1];
        AddTriangle(first, a, b);
        a = b;
        b = b->next;
    } while (b);
}

// orig 0x10009F30: the object's matrix (Matrix::Copy's row loop, inline), then the matrices that depend on it
void Device::SetObjectMatrix(const Matrix *m)
{
    g_world_mat.Set(*m);
    UpdateMatrices();
}

// ---- vdrstate (orig 0x10009F80)
// The render states as last set (not reset when a device opens): g_shademode, g_alpha_ref, g_alpha_func, g_depth_func,
// defined with the drawing state's other initialised globals (vdstate above)

// ZWRITEENABLE when it changes (inline; ResetStates writes the same out)
inline void SetZWrite(int on)
{
    if (g_zwrite != on) {
        if (g_dev2) {
            FlushBatch();
            g_dev2->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, on);
        }
        g_zwrite = on;
    }
}

Material g_zero_mat;            // 0x10027500 SetMaterial(0)'s (initialiser orig 0x10009F80)

// orig 0x10009FC0 (vtable slot 0x54): makes a material current (0: the default one); nothing for the current one or
// while the device has an error; without an open device only the material and g_drop_back_faces_on. The filter flag is
// 0 before the texture test, the shade mask through a variable (a ?: gives neg/sbb). Shade 0 leaves mode unset: the
// original reads whatever the parameter's slot holds (the argument), kept
void Device::SetMaterial(const Material *m)
{
    if (!m) m = &g_zero_mat;
    if (m == material || error) return;
    material = m;
    if (!(m->flags & 2) && (state & 4)) g_drop_back_faces_on = 1;
    else g_drop_back_faces_on = 0;
    if (!g_dev2) return;
    g_material_tex = material->texture;
    g_material_second_tex = material->texture2;
    g_tex_mode = g_material_tex != 0;
    if (g_material_second_tex) g_tex_mode |= 2;
    switch (g_tex_mode) {
    case 0:
        BindTexture(0);
        break;
    case 1:
        if (g_material_tex != g_cur_tex) BindTexture(g_material_tex);
        break;
    case 2:
        if (g_material_second_tex != g_cur_tex) BindTexture(g_material_second_tex);
        break;
    }
    int filter = 0;
    if (g_material_tex) {
        if (g_material_tex->flags & 1) filter = 1;
        if (g_cur_filter != filter) {
            FlushBatch();
            if (filter && g_cur_rec->hardware) {
                g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_LINEAR);
                g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_MIPLINEAR);
            } else {
                g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_NEAREST);
                g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_MIPNEAREST);
            }
            g_cur_filter = filter;
        }
        unsigned flags = g_material_tex->flags;
        int clamp_v = 0, clamp_u = 0;
        if (flags & 8) clamp_v = 1;
        if (flags & 4) clamp_u = 1;
        if (clamp_v != g_clamp_v) {
            FlushBatch();
            if (clamp_v) g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREADDRESSV, D3DTADDRESS_CLAMP);
            else g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREADDRESSV, D3DTADDRESS_WRAP);
            g_clamp_v = clamp_v;
        }
        if (clamp_u != g_clamp_u) {
            FlushBatch();
            if (clamp_u) g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREADDRESSU, D3DTADDRESS_CLAMP);
            else g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREADDRESSU, D3DTADDRESS_WRAP);
            g_clamp_u = clamp_u;
        }
    }
    SetBlend(material->src_blend, material->dst_blend);
    g_shade_none = 0;
    int mode;
    switch (material->shade) {
    case 0:
        g_shade_none = 1;
        break;
    case 1:
        mode = D3DSHADE_FLAT;
        break;
    case 2:
        mode = D3DSHADE_GOURAUD;
        break;
    default:
        return;
    }
    if (mode != g_shademode) {
        FlushBatch();
        g_dev2->SetRenderState(D3DRENDERSTATE_SHADEMODE, mode);
        g_shademode = mode;
    }
    int mask = 0;
    if (state & 1) mask = -1;
    g_effective_shading = material->shade & mask;
    g_alpha_type = material->alpha_mode;
    if (state & 8) {
        if (material->flags & 1) {
            g_defer_alpha = 1;
            SetZWrite(0);
        } else {
            g_defer_alpha = 0;
            SetZWrite(1);
        }
    } else {
        g_defer_alpha = 0;
        SetZWrite(0);
    }
    // Original bug, kept: a blended material with two textures isn't held back, and DrawFan draws its first pass opaque,
    // without z-writes. None of the nine car models has one
    if (g_tex_mode == 3 && material->tex2_mode) {
        g_defer_alpha = 0;
        g_texture2_mode = material->tex2_mode;
    }
}

// The game's compare code as D3DCMPFUNC (inline; NEVER for an unknown one)
inline int CmpFunc(int code)
{
    switch (code) {
    case 0: return D3DCMP_NEVER;
    case 1: return D3DCMP_LESS;
    case 2: return D3DCMP_LESSEQUAL;
    case 3: return D3DCMP_EQUAL;
    case 4: return D3DCMP_GREATEREQUAL;
    case 5: return D3DCMP_GREATER;
    case 6: return D3DCMP_NOTEQUAL;
    case 7: return D3DCMP_ALWAYS;
    }
    return D3DCMP_NEVER;
}

// orig 0x1000A520 (vtable slot 0x3C): the alpha test's function and reference (clamped to 0..1; unchanged when equal).
// Original bug, kept: nothing in the driver ever sets ALPHATESTENABLE, and Direct3D starts with it off, so this has no
// effect. Returns 1
int Device::SetAlphaFunc(int cmp, float ref)
{
    if (g_dev2) {
        if (g_alpha_func != cmp) {
            FlushBatch();
            g_dev2->SetRenderState(D3DRENDERSTATE_ALPHAFUNC, CmpFunc(cmp));
            g_alpha_func = cmp;
        }
        if (g_alpha_ref != ref) {
            FlushBatch();
            if (ref > 1.0f) ref = 1.0f;
            else if (ref < 0.0f) ref = 0.0f;
            g_dev2->SetRenderState(D3DRENDERSTATE_ALPHAREF, (long)(ref * 255.0f));
            g_alpha_ref = ref;
        }
    }
    return 1;
}

// orig 0x1000A690 (vtable slot 0x40): the depth test's function. Returns 1
int Device::SetDepthFunc(int cmp)
{
    if (g_dev2 && g_depth_func != cmp) {
        FlushBatch();
        g_dev2->SetRenderState(D3DRENDERSTATE_ZFUNC, CmpFunc(cmp));
        g_depth_func = cmp;
    }
    return 1;
}

// ---- vdimmed (orig 0x1000A760)
Vec3 g_face_normal_vec;                     // 0x1002BCE8 the face normal (plain: no start-up code)
// DrawTriFan's last vertex: a vertex with an inline empty constructor, so that its construction runs the vector
// constructor iterator on the texture coordinates (a plain static Vertex constructs nothing) while its destructor
// stays empty (a static array's runs the destructor iterator)
struct FanVertex : Vertex {
    FanVertex() {}
};
// Draws untextured: the batch first, then no texture (inline). Original bug, kept: the current material isn't forgotten,
// so setting it again right after doesn't bring its texture back
inline void Untextured()
{
    FlushBatch();
    if (g_cur_tex) {
        g_dev2->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, 0);
        g_cur_tex = 0;
    }
}

// orig 0x1000AA80: p into o by g_object_to_screen (to clip space), with the outcode; without the driver projecting,
// screen coordinates and z, w by the zoom. VC6 orders each sum's terms by operand rank: these groupings give the
// original's order (an in-file search over ten shapes per row). An inline function that every caller leaves as a call
// (VC6's inline budget), defined before DrawPoints, which calls it first: its copy then comes out with DrawPoints'
// needs, before the static's destructor stub, the original's order (defined after DrawPoints, the copy follows the
// stub). The 48 empty statements stand for the weight of the original's form: with fewer than 46 some callers expand it
inline void TransformVertex(::Vertex *o, const Vec3 &p)
{
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    unsigned c;
    if (g_homogeneous_on) {
        o->x = g_object_to_screen.m[3][0] + (g_object_to_screen.m[0][0] * p.x + g_object_to_screen.m[1][0] * p.y + g_object_to_screen.m[2][0] * p.z);
        o->y = g_object_to_screen.m[1][1] * p.y + g_object_to_screen.m[0][1] * p.x + g_object_to_screen.m[2][1] * p.z + g_object_to_screen.m[3][1];
        o->w = g_object_to_screen.m[3][3] + (g_object_to_screen.m[1][3] * p.y + (g_object_to_screen.m[2][3] * p.z + g_object_to_screen.m[0][3] * p.x));
        o->z = g_object_to_screen.m[3][2] + (g_object_to_screen.m[2][2] * p.z + (g_object_to_screen.m[1][2] * p.y + g_object_to_screen.m[0][2] * p.x));
        c = 0;
        if (o->w < g_clip_near_z_plane) {
            c = 0x10;
            if (-o->w > o->x) c |= 1;
            if (o->x > o->w) c |= 2;
            if (-o->w > o->y) c |= 4;
            if (o->y > o->w) c |= 8;
        } else {
            if (o->w > g_clip_max_z) c = 0x20;
            if (-o->w > o->x) c |= 1;
            else if (o->x > o->w) c |= 2;
            if (-o->w > o->y) c |= 4;
            else if (o->y > o->w) c |= 8;
        }
    } else {
        o->x = p.x;
        o->y = p.y;
        o->z = g_depth_coef_f * p.z;
        o->w = g_depth_coef_f * p.z;
        c = 0;
        if (o->x < g_window_min.x) c = 1;
        else if (o->x > g_window_upper.x) c = 2;
        if (o->y < g_window_min.y) c |= 4;
        else if (o->y > g_window_upper.y) c |= 8;
    }
    o->clip = c;
}

// orig 0x1000A760 (vtable slot 0x7C): n points, each transformed, dropped when outside, projected and drawn at once as a
// POINTLIST. The colour is read through a reference (Scaled; read directly, the loop's biased pointer differs); its
// red stays on the FPU for the packing. The point is a static Vertex with the implicit constructor (no code)
void Device::DrawPoints(const GVertex *v, int n)
{
    if (g_draw_off || !v || error) {
        return;
    }
    Untextured();
    static ::Vertex pt_out;
    for (int i = 0; i < n; i++) {
        TransformVertex(&pt_out, v[i].pos);
        if (pt_out.clip) continue;
        if (g_homogeneous_on) {
            float w = pt_out.w;
            float inv = 1.0f / w;
            pt_out.x = pt_out.x * g_viewport_half[0];
            pt_out.y = pt_out.y * g_viewport_half[1];
            pt_out.x = inv * pt_out.x;
            pt_out.y = inv * pt_out.y;
            pt_out.z = inv * pt_out.z;
            pt_out.w = inv;
            pt_out.x = g_view_centre_xy[0] + pt_out.x;
            pt_out.y = g_view_centre_xy[1] + pt_out.y;
        } else {
            pt_out.z = 1.0f - 1.0f / pt_out.w;
            pt_out.w = 1.0f;
        }
        Vec3V c = Scaled(v[i].color, 255.0f);
        D3DTLVERTEX t;
        pt_out.color = c;
        t.sx = pt_out.x;
        t.sy = pt_out.y;
        t.sz = pt_out.z;
        pt_out.a = v[i].a * 255.0f;
        if (pt_out.z < 1e-4f) t.sz = 1e-4f;
        else if (pt_out.z > 1.0f) t.sz = 1.0f;
        t.rhw = pt_out.w;
        t.color = (((long)pt_out.a << 8 | (long)c.x) << 8 | (long)c.y) << 8 | (long)c.z;
        t.specular = 0;
        if (g_fog_on && g_cur_rec->vertex_fog) {
            if (t.sz < g_fog_start) {
                t.specular = 0xFF000000;
            } else if (t.sz < g_fog_end) {
                float f = (1.0 - (t.sz - g_fog_start) * g_fog_scale) * 255.0;
                if (f > 255.0f) f = 255.0f;
                else if (f < 0.0f) f = 0.0f;
                t.specular = (long)f << 24;
            }
        }
        t.tu = 0;
        t.tv = 0;
        g_dev2->DrawPrimitive(D3DPT_POINTLIST, D3DVT_TLVERTEX, &t, 1, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS);
    }
}

// orig 0x1000AC70 (vtable slot 0x80): n / 2 separate lines: both ends transformed and coloured, dropped when outside
// the same plane, else clipped, projected and drawn. The ends are a static array of Vertex (the implicit constructor:
// the vector constructor iterator per element); the current vertex moves on in the loop's increment
void Device::DrawLines(const GVertex *v, int n)
{
    if (!v || error) return;
    Untextured();
    static ::Vertex line_pair[2];
    if (n < 2) return;
    unsigned k = (unsigned)n >> 1;
    do {
        g_cull_either_mask = 0;
        g_clip_both = 0xFFFFFFFF;
        g_work_v = line_pair;
        for (int e = 0; e < 2; e++, v++, g_work_v++) {
            TransformVertex(g_work_v, v->pos);
            g_cull_either_mask |= g_work_v->clip;
            g_clip_both &= g_work_v->clip;
            g_work_v->color = Scaled(v->color, 255.0f);
            g_work_v->a = v->a * 255.0f;
        }
        if (g_clip_both) continue;
        if (g_cull_either_mask && !ClipLine(line_pair, g_cull_either_mask)) continue;
        ToScreen(&line_pair[0]);
        ToScreen(&line_pair[1]);
        DrawLine(&line_pair[0], &line_pair[1]);
    } while (--k);
}

// orig 0x1000AFB0 (vtable slot 0x84): a strip of n points as n - 1 lines; each segment starts from the last point as
// transformed, but without its z (the segment keeps the z the one before left: kept). One point makes the count wrap
// (kept). The copies are field by field: Vec3's operator= there uses up the inline budget and leaves the second
// projection a call. n is counted down in place
void Device::DrawLineStrip(const GVertex *v, int n)
{
    if (!v || n < 1 || error) {
        return;
    }
    Untextured();
    static ::Vertex first;
    static StaticEndVertex segment[2];
    TransformVertex(&first, v->pos);
    first.color = Scaled(v->color, 255.0f);
    first.a = v->a * 255.0f;
    n--;
    do {
        segment[0].x = first.x;
        segment[0].y = first.y;
        segment[0].w = first.w;
        segment[0].a = first.a;
        segment[0].color.x = first.color.x;
        segment[0].color.y = first.color.y;
        segment[0].color.z = first.color.z;
        g_clip_both = g_cull_either_mask = first.clip;
        v++;
        TransformVertex(&segment[1], v->pos);
        g_cull_either_mask |= segment[1].clip;
        g_clip_both &= segment[1].clip;
        segment[1].color = Scaled(v->color, 255.0f);
        segment[1].a = v->a * 255.0f;
        first.x = segment[1].x;
        first.y = segment[1].y;
        first.w = segment[1].w;
        first.a = segment[1].a;
        first.color.x = segment[1].color.x;
        first.color.y = segment[1].color.y;
        first.color.z = segment[1].color.z;
        first.clip = segment[1].clip;
        if (g_clip_both) continue;
        if (g_cull_either_mask && !ClipLine(segment, g_cull_either_mask)) continue;
        ToScreen(&segment[0]);
        ToScreen(&segment[1]);
        DrawLine(&segment[0], &segment[1]);
    } while (--n);
}
// folded with the other empty constructors (the copy kept is Vertex's, orig 0x1000B390, see StaticEndVertex)
SegVertex::SegVertex() {}
ClipUV::ClipUV() {}                     // ClipPolygon's head coordinates (folded with it)

inline float Len(const Vec3 &v) { return (float)sqrt(LenSq(v)); }
// The engine's checked normalisation
inline void NormalizeChecked(Vec3 &v)
{
    float l = Len(v);
    if (l == 0)
        v.Zero();
    else {
        v.Copy(v * (1.0f / l));
        if (!(Len(v) > 0)) v.Zero();
        if (Len(v) > 2) v.Zero();
    }
}
Vec3V Cross(const Vec3 &a, const Vec3 &b);
void UVOrTint(const GVertex *v);
// The face normal of a triangle, normalised (inline)
inline void FaceNormal(const GVertex *v)
{
    Vec3V c = Cross(v[1].pos - v[0].pos, v[2].pos - v[0].pos);
    memcpy(&g_face_normal_vec, &c, sizeof c);
    NormalizeChecked(g_face_normal_vec);
}
// A flat face's colour: ambient, emissive and the lights at its first vertex, clamped (inline). Original bug, kept: the
// lights are those of the object drawn last, in its space; Sprites::Render doesn't clear them, so the particles, which are
// flat-shaded, are lit by them too
inline void Device::LightFace(const GVertex *v)
{
    g_this_face_colour.Copy(ambient + material->emissive);
    for (Light *l = lights; l; l = l->next)
        l->Apply(v->pos, g_face_normal_vec, g_this_face_colour);
    g_this_face_colour.Clamp1();
}
// The current vertex's colour by the shading (inline; the clamp inside stays a call: the inline budget)
inline void Device::ShadeVertex(const GVertex *v)
{
    switch (g_effective_shading) {
    case 0: {
        Vec3V t;
        g_work_v->color.Copy(t.Set(255.0f, 255.0f, 255.0f));
        break;
    }
    case 1:
        g_work_v->color.Copy(g_this_face_colour * 255.0f);
        break;
    case 2:
        g_work_v->color.Copy(ambient + material->emissive);
        for (Light *l = lights; l; l = l->next)
            l->Apply(v->pos, v->normal, g_work_v->color);
        g_work_v->color.Clamp1();
        g_work_v->color.Scale(255.0f);
        break;
    }
}

// orig 0x1000B3E0 (vtable slot 0x88): n / 3 separate triangles; wireframe, the vertices as a line strip. With culling
// or flat, each gets a face normal; with culling, a back face is dropped (the vertex pointer is not moved on: the
// triangles after it test the same one again, kept); flat, its colour from the lights. Then three pool vertices are
// transformed and coloured, clipped, projected and drawn (or held back). The face normal, the flat colour and the
// shading are inline helpers: VC6's inline budget is spent breadth-first, so the clamp in the shading and UVOrTint stay
// calls, as in the original
void Device::DrawTriangles(const GVertex *v, int n)
{
    // two empty statements: this function's own weight. With TransformVertex inline (above DrawPoints), VC6 otherwise
    // leaves FaceNormal's NormalizeChecked a call and expands the shading's Clamp1
    do { } while (0); do { } while (0);
    if (!v || error) return;
    if (g_wireframe) {
        DrawLineStrip(v, n);
        return;
    }
    if (n < 3) return;
    unsigned k = (unsigned)n / 3;
    do {
        stats[0]++;
        if (g_drop_back_faces_on || g_effective_shading == 1) {
            FaceNormal(v);
            if (g_drop_back_faces_on) {
                if (g_perspective_proj) {
                    float d = g_face_normal_vec.Dot(*(const Vec3 *)g_viewer_to_object.m[3]);
                    if (v->pos.Dot(g_face_normal_vec) < d) {
                    } else {
                        continue;
                    }
                } else if (!(g_face_normal_vec.z > 0)) {
                    continue;
                }
            }
            if (g_effective_shading == 1) {
                LightFace(v);
            }
        }
        g_cull_either_mask = 0;
        g_clip_both = 0xFFFFFFFF;
        g_vtx_pool_obj.Reset();
        g_current_chain = g_vtx_pool_obj.mark;
        g_work_v = g_vtx_pool_obj.Alloc(3);
        for (int j = 3; j; j--, v++) {
            TransformVertex(g_work_v, v->pos);
            g_cull_either_mask |= g_work_v->clip;
            g_clip_both &= g_work_v->clip;
            ShadeVertex(v);
            g_work_v->a = material->alpha * 255.0f;
            UVOrTint(v);
            g_work_v++;
        }
        if (g_cull_either_mask) stats[5]++;
        if (g_clip_both) continue;
        if (g_cull_either_mask && !ClipPolygon(&g_current_chain, g_cull_either_mask)) continue;
        ::Vertex *p = g_current_chain;
        do {
            ProjectVertex(p);
            p = p->next;
        } while (p);
        stats[2]++;
        if (g_defer_alpha) {
            g_vtx_pool_obj.Keep();
            g_trans_store.Add(g_current_chain, 2, material);
        } else {
            DrawFan(g_current_chain);
        }
    } while (--k);
}

// orig 0x1000B8A0
Vec3V Vec3::operator+(const Vec3 &b) const { return Vec3V(x + b.x, y + b.y, z + b.z); }
// orig 0x1000B8D0. The y component reads b through a reference (the original loads a.x before b.z in its second
// product; every commutative spelling of the direct form compiles the other way)
Vec3V Cross(const Vec3 &a, const Vec3 &b)
{
    const Vec3 &v = b;
    return Vec3V(a.y * b.z - a.z * b.y, a.z * v.x - a.x * v.z, a.x * b.y - a.y * b.x);
}
inline void Vec3::Clamp1()
{
    if (*(unsigned *)&x > 0x3F800000) x = 1.0f;
    if (*(unsigned *)&y > 0x3F800000) y = 1.0f;
    if (*(unsigned *)&z > 0x3F800000) z = 1.0f;
}
// orig 0x1000B930: textured, the vertex's texture coordinates into the current vertex; else its colour multiplied in.
// (a plain function)
void UVOrTint(const GVertex *v)
{
    if (g_tex_mode) {
        g_work_v->uv[0] = v->uv[0];
        g_work_v->uv[1] = v->uv[1];
        return;
    }
    g_work_v->color.MulBy(v->color);
}

// The normal of the triangle a, b, c, unnormalised (inline; out of line 0x1000C140, after DrawTriStrip). One unused read of
// u.z: without it VC6 orders the products' operands otherwise (a leftover in the original, as in FacesCamera)
inline Vec3V FaceNormal3(const Vec3 &a, const Vec3 &b, const Vec3 &c)
{
    Vec3V u(c.x - a.x, c.y - a.y, c.z - a.z);
    Vec3V t(b.x - a.x, b.y - a.y, b.z - a.z);
    float unused = u.z;
    return Vec3V(u.z * t.y - u.y * t.z, u.x * t.z - u.z * t.x, u.y * t.x - u.x * t.y);
}
inline void Vertex::CopyData(const Vertex &o)
{
    x = o.x;
    y = o.y;
    z = o.z;
    color = o.color;
    a = o.a;
    w = o.w;
    uv[0] = o.uv[0];
    uv[1] = o.uv[1];
}
// 1 if the face with normal n through p faces the camera: with a perspective projection, n.camera above n.p (or NaN);
// orthographic, n.z above 0 (inline; out of line 0x1000C210). The camera position's three unused reads give the
// original's term order in its dot product
inline int FacesCamera(const Vec3 &n, const Vec3 &p)
{
    float cx = g_viewer_to_object.m[3][0], cy = g_viewer_to_object.m[3][1], cz = g_viewer_to_object.m[3][2];
    if (g_perspective_proj) {
        if (g_viewer_to_object.m[3][2] * n.z + g_viewer_to_object.m[3][1] * n.y + g_viewer_to_object.m[3][0] * n.x > p.z * n.z + p.y * n.y + n.x * p.x)
            return 1;
        return 0;
    }
    if (n.z > 0) return 1;
    return 0;
}
// The current vertex's colour by the shading without the vector helpers, and its alpha (inline; out of line
// 0x1000C280, after DrawTriStrip)
inline void Device::LightVertex(const GVertex *v)
{
    switch (g_effective_shading) {
    case 0:
        g_work_v->color = Vec3V(255.0f, 255.0f, 255.0f);
        break;
    case 1:
        g_work_v->color = Scaled(g_this_face_colour, 255.0f);
        break;
    case 2: {
        const Vec3 &e = material->emissive;
        g_work_v->color = Vec3V(ambient.x + e.x, ambient.y + e.y, ambient.z + e.z);
        for (Light *l = lights; l; l = l->next)
            l->Apply(v->pos, v->normal, g_work_v->color);
        g_work_v->color.Clamp1();
        g_work_v->color *= 255.0f;
        break;
    }
    }
    g_work_v->a = material->alpha * 255.0f;
}
// The face normal set (inline): the address of the result is a parameter, one more value beside v, b and c, which gives
// DrawTriStrip's c its register
inline void SetFaceNormal(const Vec3 &n) { g_face_normal_vec.Copy(n); }
// Culling or flat: the face normal of v, b, c and (flat) its colour; 1 when the face is to be drawn (inline). The flat
// colour is written out here: as the LightFace helper, a third level of inlining, VC6's budget would leave it a call
inline int Device::StripFace(const GVertex *v, const GVertex *b, const GVertex *c)
{
    if (g_effective_shading == 1) {
        SetFaceNormal(FaceNormal3(v->pos, b->pos, c->pos));
        g_face_normal_vec.Normalize();
        g_this_face_colour.Copy(ambient + material->emissive);
        for (Light *l = lights; l; l = l->next)
            l->Apply(v->pos, g_face_normal_vec, g_this_face_colour);
        g_this_face_colour.Clamp1();
        if (!g_drop_back_faces_on) return 1;
    } else {
        if (!g_drop_back_faces_on) return 1;
        SetFaceNormal(FaceNormal3(v->pos, b->pos, c->pos));
        g_face_normal_vec.Normalize();
    }
    return FacesCamera(g_face_normal_vec, v->pos);
}
// A strip vertex's colour by the shading, its alpha and texture coordinates or tint (inline)
inline void Device::ColorVertex(const GVertex *v)
{
    switch (g_effective_shading) {
    case 0: {
        Vec3V t;
        g_work_v->color.Copy(t.Set(255.0f, 255.0f, 255.0f));
        break;
    }
    case 1:
        g_work_v->color.Copy(g_this_face_colour * 255.0f);
        break;
    case 2:
        g_work_v->color.Copy(ambient + material->emissive);
        for (Light *l = lights; l; l = l->next)
            l->Apply(v->pos, v->normal, g_work_v->color);
        g_work_v->color.Clamp1();
        g_work_v->color.Scale(255.0f);
        break;
    }
    g_work_v->a = material->alpha * 255.0f;
    // Dead: spends DrawTriStrip's inline budget so that its first vertex's uv[0] copy is a call, as the original's
    // (Vec2's assignment once more there; with it come the original's frame and its stepped &v->uv pointer)
    if (0) g_work_v->uv[0] = v->uv[0];
    if (g_tex_mode) {
        g_work_v->uv[0] = v->uv[0];
        g_work_v->uv[1] = v->uv[1];
    } else {
        g_work_v->color.MulBy(v->color);
    }
}
// The outcodes of the polygon from its first vertex, and of each one after (inline)
inline void StartClip()
{
    g_cull_either_mask = g_work_v->clip;
    g_clip_both = g_work_v->clip;
}
inline void AddClip()
{
    g_cull_either_mask |= g_work_v->clip;
    g_clip_both &= g_work_v->clip;
}
inline void Device::CountClipped() { if (g_cull_either_mask) stats[5]++; }
// A triangle counted and its polygon started at the pool's mark (inline)
inline void Device::StartTri()
{
    stats[0]++;
    g_vtx_pool_obj.Reset();
    g_current_chain = g_vtx_pool_obj.mark;
}
// The polygon to the screen; flat-shaded, the face colour as it is (0..1, not 0..255; kept) (inline)
inline void ProjectPolygon()
{
    ::Vertex *p = g_current_chain;
    do {
        ProjectVertex(p);
        if (g_effective_shading == 1) {
            p->color.x = g_this_face_colour.x;
            p->color.y = g_this_face_colour.y;
            p->color.z = g_this_face_colour.z;
        }
        p = p->next;
    } while (p);
}

// orig 0x1000B9B0 (vtable slot 0x8C): a strip of n - 2 triangles (wireframe: a line strip); the face of every other one
// has its second and third vertices swapped. A triangle's first two vertices are the last one's as drawn (two statics):
// both are copied without their clip, which is then read as the pool left it (original bug, kept); the third is lit by
// LightVertex. After a culled triangle the last drawn vertex is the next one's first, and the second is made anew. The
// calls are the original's, in its order (ColorVertex's dead copy and the empty statements place VC6's inline budget:
// stand-ins). j stepped as b = &v[j]; j = 3 - j; c = &v[j] (VC6 then keeps j * 0x38 in a slot of its own); the two
// drawn-already flags are an array beside cache[2], cleared in one chain (the frame's order); the pool through the
// common Alloc; b and c swapped outright for the odd faces. c must rank with the construction counter of the static
// array (22) to get ebx: StripFace's SetFaceNormal gives the missing references
void Device::DrawTriStrip(const GVertex *v, int n)
{
    if (!v || n < 3) return;
    if (error) {
        return;
    }
    if (g_wireframe) {
        DrawLineStrip(v, n);
        return;
    }
    n -= 2;
    static SegVertex cache[2];
    // Weight for the inline budget (ColorVertex's dead copy costs ProjectPolygon's expansion without it; 19 to 22 give
    // the original's calls). After the static: a block before it renumbers its decorated name, which _$E89 references
    // (their place makes no other difference)
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    do { } while (0); do { } while (0); do { } while (0); do { } while (0);
    int have[2], odd, j;
    have[0] = have[1] = 0;
    odd = 0;
    j = 1;
    do {
        const GVertex *b = &v[j];
        j = 3 - j;
        const GVertex *c = &v[j];
        if (StripFace(v, b, c)) {
            StartTri();
            g_work_v = g_vtx_pool_obj.Alloc(3);
            if (!have[0]) {
                TransformVertex(g_work_v, v->pos);
                ColorVertex(v);
            } else {
                g_work_v->CopyData(cache[0]);
            }
            StartClip();
            g_work_v++;
            if (odd) { const GVertex *t = c; c = b; b = t; }
            if (!have[1]) {
                TransformVertex(g_work_v, b->pos);
                ColorVertex(b);
            } else {
                g_work_v->CopyData(cache[1]);
            }
            cache[0].CopyData(*g_work_v);
            have[0] = 1;
            AddClip();
            g_work_v++;
            TransformVertex(g_work_v, c->pos);
            LightVertex(c);
            UVOrTint(c);
            cache[1].CopyData(*g_work_v);
            have[1] = 1;
            AddClip();
            if (g_cull_either_mask) stats[5]++;
            if (!g_clip_both && (!g_cull_either_mask || ClipPolygon(&g_current_chain, g_cull_either_mask))) {
                ProjectPolygon();
                stats[2]++;
                if (g_defer_alpha) {
                    g_vtx_pool_obj.Keep();
                    g_trans_store.Add(g_current_chain, 2, material);
                } else {
                    DrawFan(g_current_chain);
                }
            }
        } else {
            have[0] = have[1];
            cache[0].CopyData(cache[1]);
            have[1] = 0;
        }
        odd = 1 - odd;
        v++;
    } while (--n);

}

// orig 0x1000C430 (vtable slot 0x90): a fan of n - 2 triangles around the first vertex (wireframe: a line strip). The
// first vertex is made once and copied after; a triangle's second vertex is a copy of the last one's third when that
// was drawn (both copies without their clip, which is then read as the pool left it: original bug, kept; and with flat
// shading the first vertex keeps the first drawn face's colour: the same); the second and third are lit by LightVertex.
// The last vertex is a FanVertex (the original's construction and empty destructor).
void Device::DrawTriFan(const GVertex *v, int n)
{
    if (!v) {
        return;
    }
    if (n < 3) {
        return;
    }
    if (error) {
        return;
    }
    if (g_wireframe) {
        DrawLineStrip(v, n);
        return;
    }
    n -= 2;
    static ::Vertex pivot;
    int have_center = 0;
    static FanVertex prev_vert;
    int have_last = 0;
    const GVertex *b = v + 1, *c = b + 1;
    do {
        if (StripFace(v, b, c)) {
            stats[0]++;
            g_vtx_pool_obj.Reset();
            g_current_chain = g_vtx_pool_obj.mark;
            g_work_v = g_vtx_pool_obj.Alloc(3);
            if (!have_center) {
                TransformVertex(g_work_v, v->pos);
                ColorVertex(v);
                pivot.CopyData(*g_work_v);
                have_center = 1;
            } else {
                g_work_v->CopyData(pivot);
            }
            g_cull_either_mask = g_work_v->clip;
            g_clip_both = g_work_v->clip;
            g_work_v++;
            if (!have_last) {
                TransformVertex(g_work_v, b->pos);
                LightVertex(b);
                UVOrTint(b);
            } else {
                g_work_v->CopyData(prev_vert);
            }
            g_cull_either_mask |= g_work_v->clip;
            g_clip_both &= g_work_v->clip;
            g_work_v++;
            TransformVertex(g_work_v, c->pos);
            LightVertex(c);
            UVOrTint(c);
            prev_vert.CopyData(*g_work_v);
            have_last = 1;
            g_cull_either_mask |= g_work_v->clip;
            g_clip_both &= g_work_v->clip;
            CountClipped();
            if (!g_clip_both && (!g_cull_either_mask || ClipPolygon(&g_current_chain, g_cull_either_mask))) {
                ::Vertex *p = g_current_chain;
                do {
                    ProjectVertex(p);
                    p = p->next;
                } while (p);
                stats[2]++;
                if (g_defer_alpha) {
                    g_vtx_pool_obj.Keep();
                    g_trans_store.Add(g_current_chain, 2, material);
                } else {
                    DrawFan(g_current_chain);
                }
            }
        } else {
            have_last = 0;
        }
        b++;
        c++;
    } while (--n);

}

// 1 when the face with the face normal through p is turned away (inline). Original bug, kept (also in DrawMesh, DrawTriangles
// and FacesCamera): with the driver's projection off (state 2) the points are places on the screen, but they are still
// compared with the camera's place in the last object's space; such a polygon needs a two-sided material to be drawn for
// certain (the game's fade has a one-sided one)
inline int BackFace(const Vec3 &p)
{
    if (g_perspective_proj) {
        float d = g_face_normal_vec.Dot(*(const Vec3 *)g_viewer_to_object.m[3]);
        if (p.Dot(g_face_normal_vec) < d) {
        } else {
            return 1;
        }
    } else if (!(g_face_normal_vec.z > 0)) {
        return 1;
    }
    return 0;
}
// The polygon to the screen (inline). The next pointer through t and an equal-arm ?:: a temporary referenced in the
// loop raises p's register priority (p 34 -> 50, above the alpha loop's p), so p takes esi and this is reloaded into
// ebx after the loop as in the original
inline void ProjectAll()
{
    ::Vertex *p = g_current_chain;
    do {
        ProjectVertex(p);
        ::Vertex *t = p->next;
        p = t ? t : t;
    } while (p);
}

// orig 0x1000C9A0 (vtable slot 0x94): one polygon of n vertices, counted before the wireframe check (wireframe: a line
// strip). Culled or flat-lit as DrawTriangles by its first three vertices; each vertex's colour is then multiplied by
// its own, its alpha its own. Held back with vertex alpha (alpha mode 2), the colours are scaled by the alpha of the
// vertex after the last one, read past the array (kept), else by the material's. Original bug, kept: the material's
// alpha so only darkens a polygon, it doesn't make it more transparent (the particles' smoke with SetBlend(4, 5) in the
// race). The face normal is written out here (as FaceNormal, its normalisation would stay a call) and the colour
// product goes through operator* and Copy, the work vertex's colour through a reference (one address for the product
// and the copy). The deferred path's alpha choice is a float local before the chain head's load
void Device::DrawPolygon(const GVertex *v, int n)
{
    if (!v || n < 3 || error) return;
    stats[0]++;
    if (g_wireframe) {
        DrawLineStrip(v, n);
        return;
    }
    if (g_drop_back_faces_on || g_effective_shading == 1) {
        Vec3V c = Cross(v[1].pos - v[0].pos, v[2].pos - v[0].pos);
        memcpy(&g_face_normal_vec, &c, sizeof c);
        NormalizeChecked(g_face_normal_vec);
        if (g_drop_back_faces_on && BackFace(v->pos)) return;
        if (g_effective_shading == 1) LightFace(v);
    }
    g_cull_either_mask = 0;
    g_clip_both = 0xFFFFFFFF;
    g_vtx_pool_obj.Reset();
    g_current_chain = g_vtx_pool_obj.mark;
    g_work_v = g_vtx_pool_obj.Alloc(n);
    for (int j = n; j > 0; j--, v++) {
        TransformVertex(g_work_v, v->pos);
        g_cull_either_mask |= g_work_v->clip;
        g_clip_both &= g_work_v->clip;
        ShadeVertex(v);
        g_work_v->a = material->alpha * 255.0f;
        if (g_tex_mode) {
            g_work_v->uv[0] = v->uv[0];
            g_work_v->uv[1] = v->uv[1];
        }
        Vec3 &c = g_work_v->color;
        c.Copy(c * v->color);
        g_work_v->a = v->a * 255.0f;
        g_work_v++;
    }
    if (g_clip_both) return;
    if (g_cull_either_mask) {
        stats[5]++;
        if (!ClipPolygon(&g_current_chain, g_cull_either_mask)) return;
    }
    ProjectAll();
    ::Vertex *p;
    stats[2]++;
    if (g_defer_alpha) {
        float a = g_alpha_type == 2 ? v->a : material->alpha;
        p = g_current_chain;
        do {
            p->color.Scale(a);
            p = p->next;
        } while (p);
        g_vtx_pool_obj.Keep();
        g_trans_store.Add(g_current_chain, 2, material);
    } else {
        DrawFan(g_current_chain);
    }

}

// ---- vdsprite (orig 0x1000CF20)
// Two objects nothing refers to, with empty inline constructor and destructor
struct Unknown1000CF20 {
    Unknown1000CF20() {}
    ~Unknown1000CF20() {}
};
Unknown1000CF20 g_unref_2780C;     // initialiser orig 0x1000CF20
Unknown1000CF20 g_unreferenced_2A8CC;     // initialiser orig 0x1000CF60

// The game's sprite as DrawSprite takes it
struct Sprite {
    int material;               // +0x00 (not read; SpriteQuad, spritequad.h, has the pointer and 4 unused bytes at the end)
    GVertex tl;                 // +0x04
    GVertex br;                 // +0x3C
    float w;                    // +0x74
};

// orig 0x1000CFA0 (vtable slot 0xA8): a screen rectangle from tl to br, cut to the viewport with its texture coordinates
// (x first, then y), as two triangles or one held-back quad. z = 1 - 1/w within 1e-4..1, w 1; colour and alpha all the
// alpha * 255. The corners are plain static float arrays (no guard). The colour through a reference, x, y, z: the loop's
// pointer then starts at color.z with the stores in the original's order.
void Device::DrawSprite(const void *qp)
{
    const Sprite *quad = (const Sprite *)qp;
    static float tex_uv[2][2];
    static float sp[2][3];
    if (!quad || !image) return;
    sp[0][0] = quad->tl.pos.x; sp[0][1] = quad->tl.pos.y; sp[0][2] = quad->tl.pos.z;
    sp[1][0] = quad->br.pos.x; sp[1][1] = quad->br.pos.y; sp[1][2] = quad->br.pos.z;
    tex_uv[0][0] = quad->tl.uv[0].u; tex_uv[0][1] = quad->tl.uv[0].v;
    tex_uv[1][0] = quad->br.uv[0].u; tex_uv[1][1] = quad->br.uv[0].v;
    for (int k = 0; k < 2; k++) {
        float *p0 = sp[0], *p1 = sp[1], *t0 = tex_uv[0], *t1 = tex_uv[1];
        if (p0[k] > (&g_window_upper.x)[k]) return;
        if (p1[k] < (&g_window_min.x)[k]) return;
        if (p0[k] < (&g_window_min.x)[k]) {
            float t = ((&g_window_min.x)[k] - p0[k]) / (p1[k] - p0[k]);
            t0[k] = (t1[k] - t0[k]) * t + t0[k];
            p0[k] = (&g_window_min.x)[k];
        }
        if (p1[k] > (&g_window_upper.x)[k]) {
            float t = ((&g_window_upper.x)[k] - p1[k]) / (p1[k] - p0[k]);
            t1[k] = (t1[k] - t0[k]) * t + t1[k];
            p1[k] = (&g_window_upper.x)[k];
        }
    }
    if (sp[1][0] - sp[0][0] <= 0) return;
    if (sp[1][1] - sp[0][1] <= 0) return;
    g_vtx_pool_obj.Reset();
    ::Vertex *v = g_vtx_pool_obj.AllocS(4);
    float z = 1.0f - 1.0f / quad->w;
    if (z < 1e-4f) z = 1e-4f;
    else if (z > 1.0f) z = 1.0f;
    v[0].z = v[1].z = v[2].z = v[3].z = z;
    v[0].x = sp[0][0]; v[0].y = sp[0][1]; v[0].w = 1.0f;
    v[1].x = sp[1][0]; v[1].y = sp[0][1]; v[1].w = 1.0f;
    v[2].x = sp[1][0]; v[2].y = sp[1][1]; v[2].w = 1.0f;
    v[3].x = sp[0][0]; v[3].y = sp[1][1]; v[3].w = 1.0f;
    v[0].uv[0].u = tex_uv[0][0]; v[0].uv[0].v = tex_uv[0][1];
    v[1].uv[0].u = tex_uv[1][0]; v[1].uv[0].v = tex_uv[0][1];
    v[2].uv[0].u = tex_uv[1][0]; v[2].uv[0].v = tex_uv[1][1];
    v[3].uv[0].u = tex_uv[0][0]; v[3].uv[0].v = tex_uv[1][1];
    float a = (g_alpha_type == 2 ? quad->tl.a : material->alpha) * 255.0f;
    for (int i = 0; i < 4; i++) {
        Vec3 &c = v[i].color;
        c.x = a;
        c.y = a;
        c.z = a;
        v[i].a = a;
    }
    if (g_defer_alpha) {
        g_vtx_pool_obj.Keep();
        g_trans_store.AddS(v, 0, material);
    } else {
        AddTriangle(&v[0], &v[1], &v[2]);
        AddTriangle(&v[0], &v[2], &v[3]);
    }
}

// orig 0x1000D540: back to the start of the newest block
void VertexPool::Rewind()
{
    mark = next = newest;
    left = block_size;
    used = 0;
}

// orig 0x1000D560: the held-back polygons, sorted, the largest key first (of equal keys, as pictures placed straight on
// the screen have, the last added first, so it ends up below: original bug, kept), each with its material: kind 0 as
// two triangles of its four vertices, kinds 1 and 2 as a fan (the chain gathered into g_fan first)
void AlphaList::Draw(Device *dev)
{
    int n = end - begin;
    if (!n) return;
    Sort();
    AlphaEntry **p = order + n;
    for (int k = n; k > 0; k--) {
        AlphaEntry *e = *--p;
        switch (e->kind) {
        case 0:
            dev->SetMaterial(e->material);
            AddTriangle(e->verts, e->verts + 1, e->verts + 2);
            AddTriangle(e->verts, e->verts + 2, e->verts + 3);
            break;
        case 1:
        case 2: {
            dev->SetMaterial(e->material);
            int m = 0;
            for (::Vertex *v = e->verts; v; v = v->next) g_fan[m++] = v;
            for (int i = 1; i < m - 1; i++) AddTriangle(g_fan[0], g_fan[i], g_fan[i + 1]);
            break;
        }
        }
    }
}

// orig 0x1000D650: order sorted by key, a radix sort (the low byte into sorted, then the high byte back); each digit's
// start is a running pointer (an expression of next[d] rereads it)
void AlphaList::Sort()
{
    AlphaEntry *b = begin;
    int n = end - b;
    if (!n) return;
    AlphaEntry **o = order;
    for (int i = 0; i < n; i++) *o++ = b++;
    int count[256];
    AlphaEntry **next[256];
    AlphaEntry **e, **q;
    int k, d;
    memset(count, 0, sizeof count);
    e = order;
    for (k = n; k; k--, e++) count[(*e)->key & 0xFF]++;
    q = sorted;
    next[0] = q;
    for (d = 0; d < 255; d++) {
        q += count[d];
        next[d + 1] = q;
    }
    e = order;
    for (k = n; k; k--, e++) *next[(*e)->key & 0xFF]++ = *e;
    memset(count, 0, sizeof count);
    e = sorted;
    for (k = n; k; k--, e++) count[(*e)->key >> 8]++;
    q = order;
    next[0] = q;
    for (d = 0; d < 255; d++) {
        q += count[d];
        next[d + 1] = q;
    }
    e = sorted;
    for (k = n; k; k--, e++) *next[(*e)->key >> 8]++ = *e;
}

// Not in d3d.vd: a function nothing called, dropped by the linker (name and body unknown). The runtime's crt0dat comes
// right after ftol in the original's runtime order, and its imports (ExitProcess, TerminateProcess, GetCurrentProcess)
// right after exsup's in the hint/name table: a reference to a crt0dat name after this file's __ftol. This stand-in has
// only that reference.
void UnreferencedExit()
{
    exit(0);
}
