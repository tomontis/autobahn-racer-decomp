// PickResult: the node and face a ray hits first.
#ifndef PICKRESULT_H
#define PICKRESULT_H
struct Node;
struct MeshFace;
struct Ray;
struct PickResult {
    Node *node;
    MeshFace *face;
    PickResult();                                           // orig 0x460FD0
    int Pick(Node *scene, Ray *ray);                        // orig 0x460FE0
};
#endif
