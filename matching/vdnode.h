// The driver's Node: an entry of its doubly linked lists. Another class than the 3D engine's Node (node.h), which only
// has the same name here.
#ifndef VDNODE_H
#define VDNODE_H
struct Node {
    Node *next;             // +0x04
    Node *prev;             // +0x08
    Node() { next = prev = 0; }
    virtual ~Node() {}
};
#endif
