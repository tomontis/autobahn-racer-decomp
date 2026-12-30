// Matching decompilation: the 3DGE's material (3D engine code, /O2 /G6 without /GX: the constructor has no EH frame
// around its String member; without /Oa: Copy reloads nothing otherwise; orig 0x45BE90-0x45C01F). Visual C++ 6.0 SP4,
// compared with ar.bin by tools/matching/cmpfn.py.
#include "string3dge.h"
#include "color3.h"
#include "material.h"

struct Texture;

// orig 0x45BE90: gouraud, opaque, grey-blue. The colours are set through Color3's inline members (with plain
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

// orig 0x45BEF0
Material::~Material()
{
}

// orig 0x45BF00: flags bit 0 (blending: drawn in the transparent pass) from the alpha mode and the blend factors.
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

// orig 0x45BF70
void Material::SetShade(int s)
{
    shade = s;
}

// orig 0x45BF80
void Material::SetAlphaMode(int mode)
{
    alpha_mode = mode;
    UpdateBlend();
}

// orig 0x45BF90
void Material::SetBlend(int src, int dst)
{
    src_blend = src;
    dst_blend = dst;
    UpdateBlend();
}

// orig 0x45BFB0: member by member; the name is copied without freeing the old text
void Material::Copy(const Material &m)
{
    shade = m.shade;
    alpha_mode = m.alpha_mode;
    src_blend = m.src_blend;
    dst_blend = m.dst_blend;
    name.Copy(m.name);
    texture = m.texture;
    texture2 = m.texture2;
    tex2_mode = m.tex2_mode;
    diffuse.r = m.diffuse.r;
    diffuse.g = m.diffuse.g;
    diffuse.b = m.diffuse.b;
    alpha = m.alpha;
    emissive.r = m.emissive.r;
    emissive.g = m.emissive.g;
    emissive.b = m.emissive.b;
    flags = m.flags;
}
