// Vec2: a texture coordinate or a 2D offset, as the matching files share it (sprites3dge.cpp has its own: VC6 gives
// other code for it with this destructor).
#ifndef VEC2_H
#define VEC2_H
struct Vec2 {
    float u, v;
    Vec2() {}                                               // out-of-line copy orig 0x409470
    ~Vec2() {}                                              // out-of-line copy orig 0x409480
    Vec2(float a, float b) { u = a; v = b; }
    void operator=(const Vec2 &b) { u = b.u; v = b.v; }     // written by hand: Font3D::Draw and DrawFan copy u, then v
    void AssignOut(const Vec2 &b);                          // orig 0x420A00: operator= as a call (game.cpp)
};
#endif
