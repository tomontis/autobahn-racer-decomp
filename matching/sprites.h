// SpriteElem and Sprites: a sprite, and the scene node (type 5, 0x13C bytes) that draws an array of them.
// Needs Node (node.h), Vec2 and Vec3 before it.
#ifndef SPRITES_H
#define SPRITES_H
struct Material;
struct Texture;
struct SpriteElem {
    Material *material;     // +0x00 its own when made from a texture, else shared
    Vec3 pos;               // +0x04 in the node's frame
    float size;             // +0x10 half the side, in world units
    Vec2 axis[2];           // +0x14 the screen-space corner basis
    float depth_bias;       // +0x24 taken off the projected depth
    SpriteElem() {}
    SpriteElem(Texture *tex);                               // orig 0x461710
    ~SpriteElem();
    void SetRotation(float angle);                          // orig 0x420B80
    int Draw(Device *dev, float *proj, float scale);        // orig 0x461780
};
struct Sprites : Node {
    int count;              // +0x134
    SpriteElem *elems;      // +0x138
    Sprites(int n);                                         // orig 0x461B50
    Sprites(int n, SpriteElem *src);                        // orig 0x461C00
    virtual ~Sprites();                                     // orig 0x461D10
    virtual int Render(Device *dev, Node *camera);          // orig 0x461D90
    void SetDepthBias(float b);                             // orig 0x461D60
};
#endif
