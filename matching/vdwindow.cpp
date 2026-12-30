// Matching decompilation: d3d.vd's application window file, the object at orig 0x1000D9A0-0x1000DDE2. It is ALIBI's
// application module (ar.bin's alibiapp.cpp, 0x42C500-0x42D704) built into the driver: the window class names, the list
// of helper windows, the window procedures, the palette and dithering queries, the class registrations, the helper
// windows, the application window, the splash, the window list's clean-up and the row converters. The driver keeps six
// of them (class name C, the list's start-up stubs, the application window's procedure, its modes, its class and the
// window itself); the linker drops the rest, but their imports were pulled before (GetTickCount, the splash's message
// pump, UnregisterClassA; the original's Rich header counts 90 import members, 11 more than the driver keeps with
// alibiobject's) and the module's initialised globals stay in .data (the palette, the engine's notice, the three class
// prefixes, 0x100242A4-0x10024803). The application window is a 40x40 popup, visible but off screen, at (3170, 3170)
// that the game and the driver share: the game creates it at start-up and the driver finds it by its class name (prefix
// C, "A", the process id), or creates it if it is missing. The driver's version differs from the game's in the
// application window's procedure (no palette or dithering messages) and in class C's registration (the fields stored in
// another order); the rest is ar.bin's source. Visual C++ 6.0 SP4 /O2 /G6, compared with d3d.vd by
// tools/matching/cmpfn.py.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <iostream.h>
#include "vdnode.h"

extern char g_alibi_copyright[];    // 0x10024808 (vdimgerr.cpp, ALIBI's object base)

extern char g_class_prefix_a[], g_class_prefix_b[], g_class_prefix_c[];   // 0x100247A4.. (defined below)
// Zero-initialised: VC6 lays these out after the uninitialised list, in definition order (as the original, 0x1002C29C
// on); the driver uses only the class name C's pointer
int g_dither = 0;                       // 0x1002C29C the dithering flag the app window keeps (ALIBI's)
char *g_class_a = 0;                    // 0x1002C2A0
char *g_class_b = 0;                    // 0x1002C2A4
char *g_class_name = 0;                 // 0x1002C2A8 class C's name, new'd 0x80 bytes
extern char g_empty[];                  // 0x1002BF68 "" (vdbody.cpp's)

// Not in d3d.vd (dropped): the first window class's name, "<prefix><tick count>A<process id>", built once (the bare
// prefix if the buffer can't be had); ar.bin 0x42C500
const char *App_ClassNameA()
{
    if (!g_class_a) {
        g_class_a = new char[0x80];
        if (!g_class_a) return g_class_prefix_a;
        char num[16];
        strcpy(g_class_a, g_class_prefix_a);
        itoa(GetTickCount(), num, 10);
        strcat(g_class_a, num);
        strcat(g_class_a, "A");
        itoa(GetCurrentProcessId(), num, 10);
        strcat(g_class_a, num);
    }
    return g_class_a;
}

// Not in d3d.vd (dropped): the second's; ar.bin 0x42C600
const char *App_ClassNameB()
{
    if (!g_class_b) {
        g_class_b = new char[0x80];
        if (!g_class_b) return g_class_prefix_b;
        char num[16];
        strcpy(g_class_b, g_class_prefix_b);
        itoa(GetTickCount(), num, 10);
        strcat(g_class_b, num);
        strcat(g_class_b, "A");
        itoa(GetCurrentProcessId(), num, 10);
        strcat(g_class_b, num);
    }
    return g_class_b;
}

// orig 0x1000D9A0: the application window's class name (class C, without the tick count), built once. If its buffer
// cannot be had, the prefix alone (and built again next time)
const char *AppClassName()
{
    if (!g_class_name) {
        g_class_name = new char[0x80];
        if (!g_class_name) return g_class_prefix_c;
        char num[16];
        strcpy(g_class_name, g_class_prefix_c);
        strcat(g_class_name, "A");
        itoa(GetCurrentProcessId(), num, 10);   // the old name: the runtime's xtoa comes in its second pass
        strcat(g_class_name, num);
    }
    return g_class_name;
}

