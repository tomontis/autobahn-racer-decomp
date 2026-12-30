// Matching decompilation: ALIBI's keyboard (platform library, /Ox /Oa; orig 0x42F850-0x42FB5D): a WH_KEYBOARD hook that
// keeps a pressed flag per scan code and calls a character callback (the game sets none), and a WH_CBT hook that passes
// through. Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
#include <windows.h>
#include "image.h"
inline Object::Object() { error = 0; }
inline Object::~Object() {}

#include "alibi.h"

// ToAscii's buffer, passed on whole: the callback gets 4 bytes
union KbChar { WORD c[2]; DWORD d; };
typedef void (*CharFn)(unsigned char key, DWORD ch);   // the scan code (| 0x80 when released) and its character(s)

#include "input.h"

static const char *g_keyboard_errors[2] = {     // 0x482258 by (error - 200) % 2
    "No errors have occured.", "Unable to initialize keyboard object."
};

unsigned char g_unused_5B4F94[0x104];   // 0x5B4F94 nothing refers to it
unsigned char g_kb_key_state[256];    // 0x5B5098 GetKeyboardState's, kept for ToAscii
unsigned char g_kb_keys[256];       // 0x5B5198 by scan code
int g_kb_not_used;          // 0x5B5298 nothing refers to it
HHOOK g_kb_hook;            // 0x5B529C
HHOOK g_kb_cbt;             // 0x5B52A0
// zero-initialised: after the uninitialised in .bss, in definition order
int g_kb_refs = 0;          // 0x5B52A4
CharFn g_kb_char_fn = 0;    // 0x5B52A8
KbChar g_kb_ascii = {0};   // 0x5B52AC
int g_unused_5B52B0 = 0;    // 0x5B52B0 nothing refers to it

LRESULT CALLBACK Keyboard_HookProc(int code, WPARAM vk, LPARAM lp);
LRESULT CALLBACK Keyboard_CbtProc(int code, WPARAM wp, LPARAM lp);

// orig 0x42F850
const char *Keyboard::ErrorText()
{
    if (error) return g_keyboard_errors[(error - 200) % 2];
    return g_keyboard_errors[0];
}

// orig 0x42F880: the first instance clears the state and installs both hooks
Keyboard::Keyboard()
{
    g_kb_refs++;
    App_GetWindow();
    keys = (char *)g_kb_keys;
    if (!g_kb_hook && g_kb_refs <= 1) {
        g_kb_char_fn = 0;
        for (int i = 0; i < 256; i++) keys[i] = 0;
        if (!GetKeyboardState(g_kb_key_state)) memset(g_kb_key_state, 0, 256);
        g_kb_hook = SetWindowsHookExA(WH_KEYBOARD, Keyboard_HookProc, 0, GetCurrentThreadId());
        if (!g_kb_hook || !(g_kb_cbt = SetWindowsHookExA(WH_CBT, Keyboard_CbtProc, 0, GetCurrentThreadId())))
            error = 201;
    }
}

// orig 0x42F940: the last one removes them
Keyboard::~Keyboard()
{
    if (g_kb_refs > 0) g_kb_refs--;
    if (g_kb_hook && !g_kb_refs) {
        UnhookWindowsHookEx(g_kb_hook);
        g_kb_hook = 0;
        if (g_kb_cbt) {
            UnhookWindowsHookEx(g_kb_cbt);
            g_kb_cbt = 0;
        }
        g_kb_char_fn = 0;
    }
}

// orig 0x42F9B0
void Keyboard::SetCharCallback(CharFn fn)
{
    g_kb_char_fn = fn;
}

// orig 0x42F9C0
CharFn Keyboard::GetCharCallback()
{
    return g_kb_char_fn;
}

// orig 0x42F9D0: every key is swallowed. A press toggles the key's lock bit in the ToAscii state (the original's). The
// shape: lp shifted in place (ebx), the callback's key an unsigned char (`or bl,0x80; push ebx`), the key table indexed
// by (unsigned char)lp (a byte mask apart from ToAscii's int one), a return in each branch (each path its own epilogue,
// esi saved on the press path only). The character goes to the callback as 4 bytes (KbChar above). For a character the
// temporary t is filled in the n > 0 branch (the buffer's second word, or the whole buffer copied) and passed by one
// call, the n <= 0 call apart: VC6 merges the calls' common tails either way, but this form makes the picks of the
// original (the 4-byte reload in eax).
LRESULT CALLBACK Keyboard_HookProc(int code, WPARAM vk, LPARAM lp)
{
    if (code < 0) return CallNextHookEx(g_kb_hook, code, vk, lp);
    if (lp & 0x80000000) {
        lp >>= 16;
        g_kb_keys[(unsigned char)lp & 0x7F] = 0;
        g_kb_key_state[vk & 0xFF] &= 0x7F;
        if (g_kb_char_fn) {
            int n = ToAscii(vk, lp & 0x7F, g_kb_key_state, (LPWORD)&g_kb_ascii, 0);
            if (n > 0) {
                KbChar t;
                if (n == 2) t.c[0] = g_kb_ascii.c[1];
                else t = g_kb_ascii;
                g_kb_char_fn(lp | 0x80, t.d);
            } else
                g_kb_char_fn(lp | 0x80, 0);
        }
        return 1;
    } else {
        lp >>= 16;
        g_kb_key_state[vk & 0xFF] ^= 1;
        g_kb_key_state[vk & 0xFF] |= 0x80;
        g_kb_keys[(unsigned char)lp & 0x7F] = 1;
        if (g_kb_char_fn) {
            int n = ToAscii(vk, lp & 0x7F, g_kb_key_state, (LPWORD)&g_kb_ascii, 0);
            if (n > 0) {
                KbChar t;
                if (n == 2) t.c[0] = g_kb_ascii.c[1];
                else t = g_kb_ascii;
                g_kb_char_fn(lp & 0x7F, t.d);
            } else
                g_kb_char_fn(lp & 0x7F, 0);
        }
        return 1;
    }
}

// orig 0x42FB20
LRESULT CALLBACK Keyboard_CbtProc(int code, WPARAM wp, LPARAM lp)
{
    return CallNextHookEx(g_kb_cbt, code, wp, lp);
}
