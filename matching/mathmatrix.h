// MathMatrix: a matrix with a destructor, as the 3DS loader sees it (its constructor isn't declared: a call would
// appear otherwise). Needs Matrix before it. The other files have their own, each with a different constructor.
#ifndef MATHMATRIX_H
#define MATHMATRIX_H
struct MathMatrix : Matrix {
    ~MathMatrix();                                          // orig 0x409480 (empty; folded)
};
#endif