// A listed helper window (0x10 bytes)
struct WinNode : Node {
    HWND hwnd;                  // +0x0C
    WinNode(HWND h) { hwnd = h; }
};
// An intrusive list. Destroying it unlinks what is left, from the head
template <class T> struct List {
    T *head;                    // +0x00
    T *tail;                    // +0x04
    int count;                  // +0x08
    List() { head = tail = 0; count = 0; }
    ~List()
    {
        while (head)
            Remove(head);
    }
    // at the head (unless it has a neighbour in a list; a list's only element isn't noticed)
    void AddHead(T *n)
    {
        if (n->prev || n->next) return;
        n->prev = 0;
        n->next = head;
        if (head) head->prev = n;
        else tail = n;
        head = n;
        count++;
    }
    void Remove(T *n)
    {
        count--;
        // The two clears in every branch, as in the other lists' Remove: of this file's functions only WindowList_Destroy,
        // which isn't linked, comes out differently with them once after the branches
        if (n == head) {
            head = (T *)n->next;
            n->next = 0;
            n->prev = 0;
        } else if (!n->next) {
            tail = (T *)n->prev;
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

// The helper windows, the last created first (initialiser orig 0x1000DA80; nothing in the driver adds one)
List<Node> g_unused_list;               // 0x1002C290
HWND g_app_hwnd = 0;                    // 0x1002C2AC
int g_app_mode = 0;                     // 0x1002C2B0 0 hidden, 1 fullscreen, 2 shown
// The shared palette (0x300 bytes) the app window keeps: this object's first initialised global (0x100242A4)
unsigned char g_shared_palette[768] = {
    0, 0, 0, 16, 16, 16, 32, 32, 32, 48, 48, 48, 64, 64, 64, 80, 80, 80, 96, 96, 96, 112, 112, 112,
    128, 128, 128, 144, 144, 144, 160, 160, 160, 176, 176, 176, 192, 192, 192, 208, 208, 208, 224,
    224, 224, 240, 240, 240, 24, 24, 24, 40, 40, 40, 88, 88, 88, 104, 104, 104, 0, 0, 51, 0, 0,
    102, 0, 0, 153, 0, 0, 204, 255, 255, 255, 0, 51, 51, 0, 51, 102, 0, 51, 153, 0, 51, 204, 0, 51,
    255, 0, 102, 0, 0, 102, 51, 0, 102, 102, 0, 102, 153, 0, 102, 204, 0, 102, 255, 0, 153, 0, 0,
    153, 51, 0, 153, 102, 0, 153, 153, 0, 153, 204, 0, 153, 255, 0, 204, 0, 0, 204, 51, 0, 204,
    102, 0, 204, 153, 0, 204, 204, 0, 204, 255, 0, 255, 51, 0, 255, 102, 0, 255, 153, 0, 255, 204,
    255, 255, 255, 51, 0, 51, 51, 0, 102, 51, 0, 153, 51, 0, 204, 51, 0, 255, 255, 255, 255, 51,
    51, 51, 51, 51, 102, 51, 51, 153, 51, 51, 204, 51, 51, 255, 51, 102, 0, 51, 102, 51, 51, 102,
    102, 51, 102, 153, 51, 102, 204, 51, 102, 255, 51, 153, 0, 51, 153, 51, 51, 153, 102, 51, 153,
    153, 51, 153, 204, 51, 153, 255, 51, 204, 0, 51, 204, 51, 51, 204, 102, 51, 204, 153, 51, 204,
    204, 51, 204, 255, 51, 255, 0, 51, 255, 51, 51, 255, 102, 51, 255, 153, 51, 255, 204, 51, 255,
    255, 102, 0, 0, 102, 0, 51, 102, 0, 102, 102, 0, 153, 102, 0, 204, 102, 0, 255, 255, 255, 255,
    102, 51, 51, 102, 51, 102, 102, 51, 153, 102, 51, 204, 102, 51, 255, 102, 102, 0, 102, 102, 51,
    102, 102, 102, 102, 102, 153, 102, 102, 204, 102, 102, 255, 102, 153, 0, 102, 153, 51, 102,
    153, 102, 102, 153, 153, 102, 153, 204, 102, 153, 255, 102, 204, 0, 102, 204, 51, 102, 204,
    102, 102, 204, 153, 102, 204, 204, 102, 204, 255, 102, 255, 0, 102, 255, 51, 102, 255, 102,
    102, 255, 153, 102, 255, 204, 102, 255, 255, 255, 255, 255, 153, 0, 51, 153, 0, 102, 153, 0,
    153, 153, 0, 204, 153, 0, 255, 255, 255, 255, 153, 51, 51, 153, 51, 102, 153, 51, 153, 153, 51,
    204, 153, 51, 255, 153, 102, 0, 153, 102, 51, 153, 102, 102, 153, 102, 153, 153, 102, 204, 153,
    102, 255, 153, 153, 0, 153, 153, 51, 153, 153, 102, 153, 153, 153, 153, 153, 204, 153, 153,
    255, 153, 204, 0, 153, 204, 51, 153, 204, 102, 153, 204, 153, 153, 204, 204, 153, 204, 255,
    153, 255, 0, 153, 255, 51, 153, 255, 102, 153, 255, 153, 153, 255, 204, 153, 255, 255, 255,
    255, 255, 204, 0, 51, 204, 0, 102, 204, 0, 153, 204, 0, 204, 204, 0, 255, 255, 255, 255, 204,
    51, 51, 204, 51, 102, 204, 51, 153, 204, 51, 204, 204, 51, 255, 204, 102, 0, 204, 102, 51, 204,
    102, 102, 204, 102, 153, 204, 102, 204, 204, 102, 255, 204, 153, 0, 204, 153, 51, 204, 153,
    102, 204, 153, 153, 204, 153, 204, 204, 153, 255, 204, 204, 0, 204, 204, 51, 204, 204, 102,
    204, 204, 153, 204, 204, 204, 204, 204, 255, 204, 255, 0, 204, 255, 51, 204, 255, 102, 204,
    255, 153, 204, 255, 204, 204, 255, 255, 255, 0, 51, 255, 0, 102, 255, 0, 153, 255, 0, 204, 255,
    51, 0, 255, 51, 51, 255, 51, 102, 255, 51, 153, 255, 51, 204, 255, 51, 255, 255, 102, 0, 255,
    102, 51, 255, 102, 102, 255, 102, 153, 255, 102, 204, 255, 102, 255, 255, 153, 0, 255, 153, 51,
    255, 153, 102, 255, 153, 153, 255, 153, 204, 255, 153, 255, 255, 204, 0, 255, 204, 51, 255,
    204, 102, 255, 204, 153, 255, 204, 204, 255, 204, 255, 255, 255, 51, 255, 255, 102, 255, 255,
    153, 255, 255, 204, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 51, 0, 0, 102, 0, 0, 153, 0, 0,
    204, 0, 0, 0, 51, 0, 51, 51, 0, 102, 51, 0, 153, 51, 0, 204, 51, 0, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 0, 0, 0, 255, 0, 255, 255, 0, 0, 0, 255, 255, 0, 255, 0, 255, 255,
    255, 255, 255
};
// 0x100245A4: the engine's hidden copyright notice (395 bytes set, the rest zero), the object's second initialised global.
// Nothing in the program refers to it. The bytes from 24 on are text, XORed with the 8 bytes at 16 (repeated):
//   ALIBI Copyright 1996-1998 by Twilight 3D Finland Corp Oy (Rn:o 610.892). All Rights Reserved.
//   3D Graphics Engine 3DGE Copyright 1996-1998 by Twilight 3D Finland Corp Oy (Rn:o 610.892). All Rights Reserved.
//   This watermark proves that this program has been compiled using the ALIBI and 3DGE libraries.
// and the company's postal address. The first 16 bytes are not text.
unsigned char g_engine_notice[512] = {
    0xC5, 0x35, 0x58, 0x0F, 0xCF, 0x5D, 0x98, 0x89, 0x49, 0x09, 0x21, 0xCB, 0x5F, 0x1B, 0x85, 0xBC,
    0x55, 0x3A, 0x6C, 0xCB, 0x47, 0xC7, 0x1F, 0x9B, 0x14, 0x76, 0x25, 0x89, 0x0E, 0xE7, 0x5C, 0xF4,
    0x25, 0x43, 0x1E, 0xA2, 0x20, 0xAF, 0x6B, 0xBB, 0x64, 0x03, 0x55, 0xFD, 0x6A, 0xF6, 0x26, 0xA2,
    0x6D, 0x1A, 0x0E, 0xB2, 0x67, 0x93, 0x68, 0xF2, 0x39, 0x53, 0x0B, 0xA3, 0x33, 0xE7, 0x2C, 0xDF,
    0x75, 0x7C, 0x05, 0xA5, 0x2B, 0xA6, 0x71, 0xFF, 0x75, 0x79, 0x03, 0xB9, 0x37, 0xE7, 0x50, 0xE2,
    0x75, 0x12, 0x3E, 0xA5, 0x7D, 0xA8, 0x3F, 0xAD, 0x64, 0x0A, 0x42, 0xF3, 0x7E, 0xF5, 0x36, 0xB5,
    0x5F, 0x7B, 0x00, 0xA7, 0x67, 0x95, 0x76, 0xFC, 0x3D, 0x4E, 0x1F, 0xEB, 0x15, 0xA2, 0x6C, 0xFE,
    0x27, 0x4C, 0x09, 0xAF, 0x69, 0xCD, 0x2C, 0xDF, 0x75, 0x7D, 0x1E, 0xAA, 0x37, 0xAF, 0x76, 0xF8,
    0x26, 0x1A, 0x29, 0xA5, 0x20, 0xAE, 0x71, 0xFE, 0x75, 0x09, 0x28, 0x8C, 0x02, 0xE7, 0x5C, 0xF4,
    0x25, 0x43, 0x1E, 0xA2, 0x20, 0xAF, 0x6B, 0xBB, 0x64, 0x03, 0x55, 0xFD, 0x6A, 0xF6, 0x26, 0xA2,
    0x6D, 0x1A, 0x0E, 0xB2, 0x67, 0x93, 0x68, 0xF2, 0x39, 0x53, 0x0B, 0xA3, 0x33, 0xE7, 0x2C, 0xDF,
    0x75, 0x7C, 0x05, 0xA5, 0x2B, 0xA6, 0x71, 0xFF, 0x75, 0x79, 0x03, 0xB9, 0x37, 0xE7, 0x50, 0xE2,
    0x75, 0x12, 0x3E, 0xA5, 0x7D, 0xA8, 0x3F, 0xAD, 0x64, 0x0A, 0x42, 0xF3, 0x7E, 0xF5, 0x36, 0xB5,
    0x5F, 0x7B, 0x00, 0xA7, 0x67, 0x95, 0x76, 0xFC, 0x3D, 0x4E, 0x1F, 0xEB, 0x15, 0xA2, 0x6C, 0xFE,
    0x27, 0x4C, 0x09, 0xAF, 0x69, 0xCD, 0x15, 0xCF, 0x3D, 0x53, 0x1F, 0xEB, 0x30, 0xA6, 0x6B, 0xFE,
    0x27, 0x57, 0x0D, 0xB9, 0x2C, 0xE7, 0x6F, 0xE9, 0x3A, 0x4C, 0x09, 0xB8, 0x67, 0xB3, 0x77, 0xFA,
    0x21, 0x1A, 0x18, 0xA3, 0x2E, 0xB4, 0x3F, 0xEB, 0x27, 0x55, 0x0B, 0xB9, 0x26, 0xAA, 0x3F, 0xF3,
    0x34, 0x49, 0x4C, 0xA9, 0x22, 0xA2, 0x71, 0xBB, 0x36, 0x55, 0x01, 0xBB, 0x2E, 0xAB, 0x7A, 0xFF,
    0x75, 0x4F, 0x1F, 0xA2, 0x29, 0xA0, 0x3F, 0xEF, 0x3D, 0x5F, 0x4C, 0x8A, 0x0B, 0x8E, 0x5D, 0xD2,
    0x75, 0x5B, 0x02, 0xAF, 0x67, 0xF4, 0x5B, 0xDC, 0x10, 0x1A, 0x00, 0xA2, 0x25, 0xB5, 0x7E, 0xE9,
    0x3C, 0x5F, 0x1F, 0xE5, 0x4D, 0xCD, 0x4B, 0xEC, 0x3C, 0x56, 0x05, 0xAC, 0x2F, 0xB3, 0x3F, 0xA8,
    0x11, 0x1A, 0x2A, 0xA2, 0x29, 0xAB, 0x7E, 0xF5, 0x31, 0x1A, 0x2F, 0xA4, 0x35, 0xB7, 0x3F, 0xD4,
    0x2C, 0x30, 0x25, 0xB8, 0x28, 0xA9, 0x32, 0xEB, 0x30, 0x4E, 0x0D, 0xA0, 0x34, 0xA2, 0x71, 0xEF,
    0x3C, 0x5F, 0x4C, 0xF9, 0x4D, 0xF7, 0x2E, 0xA8, 0x63, 0x0A, 0x4C, 0x9D, 0x26, 0xA9, 0x6B, 0xFA,
    0x34, 0x30, 0x2A, 0xA2, 0x29, 0xAB, 0x7E, 0xF5, 0x31, 0x30, 0x6C,
};
// The window classes' name prefixes (initialised globals, after the table)
char g_class_prefix_a[] = "igAi9QI2FogjQmZngUjbRi7GFU6HqD";   // 0x100247A4
char g_class_prefix_b[] = "kBfg5AczGjYQ28bvJaZotn5KfkZmqk";   // 0x100247C4
char g_class_prefix_c[] = "aFtjGjwiq81qAbzpi18rfAjfi24Abz";   // 0x100247E4

HWND AppWindow();
void RegisterAppClass();
#include "alibi.h"

// Not in d3d.vd (dropped): classes A and B: clicks, mouse moves, WM_COMPACTING and WM_NCPAINT swallowed, nothing
// painted, the background never erased; ar.bin 0x42C860
LRESULT CALLBACK WndProc_Helper(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCLBUTTONDOWN || msg == WM_NCRBUTTONDOWN || msg == WM_NCMBUTTONDOWN || msg == WM_LBUTTONDOWN ||
        msg == WM_RBUTTONDOWN || msg == WM_MBUTTONDOWN || msg == WM_MOUSEMOVE || msg == WM_NCMOUSEMOVE ||
        msg == WM_COMPACTING || msg == WM_NCPAINT)
        return 0;
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(w, &ps);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcA(w, msg, wp, lp);
}

// orig 0x1000DB20: the application window's procedure. While the window is in use (mode not 0) it paints itself black
// and hides the cursor over it; keyboard and command messages are swallowed
LRESULT CALLBACK AppWndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(w, &ps);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_ERASEBKGND: {
        if (!g_app_mode)
            return DefWindowProc(w, msg, wp, lp);
        RECT rc;
        GetClientRect(w, &rc);
        HBRUSH b = CreateSolidBrush(0);
        HGDIOBJ old = SelectObject((HDC)wp, b);
        FillRect((HDC)wp, &rc, b);
        SelectObject((HDC)wp, old);
        DeleteObject(b);
        return 1;
    }
    case WM_SETCURSOR:
        if (!g_app_mode)
            return DefWindowProc(w, msg, wp, lp);
        SetCursor(0);
        return 0;
    default:
        return DefWindowProc(w, msg, wp, lp);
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
        return 0;
    }
}

