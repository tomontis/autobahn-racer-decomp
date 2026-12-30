// Params: a block of motion constants (params3dge.cpp; 0x38 bytes) that nothing reads; what they are for is unknown and
// the names are guesses. Needs Vec3 before it.
#ifndef PARAMS_H
#define PARAMS_H
struct Params {
    Vec3 pos;               // +0x00
    Vec3 pos_gain;          // +0x0C
    Vec3 vel;               // +0x18
    Vec3 vel_gain;          // +0x24
    float damp;             // +0x30
    float damp2;            // +0x34
    Params();
};
#endif
