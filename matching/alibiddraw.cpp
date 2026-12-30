// Matching decompilation: ALIBI's DirectDraw display (platform library, /Ox /Oa; orig 0x42FB60-0x431E85): the display
// object, its list of modes, setting a mode, presenting an image (through the pixel converters), the palette, locking
// the screen into an image, the error texts, the display's own window and its class.
// Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
#include <windows.h>
#include <string.h>
#include <ddraw.h>
#include "image.h"
#include "listnode.h"

#include "alibi.h"

// The row converters (alibiapp.cpp's): (dst, src, bytes)
void Mem_Copy(void *dst, const void *src, unsigned n);
#include "pixels.h"
void Pix_Double8(unsigned char *dst, unsigned char *src, unsigned n);
void Pix_Double16(unsigned short *dst, unsigned short *src, unsigned n);
void Pix_Double24(void *dst, void *src, unsigned n);
void Pix_Double32(unsigned *dst, unsigned *src, unsigned n);
typedef void (*RowFn)(void *dst, void *src, unsigned n);

inline Object::Object() { error = 0; }
inline Object::~Object() {}

// A display mode (0x2C bytes, vtable 0x476904: its deleting destructor folded with the codecs' at 0x437B50)
struct Mode : ListNode {
    unsigned flags;         // +0x0C 1: a 320x240 mode drawn doubled (640x480 set), 2: needs DDSCL_ALLOWMODEX
    short index;            // +0x10 what SetMode returns (0x80 up)
    int width;              // +0x14
    int height;             // +0x18
    int pitch;              // +0x1C bytes per row
    int bpp;                // +0x20 8, 15, 16, 24 or 32
    int bytes_pp;           // +0x24 (bpp + 1) / 8
    int buffers;            // +0x28 the surfaces SetMode got (3, or 2); nothing reads it
    Mode() { flags = 0; }
};

// The enumerated modes, the last added first
struct ModeList {
    Mode *head;
    Mode *tail;
    int count;
    ModeList() { head = tail = 0; count = 0; }
    ~ModeList() { while (head) Remove(head); }
    // at the head (unless it has a neighbour in a list; a list's only element isn't noticed)
    void AddHead(Mode *n)
    {
        if (n->prev || n->next) return;
        n->prev = 0;
        n->next = head;
        if (head) head->prev = n;
        else tail = n;
        head = n;
        count++;
    }
    // Original bug, kept, in this and the other lists' Remove (alibiapp.cpp, alibilstream.cpp, loader3ds.h,
    // sceneloader.h, sceneloader3dge.cpp, vdlist.h, vdwindow.cpp): after the first node is removed, the new first one's
    // prev, or tail when none is left, still points at it. In the program it does no harm: AddHead sets both again,
    // Remove looks at prev only behind the first node, and the one other reader, DDraw::PrevMode, has a list that loses
    // its modes only all at once, at the end
    void Remove(Mode *n)
    {
        count--;
        // The two clears in every branch, as in the other lists' Remove, where it matters (here VC6 gives the same code
        // for them once after the branches)
        if (n == head) {
            head = (Mode *)n->next;
            n->next = 0;
            n->prev = 0;
        } else if (!n->next) {
            tail = (Mode *)n->prev;
            n->prev->next = 0;
            n->next = 0;
            n->prev = 0;
        } else {
            n->prev->next = n->next;
            n->next->prev = n->prev;
            n->next = 0;
            n->prev = 0;
        }
    }
};

// A display: its modes, and setting one (vtable 0x4768D8). Its destructor is written (an implicit one doesn't store the
// vtable on the way down)
struct Display : Object {
    ModeList modes;         // +0x08
    ~Display() {}
    virtual int SetModeNode(Mode *m) = 0;
    virtual int SetMode(int w, int h, int bpp) = 0;
    virtual int NextMode() = 0;
    virtual int PrevMode() = 0;
    virtual void Release() {}               // the original's slot: an empty function (folded, 0x409480)
    virtual Mode *FindMode(int w, int h, int bpp) = 0;
    virtual int Present(Image *img) = 0;
    virtual int SetPalette(unsigned char *pal) = 0;
    virtual void WaitVSync() {}             // likewise
};

// The DirectDraw display (0x840 bytes, vtable 0x4768AC)
struct DDraw : Display {
    Mode *mode;             // +0x014 the current one, 0 when none is set
    int unused;             // +0x018
    int ok;                 // +0x01C SetOk's
    int code;               // +0x020 the last error's
    char text[0x100];       // +0x024 and its text
    IDirectDraw *ddraw;     // +0x124
    IDirectDrawSurface *surface[2];     // +0x128 the flipping primary and its back buffer
    IDirectDrawPalette *palette;        // +0x130 (8-bit modes)
    PALETTEENTRY entries[0x100];        // +0x134
    Image *locked;          // +0x534 the image LockScreen filled, 0 when nothing is locked
    unsigned char rgb[0x300];           // +0x538 the palette last set
    unsigned char lockable; // +0x838 1: the primary can be locked (Present draws into it and doesn't flip)
    HWND hwnd;              // +0x83C the app window, or an own "ADDrawClass" popup
    DDraw();
    DDraw(int w, int h, int bpp);
    ~DDraw();
    void Init();
    const char *ErrorText();
    int SetModeNode(Mode *m);
    int SetMode(int w, int h, int bpp);
    virtual int NextMode();
    virtual int PrevMode();
    virtual void Release();
    virtual Mode *FindMode(int w, int h, int bpp);
    virtual int Present(Image *img);
    virtual int SetPalette(unsigned char *pal);
    virtual void WaitVSync();
    Image *LockScreen(WORD index);
    void Unlock();
    void SetOk(int v);
    void SetError(int c, const char *t);
    int CheckResult(HRESULT hr);
};

typedef HRESULT (WINAPI *DDCreateFn)(GUID *guid, IDirectDraw **dd, IUnknown *outer);

