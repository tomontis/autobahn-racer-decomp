// SaveData: autobahn.inf, the best times and the last menu choices. The file holds the first 0x98 bytes; the
// destructor writes them.
#ifndef SAVEDATA_H
#define SAVEDATA_H
struct SaveData {
    float best_time[32];    // +0x00 per track slot
    int driver;             // +0x80
    int car;                // +0x84
    int track;              // +0x88
    int car_variant;        // +0x8C
    int input;              // +0x90
    int options;            // +0x94 bits 0-1 detail, bit 2 music, bit 3 Fe_GetOption3 (always 0)
    char path[0x200];       // +0x98 the full path of autobahn.inf
    int no_save;            // +0x298 1 while loading or without a path: the destructor writes nothing
    SaveData(const char *exe_path);                         // orig 0x427CE0
    ~SaveData();                                            // orig 0x427E70
    float BestTime(int slot);
    int Driver();
    int Track();
    int Car();
    int CarVariant();
    int Input();
    int Options();
};
#endif
