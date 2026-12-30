// MeshVertex: a mesh's vertex (0x4C bytes). Needs Vec3 before it.
// mesh3dge.cpp has its own (its constructor and destructor, and the lit colour's class, shape the code: see there).
#ifndef MESHVERTEX_H
#define MESHVERTEX_H
struct MeshVertex {
    Vec3 pos;               // +0x00
    Vec3 normal;            // +0x0C
    float r, g, b, a;       // +0x18 a colour of its own, added to the ambient light (0 by default), and its alpha
    float sx, sy, sz, w;    // +0x28 the driver's transformed position (Object_EnvMapUV keeps its uv in sx, sy)
    Vec3 lit;               // +0x38 the driver's lit colour
    int valid;              // +0x44
    unsigned int clip;      // +0x48 the driver's clip flags; the weld's class
};
#endif