ModeList *g_dd_modes;       // 0x5B52E4 the display's modes
IDirectDrawSurface *g_dd_offscreen; // 0x5B55E8 a system-memory copy of the primary (Present draws into it)
int g_dd_mode_index;        // 0x5B55EC the next mode's index
// zero-initialised: after the uninitialised in .bss, in definition order
int g_dd_class_refs = 0;    // 0x5B55F0 "ADDrawClass" registrations; 0: no display
int g_dd_is_nt = 0;         // 0x5B55F4
HMODULE g_dd_dll = 0;       // 0x5B55F8 DDRAW.DLL
WORD g_dd_surface_idx = 0;  // 0x5B55FC the surface LockScreen locked

int DDraw_RegisterClass(HINSTANCE inst);
int DDraw_UnregisterClass();
int DDraw_AddMode(int unused, int index, unsigned char modex, unsigned char doubled, DWORD width, DWORD height,
                  DWORD pitch, int buffers, DWORD bpp);
void Display_Idle();
HRESULT WINAPI DDraw_EnumModeA(DDSURFACEDESC *sd, void *ctx);
HRESULT WINAPI DDraw_EnumModeB(DDSURFACEDESC *sd, void *ctx);
LRESULT CALLBACK WndProc_DDraw(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

// orig 0x42FB60
DDraw::DDraw()
{
    Init();
}

// orig 0x42FB80: and the mode, unless Init set the error field. Original bug, kept: a DirectDraw call that failed there
// doesn't set it (CheckResult), so the mode is still tried
DDraw::DDraw(int w, int h, int bpp)
{
    Init();
    if (IsOk()) SetMode(w, h, bpp);
}

// orig 0x42FBD0: leaves the mode, releases DirectDraw, destroys the own window (or hides the app's), unloads the
// library and drops the class (which frees the modes)
DDraw::~DDraw()
{
    if (ddraw) {
        Release();
        ShowCursor(FALSE);
        ddraw->Release();
        ddraw = 0;
    }
    if (hwnd) {
        if (!App_GetWindow()) {
            ShowWindow(hwnd, SW_SHOW);
            DestroyWindow(hwnd);
        } else
            App_Show(0);
        hwnd = 0;
    }
    if (g_dd_dll) {
        FreeLibrary(g_dd_dll);
        g_dd_dll = 0;
    }
    g_dd_modes = &modes;
    DDraw_UnregisterClass();
    ShowCursor(TRUE);
}

// orig 0x42FCA0: loads DirectDraw, registers the class, takes the app window (or makes an own popup), creates the
// DirectDraw object, lists the modes twice (the second time with mode X allowed) and adds 320x240 modes drawn doubled
// for the 640x480 depths there are. The first cooperative level's result is ignored (the original's). Original bug,
// kept: ddraw and hwnd are not set when DDRAW.DLL can't be loaded or has no DirectDrawCreate (ddraw also when there is
// no window), and the destructor uses them
void DDraw::Init()
{
    OSVERSIONINFOA vi;
    g_dd_offscreen = 0;
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (!GetVersionExA(&vi)) g_dd_is_nt = 1;
    else g_dd_is_nt = vi.dwPlatformId == VER_PLATFORM_WIN32_NT;
    mode = 0;
    locked = 0;
    palette = 0;
    surface[1] = 0;
    surface[0] = 0;
    g_dd_modes = &modes;
    SetError(0, "Ok");
    SetOk(1);
    g_dd_dll = LoadLibraryA("DDRAW.DLL");
    if (!g_dd_dll) {
        SetError(101, "No Direct Draw support found.");
        SetOk(0);
        return;
    }
    DDCreateFn create = (DDCreateFn)GetProcAddress(g_dd_dll, "DirectDrawCreate");
    if (!create) {
        SetError(101, "Direct Draw library corrupted.");
        SetOk(0);
        return;
    }
    if (!DDraw_RegisterClass(0)) {
        strcpy(text, "Could not initialize the Win32 environment");
        error = code = 112;
        return;
    }
    hwnd = App_GetWindow();
    if (hwnd) App_Show(2);
    else {
        hwnd = CreateWindowExA(WS_EX_TOPMOST, "ADDrawClass", "", WS_POPUP | WS_VISIBLE, 3170, 3170, 40, 40, 0, 0, 0, 0);
        if (!hwnd) {
            char *msg;
            FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(),
                           MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPSTR)&msg, 0, 0);
            strcpy(text, "Could not create DirectDraw window: ");
            strcat(text, msg);
            error = code = 112;
            LocalFree(msg);
            return;
        }
    }
    if (CheckResult(create(0, &ddraw, 0))) return;
    ddraw->SetCooperativeLevel(0, DDSCL_NORMAL);
    if (CheckResult(ddraw->SetCooperativeLevel(hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_NOWINDOWCHANGES))) return;
    if (CheckResult(ddraw->EnumDisplayModes(0, 0, 0, DDraw_EnumModeA))) return;
    if (CheckResult(ddraw->SetCooperativeLevel(hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN | DDSCL_NOWINDOWCHANGES |
                                                         DDSCL_ALLOWMODEX))) return;
    if (CheckResult(ddraw->EnumDisplayModes(0, 0, 0, DDraw_EnumModeB))) return;
    if (CheckResult(ddraw->SetCooperativeLevel(hwnd, DDSCL_NORMAL))) return;
    if (FindMode(640, 480, 8)) DDraw_AddMode(0, g_dd_mode_index++, 0, 1, 320, 240, 320, 2, 8);
    if (FindMode(640, 480, 16)) DDraw_AddMode(0, g_dd_mode_index++, 0, 1, 320, 240, 640, 2, 16);
    Mode *m = FindMode(640, 480, 24);
    if (m && m->bpp == 24) DDraw_AddMode(0, g_dd_mode_index++, 0, 1, 320, 240, 960, 2, 24);
    m = FindMode(640, 480, 32);
    if (m && m->bpp == 32) DDraw_AddMode(0, g_dd_mode_index++, 0, 1, 320, 240, 1280, 2, 32);
}

// orig 0x430090: SetMode with the mode's size and depth
int DDraw::SetModeNode(Mode *m)
{
    if (!m) return 0;
    return SetMode(m->width, m->height, m->bpp);
}

