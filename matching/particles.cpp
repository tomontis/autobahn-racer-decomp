// Matching decompilation: the particle effects (/Ox /Oa /GX; orig 0x424E50-0x427CDF: a base class on the 3DGE's sprite
// node and six emitters, of which the game uses only the damaged car's smoke). Visual C++ 6.0 SP4, compared with ar.bin
// by tools/matching/cmpfn.py. One object in the original: the functions in address order; compiled /Ox, the file's code
// section is the original's 0x424E50 block (tools/matching/objcheck.py).
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "image.h"
#include "string3dge.h"
#include "vec2.h"
#include "texture.h"

// The operators are inline but never expanded (they return a class with a destructor under /GX): VC6 calls their
// out-of-line copies, and treats a call as possibly throwing until it has compiled that copy, so only the file's
// first calls of each get EH state stores (Sparks::Init's subtraction, Sparks::Update's sum).
struct Vec3 {
    float x, y, z;
    Vec3() {}
    ~Vec3() {}
    Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    void operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    void Zero() { x = y = z = 0; }
    Vec3 operator+(const Vec3 &b) const { return Vec3(x + b.x, y + b.y, z + b.z); }   // orig 0x401C60
    Vec3 operator-(const Vec3 &b) const { return Vec3(x - b.x, y - b.y, z - b.z); }   // orig 0x401C90
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }               // orig 0x401CC0
    void Set(const Vec3 &v) throw();                        // orig 0x409390, out of line
    // orig 0x409390 too: Set as Explosion::Update calls it, possibly throwing (the original stores an EH state before
    // that call, DamageSmoke::Update before its own not). Why the original's call differs isn't known
    void SetMayThrow(const Vec3 &v);
    void operator+=(const Vec3 &v) throw();                 // orig 0x409500
};
inline Vec3 operator*(float s, const Vec3 &v)
{
    return v * s;
}
struct Device;
struct Material {
    char pad00[0x14];
    Texture *texture;       // +0x14
    char pad18[0x2C - 0x18];
    float alpha;            // +0x2C
    Vec3 emissive;          // +0x30
    int flags;              // +0x3C bit 1: two-sided
    Material();                                             // orig 0x45BE90
    ~Material();                                            // orig 0x45BEF0
    void SetShade(int shade);                               // orig 0x45BF70
    void SetAlphaMode(int mode);                            // orig 0x45BF80
    void SetBlend(int src, int dst);                        // orig 0x45BF90
};
struct Node {
    char pad04[0x58 - 4];
    Vec3 pos;               // +0x58
    char pad64[0x134 - 0x64];
    virtual ~Node();
    virtual int Prepare();                                  // orig 0x45B960
    virtual int Render(Device *dev, Node *camera);          // orig 0x45B970
};
#include "sprites.h"
#include "particles.h"
// Out of line in game main's file (orig 0x420B80)
inline void SpriteElem::SetRotation(float angle)
{
    float s = (float)sin(angle);
    float c = (float)cos(angle);
    axis[0] = Vec2(-c, -s);
    axis[1] = Vec2(-s, c);
}

