// Color3: a colour without alpha (0..1), as the matching files share it.
#ifndef COLOR3_H
#define COLOR3_H
struct Color3 {
    float r, g, b;
    Color3() {}
    ~Color3() {}
    Color3(float ar, float ag, float ab) { r = ar; g = ag; b = ab; }
    void operator=(const Color3 &c) { r = c.r; g = c.g; b = c.b; }
    void Set(float ar, float ag, float ab) { r = ar; g = ag; b = ab; }
    void Zero() { r = 0; g = 0; b = 0; }
};
#endif
