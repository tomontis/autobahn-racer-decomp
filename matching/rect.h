// Rect: ALIBI's rectangle.
#ifndef RECT_H
#define RECT_H
struct Rect {
    int left, top, right, bottom;
    Rect();                                                 // orig 0x4292F0 (zeroes it)
    Rect(int l, int t, int r, int b);                       // orig 0x429300
    Rect(const Rect &r);                                    // orig 0x429320
    ~Rect() {}
    void Set(int l, int t, int r, int b);                   // orig 0x429340
};
#endif
