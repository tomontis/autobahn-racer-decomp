// Node: the 3D engine's scene node (0x134 bytes), the base of its objects, cameras, lights and scenes.
// Needs String, Extent, Vec3 and Matrix (string3dge.h, extent.h, vec3.h, matrix.h) before it.
// Files with their own: nodes3dge.cpp, which defines it (matrices of another class: see there), camera3dge.cpp (vectors of
// another class), particles.cpp (its own Vec3), pick.cpp (one plain type for nodes, cameras and scenes).
#ifndef NODE_H
#define NODE_H
struct Device;
struct Node {
    int type;               // +0x04 4: a mesh object, 5: sprites
    unsigned int flags;     // +0x08 bit 0 hidden, bit 1 skip children
    Node *scene;            // +0x0C the root (a scene points to itself)
    Node *next;             // +0x10 next sibling
    Node *prev;             // +0x14
    Node *parent;           // +0x18
    Node *child;            // +0x1C first child
    Node *target;           // +0x20 look-at target
    String name;            // +0x24
    Node *render_next;      // +0x28 the scene's per-frame lists
    int light_mask;         // +0x2C lit only by lights whose mask overlaps it
    int render_mode;        // +0x30 2 solid, 1 wireframe, 0 skipped
    int debug_draw;         // +0x34
    Extent ext;             // +0x38 flags (bit 1: cull by bounding sphere), bounding box, radius
    Vec3 pos;               // +0x58 local position
    Vec3 pivot;             // +0x64
    Matrix rot;             // +0x70 local rotation (the position is pos, not row 3)
    Matrix world;           // +0xB0
    Matrix view;            // +0xF0 driver-side
    unsigned int unused130; // +0x130
    Node();                                                 // orig 0x45B330
    virtual ~Node();                                        // orig 0x45B460
    virtual int Prepare();                                  // orig 0x45B960
    virtual int Render(Device *dev, Node *camera);          // orig 0x45B970
    void LookAt(const Vec3 &target, const Vec3 &down);      // orig 0x45B5B0
    void LookAtNode(Node *t);                               // orig 0x45B7C0
    int AttachTo(Node *p);                                  // orig 0x45B480
    int Detach();                                           // orig 0x45B4F0
    void SetSceneTree(Node *first, Node *s);
    void SetTarget(Node *t);                                // orig 0x45B5A0
    void DrawAxes(Device *dev, float len);                  // orig 0x45B980
    void DrawPivotAxes(Device *dev, float len);             // orig 0x45BBA0
    int Visible() const { return !(flags & 1); }
    int ChildrenVisible() const { return !(flags & 2); }
};
#endif
