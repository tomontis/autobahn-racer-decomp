// SpriteQuad: a screen rectangle the driver draws (0x7C bytes). Needs GVertex (gvertex.h) before it.
// font3d.cpp has its own (corners of another class).
#ifndef SPRITEQUAD_H
#define SPRITEQUAD_H
struct Material;
struct SpriteQuad {
    Material *material;     // +0x00
    GVertex v[2];           // +0x04 top left, bottom right
    float w;                // +0x74 1 by default; 0.1 for a flare's elements, the depth for a flare's sun sprite (the game makes none)
    int unused78;           // +0x78
    SpriteQuad(Material *m);                                // orig 0x45BE20
    ~SpriteQuad();
    void Place(const Vec3 &c, float size);                  // ours: not called, no trace of it in the original
};
#endif
