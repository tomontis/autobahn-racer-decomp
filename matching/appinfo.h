// AppInfo: ALIBI's application object, and the Windows structures it fills (declared without <windows.h>).
#ifndef APPINFO_H
#define APPINFO_H
// SYSTEM_INFO (0x24 bytes)
struct SystemInfo {
    unsigned short arch;    // +0x00 0 Intel, 1 MIPS, 2 Alpha, 3 PowerPC
    unsigned short reserved;
    unsigned long page_size;
    void *min_address, *max_address;
    unsigned long mask, count;
    unsigned long type;     // +0x18 386, 486, 586
    unsigned long granularity;
    unsigned short level;   // +0x20 3, 4, 5 (NT)
    unsigned short revision;
};
// MEMORYSTATUS (0x20 bytes)
struct MemoryStatus {
    unsigned long size, load;
    unsigned long total_phys, avail_phys;           // +0x08
    unsigned long total_page, avail_page;
    unsigned long total_virtual, avail_virtual;     // +0x18
};
// OSVERSIONINFOA (0x94 bytes)
struct OsVersionInfo {
    unsigned long size;
    unsigned long major, minor;
    unsigned long build;    // +0x0C
    unsigned long platform;
    char csd[128];
};
// CONSOLE_SCREEN_BUFFER_INFO (22 bytes)
struct ConsoleInfo {
    short size_x, size_y, cursor_x, cursor_y;
    unsigned short attributes;
    short left, top, right, bottom;
    short max_x, max_y;
};
// A COM interface identifier
struct Guid {
    unsigned long a;
    unsigned short b, c;
    unsigned char d[8];
};
// The application object (0x20 bytes)
struct AppInfo {
    int argc;               // +0x00
    char **argv;            // +0x04
    void *instance;         // +0x08
    int platform;           // +0x0C 2 Win32s, 3 Win9x, 4 NT, 0 unknown
    int cpu;                // +0x10 0 386, 1 486, 2 Pentium, 3 MMX, 4 Alpha, 5 PowerPC, 6 MIPS, 7 unknown
    unsigned long dx_version;   // +0x14
    const char *os_name;    // +0x18
    int os_version;         // +0x1C major << 8 | minor
    AppInfo();                                              // orig 0x42C2A0
    int GameMain();                                         // orig 0x417AC0
    void Shutdown();
    unsigned long TotalPhys();
    unsigned long AvailPhys();
    unsigned long TotalVirtual();
    unsigned long AvailVirtual();
    int SetConsoleTitle(const char *title);
    void Exit();
};
#endif