// orig 0x4300C0: switches to a listed mode: the flipping primary with two back buffers, else one, else outside video
// memory; a 15-bit "16-bit" mode is told by its red mask; in 8 bits a black palette; whether the primary can be locked;
// the system-memory copy. Returns the mode's index, 0 on an error. The two cooperative levels and the two display modes
// are separate calls (a ternary argument becomes arithmetic); the lock loop tests DDERR_SURFACELOST before
// DDERR_WASSTILLDRAWING
int DDraw::SetMode(int w, int h, int bpp)
{
    SetOk(1);
    if (!g_dd_class_refs) return 0;
    if (mode) DDraw::Release();
    mode = FindMode(w, h, bpp);
    if (!mode) {
        SetError(107, "Could not find requested mode");
        return 0;
    }
    if (mode->flags & 2) {
        if (CheckResult(ddraw->SetCooperativeLevel(hwnd, 0x55))) return 0;
    } else {
        if (CheckResult(ddraw->SetCooperativeLevel(hwnd, 0x15))) return 0;
    }
    if (mode->flags & 1) {
        if (CheckResult(ddraw->SetDisplayMode(w * 2, h * 2, mode->bpp))) return 0;
    } else {
        if (CheckResult(ddraw->SetDisplayMode(w, h, mode->bpp))) return 0;
    }
    HWND wnd = hwnd;
    if (wnd) {
        if (App_GetWindow()) App_Show(1);
        else {
            ShowWindow(wnd, SW_SHOW);
            SetForegroundWindow(wnd);
            SetWindowPos(wnd, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 0);
        }
    }
    DDSURFACEDESC sd;
    sd.dwSize = sizeof(sd);
    sd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
    sd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_VIDEOMEMORY;
    sd.dwBackBufferCount = 2;
    mode->buffers = 3;
    if (ddraw->CreateSurface(&sd, &surface[0], 0)) {
        sd.dwBackBufferCount = 1;
        mode->buffers = 2;
        if (ddraw->CreateSurface(&sd, &surface[0], 0)) {
            sd.ddsCaps.dwCaps &= ~DDSCAPS_VIDEOMEMORY;
            if (CheckResult(ddraw->CreateSurface(&sd, &surface[0], 0))) return 0;
        }
    }
    if (mode->bpp == 16) {
        DDPIXELFORMAT pf;
        pf.dwSize = sizeof(pf);
        surface[0]->GetPixelFormat(&pf);
        if (pf.dwRBitMask < 0x8000 && pf.dwRBitMask > 0x1FFF) mode->bpp = 15;
    }
    DDSCAPS caps;
    caps.dwCaps = DDSCAPS_BACKBUFFER;
    if (CheckResult(surface[0]->GetAttachedSurface(&caps, &surface[1]))) return 0;
    if (bpp == 8) {
        if (CheckResult(surface[0]->GetCaps(&caps))) return 0;
        if (!(caps.dwCaps & DDCAPS_PALETTE)) {     // (a driver caps flag on surface caps: DDSCAPS_VISIBLE)
            SetError(113, "Device lacks DirectDraw palette support.");
            return 0;
        }
        for (int i = 0; i < 0x100; i++) {
            entries[i].peRed = 0;
            entries[i].peGreen = 0;
            entries[i].peBlue = 0;
            entries[i].peFlags = 0;
        }
        if (CheckResult(ddraw->CreatePalette(DDPCAPS_8BIT | DDPCAPS_ALLOW256, entries, &palette, 0))) return 0;
        if (CheckResult(surface[0]->SetPalette(palette))) return 0;
        if (CheckResult(surface[1]->SetPalette(palette))) return 0;
    }
    sd.dwSize = sizeof(sd);
    while (1) {
        HRESULT hr = surface[0]->Lock(0, &sd, DDLOCK_WRITEONLY, 0);
        if (hr == DD_OK) {
            lockable = 1;
            if (CheckResult(surface[0]->Unlock(0))) return 0;
            break;
        }
        if (hr == DDERR_SURFACELOST) {
            if (CheckResult(surface[0]->Restore())) return 0;
            Display_Idle();
        } else if (hr != DDERR_WASSTILLDRAWING) {
            lockable = 0;
            break;
        }
    }
    sd.dwSize = sizeof(sd);
    sd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    surface[0]->GetSurfaceDesc(&sd);
    sd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    sd.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
    if (ddraw->CreateSurface(&sd, &g_dd_offscreen, 0)) g_dd_offscreen = 0;
    ShowCursor(FALSE);
    SetCursor(0);
    SetCapture(hwnd);
    return mode->index;
}

// orig 0x430550: leaves the mode: a black palette, the primary cleared, the desktop's mode back, the primary, the
// offscreen surface and the palette released, the window hidden. Original bug, kept: the back buffer's reference
// (surface[1], from GetAttachedSurface) is neither released nor cleared. The blit's struct is declared before the `if`
// (in it its stores move)
void DDraw::Release()
{
    SetOk(1);
    if (palette && mode->bpp == 8) {
        for (int i = 0; i < 0x100; i++) {
            entries[i].peRed = 0;
            entries[i].peGreen = 0;
            entries[i].peBlue = 0;
        }
        palette->SetEntries(0, 0, 0x100, entries);
    }
    IDirectDrawSurface *prim = surface[0];
    DDBLTFX fx;
    if (prim) {
        fx.dwSize = sizeof(fx);
        fx.dwFillColor = 0;
        prim->Blt(0, 0, 0, DDBLT_COLORFILL, &fx);
    }
    if (mode) mode = 0;
    IDirectDraw *dd = ddraw;
    if (dd) {
        dd->SetCooperativeLevel(hwnd, DDSCL_NORMAL);
        dd->RestoreDisplayMode();
    }
    if (prim) {
        prim->Release();
        surface[0] = 0;
    }
    if (g_dd_offscreen) {
        g_dd_offscreen->Release();
        g_dd_offscreen = 0;
    }
    if (palette) {
        palette->Release();
        palette = 0;
    }
    HWND w = hwnd;
    if (w) {
        App_Show(0);
        ShowWindow(w, SW_HIDE);
    }
    ReleaseCapture();
    ShowCursor(TRUE);
}

