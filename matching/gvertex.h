// GVertex: the engine's immediate-mode vertex (0x38 bytes). Needs Vec3, Vec2 and Color before it.
// Files with their own: camera3dge.cpp (positions of another class), mesh3dge.cpp and vdbody.cpp (the colour and
// its alpha apart), vdbase.cpp (plain numbers).
// The constructor and destructor are empty. A file in which the original has them expanded in place defines them `inline`
// after this header; in the others they are calls.
#ifndef GVERTEX_H
#define GVERTEX_H
struct GVertex {
    Vec3 pos;               // +0x00
    Vec3 normal;            // +0x0C
    Color c;                // +0x18
    Vec2 uv[2];             // +0x28
    GVertex();                                              // orig 0x409420
    ~GVertex();
};
#endif