#define WM_ALIBI_PALETTE 0x53D
#define WM_ALIBI_DITHER 0x53E

// Not in d3d.vd (dropped): the shared palette the app window keeps, and the dithering flag; ar.bin 0x42CAE0-0x42CB5F
unsigned char *App_GetPalette()
{
    return (unsigned char *)SendMessageA(AppWindow(), WM_ALIBI_PALETTE, 0, 0);
}

void App_SetPalette(const unsigned char *pal)
{
    if (pal) {
        unsigned char *d = App_GetPalette();
        if (d) memcpy(d, pal, 0x300);
    }
}

int App_GetDither()
{
    return SendMessageA(AppWindow(), WM_ALIBI_DITHER, 0, 0);
}

int App_SetDither(int on)
{
    g_dither = on;
    return SendMessageA(AppWindow(), WM_ALIBI_DITHER, on, 1);
}

// orig 0x1000DCB0: 0 hides the application window off screen again (and repaints the desktop); otherwise it is shown,
// brought to the front and focused, and for 1 made topmost over the whole screen
void SetAppWindowMode(int mode)
{
    g_app_mode = mode;
    if (mode) {
        ShowWindow(AppWindow(), SW_SHOW);
        SetForegroundWindow(AppWindow());
        if (mode == 1)
            SetWindowPos(AppWindow(), HWND_TOPMOST, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), 0);
        SetFocus(AppWindow());
    } else {
        SetWindowPos(AppWindow(), 0, 0xC62, 0xC62, 0x28, 0x28, 0);
        InvalidateRect(0, 0, TRUE);
    }
}