// The names of this class and the next four (Sparks, Flame, Explosion, Dust, FireSmoke) are guesses from what their code
// does: the game never creates them, and nothing in the program names them.
// Yellow sparks turning red, a 20-frame life
struct Sparks : ParticleSystem {
    Sparks(const char *tex, int n, Device *dev);            // orig 0x424E70
    virtual ~Sparks();
    virtual void Init(float s);                             // orig 0x425130
    virtual void Update();                                  // orig 0x4252A0
};
// Rotating orange flames, a 20-frame life (0x168 bytes)
struct Flame : ParticleSystem {
    int *angle;             // +0x15C
    int *spin;              // +0x160
    Vec2 *table;            // +0x164
    Flame(const char *tex, int n, Device *dev);             // orig 0x425430
    virtual ~Flame();
    virtual void Init(float s);                             // orig 0x425850
    virtual void Update();                                  // orig 0x425A00
};
// A fireball with a life per particle and damped velocities (0x170 bytes)
struct Explosion : ParticleSystem {
    int *life;              // +0x15C
    int *angle;             // +0x160
    int *spin;              // +0x164
    Vec2 *table;            // +0x168
    int unused16c;          // +0x16C
    Explosion(const char *tex, int n, Device *dev);         // orig 0x425C30: one counter for both loops (as Flame)
    virtual ~Explosion();
    virtual void Init(float s);                             // orig 0x426070
    virtual void Update();                                  // orig 0x426290
};
// Grey puffs sharing one material (`materials` points at a single one; 0x170 bytes)
struct Dust : ParticleSystem {
    int *life;              // +0x15C
    int *angle;             // +0x160
    int *spin;              // +0x164
    Vec2 *table;            // +0x168
    int unused16c;          // +0x16C
    Dust(const char *tex, int n, Device *dev);              // orig 0x426480
    virtual ~Dust();
    virtual void Init(float s);                             // orig 0x426850
    virtual void Update();                                  // orig 0x4269E0
};
// Hot smoke fading to dark (0x170 bytes)
struct FireSmoke : ParticleSystem {
    int *life;              // +0x15C
    int *angle;             // +0x160
    int *spin;              // +0x164
    Vec2 *table;            // +0x168
    int unused16c;          // +0x16C
    FireSmoke(const char *tex, int n, Device *dev);         // orig 0x426AF0: one counter for both loops (as Flame)
    virtual ~FireSmoke();
    virtual void Init(float s);                             // orig 0x426F30
    virtual void Update();                                  // orig 0x4270D0
};

// orig 0x424E50
ParticleSystem::ParticleSystem(int n) : Sprites(n)
{
}

// orig 0x424E70
Sparks::Sparks(const char *tex, int n, Device *dev) : ParticleSystem(n)
{
    materials = new Material[n];
    texture = new Texture(tex, 0x11, 3);
    texture->Upload(dev);
    vel = new Vec3[n];
    age = new int[n];
    for (int i = 0; i < n; i++) {
        materials[i].texture = texture;
        materials[i].SetBlend(4, 5);
        materials[i].SetShade(1);
        materials[i].SetAlphaMode(1);
        materials[i].flags |= 2;
        materials[i].emissive = Vec3(1.0f, 1.0f, 0.2f);
        elems[i].material = &materials[i];
        elems[i].size = 1.0f;
        elems[i].SetRotation(1.0f);
    }
    Init(1.0f);
}

// orig 0x425070
Sparks::~Sparks()
{
    if (texture) delete texture;
    delete[] materials;
    delete[] vel;
    delete age;
}

// orig 0x425130: all sparks at the node's origin with a random velocity and age. The velocities aren't centred (x and y
// 0 to 1.02 less 0.002, z 0 to 20.4), so all sparks fly towards +z, and a little towards +x and +y. The random
// components are named locals (VC6 evaluates constructor arguments right to left; the original draws x first), and the
// block ends the vectors' lives before the age's rand() (the EH state goes to -1 there).
void Sparks::Init(float s)
{
    scale = s;
    for (int i = 0; i < count; i++) {
        elems[i].pos.x = elems[i].pos.y = elems[i].pos.z = 0;
        {
            Vec3 c(0.002f, 0.002f, 0.0f);
            float x = (rand() & 0xFF) * 0.004f;
            float y = (rand() & 0xFF) * 0.004f;
            float z = (rand() & 0xFF) * 0.08f;
            Vec3 v(x, y, z);
            vel[i] = s * (v - c);
        }
        age[i] = rand() % 20;
        elems[i].size = s;
    }
}

