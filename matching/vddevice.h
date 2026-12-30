// The driver's device: DeviceBase (the interface the game calls through; device.h is the game's view of it) and Device
// (the Direct3D one). Needs <windows.h>, the driver's Node (vdnode.h), String (string3dge.h) and Vec3 (vec3.h) before it.
#ifndef VDDEVICE_H
#define VDDEVICE_H
struct Image;
struct Material;
struct Matrix;
struct GVertex;
struct Fog;
struct Mode;
struct TexMgr;
struct DevRec;
struct Light;
// The game's device interface (device.h), the driver's base of it (vtable 0x10017410; constructor 0x100157A0): pure but
// for SetMaterial and the batch helpers
struct DeviceBase : Node {
    Image *image;               // +0x0C the frame buffer's description, made on opening (Lock sets its pixels)
    HWND hwnd;                  // +0x10 never given a value (see SetState 0x10)
    int stats[7];               // +0x14 per-frame counters
    const Material *material;   // +0x30 the current material
    Vec3 ambient;               // +0x34 the ambient light
    // +0x40 x, y, w, h: a type with its own constructor (zeroed before the strings are made)
    struct Rect {
        int v[4];
        Rect() { v[0] = 0; v[1] = 0; v[2] = 0; v[3] = 0; }
    } viewport;
    unsigned state;             // +0x50
    int depth_class;            // +0x54
    unsigned caps;              // +0x58
    int unused5c;               // +0x5C
    int unused60;               // +0x60
    String name;                // +0x64
    String desc;                // +0x68
    DeviceBase();
    ~DeviceBase() {}            // written: an implicit one doesn't store the vtable on the way down
    virtual void OpenWindow(HWND w) = 0;                                    // +0x04
    virtual int Open(int w, int h) = 0;                                     // +0x08
    virtual int Close() = 0;                                                // +0x0C
    virtual void *Lock(int flags) = 0;                                      // +0x10
    virtual int Unlock() = 0;                                               // +0x14
    virtual int SetClearColor(const float *rgb) = 0;                        // +0x18
    virtual int SetClearDepth(float z) = 0;                                 // +0x1C
    virtual int Stub20(int a) = 0;                                          // +0x20
    virtual int Stub24(int a) = 0;                                          // +0x24
    virtual int Clear(unsigned what) = 0;                                   // +0x28
    virtual int Stub2C(int a, int b, int c) = 0;                            // +0x2C
    virtual int Stub30(int a) = 0;                                          // +0x30
    virtual int Stub34(int a, int b, int c) = 0;                            // +0x34
    virtual int Stub38(int a, int b) = 0;                                   // +0x38
    virtual int SetAlphaFunc(int cmp, float ref) = 0;                       // +0x3C
    virtual int SetDepthFunc(int cmp) = 0;                                  // +0x40
    virtual void ResetStates() = 0;                                         // +0x44
    virtual int Frame(int phase) = 0;                                       // +0x48
    virtual unsigned SetState(unsigned flag, int on) = 0;                   // +0x4C
    virtual int SetFog(const Fog *fog) = 0;                               // +0x50
    // +0x54 orig 0x100063A0: empty, inline (its copy follows ~Device, which needs this vtable first through the inline
    // ~DeviceBase, before the deleting destructor, as VC6 orders a vtable's inline functions). vdbase.obj has a second
    // copy, which the linker drops
    virtual void SetMaterial(const Material *m) {}
    virtual int SetViewport(const int *xywh) = 0;                           // +0x58
    virtual void DrawMesh(const void *mesh) = 0;                            // +0x5C
    virtual void SetObjectMatrix(const Matrix *m) = 0;                      // +0x60
    virtual void SetCameraMatrix(const Matrix *m) = 0;                      // +0x64
    virtual void SetPerspective(float zoom, float aspect, float znear, float zfar) = 0;                 // +0x68
    virtual void SetOrtho(float l, float t, float r, float b, float znear, float zfar) = 0;            // +0x6C
    virtual void Project(float *out, const float *in) = 0;                  // +0x70
    virtual void ClearLights() = 0;                                         // +0x74
    virtual void AddLight(void *light) = 0;                                 // +0x78
    virtual void DrawPoints(const GVertex *v, int n) = 0;                   // +0x7C
    virtual void DrawLines(const GVertex *v, int n) = 0;                    // +0x80
    virtual void DrawLineStrip(const GVertex *v, int n) = 0;                // +0x84
    virtual void DrawTriangles(const GVertex *v, int n) = 0;                // +0x88
    virtual void DrawTriStrip(const GVertex *v, int n) = 0;                 // +0x8C
    virtual void DrawTriFan(const GVertex *v, int n) = 0;                   // +0x90
    virtual void DrawPolygon(const GVertex *v, int n) = 0;                  // +0x94
    virtual void Begin(int prim);                                           // +0x98 orig 0x100157F0
    virtual void Vertex(const GVertex *v);                                  // +0x9C orig 0x10015810
    virtual int MaxVertices();                                              // +0xA0 orig 0x100157E0
    virtual void FillRect(int x, int y, int w, int h) = 0;                  // +0xA4
    virtual void DrawSprite(const void *quad) = 0;                          // +0xA8
    virtual int StubAC(int a) = 0;                                          // +0xAC
    virtual int StubB0(int a) = 0;                                          // +0xB0
    virtual int StubB4(int a) = 0;                                          // +0xB4
};
// A 3D device of a driver at one colour depth (0x98 bytes, vtable 0x10017338). The stubs d3d.vd leaves unimplemented
// are inline: their out-of-line copies follow the constructor (which emits the vtable), folded by the linker
// (0x100055B0, 0x100055C0, 0x100055D0); SetClearDepth's is at 0x10008810. The last three, whose slots hold that address
// too, are only declared: the link step (objalias.py) points them at SetClearDepth
struct Device : DeviceBase {
    Mode *modes;                // +0x6C
    TexMgr *texmgr;             // +0x70
    Image *locked;              // +0x74
    int error;                  // +0x78 0 ok, 1 no texture manager or frame image, 2 the driver could not be opened
    DevRec *rec;                // +0x7C
    char pad80[0x10];
    Light *lights;              // +0x90
    int closed;                 // +0x94
    Device();
    ~Device();
    int OpenSurfaces(int w, int h);
    // The viewport from four ints (inline; written out in the callers, VC6 schedules the array's address later)
    void SetViewportRect(int x, int y, int w, int h) { int vp[4] = { x, y, w, h }; SetViewport(vp); }
    int ResetImage(int w, int h);
    void ClearStats() { stats[0] = 0; stats[1] = 0; stats[2] = 0; stats[3] = 0; stats[4] = 0; stats[5] = 0; stats[6] = 0; }
    void OpenWindow(HWND w);
    int Open(int w, int h);
    int Close();
    void *Lock(int flags);
    int Unlock();
    int SetClearColor(const float *rgb);
    int SetClearDepth(float z);
    int Stub20(int a) { return 0; }
    int Stub24(int a) { return 0; }
    int Clear(unsigned what);
    int Stub2C(int a, int b, int c) { return 0; }
    int Stub30(int a) { return 0; }
    int Stub34(int a, int b, int c) { return 0; }
    int Stub38(int a, int b) { return 0; }
    int SetAlphaFunc(int cmp, float ref);
    int SetDepthFunc(int cmp);
    void ResetStates();
    int Frame(int phase);
    unsigned SetState(unsigned flag, int on);
    void SetProject(int on);    // orig 0x100019E0
    // Sets or clears state bits. Inline with its own parameters: written out in the cases, VC6 swaps the zero and
    // flag registers and saves ebx at entry
    void SetBit(unsigned f, int o) { if (o) state |= f; else state &= ~f; }
    int SetFog(const Fog *fog);
    void SetMaterial(const Material *m);
    int SetViewport(const int *xywh);
    void DrawMesh(const void *mesh);
    void SetObjectMatrix(const Matrix *m);
    void SetCameraMatrix(const Matrix *m);
    void SetPerspective(float zoom, float aspect, float znear, float zfar);
    void SetOrtho(float l, float t, float r, float b, float znear, float zfar);
    void Project(float *out, const float *in);
    void ClearLights();
    void AddLight(void *light);
    void DrawPoints(const GVertex *v, int n);
    void DrawLines(const GVertex *v, int n);
    void DrawLineStrip(const GVertex *v, int n);
    void DrawTriangles(const GVertex *v, int n);
    void DrawTriStrip(const GVertex *v, int n);
    void DrawTriFan(const GVertex *v, int n);
    void DrawPolygon(const GVertex *v, int n);
    void FillRect(int x, int y, int w, int h);
    void DrawSprite(const void *quad);
    int StubAC(int a);
    int StubB0(int a);
    int StubB4(int a);
    void LightFace(const GVertex *v);
    void ShadeVertex(const GVertex *v);
    void LightVertex(const GVertex *v);
    void ColorVertex(const GVertex *v);
    void CountClipped();
    void StartTri();
    int StripFace(const GVertex *v, const GVertex *b, const GVertex *c);
};
#endif