// Not in d3d.vd (dropped): the helper classes' registrations; ar.bin 0x42CBF0, 0x42CC40
ATOM App_RegisterClassA()
{
    WNDCLASSA wc;
    wc.lpfnWndProc = WndProc_Helper;
    wc.cbWndExtra = 0;
    wc.cbClsExtra = 0;
    wc.style = 0;
    wc.hInstance = 0;
    wc.hIcon = 0;
    wc.hCursor = 0;
    wc.hbrBackground = 0;
    wc.lpszMenuName = 0;
    wc.lpszClassName = App_ClassNameA();
    return RegisterClassA(&wc);
}

ATOM App_RegisterClassB()
{
    WNDCLASSA wc;
    wc.lpfnWndProc = WndProc_Helper;
    wc.cbWndExtra = 0;
    wc.cbClsExtra = 0;
    wc.style = 0;
    wc.hInstance = 0;
    wc.hIcon = 0;
    wc.hCursor = 0;
    wc.hbrBackground = 0;
    wc.lpszMenuName = 0;
    wc.lpszClassName = App_ClassNameB();
    return RegisterClassA(&wc);
}

// orig 0x1000DD40: class C (the fields in the original's store order: in structure order VC6 keeps it)
void RegisterAppClass()
{
    WNDCLASS wc;
    wc.cbWndExtra = 0;
    wc.cbClsExtra = 0;
    wc.style = 0;
    wc.hInstance = 0;
    wc.hIcon = 0;
    wc.hCursor = 0;
    wc.hbrBackground = 0;
    wc.lpszMenuName = 0;
    wc.lpfnWndProc = AppWndProc;
    wc.lpszClassName = AppClassName();
    RegisterClass(&wc);
}