// orig 0x4252A0: every 20 frames a spark restarts at the origin; its alpha goes to 0 (in d3d.vd that only darkens it,
// see DamageSmoke::Update) while its colour goes from yellow to red. The colours are temporaries: VC6 evaluates the
// right operand of the member operator+ first (the EH states: red, f * red, yellow, a * yellow). The restart position
// is zeroed through Vec3::Zero (with a plain chain VC6 moves the restart colour's 1.0 load).
void Sparks::Update()
{
    for (int i = 0; i < count; i++) {
        if (++age[i] >= 20) {
            elems[i].pos.Zero();
            age[i] = 0;
            materials[i].emissive = Vec3(1.0f, 1.0f, 0.2f);
        }
        elems[i].pos = elems[i].pos + vel[i];
        float f = age[i] / 20.0f;
        float a = 1.0f - f;
        materials[i].alpha = a;
        materials[i].emissive = a * Vec3(1.0f, 1.0f, 0.2f) + f * Vec3(1.0f, 0.0f, 0.0f);
    }
}

// orig 0x425430: the first half of the sprites blends (4, 1), the rest (4, 5). One counter for both loops (the sprites
// and the 256-entry table): a second one moves the spills to the other dead parameter slots (Dust and DamageSmoke have
// their own j, Flame, Explosion and FireSmoke share i)
Flame::Flame(const char *tex, int n, Device *dev) : ParticleSystem(n)
{
    materials = new Material[n];
    texture = new Texture(tex, 0x11, 3);
    texture->Upload(dev);
    vel = new Vec3[n];
    age = new int[n];
    angle = new int[n];
    spin = new int[n];
    int i;
    for (i = 0; i < n; i++) {
        materials[i].texture = texture;
        materials[i].SetShade(1);
        materials[i].SetAlphaMode(1);
        materials[i].flags |= 2;
        if (i >= n / 2) materials[i].SetBlend(4, 5);
        else materials[i].SetBlend(4, 1);
        elems[i].material = &materials[i];
        elems[i].SetRotation(1.0f);
        angle[i] = rand() & 0xFF;
        spin[i] = (rand() & 0xF) - 8;
    }
    Init(1.0f);
    table = new Vec2[256];
    for (i = 0; i < 256; i++) {
        float a = i * 0.024543673f;
        table[i] = Vec2((float)cos(a), (float)sin(a));
    }
}

// orig 0x425740
Flame::~Flame()
{
    if (texture) delete texture;
    delete[] materials;
    delete[] vel;
    delete age;
    delete[] table;
    delete angle;
    delete spin;
}

// orig 0x425850: the flames' colour and alpha, the origin, a random velocity, age and the start size
void Flame::Init(float s)
{
    scale = s;
    for (int i = 0; i < count; i++) {
        materials[i].emissive = Vec3(0.8f, 0.6f, 0.05f);
        materials[i].alpha = 1.0f;
        elems[i].pos.Zero();
        {
            Vec3 c(1.27f, 1.27f, 1.27f);
            float x = (rand() & 0xFF) * 0.01f;
            float y = (rand() & 0xFF) * 0.01f;
            float z = (rand() & 0xFF) * 0.01f;
            Vec3 v(x, y, z);
            vel[i] = s * 2.0f * (v - c);
        }
        age[i] = rand() % 20;
        elems[i].size = s * 20.0f;
    }
}

// orig 0x425A00 (the class is unused): every 20 frames a flame restarts at the origin (original bug, kept: with alpha
// 0, and it only ever gets multiplied, so from then on the first half of the flames, which are added to the picture, is
// invisible, and in d3d.vd the other half black); it drifts, grows, turns, darkens towards (20, 14, 10) / 255 and
// fades. Original bug kept: the colour is blended from material 0's, not the sprite's own. The arrays indexed (walk
// pointers for the sprite and the material set up before the loop's test, and save two registers there), angle[i] read
// where used (a local for it moves the zero and the walked array) and the position zeroed through Zero().
void Flame::Update()
{
    for (int i = 0; i < count; i++) {
        if (++age[i] >= 20) {
            elems[i].pos.Zero();
            materials[i].emissive = Vec3(0.8f, 0.6f, 0.05f);
            elems[i].size = scale * 10.0f;
            age[i] = 0;
            materials[i].alpha = 0.0f;
        }
        elems[i].pos = elems[i].pos + vel[i];
        elems[i].size = scale * 0.1f + elems[i].size;
        elems[i].axis[0] = table[angle[i] & 0xFF];
        elems[i].axis[1] = table[(angle[i] + 64) & 0xFF];
        angle[i] = spin[i] + angle[i];
        materials[i].emissive = 0.9f * materials[0].emissive + 0.1f * Vec3(0.078431375f, 0.054901961f, 0.039215688f);
        // this way round VC6 emits 0.86f's constant before 0.96f's, as the original's .rdata has them
        if (materials[i].alpha >= 0.9f) materials[i].alpha *= 0.96f;
        else materials[i].alpha *= 0.86f;
    }
}

