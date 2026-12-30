// Vec3: the engine's vector, as the matching files share it. The operators and longer members are only declared here. A file
// in which the original has one expanded in place defines it `inline` itself, after this header; in the others it is a call
// to the function at the address given (ar.bin's; d3d.vd's own copies where known).
// Files with their own Vec3, because VC6 gives other code with this one: mesh3dge.cpp, pick.cpp, scene3dge.cpp (no
// destructor), camera3dge.cpp (a setter with double parameters), car.cpp, game.cpp, particles.cpp (some members can't
// throw) and vdbody.cpp (the operators return another class).
#ifndef VEC3_H
#define VEC3_H
struct Matrix;
struct Vec3 {
    float x, y, z;
    Vec3() {}                                               // out-of-line copy orig 0x409470
    ~Vec3() {}                                              // out-of-line copy orig 0x409480
    Vec3(float ax, float ay, float az);                     // orig 0x409490, Set's code: declared only, see intro.cpp
    Vec3(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }      // out-of-line copy orig 0x4094B0
    void operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    void Zero() { x = y = z = 0; }
    Vec3 &Set(float ax, float ay, float az);                // orig 0x409490 (d3d.vd 0x100017E0)
    void Set(const Vec3 &v);                                // orig 0x409390 (d3d.vd 0x100016D0)
    Vec3 &Copy(const Vec3 &v);                              // orig 0x4094B0 (name unknown)
    void Assign(float ax, float ay, float az);              // orig 0x409A40 (name unknown)
    void SetCross(const Vec3 &a, const Vec3 &b);            // orig 0x409600
    Vec3 operator+(const Vec3 &b) const;                    // orig 0x401C60 (d3d.vd 0x1000B8A0)
    Vec3 operator-(const Vec3 &b) const;                    // orig 0x401C90
    Vec3 Sub(const Vec3 &b) const;                          // the difference made with Set (load3ds.cpp)
    Vec3 operator*(float s) const;                          // orig 0x401CC0
    Vec3 operator*(const Matrix &m) const;
    Vec3 operator-() const;                                 // orig 0x4094D0
    void operator+=(const Vec3 &b);                         // orig 0x409500
    void operator-=(const Vec3 &b);
    void operator*=(float s);                               // orig 0x409560
    void operator*=(const Matrix &m);
    float Length() const;
    void Normalize();                                       // orig 0x420890
};
float LenSq(const Vec3 &v);                                 // orig 0x401CF0
#endif
