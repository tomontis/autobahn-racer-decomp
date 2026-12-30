// Matching decompilation: the 3DGE's mesh object node (3D engine, /O2 /G6 like nodes3dge.cpp; orig 0x45CA50-0x45CFBF: a
// node holding a mesh and a LOD list, and its render with the wireframe's statics). Visual C++ 6.0 SP4, compared with
// ar.bin by tools/matching/cmpfn.py.

#include <math.h>
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "color.h"
#include "color3.h"
#include "matrix.h"
#include "material.h"
#include "gvertex.h"
#include "extent.h"
#include "mesh.h"
#include "node.h"
#include "device.h"
#include "lodlist.h"
#include "meshvertex.h"
#include "meshface.h"
#include "objectnode.h"
#include "fog.h"
#include "scene.h"

#include "vecfuncs.h"
inline float Len(const Vec3 &v) { return (float)sqrt(LenSq(v)); }
// The distance between two points: the difference written member by member into the length's argument (an inline
// operator- returning a local copies it into a second temporary first)
inline float Dist(const Vec3 &a, const Vec3 &b)
{
    Vec3 d;
    d.x = a.x - b.x;
    d.y = a.y - b.y;
    d.z = a.z - b.z;
    return Len(d);
}
// The engine's immediate-mode vertex (0x38 bytes); here its constructor and destructor are inline (the static is
// not built by a call, and its atexit clean-up is a bare ret)
inline GVertex::GVertex() {}
inline GVertex::~GVertex() {}
struct Device;
struct Camera;

struct Node;

// orig 0x45CA50: an empty mesh and an empty LOD list
ObjectNode::ObjectNode()
{
    type = 4;
    mesh = new Mesh;
    lods = new LodList;
}

// orig 0x45CAD0
ObjectNode::ObjectNode(int nverts, int nfaces)
{
    type = 4;
    mesh = new Mesh(nverts, nfaces);
    lods = new LodList;
}

// orig 0x45CB40 (its scalar deleting destructor is orig 0x45CAB0). The LOD list's entries would not be freed, but there
// never are any.
ObjectNode::~ObjectNode()
{
    delete mesh;
    delete lods;
}

// orig 0x45CB90: an instance of src: its mesh and LOD list shared, its name copied. Original bug, kept: the node's own
// mesh and list from the constructor leak, and both nodes' destructors delete the shared ones
void ObjectNode::Instance(const ObjectNode *src)
{
    mesh = src->mesh;
    lods = src->lods;
    name = src->name.c_str();
    Prepare();
}

// orig 0x45CBD0: the mesh's flags and bounds
int ObjectNode::Prepare()
{
    mesh->CalcBounds();
    ext = mesh->ext;
    return 1;
}

// 0x5D3BC0-0x5D3BC7: 8 bytes nothing refers to between lists3dge's vertex buffer and Render's statics; lower-case hex
// for a hash bucket below the guard's (407)
int g_unused_5d3bc0[2];

// orig 0x45CC20: render mode 0 draws nothing, 1 a white wireframe (line strips with the static material and vertex;
// their atexit clean-ups are orig 0x45CFB0 and 0x45CFA0), 2 the solid mesh after adding the lights whose mask
// overlaps the node's and whose sphere (if limited) reaches it; any other mode a wireframe without the object
// matrix. The mesh is the LOD entry for the camera distance or the node's own; 0 when the box is off screen. Then
// the debug overlays the scene's mask allows. The face loop steps a pointer (indexed, VC6 keeps an offset local)
int ObjectNode::Render(Device *dev, Node *camera)
{
    if (!dev || !camera) return 0;
    switch (render_mode) {
    case 0:
        return 1;
    case 1:
        dev->SetObjectMatrix(&world);
        break;
    case 2:
        dev->SetObjectMatrix(&world);
        dev->ClearLights();
        for (Node *l = ((Scene *)scene)->light_list; l; l = l->render_next) {
            if (light_mask & l->light_mask) {
                if (!(l->ext.flags & 2) || Dist(l->world.t, world.t) < l->ext.radius + ext.radius) dev->AddLight(l);
            }
        }
        break;
    }
    float dist = Dist(world.t, camera->world.t);
    Mesh *m = (Mesh *)lods->Select(dist);
    if (!m) m = mesh;
    if (!ext.Visible(dev, (Camera *)camera)) return 0;
    ((Scene *)scene)->drawn++;
    if (render_mode == 2) {
        dev->DrawMesh(m);
    } else {
        static Material wiremat;    // named for its hash bucket: after the guard's, before v's (the original's order)
        dev->SetMaterial(&wiremat);
        static GVertex v;
        v.c.r = 1.0f;
        v.c.g = 1.0f;
        v.c.b = 1.0f;
        MeshFace *f = m->faces;
        for (int i = 0; i < m->nfaces; i++, f++) {
            dev->Begin(3);
            for (int k = 0; k < f->n; k++) {
                v.pos = f->v[k]->pos;
                dev->Vertex(&v);
            }
            v.pos = f->v[0]->pos;
            dev->Vertex(&v);
            dev->Vertex(0);
        }
    }
    int dbg = ((Scene *)scene)->debug_mask & debug_draw;
    if (dbg & 1) ext.DrawBox(dev);
    if (dbg & 2) ext.DrawSphere(dev);
    if (dbg & 4) DrawAxes(dev, 2.0f);
    if (dbg & 0x20) DrawPivotAxes(dev, 2.0f);
    if (dbg & 8) {
        Color3 c;
        c.r = 1.0f;
        c.g = 0.4f;
        c.b = 0.4f;
        m->DrawVertexNormals(dev, &c, 1.0f);
    }
    if (dbg & 0x10) {
        Color3 c;
        c.r = 0.5f;
        c.g = 0.5f;
        c.b = 0.9f;
        m->DrawFaceNormals(dev, &c, 1.0f);
    }
    return 1;
}
