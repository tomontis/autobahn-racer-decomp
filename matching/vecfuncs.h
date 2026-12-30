// The vector and matrix functions of intro.cpp and vec3.cpp's LenSq, as most files call them. Needs Vec3 before it.
// car.cpp and game.cpp have their own: with throw() VC6 keeps no exception state around the calls, and game.cpp's
// matrices are MathMatrix values. vdbody.cpp's Cross returns its Vec3V.
#ifndef VECFUNCS_H
#define VECFUNCS_H
struct Matrix;
float LenSq(const Vec3 &v);                                 // orig 0x401CF0 (cdecl)
Vec3 Cross(const Vec3 &a, const Vec3 &b);                   // orig 0x409640
Vec3 Normalized(const Vec3 &v);                             // orig 0x409690
Matrix ScaleMatrix(float sx, float sy, float sz);           // orig 0x409890
#endif