// orig 0x430670: the next listed mode with this depth (after the last, the first)
int DDraw::NextMode()
{
    SetOk(1);
    if (mode && g_dd_class_refs) {
        int bpp = mode->bpp;
        Mode *n = mode;
        do {
            n = (Mode *)n->next;
            if (!n) n = modes.head;
        } while (n->bpp != bpp);
        SetMode(n->width, n->height, n->bpp);
        return 1;
    }
    SetError(103, "No mode has been selected");
    return 0;
}

// orig 0x4306D0: the previous one
int DDraw::PrevMode()
{
    SetOk(1);
    if (mode && g_dd_class_refs) {
        int bpp = mode->bpp;
        Mode *n = mode;
        do {
            n = (Mode *)n->prev;
            if (!n) n = modes.tail;
        } while (n->bpp != bpp);
        SetModeNode(n);
        return 1;
    }
    SetError(103, "No mode has been selected");
    return 0;
}

// orig 0x430720: the listed mode with this size and depth, else the same size at the other 15/16 or 24/32 depth
Mode *DDraw::FindMode(int w, int h, int bpp)
{
    Mode *n;
    for (n = modes.head; n; n = (Mode *)n->next)
        if (w == n->width && h == n->height && bpp == n->bpp) return n;
    int alt = 0;
    if (bpp == 15 || bpp == 16) alt = 31 - bpp;
    if (bpp == 24 || bpp == 32) alt = 56 - bpp;
    if (alt)
        for (n = modes.head; n; n = (Mode *)n->next)
            if (w == n->width && h == n->height && alt == n->bpp) return n;
    return 0;
}

// orig 0x4307A0: copies an image of the mode's size to the screen, row by row through the converter for the image's
// format and the mode's depth (a plain copy where there is none, as from or to 8 bits): into the system-memory copy
// (then onto the primary or the back buffer), or straight into the primary (when it can be locked) or the back buffer;
// then flips, unless the primary was drawn. The doubled modes widen the image first and write each row twice. Original
// bugs, kept: the doubling buffer leaks on an error, doubling takes the image's pixels to be as large as the mode's,
// the locked surface's own pitch (sd.lPitch) is ignored for the mode's, and so is BltFast's result (a lost surface goes
// unnoticed here). The format tests read the image's fields, not locals (a local format or size lets the compiler
// thread the if chains); `|` in the first test is the original's
int DDraw::Present(Image *img)
{
    if (!surface[0] | !surface[1]) {
        SetError(112, "Display surface has not been initialized");
        return 0;
    }
    if (!img || !img->pixels || !img->IsOk()) {
        SetError(102, "One or more invalid parameters");
        return 0;
    }
    if (locked) {
        SetError(109, "Attempted copy to locked surface");
        return 0;
    }
    Mode *m = mode;
    int w = img->width;
    if (m->width != w || m->height != img->height) {
        SetError(104, "Incompatible size");
        return 0;
    }
    unsigned char *src = img->pixels;
    RowFn conv = (RowFn)Mem_Copy;
    if (img->format == 15 && m->bpp == 16) conv = (RowFn)Pix_15to16;
    if (img->format == 16 && m->bpp == 15) conv = (RowFn)Pix_16to15;
    if (img->format == 24 && m->bpp == 32) conv = (RowFn)Pix_24to32;
    if (img->format == 32 && m->bpp == 24) conv = (RowFn)Pix_32to24;
    if (img->format == 16 && m->bpp == 32) conv = (RowFn)Pix_16to32;
    if (img->format == 15 && m->bpp == 32) conv = (RowFn)Pix_15to32;
    if (img->format == 32 && m->bpp == 16) conv = (RowFn)Pix_32to16;
    if (img->format == 32 && m->bpp == 15) conv = (RowFn)Pix_32to15;
    if (img->format == 24 && m->bpp == 15) conv = (RowFn)Pix_24to15;
    if (img->format == 24 && m->bpp == 16) conv = (RowFn)Pix_24to16;
    if (img->format == 15 && m->bpp == 24) conv = (RowFn)Pix_15to24;
    if (img->format == 16 && m->bpp == 24) conv = (RowFn)Pix_16to24;
    int mul = 1;
    unsigned char *dbl = 0;
    if (m->flags & 1) {
        unsigned n = m->bytes_pp * img->pixel_count;
        dbl = new unsigned char[n * 2];
        if (img->bytes_pp == 1) Pix_Double8(dbl, src, n);
        if (img->bytes_pp == 2) Pix_Double16((unsigned short *)dbl, (unsigned short *)src, n);
        if (img->bytes_pp == 3) Pix_Double24(dbl, src, n);
        if (img->bytes_pp == 4) Pix_Double32((unsigned *)dbl, (unsigned *)src, n);
        src = dbl;
        mul = 2;
    }
    int depth = m->bpp;
    if (depth != 8 && depth != 15 && depth != 16 && depth != 24 && depth != 32) {
        SetError(106, "Unsupported format");
        return 0;
    }
    DDSURFACEDESC sd;
    IDirectDrawSurface *target = 0, *lock;
    sd.dwSize = sizeof(sd);
    if (g_dd_offscreen) {
        lock = g_dd_offscreen;
        if (lockable) target = surface[0];
        else target = surface[1];
    } else {
        if (lockable) lock = surface[0];
        else lock = surface[1];
    }
    while (1) {
        HRESULT hr = lock->Lock(0, &sd, DDLOCK_WRITEONLY, 0);
        if (hr == DD_OK) break;
        if (hr == DDERR_SURFACELOST) {
            if (CheckResult(lock->Restore())) return 0;
            if (mode->flags & 1) Display_Idle();
        } else if (hr != DDERR_WASSTILLDRAWING) {
            CheckResult(hr);
            return 0;
        }
    }
    m = mode;
    unsigned char *dst = (unsigned char *)sd.lpSurface;
    int pitch = m->pitch * mul;
    if (g_dd_offscreen) pitch = m->bytes_pp * m->width * mul;
    unsigned row = img->bytes_pp * img->width * mul;
    if (m->flags & 1) {
        for (int y = 0; y < m->height; y++) {
            conv(dst, src, row);
            dst += pitch;
            conv(dst, src, row);
            dst += pitch;
            src += row;
        }
    } else {
        for (int y = 0; y < m->height; y++) {
            conv(dst, src, row);
            dst += pitch;
            src += row;
        }
    }
    if (CheckResult(lock->Unlock(0))) return 0;
    if (g_dd_offscreen) {
        RECT r;
        if (mode->flags & 1) SetRect(&r, 0, 0, mode->width * 2, mode->height * 2);
        else SetRect(&r, 0, 0, mode->width, mode->height);
        target->BltFast(0, 0, lock, &r, DDBLTFAST_WAIT);
    }
    if (!lockable) {
        while (1) {
            HRESULT hr = surface[0]->Flip(0, 0);
            if (hr == DD_OK) break;
            if (hr == DDERR_SURFACELOST) {
                if (CheckResult(surface[0]->Restore())) return 0;
                if (mode->flags & 1) Display_Idle();
            } else if (hr != DDERR_WASSTILLDRAWING) {
                CheckResult(hr);
                return 0;
            }
        }
    }
    if (mode->flags & 1) delete dbl;
    return 1;
}

