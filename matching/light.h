// Light: a scene node that lights others (0x158 bytes), and its two kinds. Needs Node (node.h) and Color3 before it.
// game.cpp has its own (its colour is a Vec3); the driver's view of it is vdlight.h.
#ifndef LIGHT_H
#define LIGHT_H
struct Light : Node {
    int kind;               // +0x134 1 point, 0 directional
    float unused138;        // +0x138 10; nothing reads it
    float range;            // +0x13C also the node's radius
    float intensity;        // +0x140
    float falloff;          // +0x144 intensity / range
    Light *driver_next;     // +0x148 the device's light list
    Color3 color;           // +0x14C
    Light();                                                // orig 0x460310
    ~Light() {}
    void SetUnused138(float v);
    void SetRange(float r);                                 // orig 0x460460
    void SetIntensity(float i);                             // orig 0x460490
};
struct PointLight : Light {
    PointLight();                                           // orig 0x4603D0
};
struct DirLight : Light {
    DirLight();                                             // orig 0x460380
};
#endif
