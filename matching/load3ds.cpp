// Matching decompilation: the 3DGE's Autodesk 3DS loader (3D engine, /Ox /G6 /Oa: no function-level COMDATs, so the
// original keeps its five identical Chunk_Walk wrappers and Chunk_Ignore apart, where /O2's /Gy lets the linker fold
// them; orig 0x461EB0-0x46414F: the keyframer record, the chunk handlers, the chunk walk, the loading and the loader's
// constructor, then its scalar deleting destructor at the object's end). The loader's destructor, lookups and key
// interpolation are a second object, load3dskeys.cpp. Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py.
//
// The parser is table driven: Chunk_Walk reads each chunk's header from the global stream and calls the handler
// registered for its id (the table at orig 0x486430); all parser state is in this file's globals.
#include <string.h>
#include <math.h>
#include <iostream.h>
#include <fstream.h>
#include "image.h"
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "color3.h"
#include "matrix.h"
#include "material.h"
#include "texture.h"
#include "extent.h"
#include "mesh.h"
#include "node.h"
#include "meshvertex.h"
#include "meshface.h"
#include "objectnode.h"
#include "camera.h"
#include "light.h"
#include "fog.h"
#include "scene.h"
#include "lstream.h"
#include "texturelist.h"

// Vec3's members that the original has expanded in place in this file (vec3.h)
inline Vec3::Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
inline Vec3 Vec3::operator+(const Vec3 &v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
inline Vec3 Vec3::operator-(const Vec3 &v) const { return Vec3(x - v.x, y - v.y, z - v.z); }
// the difference built by the out-of-line Set (Chunk_MeshMatrix; Chunk_Pivot needs operator-'s constructor form)
inline Vec3 Vec3::Sub(const Vec3 &v) const { Vec3 r; r.Set(x - v.x, y - v.y, z - v.z); return r; }
#include "vecfuncs.h"
#include "sceneloader.h"
#include "quat.h"
#include "loader3ds.h"
#include "mathmatrix.h"

void Chunk_ReadName();                                      // defined below (orig: see there)

// orig 0x461EB0: kind 4, no node, no parent, no tracks (with the 0xFFFF stores last VC6 reuses the zero's register for
// 0xFFFF)
Node3DS::Node3DS()
{
    node = 0;
    kind = 4;
    id = 0xFFFE;
    parent = 0xFFFF;
    unused5c = 0xFFFF;
    pivot.x = pivot.y = pivot.z = 0;
    unused60 = 0;
    pos_track = 0;
    rot_track = 0;
    roll_track = 0;
    fov_track = 0;
}

// The two global objects with constructors and destructors (both empty) defined here: their start-up code is orig
// 0x461F00-0x461F7F (per object a dynamic initialiser, the constructor call, the atexit registration and the
// destructor call; nothing tells which object is which)
Color3 g_cur_color;             // orig 0x5D43F0 the last COLOR_F chunk
Vec3 g_lights_offset;        // orig 0x5D4388 added to the lights' positions; nothing sets it, so it is always 0

// The parser's state
char g_obj_name[256];           // orig 0x5D4400 the last name read (no bounds check)
float g_multiply;         // orig 0x5D4504
Material *g_mat_ptr;       // orig 0x5D43A0 the material being read
int g_mat_translucent;            // orig 0x5D43A4 an alpha texture or transparency seen
Node3DS *g_rec_cur;             // orig 0x5D43E8 the record being read
int g_uv_count;                 // orig 0x5D4500
Vec3 *g_3ds_mesh_points;              // orig 0x5D4398 the mesh's vertices
Vec2 *g_uv_coords;                // orig 0x5D43FC
int g_unused_5D4358_a[12];  // orig 0x5D4358 nothing refers to it
int g_unused_mat_5D4394;    // orig 0x5D4394 nothing refers to it
// zero-initialised: after the uninitialised in .bss (by name), in definition order (orig 0x5D451C-0x5D4557)
lstream *g_stream = 0;       // orig 0x5D451C the file being loaded
ObjectNode *g_object = 0;    // orig 0x5D4520 the object node being built
unsigned short *g_faces = 0; // orig 0x5D4524 a, b, c, flags per face
Material **g_face_mats = 0;  // orig 0x5D4528
Scene *g_scene = 0;          // orig 0x5D452C
int g_depth = 0;             // orig 0x5D4530 the chunk nesting depth
int g_mat_additive = 0;      // orig 0x5D4534
Track *g_track = 0;          // orig 0x5D4538 the track being read
float g_inner_range = 0;     // orig 0x5D453C
// File-static: VC6 keeps a static global that the file never takes the address of in a register like a local and copies
// it to a callee-saved register before a call that could change it (Chunk_Vertices: the count in eax for the store and
// the size, `mov esi,eax` for new[]'s count); an extern global's stored value is propagated instead (the count straight
// into esi). Same .bss offset (the hash runs over the bare identifier either way).
static int g_nverts = 0;     // orig 0x5D4540
int g_nfaces = 0;            // orig 0x5D4544
Loader3DS *g_loader = 0;     // orig 0x5D4548 the loader running
float g_outer_range = 0;     // orig 0x5D454C a light's or camera's far range
unsigned short g_node_id = 0; // orig 0x5D4550 the keyframer node's id
int g_in_target = 0;         // orig 0x5D4554 inside a target track

void Chunk_Walk(int end);                                   // orig 0x463DC0
// A chunk id's handler
struct ChunkHandler {
    unsigned int id;        // 0xFFFFFFFF ends the table
    void (*fn)(int end);
    const char *name;
};
extern ChunkHandler g_chunks[];

// orig 0x461F80: chunk A300, a map's file name
void Chunk_MapName(int end)
{
    Chunk_ReadName();
}

// orig 0x461F90: a NUL-terminated name into the global buffer
void Chunk_ReadName()
{
    char *p = g_obj_name;
    do {
        g_stream->Read((char *)p, 1);
    } while (*p++);
}

// orig 0x461FB0: chunk 0010 COLOR_F
void Chunk_ColorF(int end)
{
    Color3 c;
    g_stream->Read((char *)&c, 12);
    g_cur_color = Color3(c.r, c.g, c.b);
}

// orig 0x462000: chunk 465A, a light's outer range
void Chunk_OuterRange(int end)
{
    g_stream->Read((char *)&g_outer_range, 4);
}

// orig 0x462020: chunk 4659, the inner range
void Chunk_InnerRange(int end)
{
    g_stream->Read((char *)&g_inner_range, 4);
}

// orig 0x462040: chunk 465B, the multiplier
void Chunk_Multiplier(int end)
{
    g_stream->Read((char *)&g_multiply, 4);
}

// orig 0x462060: chunk 2200 FOG: the planes read and ignored; the colour sub-chunk (0.5 grey without one) becomes
// the scene's fog colour
void Chunk_Fog(int end)
{
    float planes[4];
    g_stream->Read((char *)planes, 16);
    g_cur_color.r = 0.5f;
    g_cur_color.g = 0.5f;
    g_cur_color.b = 0.5f;
    Chunk_Walk(end);
    (Color3 &)g_scene->fog = g_cur_color;
}

// orig 0x4620D0: chunk 2201 USE_FOG
void Chunk_UseFog(int end)
{
    g_scene->fog.mode = 1;
}

// orig 0x4620E0: chunks 0002 / 3D3E, the version (read and ignored)
void Chunk_Version(int end)
{
    int v;
    g_stream->Read((char *)&v, 4);
}

// orig 0x462100: a container chunk
void Chunk_Container(int end)
{
    Chunk_Walk(end);
}

// orig 0x462110: chunk AFFF MATERIAL: the blend from what its sub-chunks saw (additive and transparent: alpha-add)
void Chunk_Material(int end)
{
    g_mat_ptr = new Material;
    g_mat_additive = 0;
    g_mat_translucent = 0;
    Chunk_Walk(end);
    g_loader->materials.AddHead(g_mat_ptr);
    switch (g_mat_additive * 2 | g_mat_translucent) {
    case 1:
        g_mat_ptr->SetBlend(4, 5);
        break;
    case 2:
        g_mat_ptr->SetBlend(1, 1);
        break;
    case 3:
        g_mat_ptr->SetBlend(4, 1);
        break;
    default:
        g_mat_ptr->SetBlend(1, 0);
        break;
    }
}

// orig 0x462200: chunk A000, the material's name
void Chunk_MatName(int end)
{
    Chunk_ReadName();
    g_mat_ptr->name = g_obj_name;
}

// orig 0x462220: chunk A020, the diffuse colour: the sub-chunk's header skipped, its COLOR_24 read
void Chunk_MatDiffuse(int end)
{
    unsigned char rgb[3];
    g_stream->Seek(6, 1);
    g_stream->Read(rgb, 3);
    g_mat_ptr->diffuse = Color3(rgb[0] * (1.0f / 255), rgb[1] * (1.0f / 255), rgb[2] * (1.0f / 255));
}

// orig 0x4622B0: chunk A200, texture map 1 (the file in the loader's texture path)
void Chunk_TexMap(int end)
{
    char path[256];
    Chunk_Walk(end);
    strcpy(path, g_loader->path);
    strcat(path, g_obj_name);
    Texture *t = g_loader->textures->Load(path);
    g_mat_ptr->texture = t;
    switch (t->format) {
    case 0xF:
    case 0x11:
    case 0x20:
        g_mat_translucent = 1;
    }
}

// orig 0x462360: chunk A33A, texture map 2 (the second stage)
void Chunk_TexMap2(int end)
{
    char path[256];
    Chunk_Walk(end);
    strcpy(path, g_loader->path);
    strcat(path, g_obj_name);
    g_mat_ptr->texture2 = g_loader->textures->Load(path);
    g_mat_ptr->flags |= 0x10;
    switch (g_mat_ptr->texture2->format) {
    case 0xF:
    case 0x11:
    case 0x20:
        g_mat_translucent = 1;
    }
}

// orig 0x462420: chunk A210, the opacity map: the diffuse texture made 32-bit, the opacity image's 8-bit pixels
// copied into its alpha bytes
void Chunk_OpacityMap(int end)
{
    char path[256];
    Chunk_Walk(end);
    strcpy(path, g_loader->path);
    strcat(path, g_obj_name);
    Texture *tex = g_mat_ptr->texture;
    if (!tex) return;
    tex->Convert(0x20);
    Texture *op = new Texture(path, 9, tex->flags);
    op->Resize(tex->width, tex->height);
    unsigned char *dst = tex->pixels;
    unsigned char *src = op->pixels;
    for (int n = tex->pixel_count; n > 0; n--) {
        dst[3] = *src;
        src++;
        dst += 4;
    }
    g_mat_translucent = 1;
    delete op;
}

// orig 0x462520: chunk A081, two-sided
void Chunk_TwoSided(int end)
{
    g_mat_ptr->flags |= 2;
}

// orig 0x462530: chunk A100, the shading: 1 flat, otherwise gouraud
void Chunk_Shading(int end)
{
    char c[2];
    g_stream->Read((char *)&c[0], 1);
    g_stream->Read((char *)&c[1], 1);
    switch (c[0]) {
    case 1:
        g_mat_ptr->SetShade(1);
        break;
    default:
        g_mat_ptr->SetShade(2);
    }
}

// orig 0x462580: chunk A050, the transparency in percent (its INT_PERCENTAGE sub-chunk read in shorts)
void Chunk_Transparency(int end)
{
    short id, len0, len1, pct;
    g_stream->Read((char *)&id, 2);
    g_stream->Read((char *)&len0, 2);
    g_stream->Read((char *)&len1, 2);
    g_stream->Read((char *)&pct, 2);
    if (pct) {
        pct = 100 - pct;
        g_mat_translucent = 1;
        g_mat_ptr->SetAlphaMode(1);
        g_mat_ptr->alpha = pct / 100.0f;      // a division: the reciprocal's own constant (orig 0x475A14), not 0.01f's
    }
}

// orig 0x462620: chunk A083, additive
void Chunk_Additive(int end)
{
    g_mat_additive = 1;
}

// orig 0x462630: chunk 4000, a named object: a record of kind 6 until its sub-chunk tells. Original bug,
// kept: an object without a mesh, light or camera chunk keeps node 0, and Load's AttachTo crashes on it
void Chunk_Object(int end)
{
    Chunk_ReadName();
    g_rec_cur = new Node3DS;
    g_rec_cur->name = g_obj_name;
    g_rec_cur->kind = 6;
    Chunk_Walk(end);
    g_loader->records.AddHead(g_rec_cur);
}

// orig 0x4626E0: chunk 4700, a camera: its position, target and roll read and ignored, the lens made the zoom. Original
// bug, kept: the lens length (mm) is used as the field of view in degrees; the camera's field-of-view track replaces it
// (all the game's files have one). (The parentheses keep VC6 from folding the two constants); the far range from its
// sub-chunk (1000 without one)
void Chunk_Camera(int end)
{
    Camera *cam = new Camera;
    cam->name = g_rec_cur->name.c_str();
    g_loader->cameras.AddHead(cam);
    g_rec_cur->node = cam;
    g_rec_cur->kind = 3;
    float pos[3], target[3], roll, lens;
    g_stream->Read((char *)pos, 12);
    g_stream->Read((char *)target, 12);
    g_stream->Read((char *)&roll, 4);
    g_stream->Read((char *)&lens, 4);
    cam->SetZoom(1.0f / (float)tan((lens * 3.1415927f / 180.0f) * 0.5f));   // pi / 180 folded: its own constant (orig 0x47734C)
    g_inner_range = 0;
    g_outer_range = 1000.0f;
    Chunk_Walk(end);
    cam->SetFar(g_outer_range);
}

// orig 0x462820: chunk 4720, the camera's ranges (the near one unused)
void Chunk_CameraRanges(int end)
{
    g_stream->Read((char *)&g_inner_range, 4);
    g_stream->Read((char *)&g_outer_range, 4);
}

void Chunk_SwapVec(Vec3 *v);
void Chunk_SwapMatrix(float *m);

// orig 0x462850: chunk 4600, a light: a white point light of range 300 and intensity 2.2 * 1.8 unless its
// sub-chunks say otherwise, moved by the light offset
void Chunk_Light(int end)
{
    PointLight *light = new PointLight;
    light->name = g_rec_cur->name.c_str();
    Vec3 p;
    g_stream->Read((char *)&p, 12);
    Chunk_SwapVec(&p);
    light->pos = p;
    g_cur_color = Color3(1.0f, 1.0f, 1.0f);
    g_inner_range = 100.0f;
    g_outer_range = 300.0f;
    g_multiply = 2.2f;
    Chunk_Walk(end);
    light->color = g_cur_color;
    light->SetRange(g_outer_range);
    light->SetIntensity(g_multiply * 1.8f);
    light->pos = g_lights_offset + light->pos;
    g_rec_cur->node = light;
    g_rec_cur->kind = 1;
    g_loader->lights.AddHead(light);
}

// orig 0x4629F0: from 3DS axes to the engine's, (x, y, z) -> (-x, z, -y)
void Chunk_SwapVec(Vec3 *v)
{
    *v = Vec3(-v->x, v->z, -v->y);
}

// orig 0x462A20: chunk 4100, a triangle mesh: the object node and its mesh from the vertex, face, mapping and material
// sub-chunks (the faces' winding reversed by the axis swap); an empty one keeps its parse buffers. Both face loops walk
// an explicit face pointer, fp++ as the body's last statement (with a reference per index, VC6 ranks its
// strength-reduced face pointer above f.v: the face pointer in edx, the zero in ebx), and the flags word is an int
// (unsigned short adds and eax,0xffff after the zero-extending load)
void Chunk_TriMesh(int end)
{
    g_uv_count = 0;
    g_nfaces = 0;
    g_nverts = 0;
    g_3ds_mesh_points = 0;
    g_faces = 0;
    g_uv_coords = 0;
    g_face_mats = 0;
    Chunk_Walk(end);
    g_object = new ObjectNode(g_nverts, g_nfaces);
    g_object->name = g_rec_cur->name.c_str();
    if (g_nverts && g_nfaces) {
        Matrix *rot = &g_object->rot;
        *rot = ScaleMatrix(1.0f, 1.0f, 1.0f);
        Mesh *mesh = g_object->mesh;
        int i;
        for (i = 0; i < g_nverts; i++) mesh->verts[i].pos = g_3ds_mesh_points[i];
        MeshFace *fp = mesh->faces;
        for (i = 0; i < g_nfaces; i++) {
            fp->v[0] = &mesh->verts[g_faces[i * 4 + 2]];
            fp->v[1] = &mesh->verts[g_faces[i * 4 + 1]];
            fp->v[2] = &mesh->verts[g_faces[i * 4]];
            fp->material = g_face_mats[i];
            fp++;
        }
        if (g_uv_count) {
            fp = mesh->faces;
            for (i = 0; i < mesh->nfaces; i++) {
                for (int k = 0; k < fp->n; k++) {
                    int vi = fp->v[k] - mesh->verts;
                    fp->uv[0][k].u = g_uv_coords[vi].u;
                    fp->uv[0][k].v = -g_uv_coords[vi].v;
                }
                int flags = g_faces[i * 4 + 3];
                fp->WrapUV(0, flags & 8, flags & 0x800);    // no file of the game sets either flag; 0x800 may be a slip for 0x10, which nearly every face has
                fp++;
            }
        }
        mesh->CalcNormals();
        g_object->Prepare();
        g_rec_cur->node = g_object;
        g_rec_cur->kind = 0;
        g_loader->objects.AddHead(g_object);
        delete g_face_mats;
        delete g_faces;
        delete[] g_3ds_mesh_points;
        delete[] g_uv_coords;
    } else {
        g_rec_cur->node = g_object;
        g_rec_cur->kind = 0;
        g_loader->objects.AddHead(g_object);
    }
}

// orig 0x462D80: chunk 4160, the object's local axes: the vertices moved into its frame, v' = (v - pos) * rot^-1 (the
// transpose, made orthonormal: the inverse only of a pure rotation). The difference comes back by value from an inline
// member that builds it with the out-of-line Set (Vec3::Sub), then is copied member by member (the original's three
// loads before three stores; a local filled by Set, an assignment, memcpy or struct copies all interleave them)
void Chunk_MeshMatrix(int end)
{
    Vec3 rot[3];
    Vec3 pos;
    g_stream->Read((char *)rot, 0x24);
    g_stream->Read((char *)&pos, 12);
    Matrix m(1.0f, 1.0f, 1.0f);
    m.x = rot[0];
    m.y = rot[1];
    m.z = rot[2];
    Chunk_SwapMatrix(&m.x.x);
    m.Transpose3();
    m.Orthonormalize();
    Chunk_SwapVec(&pos);
    for (int i = 0; i < g_nverts; i++) {
        Vec3 &v = g_3ds_mesh_points[i];
        Vec3 d = v.Sub(pos);
        v.x = d.x;
        v.y = d.y;
        v.z = d.z;
        Vec3 &w = g_3ds_mesh_points[i];
        w = Vec3(m.x.x * w.x + m.y.x * w.y + m.z.x * w.z + m.t.x,
                 m.x.y * w.x + m.y.y * w.y + m.z.y * w.z + m.t.y,
                 m.x.z * w.x + m.y.z * w.y + m.z.z * w.z + m.t.z);
    }
}

// orig 0x462F40: a rotation from 3DS axes to the engine's. The original copies rows 1 and 2 into r (r[3][3] at esp+0,
// row 0 never written) with integer moves and reads them back from the stack (copied as ints here too: VC6 forwards no
// int-stored value to an fld; float copies are forwarded from m, 93 bytes). The rest is c2's scheduler: it treats an
// access through one pointer as possibly aliasing one through another pointer at the same offset (y[1] against m[1]),
// and an access at a negative index as possibly aliasing the stores next to it (z[-2] against m[8], either of
// w[-3]/w[-2] for m[9] and m[10]; a positive index, y[2], does not). So the rows are read through y = m + 4 and z = m +
// 8 (the x row's two stores then wait for all six loads), and written through the pointer just past each row (z[-2],
// w[-3]: the integer stores to m[8] and m[10] then wait for the x87 stores before them).
void Chunk_SwapMatrix(float *m)
{
    float *y = m + 4, *z = m + 8, *w = m + 12;
    float r[3][3];
    *(int *)&r[1][0] = *(int *)&y[0];
    *(int *)&r[1][1] = *(int *)&y[1];
    *(int *)&r[1][2] = *(int *)&y[2];
    *(int *)&r[2][0] = *(int *)&z[0];
    *(int *)&r[2][1] = *(int *)&z[1];
    *(int *)&r[2][2] = *(int *)&z[2];
    float t = m[1];
    m[1] = (-m[2]);
    m[2] = t;
    z[-4] = -r[2][0];
    z[-3] = r[2][2];
    z[-2] = -r[2][1];
    w[-4] = r[1][0];
    w[-3] = -r[1][2];
    w[-2] = r[1][1];
}

// orig 0x462FC0: chunk 4110, the vertex list
void Chunk_Vertices(int end)
{
    unsigned short n;
    g_stream->Read((char *)&n, 2);
    g_nverts = n;
    g_3ds_mesh_points = new Vec3[g_nverts];        // g_nverts is file-static: see its definition
    g_stream->Read((char *)g_3ds_mesh_points, g_nverts * 12);
    for (int i = 0; i < g_nverts; i++) Chunk_SwapVec(&g_3ds_mesh_points[i]);
}

// The material of faces without one (its start-up code is orig 0x463060-0x463095)
Material g_fallback_mat;     // orig 0x5D43A8

// orig 0x4630A0: chunk 4120, the face list (a, b, c and flags as shorts), all with the default material at first
void Chunk_Faces(int end)
{
    unsigned short n;
    g_stream->Read((char *)&n, 2);
    g_nfaces = n;
    g_face_mats = new Material *[g_nfaces];
    for (int i = 0; i < g_nfaces; i++) g_face_mats[i] = &g_fallback_mat;
    g_faces = new unsigned short[g_nfaces * 4];
    g_stream->Read((char *)g_faces, g_nfaces * 8);
    Chunk_Walk(end);
}

// orig 0x463130: chunk 4140, the texture coordinates
void Chunk_Mapping(int end)
{
    unsigned short n;
    g_stream->Read((char *)&n, 2);
    g_uv_count = n;
    g_uv_coords = new Vec2[n];
    g_stream->Read((char *)g_uv_coords, n * 8);
}

// orig 0x4631A0: chunk 4130, the faces that use a material (by name)
void Chunk_FaceMaterial(int end)
{
    Chunk_ReadName();
    for (PtrLink<Material> *l = g_loader->materials.head; l; l = l->next) {
        Material *m = l->item;
        if (m && !strcmp(g_obj_name, m->name.c_str())) {
            unsigned short n;
            g_stream->Read((char *)&n, 2);
            for (int i = 0; i < n; i++) {
                unsigned short f;
                g_stream->Read((char *)&f, 2);
                g_face_mats[f] = m;
            }
            return;
        }
    }
}

// The pivot of the node being read (its start-up code is orig 0x463270-0x4632A0)
Vec3 g_kf_pivot;               // orig 0x5D4510

// orig 0x4632B0: chunk B000, the keyframer
void Chunk_Keyframer(int end)
{
    Chunk_Walk(end);
}

int g_end_frame;            // orig 0x5D4508 the keyframer's last frame; never reset, a file without chunk B008 gets the last one's (only Load reads it, for end_frame, which nothing reads)
unsigned short g_parent_link; // orig 0x5D439C the parent's id of the node being read

// orig 0x4632C0: chunk B008, the frame range
void Chunk_Frames(int end)
{
    int start, stop;
    g_stream->Read((char *)&start, 4);
    g_stream->Read((char *)&stop, 4);
    g_end_frame = stop;
}

// orig 0x463300: chunk B030, the node id
void Chunk_NodeId(int end)
{
    g_stream->Read((char *)&g_node_id, 2);
}

// orig 0x463320: chunk B002, an object's track
void Chunk_ObjectTrack(int end)
{
    Chunk_Walk(end);
}

// orig 0x463330: chunk B005, a light's track
void Chunk_LightTrack(int end)
{
    Chunk_Walk(end);
}

// orig 0x463340: chunk B003, a camera's track
void Chunk_CameraTrack(int end)
{
    Chunk_Walk(end);
}

// orig 0x463350: chunk B004, a target's track: a record of kind 5 with a plain node named "Target" in the scene
void Chunk_TargetTrack(int end)
{
    g_in_target = 1;
    g_rec_cur = new Node3DS;
    g_rec_cur->kind = 5;
    g_rec_cur->id = g_node_id;
    g_rec_cur->parent = g_parent_link;
    g_loader->records.AddHead(g_rec_cur);
    Node *n = new Node;
    g_rec_cur->node = n;
    n->AttachTo(g_scene);
    g_rec_cur->node->name = "Target";
    Chunk_Walk(end);
    g_in_target = 0;
}

// orig 0x463450: chunk B011, a dummy's name: a record with a plain node of that name
void Chunk_Dummy(int end)
{
    Chunk_ReadName();
    g_rec_cur = new Node3DS;
    g_rec_cur->id = g_node_id;
    g_rec_cur->parent = g_parent_link;
    g_rec_cur->name = g_obj_name;
    g_loader->records.AddHead(g_rec_cur);
    g_rec_cur->node = new Node;
    g_rec_cur->node->name = g_rec_cur->name.c_str();
}

// orig 0x463530: chunk B010, a node's header: the record of the named object (inside a target track the name is the
// target node's), a new one if there is none (original bug, kept: the new record never joins the list. For a dummy, the
// only case in the game's files, chunk B011 makes a listed one before the tracks, so it is only leaked); the flags read
// and ignored, the parent id kept, the pivots zeroed (the record's pivot through a reference: with g_rec_cur->pivot.x =
// ... the pops of edi and esi come after the first stores, not before them as in the original)
void Chunk_NodeHeader(int end)
{
    Chunk_ReadName();
    if (g_in_target) {
        g_rec_cur->node->name = g_obj_name;
    } else {
        g_rec_cur = 0;
        for (RecordLink *l = g_loader->records.head; l; l = l->next) {
            if (!strcmp(g_obj_name, l->item->name.c_str())) {
                g_rec_cur = l->item;
                break;
            }
        }
    }
    if (!g_rec_cur) g_rec_cur = new Node3DS;
    int flags;
    g_stream->Read((char *)&flags, 4);
    g_stream->Read((char *)&g_parent_link, 2);
    g_rec_cur->id = g_node_id;
    Vec3 &pv = g_rec_cur->pivot;
    pv.x = pv.y = pv.z = 0;
    g_rec_cur->parent = g_parent_link;
    g_kf_pivot.x = g_kf_pivot.y = g_kf_pivot.z = 0;
}

void Chunk_KeyFlags(Key *k);

// orig 0x463660: chunk B020, a position track
void Chunk_PosTrack(int end)
{
    if (!g_rec_cur) return;
    g_track = new Track(new PosKey);
    g_rec_cur->pos_track = g_track;
    g_stream->Seek(10, 1);
    int n;
    g_stream->Read((char *)&n, 4);
    for (int i = 0; i < n; i++) {
        PosKey *k = new PosKey;
        unsigned short frame;
        g_stream->Read((char *)&frame, 2);
        k->frame = frame;
        Chunk_KeyFlags(k);
        g_stream->Read((char *)&k->value, 12);
        Chunk_SwapVec(&k->value);
        g_track->Insert(k, frame);
    }
}

// orig 0x463770: a key's header: tension, continuity, bias, ease to and from for the flag bits 16-20 (any other set
// bit takes a float too)
void Chunk_KeyFlags(Key *k)
{
    int flags;
    g_stream->Read((char *)&flags, 4);
    k->tension = k->continuity = k->bias = 0;
    k->ease_to = k->ease_from = 0;
    for (int i = 0; i < 32; i++) {
        int bit = (1 << i) & flags;
        if (bit) {
            float v;
            g_stream->Read((char *)&v, 4);
            switch (bit) {
            case 0x10000:
                k->tension = v;
                break;
            case 0x20000:
                k->continuity = v;
                break;
            case 0x40000:
                k->bias = v;
                break;
            case 0x80000:
                k->ease_to = v;
                break;
            case 0x100000:
                k->ease_from = v;
                break;
            }
        }
    }
}

void Chunk_SwapQuat(Quat *q);

// orig 0x463820: chunk B021, a rotation track: the keys' rotations (an angle about an axis) relative to the previous
// key's, accumulated into absolute ones
void Chunk_RotTrack(int end)
{
    if (!g_rec_cur || !g_rec_cur->node) return;
    g_track = new Track(new RotKey);
    g_rec_cur->rot_track = g_track;
    g_stream->Seek(10, 1);
    int n;
    g_stream->Read((char *)&n, 4);
    Quat acc;
    acc.x = acc.y = acc.z = 0;
    acc.w = 1.0f;
    for (int i = 0; i < n; i++) {
        RotKey *k = new RotKey;
        unsigned short frame;
        g_stream->Read((char *)&frame, 2);
        k->frame = frame;
        Chunk_KeyFlags(k);
        float angle;
        Vec3 axis;
        g_stream->Read((char *)&angle, 4);
        g_stream->Read((char *)&axis, 12);
        Quat q;
        q.FromAxisAngle(axis, angle);
        Chunk_SwapQuat(&q);
        q = q * acc;
        acc = q;
        k->value = acc;
        g_track->Insert(k, frame);
    }
}

// orig 0x4639F0: the product of two rotations
Quat Quat::operator*(const Quat &b) const
{
    return Quat(y * b.z + b.w * x + w * b.x - b.y * z, y * b.w + w * b.y + b.x * z - x * b.z,
                w * b.z + b.w * z + b.y * x - y * b.x, w * b.w - b.x * x - y * b.y - b.z * z);
}

// orig 0x463A80: a key's rotation from 3DS axes to the engine's, and inverted (the axes alone would give x, -z, y, w, as
// Chunk_SwapMatrix does for a matrix): presumably the keys' angles turn the other way than FromAxisAngle's
void Chunk_SwapQuat(Quat *q)
{
    *q = Quat(-q->x, q->z, -q->y, q->w);
}

// orig 0x463AC0: chunk B023, a field-of-view track
void Chunk_FovTrack(int end)
{
    if (!g_rec_cur || !g_rec_cur->node) return;
    g_track = new Track(new FloatKey);
    g_rec_cur->fov_track = g_track;
    g_stream->Seek(10, 1);
    int n;
    g_stream->Read((char *)&n, 4);
    for (int i = 0; i < n; i++) {
        FloatKey *k = new FloatKey;
        unsigned short frame;
        g_stream->Read((char *)&frame, 2);
        k->frame = frame;
        Chunk_KeyFlags(k);
        float v;
        g_stream->Read((char *)&v, 4);
        k->value = v;
        g_track->Insert(k, frame);
    }
}

// orig 0x463BE0: chunk B024, a roll track (degrees to radians, negated; its key count read as a short, the other
// half skipped)
void Chunk_RollTrack(int end)
{
    if (!g_rec_cur || !g_rec_cur->node) return;
    g_track = new Track(new FloatKey);
    g_rec_cur->roll_track = g_track;
    g_stream->Seek(10, 1);
    short n;
    g_stream->Read((char *)&n, 2);
    g_stream->Seek(2, 1);
    for (int i = 0; i < n; i++) {
        FloatKey *k = new FloatKey;
        unsigned short frame;
        g_stream->Read((char *)&frame, 2);
        k->frame = frame;
        Chunk_KeyFlags(k);
        float v;
        g_stream->Read((char *)&v, 4);
        k->value = v * -0.017453294f;
        g_track->Insert(k, frame);
    }
}

// orig 0x463D10: chunk B013, the pivot: a mesh object's vertices moved so that the pivot is its origin
void Chunk_Pivot(int end)
{
    g_stream->Read((char *)&g_kf_pivot, 12);
    Chunk_SwapVec(&g_kf_pivot);
    if (g_rec_cur && g_rec_cur->kind == 0) {
        ObjectNode *obj = (ObjectNode *)g_rec_cur->node;
        Mesh *mesh = obj->mesh;
        for (int i = 0; i < mesh->nverts; i++) mesh->verts[i].pos = mesh->verts[i].pos - g_kf_pivot;
        mesh->CalcNormals();
        obj->Prepare();
    }
}

// orig 0x463DB0: chunk B006, ignored
void Chunk_Ignore(int end)
{
}

// orig 0x463DC0: the chunks up to the stream position end: each one's handler by its id (unknown ids skipped).
// The chunk header is a struct (its id and length read through pointers: the three stack slots); start is kept in
// a register as well, and the found path advances it by the length (the unknown-id path adds the struct's fields).
// Original bug, kept: a length of 0 isn't refused; in a damaged file the same chunk is read again for ever
struct ChunkHead {
    int start;
    int len;
    unsigned short id;
};
void Chunk_Walk(int end)
{
    ChunkHead h;
    while (g_stream->Tell() < end) {
        int start = g_stream->Tell();
        h.start = start;
        g_stream->Read((char *)&h.id, 2);
        g_stream->Read((char *)&h.len, 4);
        int found = -1;
        for (int i = 0; g_chunks[i].id != 0xFFFFFFFF; i++) {
            if (g_chunks[i].id == h.id) {
                found = i;
                break;
            }
        }
        if (found == -1) {
            g_stream->Seek(h.start + h.len, 0);
            continue;
        }
        start += h.len;
        g_depth++;
        if (g_chunks[found].fn) g_chunks[found].fn(start);
        else Chunk_Walk(start);
        g_depth--;
        g_stream->Seek(start, 0);
    }
}

// The chunk handlers by id (orig 0x486430); a null handler walks the chunk's sub-chunks
ChunkHandler g_chunks[] = {
    { 0x4D4D, 0, "Autodesk 3DS" },
    { 0x2, Chunk_Version, "Version" },
    { 0x3D3D, Chunk_Container, "Scene" },
    { 0x10, Chunk_ColorF, "Color" },
    { 0x465A, Chunk_OuterRange, "Outer range" },
    { 0x4659, Chunk_InnerRange, "Inner range" },
    { 0x465B, Chunk_Multiplier, "Intensity" },
    { 0x2200, Chunk_Fog, "Fog" },
    { 0x2201, Chunk_UseFog, "" },
    { 0xAFFF, Chunk_Material, "Material" },
    { 0xA000, Chunk_MatName, "Name" },
    { 0xA020, Chunk_MatDiffuse, "Diffuse color" },
    { 0xA300, Chunk_MapName, "" },
    { 0xA200, Chunk_TexMap, "TextureMap0" },
    { 0xA33A, Chunk_TexMap2, "TextureMap1" },
    { 0xA210, Chunk_OpacityMap, "OpacityMap" },
    { 0xA081, Chunk_TwoSided, "Twosided" },
    { 0xA100, Chunk_Shading, "Shading" },
    { 0xA050, Chunk_Transparency, "Transparency" },
    { 0xA083, Chunk_Additive, "Additive" },
    { 0x3D3E, Chunk_Version, "Mesh version" },
    { 0x4000, Chunk_Object, "Object" },
    { 0x4700, Chunk_Camera, "Camera" },
    { 0x4720, Chunk_CameraRanges, "Ranges" },
    { 0x4600, Chunk_Light, "Light" },
    { 0x4100, Chunk_TriMesh, "Trimesh" },
    { 0x4110, Chunk_Vertices, "Vertices" },
    { 0x4120, Chunk_Faces, "Polygons" },
    { 0x4140, Chunk_Mapping, "Mapping" },
    { 0x4130, Chunk_FaceMaterial, "Material assign" },
    { 0x4160, Chunk_MeshMatrix, "Matrix" },
    { 0xB000, Chunk_Keyframer, "Keyframer" },
    { 0xB008, Chunk_Frames, "Time" },
    { 0xB002, Chunk_ObjectTrack, "Object track" },
    { 0xB005, Chunk_LightTrack, "Light track" },
    { 0xB003, Chunk_CameraTrack, "Camera track" },
    { 0xB004, Chunk_TargetTrack, "Target track" },
    { 0xB030, Chunk_NodeId, "Node id" },
    { 0xB010, Chunk_NodeHeader, "Node" },
    { 0xB011, Chunk_Dummy, "Dummy" },
    { 0xB006, Chunk_Ignore, "TargetID" },
    { 0xB020, Chunk_PosTrack, "Location keys" },
    { 0xB021, Chunk_RotTrack, "Rotation keys" },
    { 0xB023, Chunk_FovTrack, "Fov keys" },
    { 0xB024, Chunk_RollTrack, "Roll keys" },
    { 0xB013, Chunk_Pivot, "Pivot" },
    { 0xFFFFFFFF, 0, "" },
};

// orig 0x463ED0: loads the file (the textures from texpath, into the cache given or a new one): the chunks, then
// the cameras' targets and every record's node under its parent: one attach call per case (VC6 merges them; a parent
// chosen first and attached once loads the scene up front and swaps the registers)
void Loader3DS::Load(const char *file, const char *texpath, TextureList *cache)
{
    path = 0;
    filename = 0;
    if (!cache) cache = new TextureList;
    textures = cache;
    g_stream = new lstream(file, 0xA1, filebuf::openprot);
    if (!g_stream->IsOpen()) {
        delete g_stream;
        failed = 1;
        return;
    }
    g_stream->Seek(0, ios::end);
    int size = g_stream->Tell();
    g_stream->Seek(0, ios::beg);
    filename = new char[strlen(file) + 1];
    strcpy(filename, file);
    path = new char[strlen(texpath) + 1];
    strcpy(path, texpath);
    failed = 0;
    g_scene = (Scene *)(scene = new Scene);
    g_loader = this;
    g_depth = 0;
    Chunk_Walk(size);
    end_frame = g_end_frame;
    cout << "";
    for (RecordLink *l = records.head; l; l = l->next) {
        Node3DS *r = l->item;
        if (r->kind == 3) r->node->SetTarget(g_loader->FindTarget(r->name.c_str()));
        if (r->parent != 0xFFFF) {
            Node *parent = FindById(r->parent);
            if (parent) r->node->AttachTo(parent);
            else r->node->AttachTo(g_scene);
        } else
            r->node->AttachTo(g_scene);
    }
    SetFrame(0);
    scene->name = "Autodesk3DS";
    delete g_stream;
}

// orig 0x4640F0: loads the file at once (the textures into a new cache)
Loader3DS::Loader3DS(const char *file, const char *texpath)
{
    Load(file, texpath, 0);
}