// orig 0x430C70: sets the 8-bit palette (RGB x 256; kept). 1 also in the other depths. The mode is read before its
// check (the original's)
int DDraw::SetPalette(unsigned char *pal)
{
    SetOk(1);
    if (mode->bpp != 8) return 1;
    if (!palette) {
        SetError(113, "Unable to initialize palette");
        return 0;
    }
    if (!mode) {
        SetError(103, "No mode has been selected");
        return 0;
    }
    for (int i = 0; i < 0x100; i++) {
        entries[i].peRed = pal[i * 3];
        entries[i].peGreen = pal[i * 3 + 1];
        entries[i].peBlue = pal[i * 3 + 2];
    }
    memcpy(rgb, pal, 0x300);
    return !CheckResult(palette->SetEntries(0, 0, 0x100, entries));
}

// orig 0x430D30
void DDraw::WaitVSync()
{
    if (ddraw) CheckResult(ddraw->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, 0));
}

// orig 0x430D60-0x430D9A: its start-up stubs
Image g_screen;             // 0x5B52B8 the image LockScreen describes the locked surface in
unsigned char g_screen_colours[0x300];  // 0x5B52E8 and its palette

// orig 0x430DA0: locks the primary (index 0) or the back buffer (1 and up; the primary when it can be locked) into
// g_screen. 0 without a mode, in the doubled and mode X modes, or on an error. Original bugs, kept: `locked` stays set
// after a failed lock, the pitch is the mode's, not the locked surface's, and g_screen keeps both pointers after
// Unlock, so its destructor would delete the surface's memory and a static array (nothing calls this). The image is
// filled through `locked` (then its palette loop keeps a pointer and a count)
Image *DDraw::LockScreen(WORD index)
{
    if (!mode) return 0;
    if (locked) Unlock();
    if (mode->flags & 1) return 0;
    if (mode->flags & 2) return 0;
    locked = &g_screen;
    locked->width = mode->width;
    locked->height = mode->height;
    locked->pixel_count = locked->width * locked->height;
    locked->bytes_pp = mode->bytes_pp;
    locked->pitch = mode->pitch;
    locked->format = mode->bpp;
    DDSURFACEDESC sd;
    sd.dwSize = sizeof(sd);
    g_dd_surface_idx = index;
    if (index > 1) g_dd_surface_idx = 1;
    if (lockable) g_dd_surface_idx = 0;
    while (1) {
        HRESULT hr = surface[g_dd_surface_idx]->Lock(0, &sd, 0, 0);
        if (hr == DD_OK) break;
        if (hr == DDERR_SURFACELOST) {
            if (CheckResult(surface[g_dd_surface_idx]->Restore())) return 0;
        } else if (hr != DDERR_WASSTILLDRAWING) {
            CheckResult(hr);
            return 0;
        }
    }
    locked->pixels = (unsigned char *)sd.lpSurface;
    locked->palette = g_screen_colours;
    if (mode->bytes_pp == 1) {
        for (int i = 0; i < 0x100; i++) {
            locked->palette[i * 3] = entries[i].peRed;
            locked->palette[i * 3 + 1] = entries[i].peGreen;
            locked->palette[i * 3 + 2] = entries[i].peBlue;
        }
    }
    return locked;
}

// orig 0x430F20
void DDraw::Unlock()
{
    if (locked) {
        CheckResult(surface[g_dd_surface_idx]->Unlock(0));
        locked = 0;
    }
}

// orig 0x430F60
void DDraw::SetOk(int v)
{
    ok = v;
}

// orig 0x430F70
void DDraw::SetError(int c, const char *t)
{
    code = c;
    strcpy(text, t);
    error = code;
    SetOk(0);
}

// orig 0x430FC0
const char *DDraw::ErrorText()
{
    return text;
}

