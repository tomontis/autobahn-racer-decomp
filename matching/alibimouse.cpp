// Matching decompilation: ALIBI's mouse (platform library, /Ox /Oa; orig 0x42E9F0-0x42ECEE): a WH_MOUSE hook that keeps
// the pointer position and the buttons, and calls a button callback (the game sets none). Visual C++ 6.0 SP4, compared
// with ar.bin by tools/matching/cmpfn.py.
#include <windows.h>
#include "image.h"
inline Object::Object() {}
inline Object::~Object() {}

#include "alibi.h"

typedef void (*ButtonFn)(int button);   // the button's bit, | 0x80 when pressed

#include "input.h"

static const char *g_mouse_errors[2] = {    // 0x482134 by (error - 500) % 2
    "No errors have occured.", "Unable to initialize mouse handler."
};

unsigned g_mouse_buttons;   // 0x5B4F70 bit 0 left, 1 right, 2 middle
int g_mouse_x;              // 0x5B4F74
int g_mouse_y;              // 0x5B4F78
ButtonFn g_mouse_button_fn; // 0x5B4F7C
HHOOK g_mouse_hook = 0;     // 0x5B4F80 (zero-initialised: after the uninitialised in .bss)
int g_mouse_refs = 0;       // 0x5B4F84 instances

LRESULT CALLBACK Mouse_HookProc(int code, WPARAM msg, LPARAM lp);

// orig 0x42E9F0
const char *Mouse::ErrorText()
{
    if (error) return g_mouse_errors[(error - 500) % 2];
    return g_mouse_errors[0];
}

// orig 0x42EA20: the first instance installs the hook; each focuses the app window
Mouse::Mouse()
{
    error = 501;
    g_mouse_refs++;
    if (!g_mouse_hook && g_mouse_refs <= 1) {
        g_mouse_hook = SetWindowsHookExA(WH_MOUSE, Mouse_HookProc, 0, GetCurrentThreadId());
        if (!g_mouse_hook) return;
    }
    if (App_GetWindow()) SetFocus(App_GetWindow());
    error = 0;
}

// orig 0x42EA90: the last one removes it and frees the pointer
Mouse::~Mouse()
{
    if (g_mouse_refs > 0) g_mouse_refs--;
    if (g_mouse_hook && !g_mouse_refs) {
        UnhookWindowsHookEx(g_mouse_hook);
        g_mouse_hook = 0;
        ClipCursor(0);
    }
}

// orig 0x42EAE0: the pointer confined to a rectangle
void Mouse::Clip(int left, int top, int right, int bottom)
{
    RECT r;
    r.left = left;
    r.top = top;
    r.right = right;
    r.bottom = bottom;
    ClipCursor(&r);
}

// orig 0x42EB20
unsigned Mouse::GetButtons()
{
    return g_mouse_buttons;
}

// orig 0x42EB30
void Mouse::SetPos(int x, int y)
{
    SetCursorPos(x, y);
}

// orig 0x42EB50
int Mouse::GetX()
{
    return g_mouse_x;
}

// orig 0x42EB60
int Mouse::GetY()
{
    return g_mouse_y;
}

// orig 0x42EB70
void Mouse::SetButtonCallback(ButtonFn fn)
{
    g_mouse_button_fn = fn;
}

// orig 0x42EB80
ButtonFn Mouse::GetButtonCallback()
{
    return g_mouse_button_fn;
}

// orig 0x42EB90: every mouse message is swallowed. The masks clear bits 24-31 too (the original's). The button's two
// cases meet at one call (the shared `or al, bit`; a ternary, an || test or a two-case switch over one body don't)
LRESULT CALLBACK Mouse_HookProc(int code, WPARAM msg, LPARAM lp)
{
    if (code < 0) return CallNextHookEx(g_mouse_hook, code, msg, lp);
    MOUSEHOOKSTRUCT *m = (MOUSEHOOKSTRUCT *)lp;
    g_mouse_x = m->pt.x;
    g_mouse_y = m->pt.y;
    switch (msg) {
    case WM_LBUTTONDOWN: g_mouse_buttons |= 1; break;
    case WM_LBUTTONUP: g_mouse_buttons &= 0xFFFFFE; break;
    case WM_MBUTTONDOWN: g_mouse_buttons |= 4; break;
    case WM_MBUTTONUP: g_mouse_buttons &= 0xFFFFFB; break;
    case WM_RBUTTONDOWN: g_mouse_buttons |= 2; break;
    case WM_RBUTTONUP: g_mouse_buttons &= 0xFFFFFD; break;
    }
    if (g_mouse_button_fn) {
        int s;
        switch (msg) {
        case WM_LBUTTONDOWN:
            s = 0x80;
            goto l;
        case WM_LBUTTONUP:
            s = 0;
        l:
            g_mouse_button_fn(s | 1);
            break;
        }
        switch (msg) {
        case WM_MBUTTONDOWN:
            s = 0x80;
            goto m;
        case WM_MBUTTONUP:
            s = 0;
        m:
            g_mouse_button_fn(s | 4);
            break;
        }
        switch (msg) {
        case WM_RBUTTONDOWN:
            s = 0x80;
            goto r;
        case WM_RBUTTONUP:
            s = 0;
        r:
            g_mouse_button_fn(s | 2);
            break;
        }
    }
    return 1;
}
