// ObjectNode: a scene node with a mesh (0x13C bytes). Needs Node (node.h) before it.
#ifndef OBJECTNODE_H
#define OBJECTNODE_H
struct Mesh;
struct LodList;
struct ObjectNode : Node {
    Mesh *mesh;             // +0x134
    LodList *lods;          // +0x138
    ObjectNode();                                           // orig 0x45CA50
    ObjectNode(int nverts, int nfaces);                     // orig 0x45CAD0
    virtual ~ObjectNode();
    void Instance(const ObjectNode *src);                   // orig 0x45CB90: shares src's mesh
    virtual int Prepare();
    virtual int Render(Device *dev, Node *camera);          // orig 0x45CC20
};
#endif