// orig 0x425C30
Explosion::Explosion(const char *tex, int n, Device *dev) : ParticleSystem(n)
{
    materials = new Material[n];
    texture = new Texture(tex, 0x11, 3);
    texture->Upload(dev);
    vel = new Vec3[n];
    age = new int[n];
    life = new int[n];
    angle = new int[n];
    spin = new int[n];
    int i;
    for (i = 0; i < n; i++) {
        materials[i].texture = texture;
        materials[i].SetShade(1);
        materials[i].SetAlphaMode(1);
        materials[i].flags |= 2;
        if (i >= n / 2) materials[i].SetBlend(4, 5);
        else materials[i].SetBlend(4, 1);
        elems[i].material = &materials[i];
        elems[i].SetRotation(1.0f);
        angle[i] = rand() & 0xFF;
        spin[i] = (rand() & 3) - 2;
        life[i] = rand() % 120 + 60;
    }
    Init(1.0f);
    table = new Vec2[256];
    for (i = 0; i < 256; i++) {
        float a = i * 0.024543673f;
        table[i] = Vec2((float)cos(a), (float)sin(a));
    }
}

// orig 0x425F60
Explosion::~Explosion()
{
    if (texture) delete texture;
    delete[] materials;
    delete[] vel;
    delete age;
    delete life;
    delete[] table;
    delete angle;
    delete spin;
}

// orig 0x426070: a random brightness of the fireball's colour, then as the flames
void Explosion::Init(float s)
{
    scale = s;
    for (int i = 0; i < count; i++) {
        float k = (rand() & 7) * (0.4f / 7.0f) + 0.3f;
        materials[i].emissive = k * Vec3(1.0f, 0.4f, 0.05f);
        materials[i].alpha = 1.0f;
        elems[i].pos.Zero();
        {
            Vec3 c(1.27f, 1.27f, 1.27f);
            float x = (rand() & 0xFF) * 0.01f;
            float y = (rand() & 0xFF) * 0.01f;
            float z = (rand() & 0xFF) * 0.01f;
            Vec3 v(x, y, z);
            vel[i] = s * 1.3f * (v - c);
        }
        age[i] = rand() % (life[i] >> 2);
        elems[i].size = s * 20.0f;
    }
}

// orig 0x426290: the fireball's particles drift and grow; each one's alpha goes to 0 with its age (in d3d.vd the first
// half, which is added to the picture, fades out, the others only darken, see DamageSmoke::Update) and stays 0 at the
// end of its life (until the next Init); the velocity is damped. Original bug kept: the colour decays from material
// 0's. angle[i] read where used (with a local, five addressing modes had base and index swapped: VC6 numbers the walked
// pointer by its first use), and the age and life as named floats for the fade (fild/fdivp; a cast in the division is
// fidiv).
void Explosion::Update()
{
    for (int i = 0; i < count; i++) {
        elems[i].pos.SetMayThrow(elems[i].pos + vel[i]);
        elems[i].size = scale * 0.1f + elems[i].size;
        elems[i].axis[0] = table[angle[i] & 0xFF];
        elems[i].axis[1] = table[(angle[i] + 64) & 0xFF];
        angle[i] = spin[i] + angle[i];
        if (materials[i].alpha >= 0.5f) materials[i].emissive = 0.99f * materials[0].emissive;
        else materials[i].emissive = 0.98f * materials[0].emissive;
        float g = (float)age[i];
        float fl = (float)life[i];
        materials[i].alpha = 1.0f - g / fl;
        if (++age[i] >= life[i]) {
            age[i] = life[i];
            elems[i].pos.x = elems[i].pos.y = elems[i].pos.z = 0;
            materials[i].alpha = 0.0f;
            elems[i].size = 0.0f;
        }
        vel[i] = vel[i] * 0.95f;
    }
}

