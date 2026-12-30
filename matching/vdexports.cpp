// Matching decompilation: d3d.vd's first object: DllMain (orig 0x10001070) and the exports (0x100010E0-0x100011E2:
// GetIDevices, GetIVersion, GetIDriverName, GetILogo; exported by these plain names). The driver's first matching file:
// its own code is C++ from the same Visual C++ 6.0 SP4 as ar.bin's (Rich header C++ 12.00.8799), compared with d3d.vd
// by tools/matching/cmpfn.py.

#include <string.h>
#include <iostream.h>       // its directive names libci before LIBC: the old iostream members come first in the runtime
#include "image.h"
#include "vec3.h"
#include "vec2.h"

// The driver's transformed vertex as its header declares it (0x38 bytes): unused here, but its inline empty destructor
// and constructor over the texture coordinates make VC6 emit the vector destructor and constructor iterators at the top
// of this object, in that order (the destructor declared first), where the original has them (0x10001000, 0x10001040:
// this is d3d.vd's first object; the other files' copies are dropped)
struct Vertex {
    float x, y;                 // +0x00
    Vertex *next;               // +0x08
    Vec3 color;                 // +0x0C
    unsigned clip;              // +0x18
    float a;                    // +0x1C
    float z;                    // +0x20
    float w;                    // +0x24
    Vec2 uv[2];                 // +0x28
    ~Vertex() {}
    Vertex() {}
};

struct DeviceList;
DeviceList *GetDeviceList(unsigned flags);                  // orig 0x100021E0 (startup)

int g_attached_count;            // 0x100274E0 DllMain's process-attach count (the three globals' names give the
                                 // original's .bss order: buckets 621, 844, 908, bssorder.py)
Image *g_logo;                   // 0x100274DC the logo made last
int g_logo_width = 96;                // 0x100190A0 the logo: 96 x 96,
int g_logo_height = 96;               // 0x100190A4
int g_logo_count = 96 * 96;           // 0x100190A8 its pixel count and bytes per pixel (as an image's fields go; nothing
int g_logo_bytes_pp = 4;              // 0x100190AC refers to them)
int g_logo_format = 32;               // 0x100190B0 32 bits per pixel,
unsigned char g_logo_pixels[96 * 96 * 4] = {   // 0x100190B4 its pixels
#include "vdlogo.h"
};
unsigned char g_logo_colours[4];  // 0x100274D8 only 4 bytes before g_logo: the copy below would read the
                                        // logo's own variables (an 8-bit logo never happens)

int Enumerate();                                            // orig 0x10003BA0 (enum)
void DeleteDevices();                                       // orig 0x10002360 (startup)

// Not in d3d.vd: a function nothing called, dropped by the linker (/O2 makes every function a COMDAT). Its name and
// body are unknown; what it referred to is known from what the link pulled for it, which no code in d3d.vd calls: cout
// and ostream::operator<<(const char *) (the old iostream's ostream, cout's initialisers, ios, filebuf and streambuf,
// 0x1000DE10-0x1000E6C1, with the file and exception runtime they need), and operator delete before GetIVersion's float
// marker (delete.obj is LIBC's first member there). This stand-in has those references in that order (VC6 lists a
// function's new external names in reverse order of first use).
void PrintMessage(char *text)
{
    cout << text;
    delete [] text;
}

// orig 0x10001070: the DLL entry (called by the runtime's start-up). The first attach enumerates (the load fails if
// that finds nothing); the last detach deletes the logo and the devices
extern "C" int __stdcall DllMain(void *inst, unsigned long reason, void *reserved)
{
    switch (reason) {
    case 0:                     // DLL_PROCESS_DETACH
        if (--g_attached_count <= 0) {
            delete g_logo;
            DeleteDevices();
            g_attached_count = 0;
        }
        break;
    case 1:                     // DLL_PROCESS_ATTACH
        if (!g_attached_count) {
            g_logo = 0;
            if (!Enumerate())
                return 0;
            g_attached_count++;
            return 1;
        }
        break;
    }
    return 1;
}

extern "C" {
DeviceList *GetIDevices(unsigned flags);
float GetIVersion();
const char *GetIDriverName();
Image *GetILogo();
}

// orig 0x100010E0: the devices whose flags fit, copied from the list made when the DLL was loaded
DeviceList *GetIDevices(unsigned flags)
{
    return GetDeviceList(flags);
}

// orig 0x100010F0: the driver interface's version
float GetIVersion()
{
    return 0.8f;
}

// orig 0x10001100 (the name is in .data: an array, or a literal in a file built without /Gf)
const char *GetIDriverName()
{
    return "Direct3D (Generic)";
}

// orig 0x10001110: a new image of the driver's logo (the one made before deleted); 0 while the driver is not
// attached or when memory runs out (original bug, kept: not for the pixels, which are then copied to address 0)
Image *GetILogo()
{
    if (!g_attached_count)
        return 0;
    delete g_logo;
    g_logo = new Image(g_logo_width, g_logo_height, g_logo_format);
    if (!g_logo)
        return 0;
    memcpy(g_logo->pixels, g_logo_pixels, g_logo->bytes_pp * g_logo->pixel_count);
    if (g_logo->format == 8) {
        g_logo->palette = new unsigned char[0x300];
        if (!g_logo->palette) {
            delete g_logo;
            return 0;
        }
        memcpy(g_logo->palette, g_logo_colours, 0x300);
    }
    return g_logo;
}
