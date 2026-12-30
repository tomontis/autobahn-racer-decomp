// ShadowMat: the material of the cars' shadows: ar.dat/shadow.tga on a two-sided, unshaded, alpha-blended white
// material.
#ifndef SHADOWMAT_H
#define SHADOWMAT_H
struct Texture;
struct Material;
struct TexCache;
struct Device;
struct CarSpec;
struct CameraNode;
struct ShadowMat {
    Texture *texture;       // +0x00 
    Material *material;     // +0x04
    ShadowMat(TexCache *cache);                          // orig 0x408D20
    ~ShadowMat();                                           // orig 0x408E00
    int Draw(Device *dev, CarSpec *spec, int unused, CameraNode *cam);    // orig 0x408E30
};
#endif
