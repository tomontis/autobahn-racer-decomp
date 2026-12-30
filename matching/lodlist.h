// LodList: an object node's meshes by distance.
#ifndef LODLIST_H
#define LODLIST_H
struct LodEntry;
struct LodList {
    LodEntry *head;
    LodList();                                              // orig 0x45B180 (folded with the string's)
    ~LodList() {}
    void *Select(float d);                                  // orig 0x4604B0 the mesh for a distance
};
#endif
