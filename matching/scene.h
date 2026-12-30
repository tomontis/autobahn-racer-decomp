// Scene: the root of a scene's nodes (0x170 bytes). Needs Node (node.h), Fog (fog.h) and Color3 before it.
// game.cpp has its own (its colours are Vec3s).
#ifndef SCENE_H
#define SCENE_H
struct Camera;
struct Scene : Node {
    Fog fog;                // +0x134
    Color3 ambient;         // +0x150
    int debug_mask;         // +0x15C which debug overlays may be drawn (ANDed with each node's debug_draw)
    Node *render_list;      // +0x160 rebuilt by Cull, linked through render_next
    Node *light_list;       // +0x164
    Node *list6;            // +0x168 type 6 nodes
    int drawn;              // +0x16C
    Scene();                                                // orig 0x45EA70
    ~Scene();
    int Render(Device *dev, Node *camera);
    int Update();                                           // orig 0x45EB00
    int Draw(Device *dev, Camera *cam);                     // orig 0x45F2B0
    void CullTree(Node *first);                             // orig 0x45EFD0
    int Cull(Camera *cam);                                  // orig 0x45F1B0
};
#endif
