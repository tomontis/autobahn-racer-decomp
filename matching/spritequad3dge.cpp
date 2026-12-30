// Matching decompilation: the 3DGE's sprite quad, its constructor and destructor (3D engine, /O2 /G6; orig
// 0x45BE20-0x45BE8F, between the debug draw's file and the material's). Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py. As functions of the node's file (nodes3dge.cpp) they would come before its inline tail
// (Prepare, Render at 0x45B960), so they are an object of their own, or the start of the material's (the bytes don't
// tell which).
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "color.h"
#include "color3.h"
#include "material.h"
#include "gvertex.h"
#include "spritequad.h"

inline GVertex::GVertex() {}
inline GVertex::~GVertex() {}
// orig 0x45BE20 (the corner vertices' uv pairs through the vector constructor iterator)
SpriteQuad::SpriteQuad(Material *m)
{
    material = m;
    w = 1.0f;
    unused78 = 0;
}

// orig 0x45BE60 (the uv pairs, last vertex first, through the vector destructor iterator)
SpriteQuad::~SpriteQuad()
{
}
