// Mesh: the 3D engine's mesh (0x34 bytes). Needs Extent (extent.h) before it; the vertex and face types are the file's.
#ifndef MESH_H
#define MESH_H
struct MeshVertex;
struct MeshFace;
struct Material;
struct Device;
struct Color3;
struct Mesh {
    int unused00;           // +0x00
    Extent ext;             // +0x04 flags, bounding box, radius
    int nverts;             // +0x24
    int nfaces;             // +0x28
    MeshVertex *verts;      // +0x2C
    MeshFace *faces;        // +0x30
    Mesh();                                                 // orig 0x45D200
    Mesh(int nv, int nf);                                   // orig 0x45D240
    ~Mesh();                                                // orig 0x45D310
    void CopyFrom(const Mesh *m);                           // orig 0x45D360
    void CalcNormals();                                     // orig 0x45D5B0
    void Scale(float s);                                    // orig 0x45D7F0
    void CalcBounds();                                      // orig 0x45D850
    Material **ListMaterials();                             // orig 0x45D960: the materials its faces use, 0-ended
    int DrawVertexNormals(Device *dev, const Color3 *rgb, float len);   // orig 0x45DA30
    int DrawFaceNormals(Device *dev, const Color3 *rgb, float len);     // orig 0x45DBE0
    int Weld(float eps);                                    // orig 0x45DE00
};
#endif
