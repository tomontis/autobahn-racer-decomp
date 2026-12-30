// Box and Extent: a node's size, as a box and a sphere. Needs Vec3 before it.
// camera3dge.cpp has its own (vectors of another class). A file in which the original has the constructor expanded in
// place defines it `inline` after this header.
#ifndef EXTENT_H
#define EXTENT_H
struct Device;
struct Camera;
struct Box {
    Vec3 min;
    Vec3 max;
};
struct Extent {
    unsigned int flags;     // bit 1: the sphere counts (culling; a light's reach)
    Box bbox;
    float radius;
    Extent();
    void ClearFlag(unsigned int f) { flags &= ~f; }
    void DrawBox(Device *dev);                              // orig 0x4604F0
    void DrawSphere(Device *dev);                           // orig 0x460650
    int Visible(Device *dev, Camera *cam);                  // orig 0x460860
};
#endif
