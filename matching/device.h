// Device: the render device as the game sees it. The object is the driver's (d3d.vd; vddevice.h), called through its
// vtable; the three functions at the end are the engine's. Needs Color3 before it.
// vec3.cpp has its own (Project returns the point, GetViewport is declared throw()).
#ifndef DEVICE_H
#define DEVICE_H
struct Vec3;
struct Material;
struct GVertex;
struct Matrix;
struct Mesh;
struct Node;
struct Fog;
struct Texture;
struct SpriteQuad;
struct Viewport {
    int x, y, w, h;
};
// The driver's texture manager
struct TextureManager {
    virtual void S00(); virtual void S04();
    virtual void ReleaseAll();                              // +0x08
    virtual int PreferredFormat(Texture *t);                // +0x0C
    virtual int Create(Texture *t);                         // +0x10
    virtual void S14();
    virtual int Upload(Texture *t);                         // +0x18
};
struct Device {
    virtual void S00();
    virtual void OpenWindow(void *hwnd);                    // +0x04
    virtual int Open(int w, int h);                         // +0x08
    virtual int Close();                                    // +0x0C
    virtual void *Lock(int flags);                          // +0x10
    virtual int Unlock();                                   // +0x14
    virtual int SetClearColor(const Vec3 &c);               // +0x18
    virtual int SetClearDepth(float z);                     // +0x1C
    virtual int Stub20(int a);
    virtual int Stub24(int a);
    virtual int Clear(unsigned int what);                   // +0x28 bit 0 the colour, bit 1 the depth
    virtual int Stub2C(int a, int b, int c);
    virtual int Stub30(int a);
    virtual int Stub34(int a, int b, int c);
    virtual int Stub38(int a, int b);
    virtual int SetAlphaFunc(int cmp, float ref);           // +0x3C
    virtual int SetDepthFunc(int cmp);                      // +0x40
    virtual void ResetStates();                             // +0x44
    virtual int Frame(int phase);                           // +0x48
    // +0x4C 1: shading, 2: the driver projects (off: the vertices are screen points), 4: back-face culling, 8: z-writes
    virtual unsigned int SetState(unsigned int state, int on);
    virtual int SetFog(const Fog *f);                       // +0x50
    virtual void SetMaterial(const Material *m);            // +0x54
    virtual int SetViewport(const int *xywh);               // +0x58
    virtual void DrawMesh(const Mesh *m);                   // +0x5C
    virtual void SetObjectMatrix(const Matrix *m);          // +0x60 model to world
    virtual void SetCameraMatrix(const Matrix *m);          // +0x64 the camera's own placement, camera to world (the driver inverts it)
    virtual void SetPerspective(float zoom, float aspect, float znear, float zfar);             // +0x68
    virtual void SetOrtho(float l, float t, float r, float b, float znear, float zfar);         // +0x6C
    virtual void Project(Vec3 *out, const Vec3 *in);        // +0x70 to screen x, y and depth
    virtual void ClearLights();                             // +0x74
    virtual void AddLight(Node *l);                         // +0x78
    virtual void DrawPoints(const GVertex *v, int n);       // +0x7C
    virtual void DrawLines(const GVertex *v, int n);        // +0x80 n vertices, two per line
    virtual void DrawLineStrip(const GVertex *v, int n);    // +0x84
    virtual void DrawTriangles(const GVertex *v, int n);    // +0x88
    virtual void DrawTriStrip(const GVertex *v, int n);     // +0x8C
    virtual void DrawTriFan(const GVertex *v, int n);       // +0x90
    virtual void DrawPolygon(const GVertex *v, int n);      // +0x94
    virtual void Begin(int prim);                           // +0x98 2: lines, 3: a line strip, 7: a polygon
    virtual void Vertex(const GVertex *v);                  // +0x9C 0 ends the primitive
    virtual int MaxVertices();                              // +0xA0
    virtual void FillRect(int x, int y, int w, int h);      // +0xA4
    virtual void DrawSprite(const SpriteQuad *q);           // +0xA8
    char pad04[0x34 - 4];
    Color3 ambient;         // +0x34
    Viewport viewport;      // +0x40
    unsigned int state;     // +0x50
    char pad54[0x70 - 0x54];
    TextureManager *texmgr; // +0x70
    Viewport GetViewport();                                 // orig 0x45C980
    void ClearAll();                                        // orig 0x45C9B0
    unsigned int IsStateSet(unsigned int mask);             // orig 0x45C9C0
};
#endif
