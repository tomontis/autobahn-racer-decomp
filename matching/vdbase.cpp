// Matching decompilation: d3d.vd's base classes, the object at orig 0x100156B0-0x10015A67: the texture manager base's
// binding list clean-up, the immediate-mode vertex buffer (a global array), the device base's constructor and its Begin
// / Vertex / MaxVertices, a texture binding's constructor and the fog settings' constructor. Visual C++ 6.0 SP4 /O2
// /G6, compared with d3d.vd by tools/matching/cmpfn.py.
#include <windows.h>
#include "image.h"
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "texture.h"
#include "vdnode.h"
#include "vddevice.h"
#include "fog.h"

#include "vdlist.h"
#include "vdtexmgr.h"
// The game's vertex as the driver keeps it (0x38 bytes). Named members: the copy then moves the first ten words one
// by one, as the original (an array of ten floats is copied by a loop)
struct GVertex {
    float x, y, z;              // +0x00
    float nx, ny, nz;           // +0x0C
    float r, g, b, a;           // +0x18
    Vec2 uv[2];                 // +0x28
};
struct Device;
struct TexRec;
// The table right before Binding's vtable in the original's .rdata (0x10017C60, ar.bin's textures3dge.cpp g_mip_pixels)
// is the dropped texture member's (vdtexture.cpp).

// orig 0x100156B0: deletes the bindings. As in the original: the next one is read after Remove has cleared it, so only
// the first is deleted
void TexMgrBase::DeleteBindings()
{
    Binding *n = bindings.head;
    while (n) {
        bindings.Remove(n);
        Binding *next = (Binding *)n->next;
        delete n;
        n = next;
    }
}

int g_imm_count;                        // 0x10034660 the vertices in the buffer
GVertex g_imm_buffer[0x400];            // 0x10034668 (initialiser orig 0x10015720)
int g_imm_mode = 0;                     // 0x10042668 the primitive begun, 0 none (= 0: after the hashed ones)
GVertex *g_imm_next = 0;                // 0x1004266C (= 0, as g_imm_mode)

struct Image;
struct Mode;
struct DevRec;
struct Material;
struct Fog;
struct Matrix;
struct GVertex;

// orig 0x100157A0
DeviceBase::DeviceBase() {}

// orig 0x100157E0 (vtable slot 0xA0): the buffer's size
int DeviceBase::MaxVertices() { return 0x400; }

// orig 0x100157F0 (vtable slot 0x98): starts a primitive (1 points, 2 lines, 3 line strip, 4 triangles, 5 strip, 6 fan,
// 7 polygon)
void DeviceBase::Begin(int prim)
{
    g_imm_count = 0;
    g_imm_next = g_imm_buffer;
    g_imm_mode = prim;
}

// orig 0x10015810 (vtable slot 0x9C): a vertex of the primitive, or 0 to end it: the buffer is drawn by the method of its
// kind. Points are drawn one at a time; a full buffer ends the primitive. Every drawing case clears the mode and
// returns itself and case 1 breaks to the same two statements after the switch: VC6 then keeps 0 in a register
// and gives case 1 a tail of its own (a shared one after the switch makes 0 an immediate; per-case returns for
// case 1 too merge its tail into case 2's)
void DeviceBase::Vertex(const GVertex *v)
{
    if (!v) {
        switch (g_imm_mode) {
        default:
            return;
        case 1:
            break;
        case 2:
            DrawLines(g_imm_buffer, g_imm_count);
            g_imm_mode = 0;
            return;
        case 3:
            DrawLineStrip(g_imm_buffer, g_imm_count);
            g_imm_mode = 0;
            return;
        case 4:
            DrawTriangles(g_imm_buffer, g_imm_count);
            g_imm_mode = 0;
            return;
        case 5:
            DrawTriStrip(g_imm_buffer, g_imm_count);
            g_imm_mode = 0;
            return;
        case 6:
            DrawTriFan(g_imm_buffer, g_imm_count);
            g_imm_mode = 0;
            return;
        case 7:
            DrawPolygon(g_imm_buffer, g_imm_count);
            g_imm_mode = 0;
            return;
        }
        g_imm_mode = 0;
        return;
    }
    if (g_imm_mode != 1) {
        if (g_imm_mode > 1 && g_imm_mode <= 7) {
            *g_imm_next++ = *v;
            if (++g_imm_count >= 0x400)
                Vertex(0);
        }
    } else
        DrawPoints(v, 1);
}

// orig 0x100159C0: tex's link to rec on dev, with the texture manager's preferred format
Binding::Binding(Texture *t, Device *dev, TexRec *r)
{
    tex = t;
    rec = r;
    width = t->width;
    height = t->height;
    format = ((TexMgrBase *)dev->texmgr)->PreferredFormat(t);
    tex->driver = this;
}

// orig 0x10015A30: written (the deleting destructor calls it); its own vtable store is dropped as dead, the Node's stays
Binding::~Binding() {}

// orig 0x10015A40: grey, off, from 0.5 to 1, density 0.005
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
