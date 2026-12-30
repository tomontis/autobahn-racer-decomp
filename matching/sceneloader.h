// SceneLoader: a loaded scene's nodes by kind (sceneloader3dge.cpp; 0x48 bytes), as the 3DS loader derives from it.
// sceneloader3dge.cpp has its own: there the list's removal is written in another form and LoaderBase has no
// destructor. game.cpp and car.cpp have shorter ones of their own.
#ifndef SCENELOADER_H
#define SCENELOADER_H
template <class T> struct PtrLink {
    PtrLink *next;
    PtrLink *prev;
    T *item;
    PtrLink() { next = prev = 0; }
    ~PtrLink() {}
};
template <class T> struct PtrList {
    PtrLink<T> *head;
    PtrLink<T> *tail;
    int count;
    PtrList() { head = tail = 0; count = 0; }
    ~PtrList() { while (head) Remove(head->item); }
    void AddHead(T *item)
    {
        PtrLink<T> *l = new PtrLink<T>;
        l->item = item;
        l->prev = 0;
        l->next = head;
        if (head) head->prev = l;
        else tail = l;
        head = l;
        count++;
    }
    PtrLink<T> *FindLink(T *item)
    {
        for (PtrLink<T> *l = head; l; l = l->next)
            if (l->item == item) return l;
        return 0;
    }
    // The first link holding the item (removing the head leaves the new head's prev as it was)
    void Remove(T *item)
    {
        PtrLink<T> *l = FindLink(item);
        if (l) {
            count--;
            // The two clears in every branch: VC6 merges them into one tail, but they count as uses of 0 (its zero
            // register) and keep the links from being reused across the branches; written once after them, VC6 uses
            // immediates and hoists n->prev. Written as a macro would (do ... while (0)), as in sceneloader3dge.cpp,
            // whose deleting destructor's expansions need it. Here the code is the same without it, but the linker's
            // choice among identical runtime functions changes with it, and car.cpp's number of FoldPads was found with
            // this form (written plainly, 8 of them give the original's program)
            if (l == head) {
                head = l->next;
                do { l->next = 0; l->prev = 0; } while (0);
            } else if (!l->next) {
                tail = l->prev;
                l->prev->next = 0;
                do { l->next = 0; l->prev = 0; } while (0);
            } else {
                l->prev->next = l->next;
                l->next->prev = l->prev;
                do { l->next = 0; l->prev = 0; } while (0);
            }
            delete l;
        }
    }
};
struct Node;
struct Camera;
struct ObjectNode;
struct Light;
struct Material;
struct TextureList;
// The loader's status (sceneloader3dge.cpp, which declares it without the destructor). Its empty inline destructor,
// run last, leaves the camera list's removal a call in the loader's destructor, as in the original
struct LoaderBase {
    int failed;             // +0x04
    ~LoaderBase() {}
};
struct SceneLoader : LoaderBase {
    char *filename;         // +0x08
    char *path;             // +0x0C the texture path
    Node *scene;            // +0x10 the root ("Autodesk3DS")
    PtrList<Camera> cameras;        // +0x14
    PtrList<ObjectNode> objects;    // +0x20
    PtrList<Light> lights;          // +0x2C
    PtrList<Material> materials;    // +0x38
    TextureList *textures;          // +0x44
    SceneLoader();                                          // orig 0x461480
    // The deleting destructor VC6 makes from this one here isn't ar.bin's (0x4614C0 is sceneloader3dge.cpp's, which the linker
    // keeps): LoaderBase's destructor above makes it differ (tools/matching/unlinked.py)
    virtual ~SceneLoader() {}
};
#endif