// Not in d3d.vd (dropped): class B unregistered, its name made again on the next use; ar.bin 0x42CCE0
void App_UnregisterClassB()
{
    UnregisterClassA(App_ClassNameB(), 0);
    delete g_class_b;
    g_class_b = 0;
}

// Not in d3d.vd (dropped): a hidden 40x40 popup off screen (listed) and a visible child of it, which is returned;
// ar.bin 0x42CD10
HWND AppWin_Create()
{
    App_RegisterClassA();
    HWND parent = CreateWindowExA(WS_EX_TRANSPARENT, App_ClassNameA(), "", WS_POPUP, 0xC62, 0xC62, 40, 40, 0, 0, 0, 0);
    g_unused_list.AddHead(new WinNode(parent));
    return CreateWindowExA(WS_EX_TRANSPARENT, App_ClassNameA(), "", WS_POPUP | WS_VISIBLE | WS_CHILD, 0xC62, 0xC62, 40,
                           40, parent, 0, 0, 0);
}

// Not in d3d.vd (dropped): a hidden topmost 20x20 popup off screen (listed); ar.bin 0x42CDE0
HWND AppWin_CreateSmall()
{
    App_RegisterClassA();
    HWND h = CreateWindowExA(WS_EX_TOPMOST, App_ClassNameA(), "", WS_POPUP, 0xC62, 0xC62, 20, 20, 0, 0, 0, 0);
    g_unused_list.AddHead(new WinNode(h));
    return h;
}

