// Driver: a loaded driver DLL (d3d.vd), 0x20 bytes. Needs String (string3dge.h) before it.
#ifndef DRIVER_H
#define DRIVER_H
struct Device;
struct DeviceList;
struct HINSTANCE__;
struct Driver {
    DeviceList *(*GetIDevices)(unsigned int flags);  // +0x04
    int failed;                 // +0x08 the DLL or one of its exports is missing, or it gave no logo or device list
    float version;              // +0x0C GetIVersion()
    String filename;            // +0x10
    String name;                // +0x14 GetIDriverName(), "Unknown" until loaded
    HINSTANCE__ *module;             // +0x18
    void *logo;                 // +0x1C GetILogo() (the DLL's own; it frees it)
    Driver(const char *dll);
    virtual ~Driver();
    int IsValid();
    Device *GetDevice(unsigned int flags);
    Device *GetDefaultDevice();
};
#endif
