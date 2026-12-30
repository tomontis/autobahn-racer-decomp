// Matching decompilation: the 3DGE's lights (3D engine, /O2 /G6; orig 0x460310-0x4604AA: the light, its directional and
// point subclasses and the light's setters). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
//
// The light's vtable and scalar deleting destructor in the game are game main's copies (orig 0x475C0C,
// 0x420B50); the two subclasses share one scalar deleting destructor (orig 0x460420, folded).
#include "string3dge.h"
#include "vec3.h"
#include "color3.h"
#include "matrix.h"
#include "extent.h"
#include "node.h"
#include "light.h"

struct Device;

// orig 0x460310: a white point light of intensity 1 and range 100 (the intensity is set first, so its falloff
// divides by whatever the range held; the range then sets it again)
Light::Light()
{
    type = 3;
    kind = 1;
    SetIntensity(1.0f);
    SetUnused138(10.0f);
    SetRange(100.0f);
    color.r = 1.0f;
    color.g = 1.0f;
    color.b = 1.0f;
}

// orig 0x460380: the base constructor called again in the body builds and destroys a temporary light (kept: the
// original does it); not culled by its sphere (the flag cleared through the bounds' inline member keeps the
// kind's store first)
DirLight::DirLight()
{
    Light();
    kind = 0;
    ext.ClearFlag(2);
}

// orig 0x4603D0: the same temporary
PointLight::PointLight()
{
    Light();
    kind = 1;
}

// orig 0x460450
void Light::SetUnused138(float v)
{
    unused138 = v;
}

// orig 0x460460: the range is the node's bounding radius too
void Light::SetRange(float r)
{
    range = r;
    ext.radius = r;
    falloff = intensity / r;
}

// orig 0x460490
void Light::SetIntensity(float i)
{
    intensity = i;
    falloff = i / range;
}
