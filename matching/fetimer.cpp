// Matching decompilation: the front end's timer (orig 0x420BE0-0x420D5F), a second copy of the game's timer class
// (game.cpp) without Start, and its global's start-up code. Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py.
#include <windows.h>
#include "fetimer.h"

// The time-stamp counter into an __int64 variable (edi as the pointer, as in the original)
#define READ_TSC(v) __asm _emit 0x0F __asm _emit 0x31 __asm lea edi, v __asm mov [edi], eax __asm mov [edi + 4], edx

// The counter as a value (an inline function: the constructor matches only this way, the other members either way)
static inline __int64 ReadTsc()
{
    __int64 v;
    READ_TSC(v);
    return v;
}

// orig 0x420BE0 (the same code as GameTimer's 0x40C4C0). On the NT family the performance-counter frequency is
// taken as the counter's rate.
// The counter reads are an inline function (ReadTsc), with the tick difference inside the final
// expression; the macro into named locals gives other registers and slots.
FeTimer::FeTimer()
{
    start = ReadTsc();
    OSVERSIONINFO vi;
    vi.dwOSVersionInfoSize = sizeof(vi);
    GetVersionEx(&vi);
    if (vi.dwPlatformId == VER_PLATFORM_WIN32_NT) {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        rate = f.QuadPart;
        return;
    }
    __int64 t0 = ReadTsc();
    DWORD tick = GetTickCount();
    while (GetTickCount() - tick < 120) {}
    rate = (ReadTsc() - t0) * 1000 / (GetTickCount() - tick);
}

// orig 0x420CD0: milliseconds since the start
__int64 FeTimer::ElapsedMs()
{
    return (ReadTsc() - start) * 1000 / rate;
}

// orig 0x420D20 (not called anywhere)
__int64 FeTimer::CyclesPerUs()
{
    return rate / 1000000;
}

// The front end's mouse pointer frames (mainmenu.cpp loads and draws them) are defined here too: they lie in this
// object's .bss, before the timer (0x5B4C38; the names' buckets give that order)
struct Image;
Image *g_fe_pointer_frames[30];         // 0x5B4C38
// Defined here (0x5B4CB0): its start-up code is orig 0x420D40-0x420D5F (no destructor)
FeTimer g_fe_timer;
