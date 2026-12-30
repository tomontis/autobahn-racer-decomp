// Matching decompilation: the save data, autobahn.inf (front-end code, /Ox /Oa; orig 0x427CE0-0x427F9F: its
// constructor, which reads the file, the destructor, which writes it, and the accessors). Visual C++ 6.0 SP4, compared
// with ar.bin by tools/matching/cmpfn.py.
// No /GX: the fstream locals have no EH frames. No /Gf either (/O2 implies it): with the literal pooled, VC6's
// inline strcat measures it at run time; unpooled, it copies its 13 bytes by moves (the original).
#include <string.h>
#include <fstream.h>
#include "savedata.h"

// orig 0x427CE0: the defaults, then autobahn.inf next to the program (exe_path cut after its last separator; a
// separator at index 0 is dropped too and a trailing one cut off), read when it is not empty. The early return
// repeats the tail: VC6 merges the two tails, and the extra zero makes it keep 0 in esi (the original); one
// if-block around the reading uses immediates. The cut's ternary is written with the 0 first (its branch order).
SaveData::SaveData(const char *exe_path)
{
    no_save = 1;
    memset(best_time, 0, sizeof best_time);
    driver = 0;
    track = 0;
    car = 0;
    car_variant = 0;
    input = 0;
    options = 4;
    if (!exe_path) return;
    strcpy(path, exe_path);
    int last = strlen(path) - 1;
    int i;
    for (i = last; i >= 0; i--)
        if (path[i] == '\\' || path[i] == '/') break;
    i = i <= 0 ? 0 : i + 1;
    if (i >= last) i = last;
    path[i] = 0;
    strcat(path, "autobahn.inf");
    cout << "Opening data file: " << path << endl;
    fstream f(path, ios::in | ios::nocreate | ios::binary);
    if (!f.good()) {
        f.close();
        no_save = 0;
        return;
    }
    f.seekp(0, ios::end);
    if (f.tellp()) {
        f.seekp(0, ios::beg);
        f.read((char *)this, 0x98);
    }
    f.close();
    no_save = 0;
}

// orig 0x427E70: writes the file back
SaveData::~SaveData()
{
    if (no_save) return;
    cout << "Writing data file: " << path << endl;
    fstream f(path, ios::out | ios::binary);
    if (f.good()) {
        f.seekp(0, ios::beg);
        f.write((char *)this, 0x98);
    }
}

// orig 0x427F20: 0 for a slot out of range
float SaveData::BestTime(int slot)
{
    if (slot < 32 && slot >= 0) return best_time[slot];
    return 0.0f;
}

// orig 0x427F40 (not called anywhere)
int SaveData::Driver()
{
    return driver;
}

// orig 0x427F50 (not called anywhere)
int SaveData::Track()
{
    return track;
}

// orig 0x427F60 (not called anywhere)
int SaveData::Car()
{
    return car;
}

// orig 0x427F70 (not called anywhere)
int SaveData::CarVariant()
{
    return car_variant;
}

// orig 0x427F80 (not called anywhere)
int SaveData::Input()
{
    return input;
}

// orig 0x427F90 (not called anywhere)
int SaveData::Options()
{
    return options;
}
