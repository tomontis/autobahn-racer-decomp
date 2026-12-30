// The driver's view of the engine's Light (light.h). Needs Vec3 and Matrix before it.
#ifndef VDLIGHT_H
#define VDLIGHT_H
struct Light {
    char node[0xB0];
    Matrix world;           // +0xB0
    Matrix view;            // +0xF0 in the object's space
    int unused130;          // +0x130
    int kind;               // +0x134 0 directional, 1 point, 2 nothing (Apply skips it; perhaps ambient light)
    char pad138[8];
    float intensity;        // +0x140
    float falloff;          // +0x144
    Light *next;            // +0x148 the device's light list
    Vec3 color;             // +0x14C
    void Apply(const Vec3 &p, const Vec3 &n, Vec3 &c) const;    // orig 0x10015E30
};
#endif