// orig 0x430FD0: 0 for DD_OK; else the error's text, code 110 (the error field is left alone) and hr. The cases are in the
// order of their names (their texts are stored in that order)
int DDraw::CheckResult(HRESULT hr)
{
    char buf[0x100];
    const char *msg;
    switch (hr) {
    case DD_OK:
        return 0;
    case DDERR_ALREADYINITIALIZED:
        msg = "The object has already been initialized.";
        break;
    case DDERR_BLTFASTCANTCLIP:
        msg = "A DirectDrawClipper object is attached to a source surface that has passed into a call to the IDirectDrawSurface2::BltFast method.";
        break;
    case DDERR_CANNOTATTACHSURFACE:
        msg = "A surface cannot be attached to another requested surface.";
        break;
    case DDERR_CANNOTDETACHSURFACE:
        msg = "A surface cannot be detached from another requested surface.";
        break;
    case DDERR_CANTCREATEDC:
        msg = "Windows cannot create any more device contexts (DCs).";
        break;
    case DDERR_CANTDUPLICATE:
        msg = "Primary and 3D surfaces, or surfaces that are implicitly created, cannot be duplicated.";
        break;
    case DDERR_CANTLOCKSURFACE:
        msg = "Access to this surface is refused because an attempt was made to lock the primary surface without DCI support.";
        break;
    case DDERR_CANTPAGELOCK:
        msg = "An attempt to page lock a surface failed. Page lock will not work on a display-memory surface or an emulated primary surface.";
        break;
    case DDERR_CANTPAGEUNLOCK:
        msg = "An attempt to page unlock a surface failed. Page unlock will not work on a display-memory surface or an emulated primary surface.";
        break;
    case DDERR_CLIPPERISUSINGHWND:
        msg = "An attempt was made to set a clip list for a DirectDrawClipper object that is already monitoring a window handle.";
        break;
    case DDERR_COLORKEYNOTSET:
        msg = "No source color key is specified for this operation.";
        break;
    case DDERR_CURRENTLYNOTAVAIL:
        msg = "No support is currently available.";
        break;
    case DDERR_DCALREADYCREATED:
        msg = "A device context (DC) has already been returned for this surface. Only one DC can be retrieved for each surface.";
        break;
    case DDERR_DIRECTDRAWALREADYCREATED:
        msg = "A DirectDraw object representing this driver has already been created for this process.";
        break;
    case DDERR_EXCEPTION:
        msg = "An exception was encountered while performing the requested operation.";
        break;
    case DDERR_EXCLUSIVEMODEALREADYSET:
        msg = "An attempt was made to set the cooperative level when it was already set to exclusive.";
        break;
    case DDERR_GENERIC:
        msg = "There is an undefined error condition.";
        break;
    case DDERR_HEIGHTALIGN:
        msg = "The height of the provided rectangle is not a multiple of the required alignment.";
        break;
    case DDERR_HWNDALREADYSET:
        msg = "The DirectDraw cooperative level window handle has already been set. It cannot be reset while the process has surfaces or palettes created.";
        break;
    case DDERR_HWNDSUBCLASSED:
        msg = "DirectDraw is prevented from restoring state because the DirectDraw cooperative level window handle has been subclassed.";
        break;
    case DDERR_IMPLICITLYCREATED:
        msg = "The surface cannot be restored because it is an implicitly created surface.";
        break;
    case DDERR_INCOMPATIBLEPRIMARY:
        msg = "The primary surface creation request does not match with the existing primary surface.";
        break;
    case DDERR_INVALIDCAPS:
        msg = "One or more of the capability bits passed to the callback function are incorrect.";
        break;
    case DDERR_INVALIDCLIPLIST:
        msg = "DirectDraw does not support the provided clip list.";
        break;
    case DDERR_INVALIDDIRECTDRAWGUID:
        msg = "The globally unique identifier (GUID) passed to the DirectDrawCreate function is not a valid DirectDraw driver identifier.";
        break;
    case DDERR_INVALIDMODE:
        msg = "DirectDraw does not support the requested mode.";
        break;
    case DDERR_INVALIDOBJECT:
        msg = "DirectDraw received a pointer that was an invalid DirectDraw object.";
        break;
    case DDERR_INVALIDPARAMS:
        msg = "One or more of the parameters passed to the method are incorrect.";
        break;
    case DDERR_INVALIDPIXELFORMAT:
        msg = "The pixel format was invalid as specified.";
        break;
    case DDERR_INVALIDPOSITION:
        msg = "The position of the overlay on the destination is no longer legal.";
        break;
    case DDERR_INVALIDRECT:
        msg = "The provided rectangle was invalid.";
        break;
    case DDERR_INVALIDSURFACETYPE:
        msg = "The requested operation could not be performed because the surface was of the wrong type.";
        break;
    case DDERR_LOCKEDSURFACES:
        msg = "One or more surfaces are locked, causing the failure of the requested operation.";
        break;
    case DDERR_NO3D:
        msg = "No 3D hardware or emulation is present.";
        break;
    case DDERR_NOALPHAHW:
        msg = "No alpha acceleration hardware is present or available, causing the failure of the requested operation.";
        break;
    case DDERR_NOBLTHW:
        msg = "No blitter hardware is present.";
        break;
    case DDERR_NOCLIPLIST:
        msg = "No clip list is available.";
        break;
    case DDERR_NOCLIPPERATTACHED:
        msg = "No DirectDrawClipper object is attached to the surface object.";
        break;
    case DDERR_NOCOLORCONVHW:
        msg = "The operation cannot be carried out because no color-conversion hardware is present or available.";
        break;
    case DDERR_NOCOLORKEY:
        msg = "The surface does not currently have a color key.";
        break;
    case DDERR_NOCOLORKEYHW:
        msg = "The operation cannot be carried out because there is no hardware support for the destination color key.";
        break;
    case DDERR_NOCOOPERATIVELEVELSET:
        msg = "A create function is called without the IDirectDraw2::SetCooperativeLevel method being called.";
        break;
    case DDERR_NODC:
        msg = "No DC has ever been created for this surface.";
        break;
    case DDERR_NODDROPSHW:
        msg = "No DirectDraw raster operation (ROP) hardware is available.";
        break;
    case DDERR_NODIRECTDRAWHW:
        msg = "Hardware-only DirectDraw object creation is not possible; the driver does not support any hardware.";
        break;
    case DDERR_NODIRECTDRAWSUPPORT:
        msg = "DirectDraw support is not possible with the current display driver.";
        break;
    case DDERR_NOEMULATION:
        msg = "Software emulation is not available.";
        break;
    case DDERR_NOEXCLUSIVEMODE:
        msg = "The operation requires the application to have exclusive mode, but the application does not have exclusive mode.";
        break;
    case DDERR_NOFLIPHW:
        msg = "Flipping visible surfaces is not supported.";
        break;
    case DDERR_NOGDI:
        msg = "No GDI is present.";
        break;
    case DDERR_NOHWND:
        msg = "Clipper notification requires a window handle, or no window handle has been previously set as the cooperative level window handle.";
        break;
    case DDERR_NOMIPMAPHW:
        msg = "The operation cannot be carried out because no mipmap texture mapping hardware is present or available.";
        break;
    case DDERR_NOMIRRORHW:
        msg = "The operation cannot be carried out because no mirroring hardware is present or available.";
        break;
    case DDERR_NOOVERLAYDEST:
        msg = "The IDirectDrawSurface2::GetOverlayPosition method is called on an overlay that the IDirectDrawSurface2::UpdateOverlay method has not been called on to establish a destination.";
        break;
    case DDERR_NOOVERLAYHW:
        msg = "The operation cannot be carried out because no overlay hardware is present or available.";
        break;
    case DDERR_NOPALETTEATTACHED:
        msg = "No palette object is attached to this surface.";
        break;
    case DDERR_NOPALETTEHW:
        msg = "There is no hardware support for 16- or 256-color palettes.";
        break;
    case DDERR_NORASTEROPHW:
        msg = "The operation cannot be carried out because no appropriate raster operation hardware is present or available.";
        break;
    case DDERR_NOROTATIONHW:
        msg = "The operation cannot be carried out because no rotation hardware is present or available.";
        break;
    case DDERR_NOSTRETCHHW:
        msg = "The operation cannot be carried out because there is no hardware support for stretching.";
        break;
    case DDERR_NOT4BITCOLOR:
        msg = "The DirectDrawSurface object is not using a 4-bit color palette and the requested operation requires a 4-bit color palette.";
        break;
    case DDERR_NOT4BITCOLORINDEX:
        msg = "The DirectDrawSurface object is not using a 4-bit color index palette and the requested operation requires a 4-bit color index palette.";
        break;
    case DDERR_NOT8BITCOLOR:
        msg = "The DirectDrawSurface object is not using an 8-bit color palette and the requested operation requires an 8-bit color palette.";
        break;
    case DDERR_NOTAOVERLAYSURFACE:
        msg = "An overlay component is called for a non-overlay surface.";
        break;
    case DDERR_NOTEXTUREHW:
        msg = "The operation cannot be carried out because no texture-mapping hardware is present or available.";
        break;
    case DDERR_NOTFLIPPABLE:
        msg = "An attempt has been made to flip a surface that cannot be flipped.";
        break;
    case DDERR_NOTFOUND:
        msg = "The requested item was not found.";
        break;
    case DDERR_NOTLOCKED:
        msg = "An attempt is made to unlock a surface that was not locked.";
        break;
    case DDERR_NOTPAGELOCKED:
        msg = "An attempt is made to page unlock a surface with no outstanding page locks.";
        break;
    case DDERR_NOTPALETTIZED:
        msg = "The surface being used is not a palette-based surface.";
        break;
    case DDERR_NOVSYNCHW:
        msg = "The operation cannot be carried out because there is no hardware support for vertical blank synchronized operations.";
        break;
    case DDERR_NOZBUFFERHW:
        msg = "The operation to create a z-buffer in display memory or to perform a blit using a z-buffer cannot be carried out because there is no hardware support for z-buffers.";
        break;
    case DDERR_NOZOVERLAYHW:
        msg = "The overlay surfaces cannot be z-layered based on the z-order because the hardware does not support z-ordering of overlays.";
        break;
    case DDERR_OUTOFCAPS:
        msg = "The hardware needed for the requested operation has already been allocated.";
        break;
    case DDERR_OUTOFMEMORY:
        msg = "DirectDraw does not have enough memory to perform the operation.";
        break;
    case DDERR_OUTOFVIDEOMEMORY:
        msg = "DirectDraw does not have enough display memory to perform the operation.";
        break;
    case DDERR_OVERLAYCANTCLIP:
        msg = "The hardware does not support clipped overlays.";
        break;
    case DDERR_OVERLAYCOLORKEYONLYONEACTIVE:
        msg = "An attempt was made to have more than one color key active on an overlay.";
        break;
    case DDERR_OVERLAYNOTVISIBLE:
        msg = "The IDirectDrawSurface2::GetOverlayPosition method is called on a hidden overlay.";
        break;
    case DDERR_PALETTEBUSY:
        msg = "Access to this palette is refused because the palette is locked by another thread.";
        break;
    case DDERR_PRIMARYSURFACEALREADYEXISTS:
        msg = "This process has already created a primary surface.";
        break;
    case DDERR_REGIONTOOSMALL:
        msg = "The region passed to the IDirectDrawClipper::GetClipList method is too small.";
        break;
    case DDERR_SURFACEALREADYATTACHED:
        msg = "An attempt was made to attach a surface to another surface to which it is already attached.";
        break;
    case DDERR_SURFACEALREADYDEPENDENT:
        msg = "An attempt was made to make a surface a dependency of another surface to which it is already dependent.";
        break;
    case DDERR_SURFACEBUSY:
        msg = "Access to the surface is refused because the surface is locked by another thread.";
        break;
    case DDERR_SURFACEISOBSCURED:
        msg = "Access to the surface is refused because the surface is obscured.";
        break;
    case DDERR_SURFACELOST:
        msg = "Access to the surface is refused because the surface memory is gone. The DirectDrawSurface object representing this surface should have the IDirectDrawSurface2::Restore method called on it.";
        break;
    case DDERR_SURFACENOTATTACHED:
        msg = "The requested surface is not attached.";
        break;
    case DDERR_TOOBIGHEIGHT:
        msg = "The height requested by DirectDraw is too large.";
        break;
    case DDERR_TOOBIGSIZE:
        msg = "The size requested by DirectDraw is too large. However, the individual height and width are OK.";
        break;
    case DDERR_TOOBIGWIDTH:
        msg = "The width requested by DirectDraw is too large.";
        break;
    case DDERR_UNSUPPORTED:
        msg = "The operation is not supported.";
        break;
    case DDERR_UNSUPPORTEDFORMAT:
        msg = "The FourCC format requested is not supported by DirectDraw.";
        break;
    case DDERR_UNSUPPORTEDMASK:
        msg = "The bitmask in the pixel format requested is not supported by DirectDraw.";
        break;
    case DDERR_UNSUPPORTEDMODE:
        msg = "The display is currently in an unsupported mode.";
        break;
    case DDERR_VERTICALBLANKINPROGRESS:
        msg = "A vertical blank is in progress.";
        break;
    case DDERR_WASSTILLDRAWING:
        msg = "The previous blit operation that is transferring information to or from this surface is incomplete.";
        break;
    case DDERR_WRONGMODE:
        msg = "This surface cannot be restored because it was created in a different mode.";
        break;
    case DDERR_XALIGN:
        msg = "The provided rectangle was not horizontally aligned on a required boundary.";
        break;
    default:
        wsprintfA(buf, "Unknown error: %d ($%x)", hr, hr);
        msg = buf;
        break;
    }
    strcpy(text, "DirectDraw specific error: ");
    strcat(text, msg);
    code = 110;
    SetOk(0);
    return hr;
}

