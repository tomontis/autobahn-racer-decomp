// Matching decompilation: the 3DGE's texture cache, three device helpers and the immediate-mode vertex buffer (3D
// engine, /O2 /G6 like nodes3dge.cpp; orig 0x45C6A0-0x45CA43). Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py.
#include <string.h>
#include "image.h"
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "color.h"
#include "color3.h"
#include "texture.h"
#include "gvertex.h"
#include "device.h"

struct Device;

#include "error3dge.h"

// A link of a pointer list
struct TextureLink {
    TextureLink *next;
    TextureLink *prev;
    void *item;
    TextureLink() { next = prev = 0; }
};

#include "texturelist.h"
inline void TextureList::AddHead(void *item)
{
    TextureLink *l = new TextureLink;
    l->item = item;
    l->prev = 0;
    l->next = head;
    if (head) head->prev = l;
    else tail = l;
    head = l;
    count++;
}

// orig 0x45C6A0
TextureList::TextureList()
{
    head = tail = 0;
    count = 0;
}

// orig 0x45C6B0: by file name (case-sensitive)
Texture *TextureList::Find(const char *name)
{
    for (TextureLink *l = head; l; l = l->next)
        if (!strcmp(name, ((Texture *)l->item)->name.c_str())) return (Texture *)l->item;
    return 0;
}

// orig 0x45C720: loaded as an image, then copied into a texture in RGB565 (0x10), or in the image's own format if that
// is 8 (paletted), 9 (grey), 0x0F (ARGB1555), 0x11 (ARGB4444) or 0x20 (ARGB8888); fatal when the file isn't there. One
// exit (all registers pushed at entry).
Texture *TextureList::Load(const char *file)
{
    Texture *t = Find(file);
    if (!t) {
        Image *img = new Image(file);
        if (!img->IsOk()) Fatal3DGE("3DGE: File \"%s\" not found.", file);
        int fmt = 16;
        switch (img->format) {
        case 8:
            fmt = 8;
            break;
        case 9:
            fmt = 9;
            break;
        case 15:
            fmt = 15;
            break;
        case 17:
            fmt = 17;
            break;
        case 32:
            fmt = 32;
            break;
        }
        t = new Texture(img, file, fmt, 3);
        AddHead(t);
        delete img;
    }
    return t;
}

// orig 0x45C850: loaded as a texture directly
Texture *TextureList::Load(const char *file, int flags)
{
    Texture *t = Find(file);
    if (t) return t;
    t = new Texture(file, 0, flags);
    AddHead(t);
    return t;
}

// orig 0x45C8E0: unless one of the same name is there already (then that one)
Texture *TextureList::Add(Texture *t)
{
    Texture *found = Find(t->name.c_str());
    if (found) return found;
    AddHead(t);
    return t;
}

// orig 0x45C950
void TextureList::UploadAll(Device *dev)
{
    if (!dev) return;
    for (TextureLink *l = head; l; l = l->next)
        ((Texture *)l->item)->Upload(dev);
}

// orig 0x45C980: by value (the copy goes to the caller's hidden result pointer, which it returns)
Viewport Device::GetViewport()
{
    return viewport;
}

// orig 0x45C9B0: colour and depth; the driver ignores the other two bits
void Device::ClearAll()
{
    Clear(0xF);
}

// orig 0x45C9C0
unsigned int Device::IsStateSet(unsigned int mask)
{
    return state & mask;
}

inline GVertex::GVertex() {}
inline GVertex::~GVertex() {}
// orig 0x45C9D0 (its initialiser), 0x45C9E0 (the constructor loop), 0x45CA10 (the atexit registration), 0x45CA20
// (the destructor loop)
GVertex g_vertex_buffer[1024];      // 0x5C5BC0; nothing uses it, the driver has its own
