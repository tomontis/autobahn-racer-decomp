// Quat: a rotation as a quaternion (x, y, z, w), as the 3DS loader uses it. Needs Vec3 and Matrix before it.
// alibiquat.cpp has its own, with the operators' bodies.
#ifndef QUAT_H
#define QUAT_H
struct Quat {
    float x, y, z, w;
    Quat() {}
    Quat(double ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }    // ax double: RotKey::Controls
    void operator=(const Quat &q) { x = q.x; y = q.y; z = q.z; w = q.w; }
    Quat operator*(const Quat &b) const;
    void FromAxisAngle(const Vec3 &axis, float angle);      // orig 0x472F50
    Matrix ToMatrix() const;                                // orig 0x472F80
    Quat &Set(float ax, float ay, float az, float aw);      // orig 0x464EB0 (see there)
    void Set(const Quat &q);                                // orig 0x464ED0
    void Squad(const Quat &q0, const Quat &c0, const Quat &c1, const Quat &q1, float t);    // orig 0x472EE0
    void Exp();                                             // orig 0x472B40
    void Log();                                             // orig 0x472BA0
    float Cos(const Quat &q) const;                         // orig 0x472C50: of the angle between them
    void LnDif(const Quat &q);                              // orig 0x472CA0: the log of the rotation from this to q
};
#endif
