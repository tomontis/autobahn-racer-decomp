// Matching decompilation: the 3DGE's scene loader base (3D engine, /O2 /G6 /Oa like pick.cpp before it; orig
// 0x461480-0x461707: the constructor, the scalar deleting destructor, the camera and object lookups and the pointer
// list's helpers emitted here). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
//
// /Oa: the inlined removals never reload a link's next or prev after a store through another link.
#include <string.h>
#include "string3dge.h"
#include "vec3.h"
#include "matrix.h"
#include "extent.h"
#include "node.h"
#include "objectnode.h"

// A link of a pointer list
template <class T> struct PtrLink {
    PtrLink *next;
    PtrLink *prev;
    T *item;
    ~PtrLink() {}
};
// A doubly linked list of pointers; destroying it frees the links, not the items. A template: the out-of-line
// copies of its inline members come at the file's end (after FindObject); this file's removals are identical to the
// 3DS loader's and fold into its copy (orig 0x4651E0)
template <class T> struct PtrList {
    PtrLink<T> *head;
    PtrLink<T> *tail;
    int count;
    PtrList() { head = tail = 0; count = 0; }
    ~PtrList() { while (head) Remove(head->item); }
    PtrLink<T> *FindLink(T *item)
    {
        for (PtrLink<T> *l = head; l; l = l->next)
            if (l->item == item) return l;
        return 0;
    }
    // The first link holding the item (removing the head leaves the new head's prev as it was). The 3DS loader's form
    // (load3ds.cpp: the link's clears in every branch, the code of orig 0x4651E0). The head branch frees the link and
    // returns itself, its clears written as a macro would (do ... while (0)), the other two plain: VC6 merges the three
    // branch tails into the one delete (the same code), but the head branch's own delete gives the link one more
    // affinity to ecx (the link's deleting destructor's this) than to eax (FindLink's result), so the inlined removals
    // keep the link in ecx as the original; and the macro's loop makes the removal just as large to its inliner as the
    // original's, so the deleting destructor expands the light and object lists' removals and calls the other two (all
    // macro clears or all plain: other lists expanded)
    void Remove(T *item)
    {
        PtrLink<T> *l = FindLink(item);
        if (l) {
            count--;
            if (l == head) {
                head = l->next;
                do { l->next = 0; l->prev = 0; } while (0);
                delete l;
                return;
            } else if (!l->next) {
                tail = l->prev;
                l->prev->next = 0;
                l->next = 0;
                l->prev = 0;
            } else {
                l->prev->next = l->next;
                l->next->prev = l->prev;
                l->next = 0;
                l->prev = 0;
            }
            delete l;
        }
    }
};
struct Camera;
struct Light;
struct Material;
struct TextureList;

// The loader's status. The 3DS loader's file declares it with an empty inline destructor (its own destructor's
// removals need it); this file's without: with it the deleting destructor calls the light list's removal too
struct LoaderBase {
    int failed;             // +0x04
};
// The loaded scene's nodes by kind (the 3DS loader derives from it; 0x48 bytes)
struct SceneLoader : LoaderBase {
    char *filename;         // +0x08
    char *path;             // +0x0C the texture path
    Node *scene;            // +0x10 the root ("Autodesk3DS")
    PtrList<Camera> cameras;        // +0x14
    PtrList<ObjectNode> objects;    // +0x20 the mesh object nodes
    PtrList<Light> lights;          // +0x2C
    PtrList<Material> materials;    // +0x38
    TextureList *textures;          // +0x44 the texture cache, given or made by the loader; never freed by it
    SceneLoader();
    virtual ~SceneLoader() {}
    int CameraCount();
    Camera *GetCamera(int i);
    int ObjectCount();
    ObjectNode *GetObject(int i);
    ObjectNode *FindObject(const char *name);
};

// orig 0x461480
SceneLoader::SceneLoader()
{
    failed = 0;
    scene = 0;
}

// orig 0x4614C0 (the scalar deleting destructor, compiler-generated): the removals of the material and camera lists are
// calls, those of the light and object lists inlined, as in the original; the found link moves from eax into ecx (the
// register the link's deleting destructor takes) through the head branch's own delete in Remove (above).

// orig 0x4615D0
int SceneLoader::CameraCount()
{
    return cameras.count;
}

// orig 0x4615E0: none out of range
Camera *SceneLoader::GetCamera(int i)
{
    if (i < CameraCount()) {
        int n = 0;
        for (PtrLink<Camera> *l = cameras.head; l; l = l->next, n++)
            if (n == i) return l->item;
    }
    return 0;
}

// orig 0x461620
int SceneLoader::ObjectCount()
{
    return objects.count;
}

// orig 0x461630: no test against the count (and an empty list is read through at 0)
ObjectNode *SceneLoader::GetObject(int i)
{
    PtrLink<ObjectNode> *l = objects.head;
    for (int n = 0; n < i; n++) {
        l = l->next;
        if (!l) return 0;
    }
    return l->item;
}

// orig 0x461660: by node name
ObjectNode *SceneLoader::FindObject(const char *name)
{
    for (PtrLink<ObjectNode> *l = objects.head; l; l = l->next) {
        ObjectNode *n = l->item;
        if (!strcmp(name, n->name.c_str())) return n;
    }
    return 0;
}
