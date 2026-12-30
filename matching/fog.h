// Fog: a scene's fog settings (0x1C bytes), as the driver gets them.
#ifndef FOG_H
#define FOG_H
struct Fog {
    float r, g, b;          // +0x00 0..1
    int mode;               // +0x0C 0 off, 1, 2
    float start;            // +0x10 in depth-buffer units (0..1), as the driver passes it on
    float end;              // +0x14 the same
    float density;          // +0x18 the driver ignores it
    Fog();                                                  // d3d.vd 0x10015A40: grey, off, 0.5 to 1, 0.005
    ~Fog() {}
};
#endif
