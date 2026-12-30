// LensFlare: the sun's lens flare, a scene node (0x170 bytes). Needs Node (node.h) and Vec3 before it.
#ifndef LENSFLARE_H
#define LENSFLARE_H
struct SpriteQuad;
struct Material;
// A flare element's record (0x30 bytes; the sun's table is g_sun_flares, 0x47F758)
struct FlareRecord {
    char texture[0x20];     // +0x00 ar.dat file
    float size;             // +0x20
    float linepos;          // +0x24 position on the line through the screen centre
    float distscale;        // +0x28
    int opaque;             // +0x2C 1: no fading by the distance from the centre (the flare's intensity still counts)
};
// The node (vtable 0x4751D0)
struct LensFlare : Node {
    Node *scene;            // +0x134 picked for occlusion
    SpriteQuad *sun;        // +0x138 drawn at the projected origin (may be 0)
    SpriteQuad **quads;     // +0x13C per element
    float *rnd_a;           // +0x140 per element (not used by the drawing)
    float *rnd_b;           // +0x144
    float *elem_size;       // +0x148
    float *linepos;         // +0x14C
    float *distscale;       // +0x150
    int *opaque;            // +0x154
    int count;              // +0x158
    float size;             // +0x15C the sun sprite's size
    float intensity;        // +0x160 0..1
    Vec3 unused164;         // +0x164 never set or read
    LensFlare(Node *scene);
    LensFlare(SpriteQuad *sun, Node *scene);
    LensFlare(Material *m, Node *scene);
    virtual ~LensFlare();
    void Init();
    void Load(const FlareRecord *table, int n, Device *dev);
    void LoadShared(const LensFlare *src, const FlareRecord *table, int n);
    void DrawElements(Device *dev, Vec3 *sun, float unused);
    virtual int Render(Device *dev, Node *camera);         // orig 0x4018A0
};
#endif
