// Matching decompilation: d3d.vd's material file, the object at orig 0x10015FF0-0x100160CF: the 3DGE's Material
// constructor, destructor and UpdateBlend. The game's own source (matching/material.cpp, orig 0x45BE90-0x45BF6F)
// compiles to the driver's copies. Visual C++ 6.0 SP4 /O2 /G6, compared with d3d.vd by tools/matching/cmpfn.py.
#include "string3dge.h"
#include "color3.h"
#include "material.h"

struct Texture;

// orig 0x10015FF0: gouraud, opaque, grey-blue. The colours are set through Color3's inline members (with plain
// member stores VC6 hoists the register-held constants).
Material::Material()
{
    flags = 0;
    diffuse.Set(0.5f, 0.5f, 0.6f);
    emissive.Zero();
    tex2_mode = 1;
    src_blend = 1;
    alpha = 1.0f;
    texture = 0;
    texture2 = 0;
    shade = 2;
    alpha_mode = 0;
    dst_blend = 0;
    UpdateBlend();
}

// orig 0x10016050
Material::~Material()
{
}

// orig 0x10016060: flags bit 0 (blending: drawn in the transparent pass) from the alpha mode and the blend factors.
// Written plainly, with the members read in every test: VC6 threads the jumps itself.
void Material::UpdateBlend()
{
    int blend = 0;
    if (alpha_mode > 0) blend = 1;
    if (src_blend != 1) blend = 1;
    if (dst_blend != 0) blend = 1;
    if (blend) {
        if (dst_blend == 0 && (src_blend == 4 || src_blend == 5)) blend = 0;
        if (dst_blend == 2 && (src_blend == 3 || src_blend == 7)) blend = 0;
        if (dst_blend == 6 && (src_blend == 3 || src_blend == 7)) blend = 0;
    }
    if (blend) flags |= 1;
    else flags &= ~1;
}

