// List: the driver's doubly linked list; its elements are Nodes (vdnode.h).
// vdwindow.cpp has its own: the original's destructor unlinks through Remove there.
#ifndef VDLIST_H
#define VDLIST_H
template <class T> struct List {
    T *head;                    // +0x00
    T *tail;                    // +0x04
    int count;                  // +0x08
    List() { head = tail = 0; count = 0; }
    // Unlinks from the head (what is left; the elements are not deleted). The next head is read through head, not n: in
    // the global lists' destructor stubs VC6 then keeps n and the address of head->next in two registers and splits the
    // count's decrement (the original's 54 bytes); through n it addresses [n+4] and decrements in memory (42). Inlined
    // in a member list's destructor both give the same code
    ~List()
    {
        while (head) {
            T *n = head;
            count--;
            head = (T *)head->next;
            n->next = 0;
            n->prev = 0;
        }
    }
    // at the head (unless it has a neighbour in a list; a list's only element isn't noticed)
    void AddHead(T *n)
    {
        if (n->prev || n->next) return;
        n->prev = 0;
        n->next = head;
        if (head) head->prev = n;
        else tail = n;
        head = n;
        count++;
    }
    // unlinks and deletes every element, the head first n taken from head, then head itself tested (one test, with n
    // copied before the branch; VC6 then enters the loop past the head's reload, as the original does)
    void DeleteAll()
    {
        T *n = head;
        if (!head) return;
        while (n) {
            T *next = (T *)n->next;
            Remove(n);
            delete n;
            n = next;
        }
    }
    void Remove(T *n)
    {
        count--;
        // The two clears in every branch: VC6 merges them into one tail, but they count as uses of 0 (its zero
        // register) and keep the links from being reused across the branches; written once after them, VC6 uses
        // immediates and hoists n->prev
        if (n == head) {
            head = (T *)n->next;
            n->next = 0;
            n->prev = 0;
        } else if (!n->next) {
            tail = (T *)n->prev;
            n->prev->next = 0;
            n->next = 0;
            n->prev = 0;
        } else {
            n->prev->next = n->next;
            n->next->prev = n->prev;
            n->next = 0;
            n->prev = 0;
        }
    }
};
#endif
