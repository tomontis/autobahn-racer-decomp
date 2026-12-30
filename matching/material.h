// Material: how a surface is drawn (0x40 bytes). Needs String (string3dge.h) and Color3 (color3.h) before it.
// Files with their own, whose code calculates with the colours as Vec3: game.cpp, particles.cpp, vdbody.cpp.
#ifndef MATERIAL_H
#define MATERIAL_H
struct Texture;
struct Material {
    int shade;              // +0x00 2 gouraud
    int alpha_mode;         // +0x04 0 opaque, 1 the material's alpha, 2 vertex alpha: read by DrawMesh, DrawSprite and, for a blended polygon's colours, DrawPolygon; the other primitives ignore it
    int src_blend;          // +0x08
    int dst_blend;          // +0x0C
    String name;            // +0x10
    Texture *texture;       // +0x14
    Texture *texture2;      // +0x18 the second stage (the cars' environment map)
    int tex2_mode;          // +0x1C
    Color3 diffuse;         // +0x20
    float alpha;            // +0x2C
    Color3 emissive;        // +0x30
    int flags;              // +0x3C bit 0: drawn in the transparent pass, bit 1: two-sided (its back faces are
                            // drawn too), bit 4: a second stage (the 3DS loader sets it; no code here reads it)
    Material();                                             // orig 0x45BE90 (d3d.vd 0x10015FF0)
    ~Material();                                            // orig 0x45BEF0 (d3d.vd 0x10016050)
    void UpdateBlend();                                     // orig 0x45BF00 (d3d.vd 0x10016060)
    void SetShade(int s);                                   // orig 0x45BF70
    void SetAlphaMode(int mode);                            // orig 0x45BF80
    void SetBlend(int src, int dst);                        // orig 0x45BF90
    void Copy(const Material &m);                           // orig 0x45BFB0
};
#endif
