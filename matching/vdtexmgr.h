// The driver's texture bindings and the texture manager's base. Needs Node (vdnode.h), Texture and List before it.
#ifndef VDTEXMGR_H
#define VDTEXMGR_H
struct Texture;
struct Device;
struct TexRec;
// A texture's link to its surfaces (0x20 bytes, vtable 0x10017C8C)
struct Binding : Node {
    Texture *tex;               // +0x0C
    TexRec *rec;                // +0x10
    int width;                  // +0x14
    int height;                 // +0x18
    int format;                 // +0x1C the texture manager's preferred format for it
    Binding(Texture *t, Device *dev, TexRec *r);    // orig 0x100159C0
    ~Binding();
};
// The texture manager's base (vtable 0x100173F4): the bindings; the methods pure
struct TexMgrBase {
    List<Binding> bindings;     // +0x04
    int unused10;               // +0x10
    virtual ~TexMgrBase() {}
    virtual unsigned FreeMemory() = 0;                      // +0x04
    virtual int ReleaseAll() = 0;                           // +0x08
    virtual int PreferredFormat(const Texture *t) = 0;      // +0x0C
    virtual int Create(Texture *t) = 0;                     // +0x10
    virtual int Release(Texture *t) = 0;                    // +0x14
    virtual int Upload(const Texture *t) = 0;               // +0x18
    void DeleteBindings();                                  // orig 0x100156B0
};
#endif
