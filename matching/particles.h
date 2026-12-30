// The particle systems, sprites nodes with a speed and an age per sprite. Needs Vec2, Vec3 and Sprites (sprites.h).
#ifndef PARTICLES_H
#define PARTICLES_H
struct Texture;
struct Material;
struct Device;
// The particle effects' base (0x15C bytes)
struct ParticleSystem : Sprites {
    float scale;            // +0x13C Init's argument: scales speeds and sizes
    Vec3 last_pos;          // +0x140 the damage smoke's node position at its last Update
    Texture *texture;       // +0x14C
    Material *materials;    // +0x150 one per sprite
    Vec3 *vel;              // +0x154 one per sprite
    int *age;               // +0x158 frames since the sprite's (re)spawn
    ParticleSystem(int n);
    virtual ~ParticleSystem() {}
    virtual void Init(float s) = 0;
    virtual void Update() = 0;
};
// The smoke of the player's car once it is badly damaged (0x170 bytes)
struct DamageSmoke : ParticleSystem {
    int *life;              // +0x15C lifetime in frames; it respawns when its age gets there
    int *angle;             // +0x160 the sprite's rotation, in table steps
    int *spin;              // +0x164 its change per frame
    Vec2 *table;            // +0x168 256 (cos, sin) pairs
    int emit;               // +0x16C 0: respawned puffs are parked out of sight
    DamageSmoke(const char *tex, int n, Device *dev);         // orig 0x427360
    virtual ~DamageSmoke();
    int Setup(Device *dev, int additive);
    virtual void Init(float s);                             // orig 0x427820
    virtual void Update();                                  // orig 0x4279D0
};
#endif
