// Ray: a line and where it hits. Needs Vec3 before it.
#ifndef RAY_H
#define RAY_H
struct Node;
struct Viewport;
struct Sphere;
struct MeshFace;
struct Ray {
    Vec3 hit;           // +0x00
    Vec3 org;           // +0x0C
    Vec3 dir;           // +0x18
    Ray() {}
    ~Ray();                                                    // orig 0x409480 (empty)
    void FromScreen(const Viewport *vp, const Node *cam, int sx, int sy);
    int HitSphere(const Sphere *sp);
    int HitFace(const MeshFace *f);
    float HitDist();                                           // orig 0x461450: |hit - org|
};
#endif
