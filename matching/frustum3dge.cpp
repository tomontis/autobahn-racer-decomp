// Matching decompilation: the 3DGE's view volume (3D engine, /O2 /G6; orig 0x460A30-0x460B1A: the constructor,
// destructor and the setters of the planes' two unused fields). Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py.

#include "vec3.h"
#include "frustum.h"

// orig 0x460A30
Frustum::Frustum(int nplanes)
{
    planes = new FrustumPlane[nplanes];
    unused_planes = new FrustumPlane[nplanes];
    n = nplanes;
    SetUnused10(1);
    SetUnused14(0);
}

// orig 0x460AA0: the second array is never freed (original leak)
Frustum::~Frustum()
{
    delete[] planes;
}

// orig 0x460AC0
void Frustum::SetUnused10(int v)
{
    for (int i = 0; i < n; i++) {
        unused_planes[i].unused10 = v;
        planes[i].unused10 = v;
    }
}

// orig 0x460AF0
void Frustum::SetUnused14(int v)
{
    for (int i = 0; i < n; i++) {
        unused_planes[i].unused14 = v;
        planes[i].unused14 = v;
    }
}
