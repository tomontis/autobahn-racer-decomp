// EulerMatrix: a rotation by angles, FromEuler's result: its empty destructor counts as an exception state. Needs Matrix before it.
#ifndef EULERMATRIX_H
#define EULERMATRIX_H
struct EulerMatrix : Matrix {
    ~EulerMatrix() {}
};
#endif
