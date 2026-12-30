// String: the 3D engine's string, a zero-terminated copy on the heap. Not called string.h, which is the C library's.
#ifndef STRING3DGE_H
#define STRING3DGE_H
struct String {
    char *str;
    String();                                               // orig 0x45B180 (d3d.vd 0x10015570)
    ~String();                                              // orig 0x45B190 (d3d.vd 0x10015580)
    void operator=(const char *s);                          // orig 0x45B1A0 (d3d.vd 0x10015590)
    const char *c_str() const;                              // orig 0x45B1F0: "NULL" for an empty string
    void Copy(const String &s);                             // orig 0x45B200: the old text leaks
    void operator=(const String &s);                        // d3d.vd 0x100155E0: the same in the driver
};
#endif