// orig 0x431920: the own popup's: keeps itself in front, paints black, swallows the keys and the menus. The three
// activation cases are separate (merged by the compiler), with WM_ACTIVATEAPP last
LRESULT CALLBACK WndProc_DDraw(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    PAINTSTRUCT ps;
    RECT r;
    switch (msg) {
    case WM_NCACTIVATE:
        if (!wp) {
            SetForegroundWindow(hwnd);
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 0);
            return 0;
        }
        break;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
            SetForegroundWindow(hwnd);
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 0);
            return 0;
        }
        break;
    case WM_ACTIVATEAPP:
        if (!wp) {
            SetForegroundWindow(hwnd);
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 0);
            return 0;
        }
        break;
    case WM_PAINT:
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    case WM_ERASEBKGND: {
        GetClientRect(hwnd, &r);
        HBRUSH brush = CreateSolidBrush(0);
        HGDIOBJ old = SelectObject((HDC)wp, brush);
        FillRect((HDC)wp, &r, brush);
        SelectObject((HDC)wp, old);
        DeleteObject(brush);
        return 1;
    }
    case WM_SETCURSOR:
        SetCursor(0);
        return 0;
    case WM_CREATE:
    case WM_SIZE:
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_SYSCHAR:
    case WM_COMMAND:
    case WM_SYSCOMMAND:
    case WM_PRINT:
    case WM_PRINTCLIENT:
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

