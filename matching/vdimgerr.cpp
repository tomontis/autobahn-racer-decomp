// Matching decompilation: d3d.vd's object base, the object at orig 0x1000DDF0-0x1000DE04 (the last game object before
// the runtime library). It is ALIBI's object base (ar.bin's alibiobject.cpp, 0x42BC30-0x42C4FF) in an older version
// built into the driver: the rectangle normaliser, the copyright banner and its random numbers, the objects' error text
// and state, the command-line split, the MMX probe, the console and the application object's system queries (no DirectX
// probe: the driver holds neither IID_IDirectDraw2 nor IID_IDirectDrawSurface3). The driver keeps two of them, the
// error text and Object::ErrorText (a tail jump to it); the linker drops the rest, but their imports were pulled before
// (GetConsoleScreenBufferInfo, SetConsoleTitleA, GetSystemInfo, GlobalMemoryStatus; with alibiapp's the 11 the
// original's Rich header counts beyond what the driver keeps) and the object's data stays: its GUIDs in .rdata
// (0x10017520-0x1001773F, 34 of ar.bin's 95, as `#define INITGUID` with this version's headers gives them), the banner
// and the seed in .data (0x10024808, 0x10024864). Visual C++ 6.0 SP4 /O2 /G6, compared with d3d.vd by
// tools/matching/cmpfn.py.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <iostream.h>
#include "image.h"
#include "appinfo.h"

