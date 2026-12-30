// MeshFace: a mesh's face (0x20 bytes). Needs Vec3 before it.
// pick.cpp has its own (it reads the corners as points).
#ifndef MESHFACE_H
#define MESHFACE_H
struct Vec2;
struct Material;
struct MeshVertex;
struct MeshFace {
    int n;                  // +0x00 corners
    MeshVertex **v;         // +0x04
    Vec2 *uv[2];            // +0x08 the corners' uv sets
    Material *material;     // +0x10
    Vec3 normal;            // +0x14
    MeshFace();
    ~MeshFace();
    void Resize(int count);
    void WrapUV(int set, int wrap_u, int wrap_v);           // orig 0x45D040
};
#endif