// orig 0x431AC0: a listed mode (the pitch from the depth when the driver gives none)
HRESULT WINAPI DDraw_EnumModeA(DDSURFACEDESC *sd, void *ctx)
{
    DWORD pitch = sd->lPitch;
    if (!(sd->dwFlags & DDSD_PITCH)) pitch = ((sd->ddpfPixelFormat.dwRGBBitCount + 1) >> 3) * sd->dwWidth;
    if (DDraw_AddMode(0, g_dd_mode_index, 0, 0, sd->dwWidth, sd->dwHeight, pitch, sd->dwBackBufferCount + 1,
                      sd->ddpfPixelFormat.dwRGBBitCount)) {
        g_dd_mode_index++;
        return DDENUMRET_OK;
    }
    return DDENUMRET_CANCEL;
}

// orig 0x431B20: one listed with mode X allowed
HRESULT WINAPI DDraw_EnumModeB(DDSURFACEDESC *sd, void *ctx)
{
    DWORD pitch = sd->lPitch;
    if (!(sd->dwFlags & DDSD_PITCH)) pitch = ((sd->ddpfPixelFormat.dwRGBBitCount + 1) >> 3) * sd->dwWidth;
    if (DDraw_AddMode(0, g_dd_mode_index, 1, 0, sd->dwWidth, sd->dwHeight, pitch, sd->dwBackBufferCount + 1,
                      sd->ddpfPixelFormat.dwRGBBitCount)) {
        g_dd_mode_index++;
        return DDENUMRET_OK;
    }
    return DDENUMRET_CANCEL;
}

// orig 0x431B80: the first registration (none with an app window) starts the mode indexes at 0x80; always 1
int DDraw_RegisterClass(HINSTANCE inst)
{
    if (g_dd_class_refs++) return 1;
    if (App_GetWindow()) {
        g_dd_mode_index = 0x80;
        g_dd_class_refs = 1;
        return 1;
    }
    WNDCLASSA wc;
    wc.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc_DDraw;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = inst;
    wc.hIcon = LoadIconA(0, IDI_APPLICATION);
    wc.hCursor = LoadCursorA(0, IDC_ARROW);
    wc.hbrBackground = 0;
    wc.lpszMenuName = 0;
    wc.lpszClassName = "ADDrawClass";
    RegisterClassA(&wc);
    g_dd_mode_index = 0x80;
    g_dd_class_refs = 1;
    return 1;
}

// orig 0x431C40: the last one frees the modes
int DDraw_UnregisterClass()
{
    if (g_dd_class_refs && !--g_dd_class_refs) {
        g_dd_mode_index = 0;
        Mode *n = g_dd_modes->head;
        while (n) {
            Mode *next = (Mode *)n->next;
            g_dd_modes->Remove(n);
            delete n;
            n = next;
        }
        g_dd_modes = 0;
        if (!App_GetWindow()) UnregisterClassA("ADDrawClass", 0);
    }
    return 1;
}

// orig 0x431CD0: lists a mode (a known one again takes back its index); the pitch from the depth when the given one
// is not more than the width. 0 when there is no list or a value is 0. The linking is written out (the list's inline
// AddHead loads the list earlier)
int DDraw_AddMode(int unused, int index, unsigned char modex, unsigned char doubled, DWORD width, DWORD height,
                  DWORD pitch, int buffers, DWORD bpp)
{
    if (!g_dd_class_refs || !g_dd_modes || !index || !height || !width || !bpp) return 0;
    for (Mode *n = g_dd_modes->head; n; n = (Mode *)n->next)
        if (n->width == width && n->height == height && n->bpp == bpp) {
            g_dd_mode_index--;
            return 1;
        }
    if (pitch <= width) pitch *= (bpp + 1) >> 3;
    Mode *m = new Mode;
    m->bpp = bpp;
    m->index = index;
    m->height = height;
    m->pitch = pitch;
    m->width = width;
    m->bytes_pp = (bpp + 1) >> 3;
    m->buffers = 0;
    DWORD f = 0;
    if (doubled) f = 1;
    if (modex) f |= 2;
    m->flags = f;
    if (!m->prev && !m->next) {
        m->prev = 0;
        m->next = g_dd_modes->head;
        if (g_dd_modes->head) g_dd_modes->head->prev = m;
        else g_dd_modes->tail = m;
        g_dd_modes->head = m;
        g_dd_modes->count++;
    }
    return 1;
}

// orig 0x431E10: called while a lost surface comes back
void Display_Idle()
{
}