// orig 0x426480: one material for all puffs
Dust::Dust(const char *tex, int n, Device *dev) : ParticleSystem(n)
{
    materials = new Material;
    texture = new Texture(tex, 0x11, 3);
    texture->Upload(dev);
    materials->texture = texture;
    materials->SetBlend(4, 5);
    materials->SetShade(1);
    materials->SetAlphaMode(1);
    materials->flags |= 2;
    vel = new Vec3[n];
    age = new int[n];
    life = new int[n];
    angle = new int[n];
    spin = new int[n];
    for (int i = 0; i < n; i++) {
        elems[i].material = materials;
        elems[i].SetRotation(1.0f);
        angle[i] = rand() & 0xFF;
        spin[i] = (rand() & 0x1F) - 16;
        life[i] = rand() % 30 + 5;
    }
    Init(1.0f);
    table = new Vec2[256];
    for (int j = 0; j < 256; j++) {
        float a = j * 0.024543673f;
        table[j] = Vec2((float)cos(a), (float)sin(a));
    }
}

// orig 0x426750: the single material goes first
Dust::~Dust()
{
    delete materials;
    if (texture) delete texture;
    delete[] vel;
    delete age;
    delete life;
    delete[] table;
    delete angle;
    delete spin;
}

// orig 0x426850: the shared material once, then per puff the origin, a random velocity, an age within its life
// and the start size
void Dust::Init(float s)
{
    scale = s;
    materials->emissive = Vec3(0.5f, 0.5f, 0.5f);
    materials->alpha = 0.5f;
    for (int i = 0; i < count; i++) {
        elems[i].pos.x = elems[i].pos.y = elems[i].pos.z = 0;
        {
            Vec3 c(0.254f, 0.0f, 0.0f);
            float x = (rand() & 0xFF) * 0.002f;
            float y = (rand() & 0xFF) / 1000.0f;
            float z = (rand() & 0xFF) * 0.01f;
            Vec3 v(x, y, z);
            vel[i] = s * (v - c);
        }
        age[i] = rand() % life[i];
        elems[i].size = s * 0.4f;
    }
}

// orig 0x4269E0: puffs restart at the origin at the end of their life, drift, grow and turn
void Dust::Update()
{
    for (int i = 0; i < count; i++) {
        if (age[i]++ >= life[i]) {
            elems[i].pos.Zero();
            age[i] = 0;
            elems[i].size = scale * 0.4f;
        }
        elems[i].pos += vel[i];
        int a = angle[i];
        elems[i].size += 0.4f;
        elems[i].axis[0] = table[a & 0xFF];
        elems[i].axis[1] = table[(a + 64) & 0xFF];
        angle[i] = spin[i] + a;
    }
}

// The fire smoke's rate factor (orig 0x476148, 1.0; read from memory, so not a literal)
extern const float g_fire_smoke_rate = 1.0f;

// orig 0x426AF0
FireSmoke::FireSmoke(const char *tex, int n, Device *dev) : ParticleSystem(n)
{
    materials = new Material[n];
    texture = new Texture(tex, 0x11, 3);
    texture->Upload(dev);
    vel = new Vec3[n];
    age = new int[n];
    life = new int[n];
    angle = new int[n];
    spin = new int[n];
    int i;
    for (i = 0; i < n; i++) {
        materials[i].texture = texture;
        materials[i].flags |= 2;
        materials[i].SetShade(1);
        materials[i].SetAlphaMode(1);
        if (i >= n / 2) materials[i].SetBlend(4, 5);
        else materials[i].SetBlend(4, 1);
        angle[i] = rand() & 0xFF;
        spin[i] = (rand() & 7) - 4;
        life[i] = rand() % 20 + 20;
        elems[i].material = &materials[i];
        elems[i].SetRotation(0.0f);
    }
    Init(1.0f);
    table = new Vec2[256];
    for (i = 0; i < 256; i++) {
        float a = i * 0.024543673f;
        table[i] = Vec2((float)cos(a), (float)sin(a));
    }
}

