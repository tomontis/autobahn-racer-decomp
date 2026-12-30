// ListNode: an element of ALIBI's doubly linked lists; its vtable (0x476868) holds only the destructor. codecs.cpp and alibiimage.cpp
// have their own: a function in each changes with the declarations before it.
#ifndef LISTNODE_H
#define LISTNODE_H
struct ListNode {
    ListNode *next;         // +0x04
    ListNode *prev;         // +0x08
    ListNode() { next = prev = 0; }
    virtual ~ListNode() {}
};
#endif
