// The DirectDraw interfaces ALIBI's application object calls, with only the methods it uses. Needs Guid (appinfo.h).
#ifndef DDRAWTYPES_H
#define DDRAWTYPES_H
// DDSURFACEDESC (0x6C bytes)
struct SurfaceDesc {
    unsigned long size;     // +0x00
    unsigned long flags;    // +0x04 1: the caps are valid
    char pad08[0x60];
    unsigned long caps;     // +0x68 0x200: the primary surface
};
struct DDSurface {
    virtual long __stdcall QueryInterface(const Guid &iid, void **out) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
};
struct IDirectDraw {
    virtual long __stdcall QueryInterface(const Guid &iid, void **out) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual void __stdcall V0C() = 0; virtual void __stdcall V10() = 0; virtual void __stdcall V14() = 0;
    virtual long __stdcall CreateSurface(SurfaceDesc *desc, DDSurface **out, void *outer) = 0;     // +0x18
    virtual void __stdcall V1C() = 0; virtual void __stdcall V20() = 0; virtual void __stdcall V24() = 0;
    virtual void __stdcall V28() = 0; virtual void __stdcall V2C() = 0; virtual void __stdcall V30() = 0;
    virtual void __stdcall V34() = 0; virtual void __stdcall V38() = 0; virtual void __stdcall V3C() = 0;
    virtual void __stdcall V40() = 0; virtual void __stdcall V44() = 0; virtual void __stdcall V48() = 0;
    virtual void __stdcall V4C() = 0;
    virtual long __stdcall SetCooperativeLevel(void *wnd, unsigned long flags) = 0;                // +0x50
};
#endif