// orig 0x426E20
FireSmoke::~FireSmoke()
{
    if (texture) delete texture;
    delete[] materials;
    delete[] vel;
    delete age;
    delete life;
    delete[] table;
    delete angle;
    delete spin;
}

// orig 0x426F30: as the damage smoke's, with a hot colour
void FireSmoke::Init(float s)
{
    scale = s;
    for (int i = 0; i < count; i++) {
        materials[i].emissive = Vec3(1.0f, 0.5f, 0.0f);
        {
            Vec3 c(0.381f, 0.0f, 0.381f);
            float x = (rand() & 0xFF) * 0.009f;
            float y = (rand() & 0xFF) * 0.016f;
            float z = (rand() & 0xFF) * 0.009f;
            Vec3 v(x, y, z);
            vel[i] = s * (v - c);
        }
        age[i] = rand() % life[i];
        elems[i].size = s * 10.0f;
        elems[i].pos.Zero();
    }
}

// orig 0x4270D0: puffs restart hot at the end of their life, turn, drift four times their velocity, grow, cool towards
// (0.08, 0.05, 0.02) and keep the material's alpha at 0.5 until half their life is over, then take it to 0 (in d3d.vd
// that makes the first half of the puffs, which are added to the picture, fade out; the others only darken, see
// DamageSmoke::Update). life[i] read where used (a local for it took a register and moved the others), the position
// zeroed through Zero() (the restart stores' order) and the fade's operands as named floats (fild/fdivp).
void FireSmoke::Update()
{
    for (int i = 0; i < count; i++) {
        if (++age[i] >= life[i]) {
            materials[i].emissive = Vec3(1.0f, 0.5f, 0.0f);
            elems[i].pos.Zero();
            age[i] = 0;
            elems[i].size = scale * 140.0f;
        }
        angle[i] += (int)(spin[i] * g_fire_smoke_rate * 0.8f);
        elems[i].pos = elems[i].pos + vel[i] * 4.0f * g_fire_smoke_rate;
        elems[i].size = g_fire_smoke_rate * scale * 0.8f + elems[i].size;
        elems[i].axis[0] = table[angle[i] & 0xFF];
        elems[i].axis[1] = table[(angle[i] + 64) & 0xFF];
        materials[i].emissive = 0.9f * materials[i].emissive + 0.1f * Vec3(0.08f, 0.05f, 0.02f) * g_fire_smoke_rate;
        float g = (float)age[i];
        float l = (float)life[i];
        float q = g / l;
        if (q < 0.5f) q = 0.5f;
        materials[i].alpha = 1.0f - q;
    }
}

// orig 0x427360: the device is not used here (Setup uploads the texture)
DamageSmoke::DamageSmoke(const char *tex, int n, Device *dev) : ParticleSystem(n)
{
    materials = new Material[n];
    texture = new Texture(tex, 0x11, 3);
    last_pos = Vec3(0.0f, 0.0f, 0.0f);
    vel = new Vec3[n];
    age = new int[n];
    life = new int[n];
    angle = new int[n];
    spin = new int[n];
    for (int i = 0; i < n; i++) {
        materials[i].texture = texture;
        materials[i].flags |= 2;
        materials[i].SetBlend(4, 5);
        materials[i].SetShade(1);
        materials[i].SetAlphaMode(1);
        angle[i] = rand() & 0xFF;
        spin[i] = (rand() & 3) - 2;
        life[i] = rand() % 70 + 30;
        elems[i].material = &materials[i];
        elems[i].SetRotation(0.0f);
    }
    Init(1.0f);
    SetDepthBias(-0.05f);
    emit = 0;
    table = new Vec2[256];
    for (int j = 0; j < 256; j++) {
        float f = (float)j;
        table[j] = Vec2((float)cos(f * 0.024543673f), (float)sin(f * 0.024543671875));
    }
}