// orig 0x1000DD90: the application window: found by its class name, or made (a visible popup, off screen)
HWND AppWindow()
{
    if (!g_app_hwnd) {
        HWND w = FindWindow(AppClassName(), 0);
        if (!w) {
            RegisterAppClass();
            w = CreateWindowEx(0, AppClassName(), g_empty, WS_POPUP | WS_VISIBLE, 0xC62, 0xC62, 0x28, 0x28, 0, 0, 0, 0);
        }
        g_app_hwnd = w;
    }
    return g_app_hwnd;
}

// Not in d3d.vd (dropped): a short-lived window pair that pumps the message queue (at most five messages a round) until
// it is idle for the sixth time, or until WM_QUIT; ar.bin 0x42CEF0
void App_Splash()
{
    App_RegisterClassB();
    HWND w = CreateWindowExA(WS_EX_TRANSPARENT, App_ClassNameB(), "", WS_POPUP, 0xC62, 0xC62, 40, 40, 0, 0, 0, 0);
    if (!CreateWindowExA(WS_EX_TRANSPARENT | WS_EX_TOPMOST, App_ClassNameB(), "", WS_POPUP | WS_VISIBLE | WS_CHILD, 0,
                         0, 20, 20, w, 0, 0, 0)) {
        App_UnregisterClassB();
        return;
    }
    unsigned idle = 0;
    MSG msg;
    for (;;) {
        if (PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE)) {
            int i = 0;
            while (PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE)) {
                if (i++ >= 5) break;
                if (!GetMessageA(&msg, 0, 0, 0)) {
                    i = -1;
                    break;
                }
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
            if (i == -1) break;
        } else {
            if (!idle) Sleep(40);
            if (idle++ >= 5) {
                DestroyWindow(w);
                break;
            }
        }
    }
    App_UnregisterClassB();
}

