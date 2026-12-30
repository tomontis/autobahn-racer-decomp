// The 3DS loader's keyframes, records and loader class. Needs SceneLoader, String, Vec3 and Quat before it.
// alibiquat.cpp has its own Key and Track (its keys have no spline settings), game.cpp a padded view of Loader3DS.
#ifndef LOADER3DS_H
#define LOADER3DS_H
struct Track;
// A key of a track (the key types' vtables have the one Interpolate)
struct Key {
    Track *track;           // +0x04
    Key *next;              // +0x08
    Key *prev;              // +0x0C
    int frame;              // +0x10
    float tension;          // +0x14
    float continuity;       // +0x18
    float bias;             // +0x1C
    float ease_to;          // +0x20
    float ease_from;        // +0x24
    // The value between k0 and k1 at t (0..1, slightly below 0 too: see Track::Update) into this prototype; p and pp are the keys before k0
    virtual void Interpolate(Key *pp, Key *p, Key *k0, Key *k1, float t) = 0;
};
// A track: its keys in frame order and the prototype that holds the interpolated value
struct Track {
    Key *first;             // +0x00
    Key *last;              // +0x04
    Key *proto;             // +0x08
    int loop;               // +0x0C never set
    Track(Key *proto);                                      // orig 0x4728A0
    int Insert(Key *k, int frame);                          // orig 0x4728C0
    int Update(float frame);                                // orig 0x472980: the prototype's value at the frame
};
// A position key (0x4C bytes)
struct PosKey : Key {
    Vec3 value;             // +0x28
    Vec3 tan_in;            // +0x34
    Vec3 tan_out;           // +0x40
    virtual void Interpolate(Key *pp, Key *p, Key *k0, Key *k1, float t);   // orig 0x4644C0
};
// A rotation key (0x58 bytes): the absolute rotation at its frame
struct RotKey : Key {
    Quat value;             // +0x28
    Quat ctrl0;             // +0x38 the squad's control rotations
    Quat ctrl1;             // +0x48
    virtual void Interpolate(Key *pp, Key *p, Key *k0, Key *k1, float t);   // orig 0x4649B0
    void Controls(Key *p, Key *k0, Key *k1);                // orig 0x464A30: ctrl0 and ctrl1
};
// A float key (0x34 bytes): the field of view or the roll
struct FloatKey : Key {
    float value;            // +0x28
    float tan_in;           // +0x2C
    float tan_out;          // +0x30
    virtual void Interpolate(Key *pp, Key *p, Key *k0, Key *k1, float t);   // orig 0x464EF0
};
// A keyframer record (0x80 bytes): the node it describes and its tracks
struct Node3DS {
    char unused00[0x4C];    // never written or read
    Node *node;             // +0x4C
    String name;            // +0x50
    int kind;               // +0x54 0 mesh, 1 light, 3 camera, 4 none (the default; dummies keep it), 5 target, 6 unresolved
    unsigned short id;      // +0x58 the keyframer node id
    unsigned short parent;  // +0x5A 0xFFFF: the scene root
    unsigned short unused5c; // +0x5C
    unsigned int unused60;  // +0x60
    Vec3 pivot;             // +0x64 always 0, nothing reads it (chunk B013's goes to g_kf_pivot)
    Track *pos_track;       // +0x70
    Track *rot_track;       // +0x74
    Track *roll_track;      // +0x78
    Track *fov_track;       // +0x7C
    Node3DS();
};
// The keyframer records' list: the same list, but its link has no destructor (an empty inline one gives the same code;
// the scene loader's links have one: its deleting destructor calls their scalar deleting destructor)
struct RecordLink {
    RecordLink *next;
    RecordLink *prev;
    Node3DS *item;
    RecordLink() { next = prev = 0; }
};
struct RecordList {
    RecordLink *head;
    RecordLink *tail;
    int count;
    RecordList() { head = tail = 0; count = 0; }
    ~RecordList() { while (head) Remove(head->item); }
    void AddHead(Node3DS *item)
    {
        RecordLink *l = new RecordLink;
        l->item = item;
        l->prev = 0;
        l->next = head;
        if (head) head->prev = l;
        else tail = l;
        head = l;
        count++;
    }
    RecordLink *FindLink(Node3DS *item)
    {
        for (RecordLink *l = head; l; l = l->next)
            if (l->item == item) return l;
        return 0;
    }
    void Remove(Node3DS *item)
    {
        RecordLink *l = FindLink(item);
        if (l) {
            count--;
            // The two clears in every branch: VC6 merges them into one tail, but they count as uses of 0 (its zero
            // register) and keep the links from being reused across the branches; written once after them, VC6 uses
            // immediates and hoists n->prev
            if (l == head) {
                head = l->next;
                l->next = 0;
                l->prev = 0;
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
// The 3DS loader (0x58 bytes)
struct Loader3DS : SceneLoader {
    int end_frame;          // +0x48
    RecordList records;     // +0x4C the keyframer's
    Loader3DS(const char *file, const char *texpath);
    virtual ~Loader3DS();
    void Load(const char *file, const char *texpath, TextureList *cache);
    Node *FindByName(const char *name);
    Node *FindById(unsigned int id);
    Node *FindTarget(const char *name);
    void SetFrame(float frame);
};
#endif
