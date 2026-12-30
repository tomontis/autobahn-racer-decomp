// Matrix: the engine's 4x4 matrix as four rows. car.cpp, game.cpp and vdbody.cpp need it as float m[4][4]: with the
// rows VC6 gives other code there. intro.cpp, pick.cpp and nodes3dge.cpp have it that way too, but the rows would give
// the same program.
#ifndef MATRIX_H
#define MATRIX_H
#include "vec3.h"
struct Matrix {
    Vec3 x; float xw;
    Vec3 y; float yw;
    Vec3 z; float zw;
    Vec3 t; float tw;       // +0x30 the position
    Matrix() {}
    Matrix(float sx, float sy, float sz) { SetScale(sx, sy, sz); }
    void operator=(const Matrix &a);                        // orig 0x409700
    void SetScale(float sx, float sy, float sz);            // orig 0x409830
    void SetEuler(float ax, float ay, float az);            // orig 0x45E350
    float Det3() const;                                     // orig 0x45E560 the 3x3 determinant
    void Invert3();                                         // orig 0x45E5A0
    void SetInverse3(const Matrix &a);                      // orig 0x45E6A0
    void Transpose3();                                      // orig 0x45E8D0
    void Mul3(const Matrix &b);                             // orig 0x45B830 the rotation part times another's
    void Orthonormalize();                                  // orig 0x45E3B0
};
#endif