// Not in d3d.vd (dropped): destroy the listed windows, then class A (only if there were any); ar.bin 0x42D020
void WindowList_Destroy()
{
    WinNode *n = (WinNode *)g_unused_list.head;
    if (n) {
        while (n) {
            WinNode *next = (WinNode *)n->next;
            DestroyWindow(n->hwnd);
            delete n;
            g_unused_list.Remove(n);
            n = next;
        }
        UnregisterClassA(App_ClassNameA(), 0);
        delete g_class_a;
        g_class_a = 0;
    }
}

// Not in d3d.vd (dropped): ar.bin 0x42D0C0
void Mem_Copy(void *dst, const void *src, unsigned n)
{
    memcpy(dst, src, n);
}

// Not in d3d.vd (dropped): ALIBI's pixel row converters (ar.bin 0x42D0E0-0x42D704; two check a letter of the banner)
void Pix_15to16(unsigned *dst, unsigned *src, unsigned n)
{
    n >>= 2;
    do {
        unsigned x = *src++;
        *dst++ = (x & 0xFFE0FFE0) + x;
    } while (--n);
}

void Pix_16to15(unsigned *dst, unsigned *src, unsigned n)
{
    if (Alibi_Copyright()[0x38] != 'e') cout << "e";
    n >>= 2;
    do {
        unsigned x = *src++;
        *dst++ = ((x >> 1) & 0xFFE0FFE0) | (x & 0x001F001F) | 0x80008000;
    } while (--n);
}

void Pix_24to32(unsigned char *dst, unsigned char *src, unsigned n)
{
    if (Alibi_Copyright()[0x3E] != 'l') cout << "l";
    n /= 3;
    do {
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = 0xFF;
    } while (--n);
}

void Pix_32to24(unsigned char *dst, unsigned char *src, unsigned n)
{
    n >>= 2;
    do {
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        src++;
    } while (--n);
}

void Pix_16to32(unsigned *dst, unsigned short *src, unsigned n)
{
    n >>= 1;
    do {
        unsigned w = *src++;
        *dst++ = ((((((w & 0xF800) | 0xFFFF0000) << 3) | (w & 0x7E0)) << 2) | (w & 0x1F)) << 3;
    } while (--n);
}

void Pix_15to32(unsigned *dst, unsigned short *src, unsigned n)
{
    n >>= 1;
    do {
        unsigned w = *src++;
        unsigned r = (w & 0x7C00) << 9, g = (w & 0x3E0) << 6, b = (w & 0x1F) << 3;
        if (w & 0x8000) b |= 0xFF000000;
        *dst++ = b | g | r;
    } while (--n);
}

void Pix_32to16(unsigned short *dst, unsigned *src, unsigned n)
{
    n >>= 2;
    do {
        unsigned x = *src++;
        *dst++ = (unsigned short)(((x >> 8) & 0xF800) | ((x >> 5) & 0x7E0) | ((x >> 3) & 0x1F));
    } while (--n);
}

void Pix_32to15(unsigned short *dst, unsigned *src, unsigned n)
{
    n >>= 2;
    do {
        unsigned x = *src++;
        *dst++ = (unsigned short)(((x >> 9) & 0x7C00) | ((x >> 6) & 0x3E0) | ((x >> 3) & 0x1F) | ((x >> 16) & 0x8000));
    } while (--n);
}

void Pix_24to16(void *dst, void *src, unsigned n)
{
    unsigned char *s = (unsigned char *)src;
    unsigned short *d = (unsigned short *)dst;
    n /= 3;
    do {
        unsigned b = *s++ >> 3;
        unsigned g = (*s++ & 0xFC) << 3;
        unsigned r = (*s++ & 0xF8) << 8;
        *d++ = r | g | b;
    } while (--n);
}

void Pix_24to15(void *dst, void *src, unsigned n)
{
    unsigned char *s = (unsigned char *)src;
    unsigned short *d = (unsigned short *)dst;
    n /= 3;
    do {
        unsigned b = *s++ >> 3;
        unsigned g = (*s++ & 0xF8) << 2;
        unsigned r = (*s++ & 0xF8) << 7;
        *d++ = r | g | b | 0x8000;
    } while (--n);
}

