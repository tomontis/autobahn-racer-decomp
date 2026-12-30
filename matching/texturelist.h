// TextureList: the 3D engine's texture cache, a list of textures by name, the last loaded first.
#ifndef TEXTURELIST_H
#define TEXTURELIST_H
struct Texture;
struct Device;
struct TextureLink;
struct TextureList {
    TextureLink *head;
    TextureLink *tail;
    int count;
    TextureList();
    Texture *Find(const char *name);
    Texture *Load(const char *file);
    Texture *Load(const char *file, int flags);
    Texture *Add(Texture *t);
    void UploadAll(Device *dev);
    void AddHead(void *item);
};
#endif
