// Matching decompilation: the 3DGE's render-driver loader (3D engine, /O2 /G6; orig 0x460180-0x460307): a driver wraps
// one of the game's .vd DLLs (d3d.vd, voodoo.vd, soft.vd) and its four exports. Visual C++ 6.0 SP4, compared with
// ar.bin by tools/matching/cmpfn.py.
#include <windows.h>
#include "string3dge.h"
#include "driver.h"

struct Device;
// The devices a driver offers (the DLL's list)
struct DeviceList {
    Device *head;
    Device *tail;
    int count;
};
typedef DeviceList *(*GetIDevicesFn)(unsigned int flags);
typedef float (*GetIVersionFn)();
typedef const char *(*GetIDriverNameFn)();
typedef void *(*GetILogoFn)();
#include "alibi.h"

// orig 0x460180: loads the DLL with the critical-error boxes off (the platform's window must exist first for the
// DLL); failed unless all four exports are there and the logo is not null
Driver::Driver(const char *dll)
{
    module = 0;
    logo = 0;
    failed = 0;
    version = 0;
    name = "Unknown";
    if (dll) {
        filename = dll;
        App_GetWindow();
        UINT mode = SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
        module = LoadLibraryA(dll);
        SetErrorMode(mode);
        if (module) {
            GetIDevices = (GetIDevicesFn)GetProcAddress(module, "GetIDevices");
            if (GetIDevices) {
                GetIVersionFn ver = (GetIVersionFn)GetProcAddress(module, "GetIVersion");
                if (ver) {
                    version = ver();
                    GetIDriverNameFn drvname = (GetIDriverNameFn)GetProcAddress(module, "GetIDriverName");
                    if (drvname) {
                        name = drvname();
                        GetILogoFn getlogo = (GetILogoFn)GetProcAddress(module, "GetILogo");
                        if (getlogo) {
                            logo = getlogo();
                            if (logo) return;
                        }
                    }
                }
            }
        }
    }
    failed = 1;
}

// orig 0x460290 (the scalar deleting destructor before it, 0x460270, comes with the vtable)
Driver::~Driver()
{
    if (module) FreeLibrary(module);
}

// orig 0x4602C0
int Driver::IsValid()
{
    return failed == 0;
}

// orig 0x4602D0: the first device of the DLL's list for these flags; no list marks the driver failed
Device *Driver::GetDevice(unsigned int flags)
{
    if (failed) return 0;
    DeviceList *list = GetIDevices(flags);
    if (!list) {
        failed = 1;
        return 0;
    }
    return list->head;
}

// orig 0x460300
Device *Driver::GetDefaultDevice()
{
    return GetDevice(0xB);
}
