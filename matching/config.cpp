// Matching decompilation: the game configuration, ar.dat/conf.txt (front-end range, /Ox /Oa like the save data; orig
// 0x427FA0-0x428265). Visual C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
#include <stdlib.h>
#include <iostream.h>
#include <fstream.h>
#include "lstream.h"
#include "gameconfig.h"

// orig 0x427FA0: the result through a local (returned straight, VC6 pops the argument into ecx instead of adding
// to esp)
double Config_Atof(const char *s)
{
    double d = atof(s);
    return d;
}

// orig 0x427FB0: lines that don't start with '-' are comments; a line is used when longer than five characters.
// Quirk kept: the line end after a '-' line is consumed without leaving the skip state, so with LF-only line ends
// the next line is ignored. One index variable i for both loops (the zeroing loop and the parse loop): it is defined
// before buf, which makes buf the base register of buf[i] ([edi+esi]); with i first defined in the parse loop VC6
// addresses it as [esi+edi]. The types, a named character and the declaration order don't change it.
GameConfig::GameConfig(const char *path)
{
    weather = 0;
    failed = 1;
    int i;
    for (i = 0; i < 2; i++) {
        v[0][i] = 0;
        v[1][i] = 0;
        v[2][i] = 0;
        v[3][i] = 0;
        v[4][i] = 0;
    }
    lstream f(path, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.IsOpen()) {
        f.Close();
        return;
    }
    f.Seek(0, ios::end);
    int size = f.Tell();
    if (!size) {
        f.Close();
        return;
    }
    f.Seek(0, ios::beg);
    char *buf = new char[size];
    if (!buf) return;
    f.Read((char *)buf, size);
    f.Close();
    int skip = 0;
    char line[256];     // original bug, kept: filled without a length check
    for (i = 0; i < size; i++) {
        if (buf[i] == '\n' || buf[i] == '\r') {
            skip = 0;
            continue;
        }
        if (skip) continue;
        if (buf[i] == '-') {
            int len = 0;
            while (i < size && buf[i] != '\n' && buf[i] != '\r') {
                line[len] = buf[i];
                i++;
                len++;
            }
            line[len] = 0;
            if (len > 5) {
                int w;
                if (line[1] == 'N') w = 0;
                else if (line[1] == 'R') w = 1;
                else continue;
                switch (line[2]) {
                case '1': v[0][w] = (float)Config_Atof(line + 4); break;
                case '2': v[1][w] = (float)Config_Atof(line + 4); break;
                case '3': v[2][w] = (float)Config_Atof(line + 4); break;
                case '4': v[3][w] = (float)Config_Atof(line + 4); break;
                case '5': v[4][w] = (float)Config_Atof(line + 4); break;
                default: continue;
                }
            }
        }
        skip = 1;
    }
    delete buf;
    failed = 0;
}

// orig 0x4281E0
GameConfig::~GameConfig()
{
}

// orig 0x4281F0: the column the getters read. Not called: GameMain writes weather itself (1 in rain)
void GameConfig::SetWeather(int w)
{
    weather = w;
}

// orig 0x428200
float GameConfig::Value1() const
{
    return v[0][weather];
}

// orig 0x428210
float GameConfig::Value2() const
{
    return v[1][weather];
}

// orig 0x428220
float GameConfig::Value3() const
{
    return v[2][weather];
}

// orig 0x428230
float GameConfig::Value4() const
{
    return v[3][weather];
}

// orig 0x428240
float GameConfig::Value5() const
{
    return v[4][weather];
}

// The configuration in use (game main publishes it once; the world code reads it)
GameConfig *g_game_config;          // 0x5B4D14

// orig 0x428250
void SetGameConfig(GameConfig *c)
{
    g_game_config = c;
}

// orig 0x428260
GameConfig *GetGameConfig()
{
    return g_game_config;
}
