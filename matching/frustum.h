// Frustum: a camera's planes. Camera::Update computes them, but nothing reads them, nor the second array. Needs Vec3
// before it.
#ifndef FRUSTUM_H
#define FRUSTUM_H
struct FrustumPlane {
    Vec3 n;                 // +0x00
    float d;                // +0x0C
    int unused10;           // +0x10 1; nothing reads it
    int unused14;           // +0x14 0; nothing reads it
    FrustumPlane() {}
    ~FrustumPlane() {}
};
struct Frustum {
    int n;
    FrustumPlane *planes;
    FrustumPlane *unused_planes;
    Frustum(int nplanes);                                   // orig 0x460A30
    ~Frustum();                                             // orig 0x460AA0
    void SetUnused10(int v);
    void SetUnused14(int v);
};
#endif