// orig 0x427680
DamageSmoke::~DamageSmoke()
{
    if (texture) delete texture;
    delete[] materials;
    delete[] vel;
    delete age;
    delete life;
    delete[] table;
    delete angle;
    delete spin;
}

// orig 0x427790: with `additive`, the texture's alpha (the top nibble of ARGB4444) is copied into all four nibbles and
// the materials blend additively with vertex alpha (the loop is fixed at 40, the game's sprite count). Then the texture
// is uploaded.
int DamageSmoke::Setup(Device *dev, int additive)
{
    if (additive) {
        unsigned short *px = (unsigned short *)texture->pixels;
        for (int i = 0; i < texture->pixel_count; i++) {
            unsigned int g = px[i] >> 12;
            px[i] = (unsigned short)((((g << 4 | g) << 4 | g) << 4) | g);
        }
        Material *m = materials;
        for (int k = 0; k < 40; k++, m++) {
            m->SetBlend(1, 1);
            m->SetShade(2);
            m->SetAlphaMode(2);
        }
    }
    return texture->Upload(dev);
}

// orig 0x427820: per sprite a grey level, a random drift, a random age within its life, the start size and the node's
// origin (also when nothing emits: these first puffs are not parked out of sight; in the race they are 3,000 units from
// the start, beyond the camera's 2,560). The drift isn't centred (x and z 0 to 0.51 less 0.127, times s), so the smoke
// leans towards +x and +z. The emissive colour is one Vec3 assignment and the position is zeroed through Vec3::Zero:
// both set the pointers' biases (with a plain chain the sprite pointer is biased to +0xC instead of +8).
void DamageSmoke::Init(float s)
{
    scale = s;
    for (int i = 0; i < count; i++) {
        float grey = (rand() & 3) * 0.078431375f;
        materials[i].emissive = Vec3(grey, grey, grey);
        {
            Vec3 c(0.127f, 0.0f, 0.127f);
            float x = (rand() & 0xFF) * 0.002f;
            float y = (rand() & 0xFF) * 0.006f;
            float z = (rand() & 0xFF) * 0.002f;
            Vec3 v(x, y, z);
            vel[i] = s * (v - c);
        }
        age[i] = rand() % life[i];
        elems[i].size = s * 0.4f;
        elems[i].pos.Zero();
    }
}

// orig 0x4279D0: a puff restarts at the node's origin at the end of its life (out of sight while not emitting), drifts,
// stays in world space while the node moves, grows, turns, and keeps the material's alpha at 0.5 until half its life is
// over, then takes it to 0. In d3d.vd that only darkens the puff, with SetBlend(4, 5) it doesn't become more
// transparent (see Device::DrawPolygon in vdbody.cpp). The position zeroed through Vec3::Zero (like the other systems)
// gives the emit test before the zero stores; the restart size goes through a local s. The original stores age[i] = 0
// before the size, VC6 schedules the size first under every statement order of the reset block; a volatile store of the
// size keeps it after. The division's operands as named floats give its fild/fild/fdivp (a cast in the expression gives
// fidiv).
void DamageSmoke::Update()
{
    for (int i = 0; i < count; i++) {
        if (++age[i] >= life[i]) {
            elems[i].pos.Zero();
            if (!emit) elems[i].pos = Vec3(31337.0f, 31337.0f, 31337.0f);
            age[i] = 0;
            float s = scale * 0.6f;
            *(volatile float *)&elems[i].size = s;
        }
        angle[i] += spin[i];
        elems[i].pos.Set(elems[i].pos + vel[i]);
        elems[i].pos = elems[i].pos + (last_pos - pos);
        elems[i].size += scale * 0.9f;
        int a = angle[i];
        elems[i].axis[0] = table[a & 0xFF];
        elems[i].axis[1] = table[(a + 64) & 0xFF];
        float g = (float)age[i];
        float l = (float)life[i];
        float q = g / l;
        if (q < 0.5f) q = 0.5f;
        materials[i].alpha = 1.0f - q;
    }
    last_pos = pos;
}
