// Matching decompilation: d3d.vd's clip plane sets, the object at orig 0x10015400-0x100154EA: the set's constructor
// (two arrays of n planes), destructor (the first array only: the second leaks) and the two setters of the planes'
// unused fields. Visual C++ 6.0 SP4 /O2 /G6, compared with d3d.vd by tools/matching/cmpfn.py.

#include "vec3.h"
// A clip plane (0x18 bytes; the arrays carry a count word: the vector's destructor makes the plane's non-trivial)
struct Plane {
    Vec3 n;                     // +0x00
    float d;                    // +0x0C
    int unused10;               // +0x10
    int unused14;               // +0x14
};
// A set of clip planes
struct PlaneSet {
    int count;                  // +0x00
    Plane *planes;              // +0x04
    Plane *planes2;             // +0x08
    int unused0C;               // +0x0C
    PlaneSet(int n);
    ~PlaneSet();
    void SetUnused10(int v);
    void SetUnused14(int v);
};

// orig 0x10015400
PlaneSet::PlaneSet(int n)
{
    planes = new Plane[n];
    planes2 = new Plane[n];
    count = n;
    SetUnused10(1);
    SetUnused14(0);
}

// orig 0x10015470
PlaneSet::~PlaneSet()
{
    delete[] planes;
}

// orig 0x10015490
void PlaneSet::SetUnused10(int v)
{
    for (int i = 0; i < count; i++) {
        planes2[i].unused10 = v;
        planes[i].unused10 = v;
    }
}

// orig 0x100154C0
void PlaneSet::SetUnused14(int v)
{
    for (int i = 0; i < count; i++) {
        planes2[i].unused14 = v;
        planes[i].unused14 = v;
    }
}

// The 0x24 bytes of .bss that follow in the original (0x1002C634) are a dropped engine member's (vddropped1.cpp).
