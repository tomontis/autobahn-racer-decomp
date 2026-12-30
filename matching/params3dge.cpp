// Matching decompilation: a block of motion constants (orig 0x465250, the last game function before the CRT; its one
// user is a local in GameMain that nothing reads). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.

#include "vec3.h"
#include "params.h"

// orig 0x465250
Params::Params()
{
    pos.x = pos.y = pos.z = 0;
    vel.x = vel.y = vel.z = 0;
    pos_gain.x = 0.04f;
    pos_gain.y = 0.04f;
    pos_gain.z = 0.06f;
    vel_gain.x = 0.0006f;
    vel_gain.y = 0.0006f;
    vel_gain.z = 0.0008f;
    damp = 0.982f;
    damp2 = 0.97f;
}
