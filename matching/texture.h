// Texture: the 3D engine's texture, an image with a name and the driver's handle (0x3C bytes).
// Needs Image (image.h) and String (string3dge.h) before it.
#ifndef TEXTURE_H
#define TEXTURE_H
struct Device;
struct Binding;
struct Texture : Image {
    Binding *driver;        // +0x2C the driver's handle
    int log2size;           // +0x30
    unsigned int flags;     // +0x34 bit 0 filter, bit 1 mipmaps, bits 2/3 clamp
    String name;            // +0x38 the file name (the texture cache's key)
    Texture(const char *file, int convert_to, int f);       // orig 0x45C030
    Texture(Image *img, const char *n, int convert_to, int f);  // orig 0x45C0F0
    virtual ~Texture();
    int Upload(Device *dev);                                // orig 0x45C1F0
    virtual void Resize(int w, int h);
    void MakeMipmaps();                                     // orig 0x45C2D0
};
#endif