void Pix_16to24(unsigned char *dst, unsigned short *src, unsigned n)
{
    n >>= 1;
    do {
        unsigned w = *src++;
        *dst++ = (unsigned char)(w << 3);
        *dst++ = (unsigned char)(w >> 3) & 0xFC;
        *dst++ = (unsigned char)(w >> 8) & 0xF8;
    } while (--n);
}

void Pix_15to24(unsigned char *dst, unsigned short *src, unsigned n)
{
    n >>= 1;
    do {
        unsigned w = *src++;
        *dst++ = (unsigned char)(w << 3);
        *dst++ = (unsigned char)(w >> 2) & 0xF8;
        *dst++ = (unsigned char)(w >> 7) & 0xF8;
    } while (--n);
}

void Pix_8to15(void *dst, void *src, unsigned count, unsigned char *pal)
{
    unsigned char *s = (unsigned char *)src;
    unsigned short *d = (unsigned short *)dst;
    for (; count > 0; count--) {
        unsigned char *p = pal + *s++ * 3;
        int r = (*p++ & 0xF8) << 7;
        int g = (*p++ & 0xF8) << 2;
        int b = *p >> 3;
        *d++ = r | g | b | 0x8000;
    }
}

void Pix_8to16(void *dst, void *src, unsigned count, unsigned char *pal)
{
    unsigned char *s = (unsigned char *)src;
    unsigned short *d = (unsigned short *)dst;
    for (; count > 0; count--) {
        unsigned char *p = pal + *s++ * 3;
        int r = (*p++ & 0xF8) << 8;
        int g = (*p++ & 0xFC) << 3;
        int b = *p >> 3;
        *d++ = r | g | b;
    }
}

void Pix_8to24(void *dst, void *src, unsigned count, unsigned char *pal)
{
    unsigned char *s = (unsigned char *)src;
    unsigned char *d = (unsigned char *)dst;
    for (; count > 0; count--) {
        unsigned char c = *s++;
        int i = c * 3;
        d[0] = pal[i + 2];
        d[1] = pal[i + 1];
        d[2] = pal[i];
        d += 3;
    }
}

void Pix_8to32(void *dst, void *src, unsigned count, unsigned char *pal)
{
    unsigned char *lut = new unsigned char[0x400];
    unsigned char *l = lut;
    for (int i = 0; i < 256; i++) {
        l[0] = pal[2];
        l[1] = pal[1];
        l[2] = pal[0];
        l[3] = 0xFF;
        pal += 3;
        l += 4;
    }
    unsigned char *s = (unsigned char *)src;
    unsigned *d = (unsigned *)dst;
    do {
        *d++ = ((unsigned *)lut)[*s++];
    } while (--count);
    delete lut;
}

void Pix_Double8(unsigned char *dst, unsigned char *src, unsigned n)
{
    __asm {
        mov ecx, n
        shr ecx, 2
        mov esi, src
        mov edi, dst
    next:
        mov eax, [esi]
        mov ebx, eax
        mov bh, al
        ror ebx, 16
        mov bl, ah
        mov bh, ah
        ror ebx, 16
        mov [edi], ebx
        ror eax, 16
        mov ebx, eax
        mov bh, al
        ror ebx, 16
        mov bl, ah
        mov bh, ah
        ror ebx, 16
        mov [edi + 4], ebx
        add edi, 8
        add esi, 4
        dec ecx
        jnz next
    }
}

void Pix_Double16(unsigned short *dst, unsigned short *src, unsigned n)
{
    __asm {
        mov ecx, n
        shr ecx, 2
        mov esi, src
        mov edi, dst
    next:
        mov eax, [esi]
        mov ebx, eax
        ror ebx, 16
        mov bx, ax
        ror ebx, 16
        mov [edi], ebx
        ror eax, 16
        mov ebx, eax
        ror ebx, 16
        mov bx, ax
        ror ebx, 16
        mov [edi + 4], ebx
        add edi, 8
        add esi, 4
        dec ecx
        jnz next
    }
}

void Pix_Double24(void *dst, void *src, unsigned n)
{
    unsigned char *s = (unsigned char *)src, *d = (unsigned char *)dst;
    for (n /= 3; n; n--) {
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        s -= 3;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
    }
}

void Pix_Double32(unsigned *dst, unsigned *src, unsigned n)
{
    __asm {
        mov ecx, n
        shr ecx, 2
        mov esi, src
        mov edi, dst
    next:
        mov eax, [esi]
        mov [edi], eax
        add esi, 4
        mov [edi + 4], eax
        add edi, 8
        dec ecx
        jnz next
    }
}