// The DirectX GUIDs this object defines (values from d3d.vd; ar.bin's alibiobject.cpp has these as its last 34,
// 0x476638-0x476848). Nothing refers to them. The five called g_guid_<address> have no name in Visual C++ 6's headers.
extern "C" const Guid IID_IDirectPlay2 = { 0x2B74F7C0, 0x9154, 0x11CF, { 0xA9, 0xCD, 0x00, 0xAA, 0x00, 0x68, 0x86, 0xE3 } };
extern "C" const Guid IID_IDirectPlay2A = { 0x9D460580, 0xA822, 0x11CF, { 0x96, 0x0C, 0x00, 0x80, 0xC7, 0x53, 0x4E, 0x82 } };
extern "C" const Guid IID_IDirectPlay3 = { 0x133EFE40, 0x32DC, 0x11D0, { 0x9C, 0xFB, 0x00, 0xA0, 0xC9, 0x0A, 0x43, 0xCB } };
extern "C" const Guid IID_IDirectPlay3A = { 0x133EFE41, 0x32DC, 0x11D0, { 0x9C, 0xFB, 0x00, 0xA0, 0xC9, 0x0A, 0x43, 0xCB } };
extern "C" const Guid g_guid_10017560 = { 0x0AB1C530, 0x4745, 0x11D1, { 0xA7, 0xA1, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };
extern "C" const Guid g_guid_10017570 = { 0x0AB1C531, 0x4745, 0x11D1, { 0xA7, 0xA1, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };
extern "C" const Guid CLSID_DirectPlay = { 0xD1EB6D20, 0x8923, 0x11D0, { 0x9D, 0x97, 0x00, 0xA0, 0xC9, 0x0A, 0x43, 0xCB } };
extern "C" const Guid DPSPGUID_IPX = { 0x685BC400, 0x9D2C, 0x11CF, { 0xA9, 0xCD, 0x00, 0xAA, 0x00, 0x68, 0x86, 0xE3 } };
extern "C" const Guid DPSPGUID_TCPIP = { 0x36E95EE0, 0x8577, 0x11CF, { 0x96, 0x0C, 0x00, 0x80, 0xC7, 0x53, 0x4E, 0x82 } };
extern "C" const Guid DPSPGUID_SERIAL = { 0x0F1D6860, 0x88D9, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid DPSPGUID_MODEM = { 0x44EAA760, 0xCB68, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid IID_IDirectPlay = { 0x5454E9A0, 0xDB65, 0x11CE, { 0x92, 0x1C, 0x00, 0xAA, 0x00, 0x6C, 0x49, 0x72 } };
extern "C" const Guid IID_IDirectPlayLobby = { 0xAF465C71, 0x9588, 0x11CF, { 0xA0, 0x20, 0x00, 0xAA, 0x00, 0x61, 0x57, 0xAC } };
extern "C" const Guid IID_IDirectPlayLobbyA = { 0x26C66A70, 0xB367, 0x11CF, { 0xA0, 0x24, 0x00, 0xAA, 0x00, 0x61, 0x57, 0xAC } };
extern "C" const Guid IID_IDirectPlayLobby2 = { 0x0194C220, 0xA303, 0x11D0, { 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid IID_IDirectPlayLobby2A = { 0x1BB4AF80, 0xA303, 0x11D0, { 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid g_guid_10017620 = { 0x2DB72490, 0x652C, 0x11D1, { 0xA7, 0xA8, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };
extern "C" const Guid g_guid_10017630 = { 0x2DB72491, 0x652C, 0x11D1, { 0xA7, 0xA8, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };
extern "C" const Guid CLSID_DirectPlayLobby = { 0x2FE8F810, 0xB2A5, 0x11D0, { 0xA7, 0x87, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };
extern "C" const Guid DPLPROPERTY_MessagesSupported = { 0x762CCDA1, 0xD916, 0x11D0, { 0xBA, 0x39, 0x00, 0xC0, 0x4F, 0xD7, 0xED, 0x67 } };
extern "C" const Guid DPLPROPERTY_LobbyGuid = { 0xF56920A0, 0xD218, 0x11D0, { 0xBA, 0x39, 0x00, 0xC0, 0x4F, 0xD7, 0xED, 0x67 } };
extern "C" const Guid DPLPROPERTY_PlayerGuid = { 0xB4319322, 0xD20D, 0x11D0, { 0xBA, 0x39, 0x00, 0xC0, 0x4F, 0xD7, 0xED, 0x67 } };
extern "C" const Guid DPLPROPERTY_PlayerScore = { 0x48784000, 0xD219, 0x11D0, { 0xBA, 0x39, 0x00, 0xC0, 0x4F, 0xD7, 0xED, 0x67 } };
extern "C" const Guid DPAID_TotalSize = { 0x1318F560, 0x912C, 0x11D0, { 0x9D, 0xAA, 0x00, 0xA0, 0xC9, 0x0A, 0x43, 0xCB } };
extern "C" const Guid DPAID_ServiceProvider = { 0x07D916C0, 0xE0AF, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid DPAID_LobbyProvider = { 0x59B95640, 0x9667, 0x11D0, { 0xA7, 0x7D, 0x00, 0x00, 0xF8, 0x03, 0xAB, 0xFC } };
extern "C" const Guid DPAID_Phone = { 0x78EC89A0, 0xE0AF, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid DPAID_PhoneW = { 0xBA5A7A70, 0x9DBF, 0x11D0, { 0x9C, 0xC1, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid DPAID_Modem = { 0xF6DCC200, 0xA2FE, 0x11D0, { 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid DPAID_ModemW = { 0x01FD92E0, 0xA2FF, 0x11D0, { 0x9C, 0x4F, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid DPAID_INet = { 0xC4A54DA0, 0xE0AF, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid DPAID_INetW = { 0xE63232A0, 0x9DBF, 0x11D0, { 0x9C, 0xC1, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
extern "C" const Guid g_guid_10017720 = { 0xE4524541, 0x8EA5, 0x11D1, { 0x8A, 0x96, 0x00, 0x60, 0x97, 0xB0, 0x14, 0x11 } };
extern "C" const Guid DPAID_ComPort = { 0xF2F0CE00, 0xE0AF, 0x11CF, { 0x9C, 0x4E, 0x00, 0xA0, 0xC9, 0x05, 0x42, 0x5E } };
#include "alibi.h"

char g_alibi_copyright[91] = " ALIBI Copyright 1997 by Jukka T. Liimatta and T. Mannfred Carlsson. All Rights Reserved. ";    // 0x10024808
int g_alibi_seed = 1;            // 0x10024864 (1 at start)

struct Rect {
    int left, top, right, bottom;
};

// ALIBI's object base
inline Object::~Object() {}

// Not in d3d.vd (dropped): the rectangle with left <= right and top <= bottom; ar.bin 0x42BC30.
// Its code is ar.bin's only with ar.bin's Rect, which has an out-of-line copy constructor (tools/matching/unlinked.py)
Rect Normalize(Rect r)
{
    if (r.left > r.right) {
        int t = r.left;
        r.left = r.right;
        r.right = t;
    }
    if (r.top > r.bottom) {
        int t = r.top;
        r.top = r.bottom;
        r.bottom = t;
    }
    return r;
}

// Not in d3d.vd (dropped): ar.bin 0x42BC70
const char *Alibi_Copyright()
{
    return g_alibi_copyright;
}

// Not in d3d.vd (dropped): the C library's generator, with its own seed; ar.bin 0x42BC80
int Alibi_Rand()
{
    g_alibi_seed = g_alibi_seed * 214013 + 2531011;
    return (g_alibi_seed >> 16) & 0x7FFF;
}

// orig 0x1000DDF0: the object base's error text, whatever the error (ALIBI's Object::NoErrors)
const char *NoErrorText() { return "No errors have occured."; }

// orig 0x1000DE00 (vtable 0x10017518 slot +0x04): a tail jump to the text
const char *Object::ErrorText() { return NoErrorText(); }

// Not in d3d.vd (dropped): also check a letter of the banner (print it when it was changed); ar.bin 0x42BCD0, 0x42BD00
int Object::IsOk()
{
    if (g_alibi_copyright[5] != 'I') cout << "I";
    return error == 0;
}

int Object::IsError()
{
    if (g_alibi_copyright[27] != 'k') cout << "k";
    return error != 0;
}

// ---- the application start-up
char g_module_path[0x104];          // argv[0]
int g_unused_cmd = 0;               // nothing refers to it
char *g_cmdline = 0;                // the line's copy the other arguments point into

// Not in d3d.vd (dropped): the offset of the next argument; ar.bin 0x42BD30
unsigned int Cmd_NextToken(const char *s)
{
    unsigned int i;
    for (i = 0; i < strlen(s); i++)
        if (s[i] == ' ') break;
    for (; i < strlen(s); i++)
        if (s[i] != ' ') break;
    return i;
}

// Not in d3d.vd (dropped): argv from the command line; ar.bin 0x42BD90
char **Cmd_Parse(int *argc, const char *cmdline)
{
    *argc = 0;
    int count = 0;
    if (cmdline && strlen(cmdline)) {
        g_cmdline = new char[strlen(cmdline) + 1];
        if (!g_cmdline) return 0;
        strcpy(g_cmdline, cmdline);
        char *p = g_cmdline;
        for (unsigned int n = Cmd_NextToken(p); n; n = Cmd_NextToken(p)) {
            p += n;
            count++;
        }
    }
    char **argv = new char *[count + 1];
    if (!argv) return 0;
    unsigned long len = GetModuleFileNameA(0, g_module_path, 0x104);
    if (!len) return 0;
    g_module_path[len + 1] = 0;
    argv[0] = g_module_path;
    if (g_alibi_copyright[2] != 'L') cout << "L";
    if (count > 0) {
        char *p = g_cmdline;
        int k = 1;
        for (unsigned int n = Cmd_NextToken(p); n; n = Cmd_NextToken(p)) {
            argv[k++] = p;
            p += n;
        }
        for (unsigned int i = 0; i < strlen(cmdline); i++)
            if (g_cmdline[i] == ' ') g_cmdline[i] = 0;
    }
    *argc = count + 1;
    return argv;
}

// Not in d3d.vd (dropped): MMX present: CPUID 1, EDX bit 23 (0 when CPUID faults); ar.bin 0x42BF00
int Cpu_HasMMX()
{
    __try {
        unsigned int features;
        __asm {
            mov eax, 1
            cpuid
            mov features, edx
        }
        return (features >> 23) & 1;
    } __except (1) {
        return 0;
    }
}

// Not in d3d.vd (dropped): the splash window, then the console titled; ar.bin 0x42BF80
void Alibi_InitConsole()
{
    ConsoleInfo info;
    App_Splash();
    void *console = GetStdHandle((unsigned long)-11);
    GetConsoleScreenBufferInfo(console, (CONSOLE_SCREEN_BUFFER_INFO *)&info);
    SetConsoleTitleA("Alibi v1.10");
}

// Not in d3d.vd (dropped): the application's module handle; ar.bin 0x42BFB0
void Alibi_SetInstance(AppInfo *app)
{
    if (app) app->instance = GetModuleHandleA(0);
}

// Not in d3d.vd (dropped): the system's platform and version, the CPU class; ar.bin 0x42C2A0 (there with the DirectX
// version, which this version lacks). UNVERIFIED in that last statement, dx_version = 0: the rest is ar.bin's source
// (its code has other registers throughout, so the bytes don't show it), and nothing in d3d.vd shows how its version
// ended
AppInfo::AppInfo()
{
    argc = 0;
    argv = 0;
    instance = 0;
    OsVersionInfo vi;
    vi.size = sizeof vi;
    if (!GetVersionExA((OSVERSIONINFOA *)&vi)) os_version = 0;
    else {
        os_version = ((vi.major & 0xFF) << 8) + (vi.minor & 0xFF);
        switch (vi.platform) {
        case 0:
            platform = 2;
            os_name = "Win32S";
            break;
        case 1:
            platform = 3;
            os_name = "Win32";
            break;
        case 2:
            platform = 4;
            os_name = "WinNT";
            break;
        default:
            platform = 0;
            os_name = 0;
            break;
        }
    }
    SystemInfo si;
    GetSystemInfo((SYSTEM_INFO *)&si);
    switch (si.arch) {
    case 0:
        if (platform == 4) {
            switch (si.level) {
            case 3: cpu = 0; break;
            case 4: cpu = 1; break;
            case 5: cpu = 2; break;
            default: cpu = 7; break;
            }
        } else {
            switch (si.type) {
            case 386: cpu = 0; break;
            case 486: cpu = 1; break;
            case 586: cpu = 2; break;
            default: cpu = 7; break;
            }
        }
        if ((cpu == 2 || cpu == 7) && Cpu_HasMMX()) cpu = 3;
        break;
    case 1: cpu = 6; break;
    case 2: cpu = 4; break;
    case 3: cpu = 5; break;
    default: cpu = 7; break;
    }
    dx_version = 0;
}

// Not in d3d.vd (dropped): ar.bin 0x42C420-0x42C4FF
void AppInfo::Shutdown()
{
    WindowList_Destroy();
    delete argv;
    delete g_cmdline;
}

unsigned long AppInfo::TotalPhys()
{
    MemoryStatus ms;
    ms.size = sizeof ms;
    GlobalMemoryStatus((MEMORYSTATUS *)&ms);
    return ms.total_phys;
}

unsigned long AppInfo::AvailPhys()
{
    MemoryStatus ms;
    ms.size = sizeof ms;
    GlobalMemoryStatus((MEMORYSTATUS *)&ms);
    return ms.avail_phys;
}

unsigned long AppInfo::TotalVirtual()
{
    MemoryStatus ms;
    ms.size = sizeof ms;
    GlobalMemoryStatus((MEMORYSTATUS *)&ms);
    return ms.total_virtual;
}

unsigned long AppInfo::AvailVirtual()
{
    MemoryStatus ms;
    ms.size = sizeof ms;
    GlobalMemoryStatus((MEMORYSTATUS *)&ms);
    return ms.avail_virtual;
}

// (windows.h's macro makes the method SetConsoleTitleA too, so the API is named with ::)
int AppInfo::SetConsoleTitle(const char *title)
{
    if (!title) return 0;
    ::SetConsoleTitleA(title);
    return 1;
}

void AppInfo::Exit()
{
    exit(1);
}
