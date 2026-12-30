// TexCache: the game's name for the 3D engine's TextureList (texturelist.h).
#ifndef TEXCACHE_H
#define TEXCACHE_H
struct Texture;
struct Device;
struct TexCache {
    Texture *Load(const char *name, int flags);             // orig 0x45C850
    Texture *Add(Texture *t);                               // orig 0x45C8E0
    void UploadAll(Device *dev);                            // orig 0x45C950
};
#endif
