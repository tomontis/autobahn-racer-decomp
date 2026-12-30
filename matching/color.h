// Color: a colour with alpha (0..1), as the matching files share it. sprites3dge.cpp has its own: its Draw needs one
// without a constructor and destructor.
#ifndef COLOR_H
#define COLOR_H
struct Color {
    float r, g, b, a;
    Color() {}
    ~Color() {}
};
#endif
