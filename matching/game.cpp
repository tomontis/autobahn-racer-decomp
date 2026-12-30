// Matching decompilation: the game's own code (orig 0x40BA40-0x420BDF): WinMain and the start-up, the race random
// numbers, music and sounds, the track, its scenery, the traffic, the collisions, the track map and GameMain. In the
// original these were probably several files; the headings below mark the parts. Visual C++ 6.0 SP4 with /Ox /Oa /GX:
// the original's identical string literals are separate copies (no /Gf, which /O2 includes).
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <iostream.h>
#include <math.h>
#include "appinfo.h"
#include "sound.h"
#include "savedata.h"
#include "gameconfig.h"
#include "image.h"
#include "input.h"
#include "texcache.h"
#include "shadowmat.h"
#include "string3dge.h"
#include "driver.h"
// LAYOUT STAND-IN: empty statements that compile to nothing but count against VC6's inline allowance, so a caller
// leaves the inline function a call and its copy is emitted where the original's is (operator*= and Lerp below;
// car.cpp's MathMatrix() does the same)
#define EMPTY10 do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0); \
                do { } while (0); do { } while (0); do { } while (0); do { } while (0); do { } while (0);
#define EMPTY100 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10 EMPTY10
#undef GetObject                    // windows.h's GetObjectA: the 3DS loader's member keeps its name

extern int g_rand_seed;             // 0x47B5B4 (initialised data)

// The globals initialised to zero, in the original's order: VC6 lays an object's zero-initialised globals out after
// its other uninitialised data, in definition order (orig 0x5B4B6C-0x5B4C2F). Two of them nothing refers to
// (0x5B4B98, 0x5B4C2C). GameMain's two "" literals follow them (0x5B4C30, 0x5B4C34: unpooled empty strings live in
// .bss).
struct Texture;
struct DamageSmoke;
struct Sound;
struct Loader3DS;
struct Node;
struct SpriteElem;
struct Scene;
struct SaveData;
int g_duel = 0;                    // 0x5B4B6C
int g_player_car = 0;              // 0x5B4B70
int g_duel_player_car = 0;            // 0x5B4B74
int g_offroad = 0;                 // 0x5B4B78
static int g_attach_lo = 0;        // 0x5B4B7C file-static
int g_attach_hi = 0;               // 0x5B4B80
int g_player_wrecked = 0;          // 0x5B4B84
int g_voodoo_ok = 0;               // 0x5B4B88: voodoo.vd made a device at start-up
int g_frame_no = 0;                // 0x5B4B8C
int g_scenery_count = 0;           // 0x5B4B90
int g_track_count = 0;             // 0x5B4B94
int g_unused_5B4B98 = 0;           // 0x5B4B98 nothing refers to
int g_traffic_level = 0;              // 0x5B4B9C
int g_software = 0;                // 0x5B4BA0
Texture *g_chrome_tex = 0;         // 0x5B4BA4
DamageSmoke *g_smoke = 0;            // 0x5B4BA8
Sound *g_music_menu = 0;           // 0x5B4BAC
Sound *g_music_ingame = 0;         // 0x5B4BB0
Sound *g_horn_sound = 0;           // 0x5B4BB4
Sound *g_select_sound = 0;         // 0x5B4BB8 loaded, never played
Sound *g_crash_sounds[4] = {0};    // 0x5B4BBC
Sound *g_option_sound = 0;         // 0x5B4BCC loaded, never played
int g_race_state = 0;              // 0x5B4BD0
Loader3DS *g_anims[2] = {0};       // 0x5B4BD4 strtanim (played after the race) and endanim (loaded, never shown)
int g_cur_car = 0;                 // 0x5B4BDC
Node *g_race_scene = 0;            // 0x5B4BE0
int g_car_current = 0;             // 0x5B4BE4
int g_cur_computer = 0;            // 0x5B4BE8
SpriteElem *g_speedo = 0;          // 0x5B4BEC
SpriteElem *g_hand = 0;            // 0x5B4BF0
float g_push_margin = 0;           // 0x5B4BF4
int g_height_cache_i = 0;          // 0x5B4BF8 its ring index
int g_cur_section = 0;          // 0x5B4BFC
int g_cur_point = 0;            // 0x5B4C00 never read
Scene *g_scene_5B4C04 = 0;         // 0x5B4C04 GameMain's second scene; never read
float g_track_length = 0;          // 0x5B4C08
int g_intro_done = 0;              // 0x5B4C0C
SaveData *g_save_data = 0;         // 0x5B4C10
int g_5B4C14 = 0;                  // 0x5B4C14 set to 1 by GameMain, never read
int g_restart = 0;                 // 0x5B4C18 1: leave GameMain's loop: the race is over, or Escape while loading (the launcher is told to start ar.bin again after the loop in any case)
int g_debug_hud = 0;               // 0x5B4C1C never set
int g_debug_car = 0;               // 0x5B4C20
int g_debug_key_prev = 0;          // 0x5B4C24
int g_cheat = 0;                   // 0x5B4C28 1 while left shift, O and P are held; nothing reads it
int g_unused_5B4C2C = 0;           // 0x5B4C2C nothing refers to
// 1,280 bytes nothing refers to (orig 0x5B43C0-0x5B48BF, between GameMain's finish_vs and the section templates):
// a buffer whose use is gone; its name places it in the hashed run.
char g_aux_005B43C0[1280];

// ---- The command-line start-up and WinMain (orig 0x40BA40-0x40BB2F): one
// object with the game's code in the original (as separate files ours were padded to 16, 11 bytes). WinMain's new has
// no EH frame: the application object's constructor is throw() as it sees it (WinApp below, the same constructor
// through symbols.tsv).

void Alibi_InitConsole();                                       // orig 0x42BF80
void Alibi_SetInstance(AppInfo *app);                       // orig 0x42BFB0
char **Cmd_Parse(int *argc, char *cmdline);                 // orig 0x42BD90

// orig 0x40BA40 (cdecl; name unknown): returns its argument
int PassThrough(int v)
{
    return v;
}

// orig 0x40BA50 (cdecl, not called anywhere): the start-up for a command-line build
int Game_Run(int argc, char **argv)
{
    Alibi_InitConsole();
    AppInfo *app = new AppInfo;
    if (!app) return 0;
    app->argc = argc;
    app->argv = argv;
    Alibi_SetInstance(app);
    return app->GameMain();
}

// The application object as WinMain sees it: its constructor does not throw (no EH frame around the new)
struct WinApp {
    int argc;               // +0x00
    char **argv;            // +0x04
    void *instance;         // +0x08
    char pad0c[0x20 - 0x0C];
    WinApp() throw();                                       // orig 0x42C2A0 (AppInfo::AppInfo; symbols.tsv)
};

// orig 0x40BAE0
int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR cmdline, int show)
{
    WinApp *app = new WinApp;
    if (!app) return 0;
    app->argv = Cmd_Parse(&app->argc, cmdline);
    app->instance = instance;
    return ((AppInfo *)app)->GameMain();
}

// orig 0x40BB30 (not called: the seed is written directly)
void Race_SRand(int seed)
{
    g_rand_seed = seed;
}

// orig 0x40BB40: the race's own random numbers (the C runtime's rand constants)
int Race_Rand()
{
    g_rand_seed = g_rand_seed * 214013 + 2531011;
    return (g_rand_seed >> 16) & 0x7FFF;
}

#include "fesettings.h"
extern Sound *g_horn_sound;         // 0x5B4BB4
extern Sound *g_crash_sounds[4];    // 0x5B4BBC
Sound *g_wav_bank[20];      // 0x5B4098: [0] the brakes (loaded, never played), [1] the engine, the rest unused

// orig 0x40BB70: starts (on) or stops the menu music; 0 if it can't be loaded. Stopping calls Stop even when there
// is no music.
int Music_Menu(int on)
{
    if (on) {
        delete g_music_menu;
        g_music_menu = new Sound("ar.dat/sound/menulo.wav");
        if (g_music_menu && g_music_menu->IsOk()) {
            g_music_menu->SetLoop(1);
            g_music_menu->Play();
            return 1;
        }
        cout << "Sound: menu wav fail." << endl;
        return 0;
    }
    g_music_menu->Stop();
    delete g_music_menu;
    g_music_menu = 0;
    return 1;
}

// orig 0x40BC90: starts (on, with the music option set) or stops the in-game music. With the option off the
// pointer is only cleared.
int Music_InGame(int on)
{
    if (on) {
        if (Fe_GetMusic()) {
            delete g_music_ingame;
            g_music_ingame = new Sound("ar.dat/sound/ingamelo.wav");
            if (g_music_ingame && g_music_ingame->IsOk()) {
                g_music_ingame->SetLoop(1);
                g_music_ingame->Play();
                return 1;
            }
            cout << "Sound: ingame wav fail." << endl;
            return 0;
        }
    } else {
        if (!g_music_ingame) return 1;
        g_music_ingame->Stop();
        delete g_music_ingame;
    }
    g_music_ingame = 0;
    return 1;
}

// orig 0x40BDC0: loads the effect sounds (old ones are overwritten, not freed)
int Sfx_Load()
{
    g_horn_sound = new Sound("ar.dat/sound/horn.wav");
    if (!g_horn_sound || g_horn_sound->IsError()) cout << "Sound: horn fail" << endl;
    g_select_sound = new Sound("ar.dat/sound/select2.wav");
    if (!g_select_sound || g_select_sound->IsError()) cout << "Sound: select fail" << endl;
    g_option_sound = new Sound("ar.dat/sound/select.wav");
    if (!g_option_sound || g_option_sound->IsError()) cout << "Sound: option fail" << endl;
    g_crash_sounds[0] = new Sound("ar.dat/sound/cranew3.wav");
    if (!g_crash_sounds[0] || g_crash_sounds[0]->IsError()) cout << "Sound: bang fail" << endl;
    g_crash_sounds[1] = new Sound("ar.dat/sound/cranew2.wav");
    if (!g_crash_sounds[1] || g_crash_sounds[1]->IsError()) cout << "Sound: bang fail" << endl;
    g_crash_sounds[2] = new Sound("ar.dat/sound/cranew3.wav");
    if (!g_crash_sounds[2] || g_crash_sounds[2]->IsError()) cout << "Sound: bang fail" << endl;
    g_crash_sounds[3] = new Sound("ar.dat/sound/crash1.wav");
    if (!g_crash_sounds[3] || g_crash_sounds[3]->IsError()) cout << "Sound: bang fail" << endl;
    g_wav_bank[0] = new Sound("ar.dat/sound/brake.wav");
    if (!g_wav_bank[0] || g_wav_bank[0]->IsError()) cout << "Sound: acc fail" << endl;
    g_wav_bank[1] = new Sound("ar.dat/sound/car1.wav");
    if (!g_wav_bank[1] || g_wav_bank[1]->IsError()) cout << "Sound: acc fail" << endl;
    for (int i = 2; i < 20; i++) g_wav_bank[i] = 0;
    return 1;
}

// orig 0x40C1A0: deletes the effect sounds
void Sfx_Free()
{
    delete g_horn_sound;
    g_horn_sound = 0;
    delete g_select_sound;
    g_select_sound = 0;
    delete g_option_sound;
    g_option_sound = 0;
    delete g_crash_sounds[0];
    g_crash_sounds[0] = 0;
    delete g_crash_sounds[1];
    g_crash_sounds[1] = 0;
    delete g_crash_sounds[2];
    g_crash_sounds[2] = 0;
    delete g_crash_sounds[3];
    g_crash_sounds[3] = 0;
    for (int i = 0; i < 20; i++) {
        delete g_wav_bank[i];
        g_wav_bank[i] = 0;
    }
}

char g_timing_text[64];         // 0x49E208

// orig 0x40C2C0: a race time in seconds as "MMmSSsCC" (minutes, seconds, hundredths), each part at least two digits
char *Race_FormatTime(float t)
{
    int cs = (int)(t * 100.0f) % 100;
    int s = (int)t;
    int sec = s % 60;
    char buf[16];
    itoa(s / 60, buf, 10);
    if (strlen(buf) <= 1) {
        buf[2] = 0;
        buf[1] = buf[0];
        buf[0] = '0';
    }
    strcpy(g_timing_text, buf);
    strcat(g_timing_text, "m");
    itoa(sec, buf, 10);
    if (strlen(buf) <= 1) {
        buf[2] = 0;
        buf[1] = buf[0];
        buf[0] = '0';
    }
    strcat(g_timing_text, buf);
    strcat(g_timing_text, "s");
    itoa(cs, buf, 10);
    if (strlen(buf) <= 1) {
        buf[2] = 0;
        buf[1] = buf[0];
        buf[0] = '0';
    }
    strcat(g_timing_text, buf);
    return g_timing_text;
}

// The engine's vector (declared here for the section template; the limiter part uses it first)
struct Vec3;
float LenSq(const Vec3 &v) throw();                         // orig 0x401CF0, cdecl
struct Vec3 {
    float x, y, z;
    Vec3() {}
    ~Vec3() {}
    Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    Vec3(const Vec3 &v) { Set(v); }
    // A copy member by member, built in place (traffic's returned copies; the copy constructor calls Set)
    explicit Vec3(const Vec3 *v) { x = v->x; y = v->y; z = v->z; }
    void operator=(const Vec3 &v) { x = v.x; y = v.y; z = v.z; }
    void Set(const Vec3 &v) throw();                        // orig 0x409390, out of line
    Vec3 &Set(float ax, float ay, float az) throw();        // orig 0x409490
    void TimesMatrixInline(const struct Matrix &a);   // 0x409590's body, expanded inline (Cars_Collide)
    void TimesMatrixXY(const struct Matrix &a);       // the same for a point in the x-y plane (Hud_CourseMap)
    Vec3 operator/(float s) const;                          // orig 0x420A60 (defined in the tail)
    Vec3 DivNT(float s) const throw();                      // orig 0x420A60: the division as sky sees it
    void operator/=(float s) { Set(*this / s); }
    void SetCross(const Vec3 &a, const Vec3 &b);            // orig 0x409600
    void SetCrossNT(const Vec3 &a, const Vec3 &b) throw();  // orig 0x409600: as game main sees it
    void ZeroAll() { x = 0; y = 0; z = 0; }   // SectionTemplate_Prepare's clears (the pointer stays in a register)
    // operator+ as an out-of-line declaration (orig 0x401C60): sections' Rotate needs it so for the order of the
    // products after it (the inline operator+ below serves everything else)
    Vec3 Plus(const Vec3 &b) const throw();
    // Sections' dot product, inline (the original's one inline Dot: the environment map's code calls its copy,
    // 0x420A20) Grouped so for the order VC6 gives the products of SectionTemplate_Prepare's later sums (its canonical
    // order follows the sums compiled before; tried again on 2026-12-30: x, y, z in a row gives other code there)
    float DotI(const Vec3 &b) const { return x * b.x + (z * b.z + y * b.y); }
    Vec3 operator+(const Vec3 &b) const { return Vec3(x + b.x, y + b.y, z + b.z); }   // orig 0x401C60
    Vec3 operator-(const Vec3 &b) const { return Vec3(x - b.x, y - b.y, z - b.z); }   // orig 0x401C90
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }               // orig 0x401CC0
    Vec3 operator-() const;                                 // orig 0x4094D0
    Vec3 NegNT() const throw();                             // orig 0x4094D0: unary minus as collide sees it
    Vec3 operator*(const struct Matrix &m) const throw();   // orig 0x4099D0 (intro.cpp's)
    // The same product as envmap sees it (possibly throwing: its products are the object's first)
    Vec3 operator*(const struct EnvMatrix &m) const;
    float Dot(const Vec3 &o) const;                         // orig 0x420A20 (game main's file)
    void SetMayThrow(const Vec3 &v);                        // orig 0x409390 too: Set as Push's Normalise calls it
    // The checked normalise, inlined: zero for a zero length, the length checked again after the scaling
    void Normalise()
    {
        float l = (float)sqrt(LenSq(*this));
        if (l == 0) {
            x = y = z = 0;
        } else {
            SetMayThrow(*this * (1.0f / l));
            if ((float)sqrt(LenSq(*this)) <= 0) x = y = z = 0;
            if ((float)sqrt(LenSq(*this)) > 2) x = y = z = 0;
        }
    }
    float LenXZ() const { return (float)sqrt(x * x + z * z); }
    // The same length expanded inline through `this` (GameMain's inline allowance is used up by then, so LenXZ would be
    // a call there): its fields are loads through address temps, not field symbols, which orders the squares x first as
    // in the original at the track-edge push
    __forceinline float LenXZInline() const { return (float)sqrt(x * x + z * z); }
    float Length() const { return (float)sqrt(LenSq(*this)); }
    // The checked normalise VC6 expands (zero vectors and results not above 0 or longer than 2 become (0, 0, 0)); the
    // out-of-line Normalize (0x420890) is another function
    void NormalizeInline()
    {
        float l = Length();
        if (l == 0) {
            x = y = z = 0;
        } else {
            Set(*this * (1.0f / l));
            if (Length() <= 0) x = y = z = 0;
            if ((float)sqrt(x * x + y * y + z * z) > 2) x = y = z = 0;
        }
    }
    void Normalize();                                       // orig 0x420890
    // Sections' normalise: all three lengths through LenSq, Set not throwing
    void NormalizeLS()
    {
        float l = (float)sqrt(LenSq(*this));
        if (l == 0) {
            x = y = z = 0;
        } else {
            Set(*this * (1.0f / l));
            if ((float)sqrt(LenSq(*this)) <= 0) x = y = z = 0;
            if ((float)sqrt(LenSq(*this)) > 2) x = y = z = 0;
        }
    }
    void Lerp(const Vec3 &a, const Vec3 &b, float t)
    {
        x = (b.x - a.x) * t + a.x;
        y = (b.y - a.y) * t + a.y;
        z = (b.z - a.z) * t + a.z;
    }
    // Lerp's out-of-line copy (orig 0x420B10, in the object's tail after game main): collide calls it, sections
    // expand the inline Lerp
    void LerpOut(const Vec3 &a, const Vec3 &b, float t);
    void LerpOutNT(const Vec3 &a, const Vec3 &b, float t) throw();   // orig 0x420B10: as the camera views see it
    int operator==(const Vec3 &b) const { return x == b.x && y == b.y && z == b.z; }
    void Blend(const Vec3 &b, float t)
    {
        x = (b.x - x) * t + x;
        y = (b.y - y) * t + y;
        z = (b.z - z) * t + z;
    }
    // Traffic's normalise: the lengths through Length(), the scaling through Set
    void NormalizeLen()
    {
        float l = Length();
        if (l == 0) {
            x = y = z = 0;
        } else {
            Set(*this * (1.0f / l));
            if (Length() <= 0) x = y = z = 0;
            if (Length() > 2) x = y = z = 0;
        }
    }
    void NormaliseMul()
    {
        float l = Length();
        if (l == 0) {
            x = y = z = 0;
        } else {
            *this *= 1.0f / l;
            if (Length() <= 0) x = y = z = 0;
            if (Length() > 2) x = y = z = 0;
        }
    }
    void operator*=(const Matrix &a) throw();               // orig 0x409590 (intro.cpp's)
    inline void MulInline(const Matrix &a);                 // the same transform, inline (sections' Rotate)
    void operator*=(float s) throw();                       // orig 0x409560
    void operator*=(const struct MathMatrix &a);            // orig 0x409590 (out of line)
    void operator+=(const Vec3 &b);                         // orig 0x409500
    void TransformInline(const struct Matrix &a);           // Place's point loops: this = this x a, through a temporary
    void AddInline(const Vec3 &b) { Set(*this + b); }       // Place's point loops: += expanded in place
    void AddNT(const Vec3 &b) throw();                      // orig 0x409500: += as the camera views and the track-edge push see it
    void Copy(const Vec3 &b) { x = b.x; y = b.y; z = b.z; }  // game main's member-wise copy
    void Assign(float ax, float ay, float az) throw();      // orig 0x409A40
};
Vec3 Normalized(const Vec3 &v) throw();                     // orig 0x409690
// GameMain's vectors: the three-float and copy constructors out of line (its inline budget runs out early)
struct GVec : Vec3 {
    GVec() {}
    GVec(float ax, float ay, float az) throw();             // orig 0x409490 (folded with Set)
    GVec(const GVec &v);                                    // orig 0x4094B0
    GVec(const Vec3 &v);                                    // orig 0x4094B0
};

// A track-section template (0x2C bytes)
struct SceneLoader;
struct ObjectNode;
struct TexCache;
struct SectionTemplate {
    SceneLoader *loader;    // +0x00 the model's 3DS scene
    Vec3 joints[2];         // +0x04 [0] the End joint, [1] the Start joint
    ObjectNode *object;     // +0x1C
    struct Node *scene;     // +0x20
    int nobjects;           // +0x24
    TexCache *textures;     // +0x28
    SectionTemplate();                                      // orig 0x420850
    ~SectionTemplate();                                     // orig 0x420870
};
// Defined here (0x5B48C0): its start-up code is orig 0x40C460-0x40C4B3
SectionTemplate g_course_defs[8];

// ---- timer (orig 0x40C4C0)
// The time-stamp counter into an __int64 variable (edi as the pointer, as in the original)
#define READ_TSC(v) __asm _emit 0x0F __asm _emit 0x31 __asm lea edi, v __asm mov [edi], eax __asm mov [edi + 4], edx

// The counter as a value (an inline function: the constructor matches only this way, the other members either way)
static inline __int64 ReadTsc()
{
    __int64 v;
    READ_TSC(v);
    return v;
}

// A cycle-counter timer (0x10 bytes)
struct GameTimer {
    __int64 start;          // +0x00 time-stamp counter at the start
    __int64 rate;           // +0x08 meant as counter cycles per second; on NT it is the performance counter's rate, another clock's (bug)
    GameTimer();
    __int64 ElapsedMs();
    __int64 CyclesPerUs();
    void Start();
};

// orig 0x40C4C0. Original bug, kept: on the NT family the rate is the performance counter's, but the time is read from
// the time-stamp counter, so ElapsedMs is right only where both run equally fast.
// The counter reads are an inline function (ReadTsc), with the tick difference inside the final
// expression; the macro into named locals gives other registers and slots.
GameTimer::GameTimer()
{
    start = ReadTsc();
    OSVERSIONINFO vi;
    vi.dwOSVersionInfoSize = sizeof(vi);
    GetVersionEx(&vi);
    if (vi.dwPlatformId == VER_PLATFORM_WIN32_NT) {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        rate = f.QuadPart;
        return;
    }
    __int64 t0 = ReadTsc();
    DWORD tick = GetTickCount();
    while (GetTickCount() - tick < 120) {}
    rate = (ReadTsc() - t0) * 1000 / (GetTickCount() - tick);
}

// orig 0x40C5B0: milliseconds since the start (wrong on NT, see the constructor)
__int64 GameTimer::ElapsedMs()
{
    return (ReadTsc() - start) * 1000 / rate;
}

// orig 0x40C600 (not called anywhere)
__int64 GameTimer::CyclesPerUs()
{
    return rate / 1000000;
}

// orig 0x40C620
void GameTimer::Start()
{
    start = ReadTsc();
}

// Defined here (0x5B4A90): its start-up code is orig 0x40C650-0x40C66F (no destructor)
GameTimer g_global_timing;

// ---- limiter (orig 0x40C670)
// Matching decompilation: the track limiters, point lists that hold the cars on the road (car code, /Ox /Oa /GX;
// orig 0x40C670-0x40D4EF, with the cars' footprint).
// One object in the original: the push (orig 0x40C950) between the debug draw and the footprint. Vec3's operators are
// inline and never expanded (they return a class with a destructor under /GX), so the file's first calls of each (the
// push's) count as possibly throwing and the later ones not, as in the original; Set, called by the push's inline
// normalise, needs the stand-in SetMayThrow (as particles.cpp's Explosion::Update).

struct MathMatrix;
struct EnvMatrix;
struct EulerMatrix;
struct MatrixV;
// The car code's matrix: plain (sections' locals have no destructor); the values envmap computes are MatrixV
struct Matrix {
    float m[4][4];
    Matrix operator*(const Matrix &b) const throw();        // orig 0x409740
    MatrixV operator*(const MatrixV &b) const;              // orig 0x409740 (folded): envmap's translations
    EnvMatrix operator*(const EnvMatrix &b) const;          // orig 0x409740 (folded)
    Vec3 &Row(int i) { return *(Vec3 *)m[i]; }
    MathMatrix operator*(const EulerMatrix &b) const throw();   // orig 0x409740 (folded)
    void operator*=(const Matrix &b);                       // orig 0x420A90 (game main's file)
    void operator=(const Matrix &a) throw();                // orig 0x409700
    // The copy as Place's frame matrix sees it: possibly throwing (the same 0x409700)
    void AssignT(const Matrix &a);
    void Copy(const Matrix &a)
    {
        for (int i = 0; i < 4; i++) {
            float *d = m[i];        // the row through a pointer: the original's addressing of the second column
            d[0] = a.m[i][0];
            d[1] = a.m[i][1];
            d[2] = a.m[i][2];
            d[3] = a.m[i][3];
        }
    }
    void SetScale(float sx, float sy, float sz);            // orig 0x409830
    void SetScaleNT(float sx, float sy, float sz) throw();  // orig 0x409830: as the camera views see it
    void Set(const Matrix &s) throw();                      // orig 0x409700 (game main's name for the copy)
    struct MatrixV MulV(const Matrix &b) const throw();     // orig 0x409740 (game main's *=)
    void Assign(const Matrix &a)
    {
        for (int i = 0; i < 4; i++) {
            m[i][0] = a.m[i][0];
            m[i][1] = a.m[i][1];
            m[i][2] = a.m[i][2];
            m[i][3] = a.m[i][3];
        }
    }
};
// A matrix value envmap computes (the translations and the intermediate products): an inline empty constructor and
// destructor (EH states, no calls)
struct MatrixV : Matrix {
    MatrixV() {}
    ~MatrixV() {}
    void operator=(const Matrix &a)
    {
        for (int i = 0; i < 4; i++) {
            m[i][0] = a.m[i][0];
            m[i][1] = a.m[i][1];
            m[i][2] = a.m[i][2];
            m[i][3] = a.m[i][3];
        }
    }
};
#include "vec2.h"
#include "color.h"
#include "gvertex.h"
inline GVertex::GVertex() {}
inline GVertex::~GVertex() {}
#include "color3.h"
#include "device.h"
// A camera node: the view comes from its world matrix
#include "string3dge.h"
struct Device;
#include "extent.h"
#include "node.h"
struct CameraNode : Node {
    char pad134[0x138 - 0x134];
    float znear;            // +0x138
    float zfar;             // +0x13C
    char pad140[0x154 - 0x140];
    float zoom;             // +0x154 1/tan(fov/2)
    CameraNode();                                           // orig 0x45F450
    void SetNear(float n);                                  // orig 0x45F610
    void SetFar(float f);                                   // orig 0x45F650
    void SetZoom(float z);                                  // orig 0x45F700
    float GetZoom() const { return zoom; }
    ~CameraNode();                                          // orig 0x45F5C0
};
// A limiter's source list (0x47F718, 8 bytes each): points ending with the marker (31337, 317, ...)
// A limit point (the tables are arrays of this struct: 8-aligned in .data, as in the original)
struct LimitPoint {
    float x, y, z;
};
struct LimitTable {
    int id;                 // its index (unused)
    Vec3 *points;
};
extern LimitPoint g_limit_points1[25];
extern LimitPoint g_limit_points2[51];
extern LimitPoint g_limit_points3[41];
extern LimitPoint g_limit_points4[51];
extern LimitPoint g_limit_points5[37];
extern LimitPoint g_limit_points6[49];
extern LimitPoint g_limit_points7[25];
extern LimitPoint g_limit_points8[49];
extern LimitTable g_limit_tables[8];

// A track limiter (0x14 bytes)
struct TrackLimiter {
    int count;              // +0x00 points before the end marker
    Vec3 *pts;              // +0x04 the copy, marker included
    int unused08;           // +0x08
    int table;              // +0x0C
    int section;            // +0x10
    TrackLimiter(int table, int section);
    ~TrackLimiter();
    void DebugDraw(Device *dev, CameraNode *cam, const Matrix *obj);
    Vec3 PushOut(struct TrafficCar *tc, Vec3 pos);
    Vec3 Push(const struct Node *node, float px, float pz);
};

// orig 0x40C670: a copy of the table's point list, end marker included: for (i = 0; i <= count; i++) pts[i] =
// table.points[i]. With that loop written out as VC6 compiled the original's. Stand-ins:
// - the original reloads count every pass but the table's pointer once (/Oa hoists both, without it both reload), so
//   count is read as a volatile int; a volatile read stays in program order, so it stands after i++ and before the
//   pointer steps;
// - the source is addressed by its difference from pts (x) and by a pointer to its z (y, z). The difference reuses
//   the source pointer's variable (d -= pts): its references there rank it above c, which gives edi and ebx.
TrackLimiter::TrackLimiter(int table, int section)
{
    this->table = table;
    this->section = section;
    Vec3 *src = g_limit_tables[table].points;
    unused08 = 0;
    int n = 0;
    while (!(src[n].x == 31337.0f && src[n].y == 317.0f)) n++;
    count = n;
    pts = new Vec3[n + 1];
    if (!pts) {
        cout << "Out of memory." << endl;
        return;
    }
    int c = *(volatile int *)&count;
    int i = 0, j = 0;
    if (i <= c) {
        int d = (int)g_limit_tables[table].points;
        float *r = (float *)(d + 8);
        d -= (int)pts;
        do {
            i++;
            Vec3 &t = pts[j];
            t.x = *(float *)(d + (int)&t);
            t.y = r[-1];
            t.z = r[0];
            c = *(volatile int *)&count;
            r += 3;
            j++;
        } while (i <= c);
    }
}

// orig 0x40C780
TrackLimiter::~TrackLimiter()
{
    delete[] pts;
}

// The perspective through an inline helper: its float arguments go through the FPU
inline void Perspective(Device *d, float zoom, float aspect, float n, float f) { d->SetPerspective(zoom, aspect, n, f); }
// orig 0x40C7B0 (not called anywhere): the points as red segments 10 above them; segments touching any marker (x 31337:
// an end or a side's) are skipped. The two vertices are a local static (destroyed at exit by orig 0x40C930).
// The points indexed (pts[i], pts[i + 1]) in the test and through references after it, the next point as the one
// after a (*(&a + 1): VC6 then biases the shared pointer to the next point's z as the original; with pts[i + 1]
// it biased it to x), the copies in x, y, z order.
void TrackLimiter::DebugDraw(Device *dev, CameraNode *cam, const Matrix *obj)
{
    dev->SetCameraMatrix(&cam->world);
    Perspective(dev, cam->zoom, 1.0f, cam->znear, cam->zfar);
    dev->SetObjectMatrix(obj);
    static GVertex border_pts[2];
    for (int i = 0; i < count - 1; i++) {
        if (pts[i].x == 31337.0f || pts[i + 1].x == 31337.0f) continue;
        const Vec3 &a = pts[i];
        const Vec3 &b = *(&a + 1);
        border_pts[0].pos.x = a.x;
        border_pts[0].pos.y = a.y + 10.0f;
        border_pts[0].pos.z = a.z;
        border_pts[1].pos.x = b.x;
        border_pts[1].pos.y = b.y + 10.0f;
        border_pts[1].pos.z = b.z;
        border_pts[0].c.r = 1.0f;
        border_pts[0].c.g = 0;
        border_pts[0].c.b = 0;
        border_pts[1].c.r = 1.0f;
        border_pts[1].c.g = 0;
        border_pts[1].c.b = 0;
        dev->Begin(2);
        dev->Vertex(&border_pts[0]);
        dev->Vertex(&border_pts[1]);
        dev->Vertex(0);
    }
}

extern float g_push_margin;         // 0x5B4BF4 the smallest edge margin of the last side tests

// SideTestXZ (below) with a by pointer (its x and z read where used): 1 if c is nearer to a + (dz, -dx)
// than to a + (-dz, dx), (dx, dz) = a - b; the smallest margin kept in g_push_margin
inline int SideTestP(const Vec3 *a, const Vec3 *b, const Vec3 *c)
{
    float dz = a->z - b->z;
    float px = dz + a->x - c->x;
    float dx = a->x - b->x;
    float pz = a->z - dx - c->z;
    float d1 = (float)sqrt(pz * pz + px * px);
    float qx = a->x - dz - c->x;
    float qz = dx + a->z - c->z;
    float d2 = (float)sqrt(qz * qz + qx * qx);
    if (d1 < d2) {
        if (d2 - d1 < g_push_margin) g_push_margin = d2 - d1;
        return 1;
    }
    return 0;
}

struct Wheel {
    Node node;          // +0x000
    Vec3 ppos;          // +0x134
    Vec3 pprev;         // +0x140
    char pad14c[0x170 - 0x14C];
    float diameter;     // +0x170
    float unused174;    // +0x174
    float spin;         // +0x178
    char pad17c[0x1BAC - 0x17C];
};
// A point of the car's hull (0x20 bytes)
struct CarHullPoint {
    Vec3 pos;               // +0x00
    char pad0c[0x20 - 0x0C];
};
struct Car {
    Node node;                  // +0x0000
    Wheel wheels[4];            // +0x0134
    char pad6fe4[0x7008 - 0x6FE4];
    Vec3 drift;                 // +0x7008
    CarHullPoint hull[12];      // +0x7014
    Vec3 prev_pos;              // +0x7194
    Vec3 last_move;             // +0x71A0
    Vec3 ground_normal;         // +0x71AC
    Vec3 normal_hist[7];        // +0x71B8
    Matrix ground_rot;          // +0x720C
    Vec3 ground_push;           // +0x724C
    int unused7258;             // +0x7258
    Vec3 front_mid;             // +0x725C
    Vec3 rear_mid;              // +0x7268
    Vec3 front_mid_prev;        // +0x7274
    Vec3 rear_mid_prev;         // +0x7280
    int reverse;                // +0x728C (sizeof(CarSpec) 0x72B8: the new CarX sizes)
    void PhysicsStep(float steer, float push, float brake, int reverse);    // orig 0x402F20
};
#include "sprites.h"
struct CarSpec {
    struct Scene *scene;    // +0x00 the body's scene
    struct ObjectNode *body;    // +0x04 the re-skinned body
    int envmap;             // +0x08
    SpriteElem *glow_proto[3];  // +0x0C light glow sprite prototypes: front, rear, indicator
    Sprites *rear_lights;       // +0x18 tail lights, larger while the player brakes
    Sprites *front_lights;      // +0x1C
    Sprites *indicator_left;    // +0x20
    Sprites *indicator_right;   // +0x24
    Car car;            // +0x28
};
struct Mouse;
struct Joystick;
struct TrafficCar {
    CarSpec *car;       // +0x000
    int prev_section;   // +0x004
    int prev_point;     // +0x008
    int section;        // +0x00C
    int point;          // +0x010
    int computer;       // +0x014
    int opponent;       // +0x018
    float dist;         // +0x01C
    float unused20, unused24;
    float heading;      // +0x028 1 along the track, -1 against it
    float cruise;       // +0x02C
    float speed;        // +0x030
    float line;         // +0x034
    float line_target;  // +0x038
    float lane_t;       // +0x03C
    int unused40;       // +0x040
    int search_all;     // +0x044
    int base_speed;     // +0x048
    int on_road;        // +0x04C frames left treated as on the road (its flat height). Original bug, kept: the set-up's first
                        // GroundHeight reads it before it is set (on a restart: the last race's)
    int hint;           // +0x050 frames left without the edge's push (set over the lanes, at 10-35% of the road's width from the centre)
    int index;          // +0x054
    Node node;          // +0x058
    float envmap_scroll;    // +0x18C
    Vec3 nearest[2];    // +0x190 the two nearest track points (an array: the destructor runs the EH vector iterator)
    int nearest_idx[2]; // +0x1A8 their indices
    float q_dist;       // +0x1B0 cache key of PointAt / SectionAt
    float pos_dist;     // +0x1B4 cache key of LinePosAt (dist)
    int pos_line;       // +0x1B8 cache key of LinePosAt (line)
    int q_point;        // +0x1BC
    int q_section;      // +0x1C0
    int blink;          // +0x1C4
    int unused1c8;      // +0x1C8
    int unused1cc;      // +0x1CC
    int hit_phase;      // +0x1D0
    int hit_hard;       // +0x1D4
    int calm_frames;    // +0x1D8
    float damage;       // +0x1DC
    int car_type;       // +0x1E0 0-8; 6 is the coach
    int crashed;        // +0x1E4
    int mouse_x;        // +0x1E8
    Vec3 pos_cache;     // +0x1EC
    // the computer cars' smoothed direction. Original bug, kept: never set for the player's car, so its footprint
    // (Car_Footprint) is a point and Cars_Collide finds only the player's hull points inside the other car, not the
    // other way round
    Vec3 dir;           // +0x1F8
    int rank;           // +0x204
    int attached;       // +0x208
    int nearby;         // +0x20C not set by the constructor (original bug: read before it is written)
    int reverse;        // +0x210 player controllers: reverse gear. Original bug, kept: not set before the first control step,
                        // but the camera reads it while the race waits to start
    float prev_dist;    // +0x214
    int grounded_ms;    // +0x218
    float ctl_a;        // +0x21C player controllers: target speed
    float ctl_b;        // +0x220 steering
    float ctl_c;        // +0x224 brake (only the debug column shows it)

    TrafficCar(CarSpec *c, int idx, int base, int type);
    ~TrafficCar();
    void SetDist(float d);
    float TrackDist(const Vec3 *p);
    float UpdateDist();
    void UpdateIndicators();
    void Update(Keyboard *keyboard, int unused, Node *camera, float player_dist);
    int PointAt(float d);
    int SectionAt(float d);
    Vec3 LinePosAt(float d, int ln);
    Vec3 NearestOnLine(const Vec3 *p);
    void Recycle();
    void ResetControls();
    void ControlDigital(float left, float right, float accel, float brake);   // orig 0x4148D0
    void KeyDrive(Keyboard *keyboard);
    void ControlMouse(Mouse *m);
    void ControlJoystick(Joystick *joy);
    int Unknown415A50(int v);
};
TrafficCar *g_racers[33];        // 0x5B3F2C
extern int g_car_current;           // 0x5B4BE4

// orig 0x40C950: the push that keeps a car beside the limiter: the nearest point (x/z, under 2500; (31337, 1 or 2)
// markers set the side flag of the points after them) and the segments to its neighbours (a missing or marker neighbour
// is (-999999, 0, 0); flag 1 swaps the ends); for the first segment that (px, pz) is beside and within, its direction
// (flat, normalised, times the margin) turned by 90 degrees. Zero while the current car's hint is set. e's length is
// e.LenXZ(): as an inline call VC6 evaluates it before the operator- call on the right and spills it across that call,
// as the original; written as sqrt(...) VC6 makes the call first. VC6 steps one pointer through c for the loop and
// derives the other addresses from it; which address it steps follows the declaration order of a and b and how each use
// is spelled. b declared first and the edge read through a (a[1] - a[0]) give the original's choice, &c[k].z (a = it -
// 8, b = it + 4, k in ebx); a declared first stepped &c[k] itself, b first with *b - *a stepped &c[k + 1].
Vec3 TrackLimiter::Push(const Node *node, float px, float pz)
{
    if (g_racers[g_car_current]->hint > 0) return Vec3(0, 0, 0);
    float best = 2500.0f;
    int best_flag = 0, flag = 0, best_i = -1;
    int n = count;
    for (int i = 0; i < n; i++) {
        if (pts[i].x == 31337.0f) {
            if (pts[i].y == 1.0f) flag = 1;
            if (pts[i].y == 2.0f) flag = 2;
            continue;
        }
        if ((node->pos - pts[i]).LenXZ() < best) {
            best = (node->pos - pts[i]).LenXZ();
            best_flag = flag;
            best_i = i;
        }
    }
    if (best_i == -1) return Vec3(0, 0, 0);
    Vec3 c[3];
    if (best_i > 0 && pts[best_i - 1].x != 31337.0f) c[0] = pts[best_i - 1];
    else c[0] = Vec3(-999999.0f, 0, 0);
    c[1] = pts[best_i];
    if (best_i < n && pts[best_i + 1].x != 31337.0f) c[2] = pts[best_i + 1];
    else c[2] = Vec3(-999999.0f, 0, 0);
    Vec3 p(px, 0, pz);
    if (best_flag == 1) {
        Vec3 t;
        t = c[0];
        c[0] = c[2];
        c[2] = t;
    }
    for (int k = 0; k < 2; k++) {
        Vec3 *b = &c[k + 1], *a = &c[k];
        g_push_margin = 999999.0f;
        if (a->x == -999999.0f || b->x == -999999.0f) continue;
        if (!SideTestP(a, b, &p)) continue;
        Vec3 e = a[1] - a[0];
        e.y = 0;
        bool within = e.LenXZ() > (*b - p).LenXZ() && e.LenXZ() > (*a - p).LenXZ();
        if (within) {
            e.Normalise();
            float m = (float)fabs(g_push_margin);
            e = e * m;
            return Vec3(e.z, 0, -e.x);
        }
    }
    return Vec3(0, 0, 0);
}

// orig 0x40CF00: the car's ground rectangle: half its wheelbase (wheel 0 to 2) along the heading x1.5 and half its
// track (wheel 0 to 1) across x1.3, corners front-right, front-left, back-left, back-right, y 0. Only operator+ may
// throw here (the EH state stores come before its calls only); the car through tc throughout (a local for it moves
// the registers)
void Car_Footprint(TrafficCar *tc, Vec3 *out)
{
    Vec3 centre(tc->car->car.node.pos);
    float hl = (tc->car->car.wheels[2].node.pos - tc->car->car.wheels[0].node.pos).LenXZ() * 0.5f;
    float hw = (tc->car->car.wheels[1].node.pos - tc->car->car.wheels[0].node.pos).LenXZ() * 0.5f;
    Vec3 f = Normalized(tc->dir);
    Vec3 side(f.z, f.y, -f.x);
    f.Set(f * 1.5f);
    side.Set(side * 1.3f);
    out[0] = centre + f * hl + side * hw;
    out[1] = centre + f * hl - side * hw;
    out[2].Set(centre - f * hl - side * hw);
    out[3].Set(centre - f * hl + side * hw);
    out[0].y = 0;
    out[1].y = 0;
    out[2].y = 0;
    out[3].y = 0;
}

// 1 if c is nearer to the point a + (dz, -dx) than to a + (-dz, dx), (dx, dz) = a - b, in the x/z plane; the smallest
// margin seen is kept in g_push_margin. The out-of-line one is orig 0x420960 (in GameMain's part)
int SideTest(const Vec3 *a, const Vec3 *b, const Vec3 *c);           // orig 0x420960
// The same test inlined with a's x and z passed as floats: the only form that gives the original's operand order
// (pointers to all three put a's loads first in the sums, three floats for each point reverse the differences)
inline int SideTestXZ(float ax, float az, const Vec3 *b, const Vec3 *c)
{
    float dz = az - b->z;
    float px = dz + ax - c->x;
    float dx = ax - b->x;
    float pz = az - dx - c->z;
    float d1 = (float)sqrt(pz * pz + px * px);
    float qx = ax - dz - c->x;
    float qz = dx + az - c->z;
    float d2 = (float)sqrt(qz * qz + qx * qx);
    if (d1 < d2) {
        if (d2 - d1 < g_push_margin) g_push_margin = d2 - d1;
        return 1;
    }
    return 0;
}

// orig 0x40D180 (this unused): the push that moves pos out of the car's footprint: the direction from the car to pos
// (flat) times the smallest edge margin; zero without a car, beyond 200 or outside the rectangle. Three edges
// through the inline test, the closing one through the out-of-line SideTest (as the original calls it); with one
// inline for all four VC6 expands all four
Vec3 TrackLimiter::PushOut(TrafficCar *tc, Vec3 pos)
{
    if (!tc) return Vec3(0, 0, 0);
    if ((tc->car->car.node.pos - pos).LenXZ() > 200) return Vec3(0, 0, 0);
    Vec3 corner[4];
    Car_Footprint(tc, corner);
    Vec3 res(0, 0, 0);
    g_push_margin = 999999.0f;
    if (SideTestXZ(corner[0].x, corner[0].z, &corner[1], &pos) &&
        SideTestXZ(corner[1].x, corner[1].z, &corner[2], &pos) &&
        SideTestXZ(corner[2].x, corner[2].z, &corner[3], &pos) && SideTest(&corner[3], &corner[0], &pos)) {
        Vec3 d = pos - tc->car->car.node.pos;
        d.y = 0;
        d.Normalize();
        res.Set(d * (float)fabs(g_push_margin));
    }
    return res;
}

// ---- carnormals (orig 0x40D4F0)
// Matching decompilation: the car bodies' angle-weighted normals (orig 0x40D4F0).

inline float Dot(const Vec3 &a, const Vec3 &b) { return a.y * b.y + a.z * b.z + a.x * b.x; }

#include "meshvertex.h"
#include "meshface.h"
#include "mesh.h"
#include "objectnode.h"

// orig 0x40D4F0: every vertex normal the sum of its faces' normals, each weighted by the corner's angle (acos of the
// dot of the two edge directions), then normalised with the checks. By the cast angle in parentheses,
// ((float)acos(...)): without them the face normal's address came after the product's return slot. The faces indexed
// (two induction pointers in the original), the angle passed straight to the product (no local), the dot of e2 and e1
// with y's term before z's in its source
void Object_CalcAngleNormals(ObjectNode *obj)
{
    Mesh *mesh = obj->mesh;
    int i;
    for (i = 0; i < mesh->nverts; i++) mesh->verts[i].normal.x = mesh->verts[i].normal.y = mesh->verts[i].normal.z = 0;
    for (int j = 0; j < mesh->nfaces; j++) {
        MeshFace *f = &mesh->faces[j];
        for (int k = 0; k < f->n; k++) {
            int n = f->n;
            Vec3 e1 = Normalized(f->v[(n + k - 1) % n]->pos - f->v[k]->pos);
            Vec3 e2 = Normalized(f->v[(k + 1) % n]->pos - f->v[k]->pos);
            f->v[k]->normal = f->v[k]->normal + f->normal * ((float)acos(Dot(e2, e1)));
        }
    }
    for (i = 0; i < mesh->nverts; i++) mesh->verts[i].normal.NormalizeInline();
}

// ---- envmap (orig 0x40D6F0)
// Matching decompilation: the car body's environment-map uvs (orig 0x40D6F0).
//
// Two matrix types (from the EH map: of the eight matrices only T, A, B and the inverse are destroyed by calls): the
// car code's with an inline empty destructor (MatrixV: the translations and the intermediate products) and the 3DGE's
// with an out-of-line one (EnvMatrix: its transpose and inverse). The product's result type follows its argument, so
// Matrix has the product for each (the linker folded them into 0x409740).

// Envmap's matrix values: MathMatrix as the object's first user of its destructor sees it (possibly throwing; the
// original's later functions call the same destructor as non-throwing)
struct EnvMatrix : Matrix {
    ~EnvMatrix();                                           // orig 0x409480 (empty; folded)
};
// The math module's matrix values (an out-of-line empty constructor and destructor, the folded 0x409470/0x409480)
struct MathMatrix : Matrix {
    MathMatrix();                                           // orig 0x409470 (empty; folded)
    ~MathMatrix() throw();                                  // orig 0x409480 (empty; folded)
    MathMatrix operator*(const Matrix &b) const throw();    // orig 0x409740 (folded)
};
MatrixV TranslationMatrix(const Vec3 &t);                   // orig 0x4098E0
EnvMatrix TransposeOf(const Matrix &a);                     // orig 0x45E940 (3DGE)
EnvMatrix InverseOf(const Matrix &a);                       // orig 0x45E7D0 (3DGE)

// A vector built by the out-of-line three-float constructor (orig 0x409490, intro.cpp's code, which the original
// calls here as possibly throwing: the EH state store comes before the call, ax's after it). Vec3's own
// three-float constructor is inline, and VC6 expands it at any count (80 constant constructions in this function
// all expanded), so the call is another function's: GameMain's calls, which the original treats as non-throwing,
// are a third declaration of the same code
struct Vec3c : Vec3 {
    Vec3c(float ax, float ay, float az);                    // orig 0x409490
};

// orig 0x40D6F0: each vertex's normal through m * transpose(rot) and its position through m * translate(offset) *
// translate(-pos) * inverse(rot); up and x, each scaled by 1 minus its dot with the normalised position p (original
// bug, kept: the component along p was probably meant to be removed, up - p * dot; so the two never turn with p, and
// the reflection's size changes with the direction), and the normal's dots with these two, as (d + 1) / 2, are the
// vertex's uv, then copied into every face corner's uv set `uvset` (v shifted by voff). The matrix part, the EH map and
// the state stores are the original's (ax through Vec3c); the dots' redundant parentheses give the `this` loads for `up
// * d` and `ax * d` after the return slot's push and the loop's pointer step before the last fmul. Indexed loops (a
// pointer stepped by the loop puts it before the count test)
void Object_EnvMapUV(const Matrix *m, const Vec3 *offset, ObjectNode *obj, const Node *node, int uvset, float voff)
{
    EnvMatrix T = TransposeOf(node->rot);
    EnvMatrix A = *m * T;
    EnvMatrix B = *m * TranslationMatrix(*offset) * TranslationMatrix(-node->pos) * InverseOf(node->rot);
    Mesh *mesh = obj->mesh;
    for (int i = 0; i < mesh->nverts; i++) {
        MeshVertex *v = &mesh->verts[i];
        Vec3 n = v->normal * A;
        Vec3 p = v->pos * B;
        p.Normalize();
        Vec3 up(0, 1, 0);
        Vec3c ax(1, 0, 0);
        // redundant parentheses (from macros, perhaps): VC6 counts their nodes in its value numbering; two pairs on the
        // first dot and one on the second match
        up.Set(up - up * ((p.Dot(up))));
        ax.Set(ax - ax * (p.Dot(ax)));
        v->sx = (n.Dot(ax) + 1.0f) * 0.5f;
        v->sy = (n.Dot(up) + 1.0f) * 0.5f;
    }
    for (int j = 0; j < mesh->nfaces; j++) {
        MeshFace *f = &mesh->faces[j];
        for (int k = 0; k < f->n; k++) f->uv[uvset][k].AssignOut(Vec2(f->v[k]->sx, voff + f->v[k]->sy));
    }
}

// ---- sections (orig 0x40DA30)
// Matching decompilation: the track sections (orig 0x40DA30-0x40F96F).

#include "eulermatrix.h"
// The point loops' frame matrix: an inline empty destructor (an EH state, never called)
struct FrameMatrix : Matrix {
    ~FrameMatrix() {}
    void operator=(const Matrix &a) { AssignT(a); }
    void operator*=(const EulerMatrix &b) { MathMatrix t = *this * b; *this = t; }
};
EulerMatrix FromEuler(float x, float y, float z);           // orig 0x45E0E0
MathMatrix EulerRotation(float x, float y, float z);        // orig 0x45E0E0 (the same function, folded)
Matrix MatrixFromEuler(float x, float y, float z);          // orig 0x45E0E0 (traffic's: a plain matrix)
Vec3 Cross(const Vec3 &a, const Vec3 &b) throw();           // orig 0x409640
MathMatrix ScaleMatrix(float sx, float sy, float sz) throw();   // orig 0x409890 (intro.cpp's; its result destroyed out of line)
MathMatrix FromAxisAngle(const Vec3 &axis, float angle);    // orig 0x45E220 (3DGE)
inline void Vec3::MulInline(const Matrix &a)
{
    *this = Vec3(x * a.m[0][0] + y * a.m[1][0] + z * a.m[2][0] + a.m[3][0],
                 x * a.m[0][1] + y * a.m[1][1] + z * a.m[2][1] + a.m[3][1],
                 x * a.m[0][2] + y * a.m[1][2] + z * a.m[2][2] + a.m[3][2]);
}
ObjectNode *CloneMesh(const ObjectNode *src);               // orig 0x401E90 (car.cpp)
// The 3DGE's scene (a node, 0x170 bytes)
struct Scene : Node {
    Vec3 fog;               // +0x134
    int fog_mode;           // +0x140
    char pad144[0x150 - 0x144];
    Vec3 ambient;           // +0x150
    char pad15c[0x170 - 0x15C];
    ~Scene();
    Scene();                                                // orig 0x45EA70
    int Update();                                           // orig 0x45EB00
    int Cull(CameraNode *camera);                           // orig 0x45F1B0
    int Draw(Device *dev, CameraNode *camera);              // orig 0x45F2B0
};
// A loaded scene (the 3DS loader's base)
struct SceneLoader {
    int failed;             // +0x04
    char pad08[0x10 - 8];
    Scene *scene;           Scene *GetScene() { return scene; }   // +0x10 the scene's root; read through the inline accessor
    char pad14[0x44 - 0x14];
    TexCache *textures;     // +0x44
    virtual ~SceneLoader();
    int ObjectCount();                                      // orig 0x461620
    ObjectNode *GetObject(int i);                           // orig 0x461630
    struct CameraNode *GetCamera(int i);                    // orig 0x4615E0
};
// A track section (0x398 bytes)
struct TrackSection : Node {
    char pad134[0x138 - 0x134];
    SectionTemplate *tmpl;  // +0x138
    ObjectNode *model;      ObjectNode *GetModel() { return model; }   // +0x13C; GameMain's first material loop reads it
                            // through the accessor
    Vec3 ends[2];           // +0x140 its start and end points, relative to pos
    Vec3 dirs[2];           // +0x158
    Vec3 offset;            // +0x170 only type 5 has one; nothing uses it
    TrackSection *next;     // +0x17C the section this one is attached behind
    TrackSection *prev;     // +0x180 the section attached behind this one
    TrackLimiter *limiter;  // +0x184
    int attached;           // +0x188
    float height;           // +0x18C
    Vec3 pts[40];           // +0x190 centre points
    Vec3 bend;              // +0x370
    int placed;             // +0x37C
    float verge_slope;      // +0x380 how fast the ground rises off the road
    float road_width;       // +0x384 the full width; the road ends at half of it from the centre line
    int type;               // +0x388
    int has_rain;           // +0x38C
    int failed;             // +0x390
    int unused394;          // +0x394
    TrackSection();
    TrackSection(int a, int b, int c, int d);
    virtual ~TrackSection();
    void ClearFailed(int a, int b, int c, int d);
    Node *FindNode(Node *first, const char *name);
    int IsReady();
    int IsFailed();
    int UploadTextures(Device *dev);
    void SetHeight(float h);
    int Attach(TrackSection *other);
    void Propagate();
    void Rotate(const Matrix &m);
    int Place(Vec3 &dir, float h0, float h1);
    void Unload();
    void Init(SectionTemplate *t, int type, int index);
};

inline void Units(Vec3 &v)
{
    float l = (float)sqrt(LenSq(v));
    if (l == 0) {
        v.x = v.y = v.z = 0;
    } else {
        v *= 1.0f / l;
        if ((float)sqrt(LenSq(v)) <= 0) v.x = v.y = v.z = 0;
        if ((float)sqrt(LenSq(v)) > 2) v.x = v.y = v.z = 0;
    }
}

// t = clamp(x / L, 0, 1)

#define BEND_T(t, px) \
    { \
        t = (px) / L; \
        if (t > 1.0f) t = 1.0f; \
        else if (t < 0) t = 0; \
    }

// The frame at t: rows (up x f, up, f), f the normalised lerp of start and bent in xz, times the Euler rotation

#define FRAME(R, f, t) \
        f.y = 0; \
        f.x = (bent.x - start.x) * t + start.x; \
        f.z = (bent.z - start.z) * t + start.z; \
        Units(f); \
        FrameMatrix R; \
        R.SetScale(1.0f, 1.0f, 1.0f); \
        R.Row(2) = f; \
        R.Row(1) = Vec3(0, 1.0f, 0); \
        R.Row(0) = Cross(R.Row(1), R.Row(2)); \
        R *= FromEuler(0, -1.5707964f, 0);

// orig 0x40DA30. The vector members are built with the EH vector constructor iterator (Vec3's out-of-line copies
// 0x409470/0x409480); their EH states give the member order. Zeroing bend and offset member by member puts the
// vtable store after them; a zero vector assigned to both keeps it first, as in the original.
TrackSection::TrackSection()
{
    Vec3 z;
    z.x = 0;
    z.y = 0;
    z.z = 0;
    bend = z;
    scene = 0;
    unused394 = 0;
    placed = 0;
    offset = z;
    next = 0;
    limiter = 0;
    prev = 0;
    failed = 1;
}

// orig 0x40DB20 (no callers): only limiter and failed are cleared; the arguments go to ClearFailed, which ignores them
TrackSection::TrackSection(int a, int b, int c, int d)
{
    limiter = 0;
    ClearFailed(a, b, c, d);
}

// orig 0x40DBF0
TrackSection::~TrackSection()
{
    if (limiter) {
        delete limiter;
        limiter = 0;
    }
}

// orig 0x40DCB0 (cdecl): the first node among first, its next siblings and (depth first) their children whose name
// starts with name (ignoring case)
Node *FindNode(Node *first, const char *name)
{
    for (Node *n = first; n; n = n->next) {
        if (!strnicmp(name, n->name.c_str(), strlen(name))) return n;
        Node *r = FindNode(n->child, name);
        if (r) return r;
    }
    return 0;
}

// orig 0x40DD10: the same as a member (nothing calls it but its own recursion, and `this` is not read)
Node *TrackSection::FindNode(Node *first, const char *name)
{
    for (Node *n = first; n; n = n->next) {
        if (!strnicmp(name, n->name.c_str(), strlen(name))) return n;
        Node *r = FindNode(n->child, name);
        if (r) return r;
    }
    return 0;
}

// orig 0x40DD70: the arguments are not used
void TrackSection::ClearFailed(int a, int b, int c, int d)
{
    failed = 0;
}

// orig 0x40DD80: a section template's model set-up: its Start and End joints relative to the object (a missing joint is
// reported), the object moved so that End is at the origin and turned so that Start lies along +x, then welded and
// scaled by 20 (the moves and turns repeated nobjects times, as in the original; the vertex centroid is computed and
// not used). Both clears through an inline Vec3::ZeroAll (the original keeps &node->pos in ebx from the start and
// clears joints[0] x, y, z through ebp before x's constructor; either clear alone gets one of the two registers and
// loses the other), the mesh read after sum's constructor (its load sits after sum's zero stores), and the dot in a
// float of its own (`float d = ...;` keeps the original's fst of the dot before acos; assigned to `a`, the store is
// killed by the next one). The d1-d3 copies are a stand-in: they compile to nothing, but the count of float symbols
// created at that point decides the second pass's term order (0 or 4 more give the original's z, x, y, but 4 changes
// GameMain; 1, 2, 5, 6 give x, y, z, and 3 gives y, z, x; where d is declared and dead reads change nothing). Also
// matching: `float c = d; float e = c; a = acosf(e);` (acosf's float parameter counts) and the copies declared at the
// top. VC6 orders a sum of products itself (36 term and operand orders of the second pass's sums compile alike), in an
// order that follows the sums compiled before it: DotI grouped as x + (z + y) gives the second pass the original's z,
// x, y (Vec3::DotI is used only here). `float a = 0;` is declared at the top and assigned later: the dead initialiser
// compiles to nothing but reorders the sums (tried again on 2026-12-30: other code without it). The count goes through
// a named float (the original stores it over nv), the vertices through a pointer (the original computes &verts[i] once
// and stores through it).
void SectionTemplate_Prepare(SectionTemplate *p)
{
    float a = 0;
    ObjectNode *node = p->object;
    Vec3 saved(node->pos);
    Vec3 sum(0, 0, 0);
    Mesh *mesh = node->mesh;
    int nv = mesh->nverts;
    for (int i = 0; i < nv; i++) sum.Set(sum + mesh->verts[i].pos);
    float fn = (float)nv;
    sum.Set(sum / fn);
    Node *j = FindNode(p->loader->GetScene(), "Start");
    if (!j) {
        cout << ": No Start joint!" << endl;
        return;
    }
    p->joints[1] = j->pos - saved;
    j = FindNode(p->loader->GetScene(), "End");
    if (!j) {
        cout << ": No End joint!" << endl;
        return;
    }
    p->joints[0] = j->pos - saved;
    node->pos.ZeroAll();
    for (int pass = 0; pass < p->nobjects; pass++) {
        Mesh *m = p->object->mesh;
        for (int i = 0; i < m->nverts; i++) {
            MeshVertex *v = &m->verts[i];
            v->pos = v->pos - p->joints[0];
        }
        m->CalcNormals();
        m->CalcBounds();
    }
    Vec3 *j1 = &p->joints[1];
    *j1 = *j1 - p->joints[0];
    p->joints[0].ZeroAll();
    Vec3 x(1.0f, 0, 0);
    Vec3 axis;
    {
        Vec3 o(0, 0, 0);
        axis.SetCross(x - o, *j1 - o);
    }
    axis.NormalizeLS();
    float d = x.DotI(Normalized(*j1));
    float d1 = d;       // d1-d3: stand-in copies, see above
    float d2 = d1;
    float d3 = d2;
    a = (float)acos(d3);
    MathMatrix m = FromAxisAngle(axis, a);
    {
        Vec3 t;
        t.Set(m.m[2][0] * j1->z + m.m[1][0] * j1->y + m.m[0][0] * j1->x + m.m[3][0],
              m.m[2][1] * j1->z + m.m[1][1] * j1->y + m.m[0][1] * j1->x + m.m[3][1],
              m.m[2][2] * j1->z + m.m[1][2] * j1->y + m.m[0][2] * j1->x + m.m[3][2]);
        j1->Set(t);
    }
    int count = p->nobjects;
    for (pass = 0; pass < count; pass++) {
        ObjectNode *o = p->object;
        Mesh *msh = o->mesh;
        for (int i = 0; i < msh->nverts; i++) {
            Vec3 t;
            Vec3 &v = msh->verts[i].pos;
            t.Set(m.m[2][0] * v.z + m.m[0][0] * v.x + m.m[1][0] * v.y + m.m[3][0],
                  m.m[2][1] * v.z + m.m[0][1] * v.x + m.m[1][1] * v.y + m.m[3][1],
                  m.m[2][2] * v.z + m.m[0][2] * v.x + m.m[1][2] * v.y + m.m[3][2]);
            v.Set(t);
        }
        msh->CalcNormals();
        o->Prepare();
    }
    for (pass = 0; pass < count; pass++) {
        ObjectNode *o = p->object;
        o->mesh->Weld(0.001f);
        o->mesh->Scale(20.0f);
        o->pos.Set(o->pos * 20.0f);
        o->pivot.Set(o->pivot * 20.0f);
        o->mesh->CalcNormals();
        o->Prepare();
    }
}

// The original's code after Dot is the object's COMDAT part (no /Gy): ??_GTrackSection, operator/, operator*=,
// ??_GScenery, Lerp, ??_GLight, ~Light, SetRotation, ??_GSaveData, i.e. these helpers were inline functions whose
// copies VC6 emitted with the first caller that did not expand them (Prepare, Place, Cars_Collide, game main). VC6
// emits a copy right after its first non-expanding caller (in definition order among one caller's copies; compiler-
// generated ones in the order they are first needed), and caps inline growth in proportion to the calling function's
// own size, stopping in source order once it is used up. Written inline as such, Place expands operator*= and
// Cars_Collide Lerp, so the original's Place and Cars_Collide had less allowance left at those calls than these
// sources: operator*= and Lerp carry 1200 empty statements as a stand-in (Lerp becomes a call in Cars_Collide at
// 200-300 of them, operator*= in Place at 400; with 700 or 1000 in only one of the two GameMain comes out differently,
// with 700 in both operator*=). Game main has used its allowance up where it calls SetRotation and the light
// destructors. The whole tail in the original's order, see Light, DirLight and SetRotation further down.
// orig 0x420A60
inline Vec3 Vec3::operator/(float s) const
{
    return *this * (1.0f / s);
}

// orig 0x40E320: the section's own scene (under the section, placed as the template's scene root) with a copy of the
// template's model, its limiter, and the 40 centre points from start to end; everything x20 (but the limiter points' y,
// which is 0 in all of them, and x, the way along the section, by the length of its line x0.01). Type 5 gets a point
// (65, 0, -13) in offset, which nothing uses (Place would bend it along, but works only on the curved types 0 and 7).
// With the matrix copy's destination row through a pointer. The copy through an inline member (Matrix's operator= is
// the out-of-line 0x409700 that Rotate calls; an inline one breaks Rotate), the centre points through an inline Lerp
// (written out with a float local for the fraction, that gets a stack slot), bend zeroed first, the scale along the
// section in parentheses
void TrackSection::Init(SectionTemplate *t, int type, int index)
{
    bend = Vec3(0, 0, 0);
    unused394 = 1;
    failed = 1;
    scene = 0;
    next = 0;
    limiter = 0;
    prev = 0;
    offset = Vec3(0, 0, 0);
    this->type = type;
    tmpl = t;
    scene = new Scene;
    scene->AttachTo(this);
    Node *root = tmpl->loader->GetScene();
    scene->pos = root->pos;
    scene->rot.Copy(root->rot);
    model = CloneMesh(tmpl->object);
    model->AttachTo(scene);
    limiter = new TrackLimiter(type, index);
    if (!limiter) {
        cout << "Nomem: limiter." << endl;
        return;
    }
    ends[0] = tmpl->joints[0];
    ends[1] = tmpl->joints[1];
    dirs[0] = Vec3(1, 0, 0);
    dirs[1] = Vec3(1, 0, 0);
    int i;
    for (i = 0; i < 40; i++) {
        Vec3 p;
        p.Lerp(ends[0], ends[1], i * 0.025f);
        pts[i] = p * 20.0f;
    }
    ends[1].Set(ends[1] * 20.0f);
    ends[0].Set(ends[0] * 20.0f);
    for (i = 0; i < limiter->count; i++) {
        if (limiter->pts[i].x == 31337.0f) continue;
        limiter->pts[i].x = ((ends[1] - ends[0]).LenXZ() / 100.0f) * limiter->pts[i].x;   // a division: the reciprocal's own constant (orig 0x475A14), not 0.01f's
        limiter->pts[i].z *= 20.0f;
    }
    if (type == 5) offset = Vec3(65, 0, -13);
    failed = 0;
}

// orig 0x40E680 (no callers found): undoes the set-up (detaches the scene, deletes the limiter, unlinks, resets the
// rotation). The model's clone and the scene are kept. It fits only a section as Init left it: AttachTo later sets
// scene to the race's scene, which Detach would leave alone.
void TrackSection::Unload()
{
    scene->Detach();
    next = 0;
    if (limiter) {
        delete limiter;
        limiter = 0;
    }
    prev = 0;
    bend.x = 0;
    bend.y = 0;
    bend.z = 0;
    rot.SetScale(1.0f, 1.0f, 1.0f);
    scene = 0;
    placed = 0;
    unused394 = 1;
    failed = 1;
}

// orig 0x40E710 (not called)
int TrackSection::IsReady()
{
    return failed == 0;
}

// orig 0x40E720
int TrackSection::IsFailed()
{
    return failed != 0;
}

// A row vector times a matrix, as Place's three point loops share it. The y and z rows are flat, y first; the x row's
// group (z + y) keeps its order in all three loops.
inline void Vec3::TransformInline(const Matrix &a)
{
    Vec3 t;
    t.Set((z * a.m[2][0] + y * a.m[1][0]) + x * a.m[0][0] + a.m[3][0],
          y * a.m[1][1] + z * a.m[2][1] + x * a.m[0][1] + a.m[3][1],
          y * a.m[1][2] + z * a.m[2][2] + x * a.m[0][2] + a.m[3][2]);
    Set(t);
}

// Stand-ins in Place: numbering and window padding, no code (see its notes)
#define PLACE_SYM(a) int a = n ? n : n;
#define PLACE_SYM8(a) PLACE_SYM(a##0) PLACE_SYM(a##1) PLACE_SYM(a##2) PLACE_SYM(a##3) PLACE_SYM(a##4) PLACE_SYM(a##5) \
    PLACE_SYM(a##6) PLACE_SYM(a##7)
#define PLACE_PAD(a) goto a; a:;
#define PLACE_PAD10(a) PLACE_PAD(a##0) PLACE_PAD(a##1) PLACE_PAD(a##2) PLACE_PAD(a##3) PLACE_PAD(a##4) PLACE_PAD(a##5) \
    PLACE_PAD(a##6) PLACE_PAD(a##7) PLACE_PAD(a##8) PLACE_PAD(a##9)

// orig 0x40E730: bends the straight section model into dir (in/out: flattened, normalised, scaled by the length): the
// mesh vertices (raised by the height change), the centre points, the limiter points and the offset, each through the
// frame at its x and then moved on by the straight end point times t; then the end point through the frame of the bent
// direction, added to the straight one (so a section with a slight bend is nearly twice as long as its template), and
// the chain behind re-placed. The passes run the template's object count times over the same data; the vertex x scan at
// the start writes locals nobody reads (VC6 keeps it).
// How it has to be written to give the original's code:
// - The offset and the end are multiplied by the out-of-line point-times-matrix 0x409590 (the MathMatrix overload,
//   which may throw; the one for a const Matrix & is declared throw()).
// - The vertex loop has no explicit guard; h1 - h0 is written inline and VC6 hoists it into the loop's guard.
// - The rows of TransformInline, which the three point loops share, are in the order found by trying.
// - The unwind map is the original's (23 states, the same parents) and so are the state stores: the point loops'
//   frame matrix has an inline empty destructor (FrameMatrix: a state, no call); the matrix copy 0x409700 may throw
//   (the frame's product temporary gets a state) while ~MathMatrix is throw() (no state store before its call);
//   the offset frame's up vector and the end frame's (0, 1, 0) are temporaries; bent and start are built by a
//   copy constructor that calls Set (their states stored after the call); FromEuler's temporary is destroyed by a
//   call in the offset and end frames (EulerRotation, the folded 0x45E0E0 with a MathMatrix result) but not in the
//   point loops (an inline destructor).
// - The pass loop rereads tmpl->nobjects (the scan loop before it has no calls and keeps it in a register).
// The limiter points move by end * 1.0f * t + pts[i], through AddInline; the mesh vertices keep pos + offset. Units
// calls the throw() LenSq (the original stores no EH state before those calls). More of what it took:
// - the point loops share one inline transform (TransformInline) and an inline += (AddInline): its `this` is one more
//   reference of the point's address, which then ranks above the limiter's pointer (esi and edi);
// - the frame's product is an inline *= whose named MathMatrix copy keeps FromEuler's temporary alive;
// - Units is an inline function.
// Stand-ins, no code: the original has more symbols before the second pass loop (35 PLACE_SYM: the address and sum
// orders follow the symbol numbers); and the x row's group is one scheduling entry too many in the limiter loop, where
// 80 PLACE_PADs (one less than a window of 81) put the window's end back.
int TrackSection::Place(Vec3 &dir, float h0, float h1)
{
    Vec3 &end = ends[1];
    float L = end.LenXZ();
    placed = 1;
    dir.y = 0;
    Units(dir);
    dir.Set(dir * L);
    Vec3 bent(dir);
    Vec3 start(end);
    float lo = L * 0.5f;
    float hi = lo;
    int n = tmpl->nobjects;
    int pass, i;
    for (pass = 0; pass < n; pass++) {
        Mesh *mesh = model->mesh;
        for (i = 0; i < mesh->nverts; i++) {
            float x = mesh->verts[i].pos.x;
            if (x < lo) lo = x;
            if (x > hi) hi = x;
        }
    }
    PLACE_SYM8(za) PLACE_SYM8(zb) PLACE_SYM8(zc) PLACE_SYM8(zd) PLACE_SYM(ze0) PLACE_SYM(ze1) PLACE_SYM(ze2)
    for (pass = 0; pass < tmpl->nobjects; pass++) {
        Mesh *mesh = model->mesh;
        for (i = 0; i < mesh->nverts; i++) {
            float t;
            BEND_T(t, mesh->verts[i].pos.x)
            Vec3 f;
            FRAME(R, f, t)
            mesh->verts[i].pos.TransformInline(R);
            mesh->verts[i].pos.Set(mesh->verts[i].pos + end * 1.0f * t);
            // (float)(sin(...)) with the call in parentheses: VC6 builds another tree than for (float)sin(...)
            mesh->verts[i].pos.y += ((float)(sin((t - 0.5f) * 3.1415927f)) + 1.0f) * (h1 - h0) * 0.5f;
        }
        mesh->CalcNormals();
        model->Prepare();
        for (i = 0; i < 40; i++) {
            Vec3 &p = pts[i];
            float t;
            BEND_T(t, p.x)
            Vec3 f;
            FRAME(R, f, t)
            p.TransformInline(R);
            pts[i].AddInline(end * 1.0f * t);
        }
        for (i = 0; i < limiter->count; i++) {
            if (limiter->pts[i].x != 31337.0f) {
                float t;
                BEND_T(t, limiter->pts[i].x)
                Vec3 f;
                FRAME(R, f, t)
                PLACE_PAD10(w0) PLACE_PAD10(w1) PLACE_PAD10(w2) PLACE_PAD10(w3)
                PLACE_PAD10(w4) PLACE_PAD10(w5) PLACE_PAD10(w6) PLACE_PAD10(w7)
                limiter->pts[i].TransformInline(R);
                limiter->pts[i].AddInline(end * 1.0f * t);
            }
        }
        if (offset.LenXZ() != 0) {
            float t;
            BEND_T(t, offset.x)
            Vec3 f;
            f.y = 0;
            f.x = (bent.x - start.x) * t + start.x;
            f.z = (bent.z - start.z) * t + start.z;
            Units(f);
            MathMatrix R;
            R.SetScale(1.0f, 1.0f, 1.0f);
            R.Row(2) = f;
            R.Row(1).Set(Vec3(0, 1.0f, 0));
            R.Row(0).Set(Cross(R.Row(1), R.Row(2)));
            R *= EulerRotation(0, -1.5707964f, 0);
            offset *= R;
            offset += end * 1.0f * t;
        }
    }
    MathMatrix F;
    F.SetScale(1.0f, 1.0f, 1.0f);
    F.Row(2).Set(Normalized(bent));
    F.Row(1).Set(Vec3().Set(0, 1.0f, 0));
    F.Row(0).Set(Cross(F.Row(1), F.Row(2)));
    F *= EulerRotation(0, -1.5707964f, 0);
    Vec3 old(end);   // the copy constructor (Set): its EH state after the call, as the original's
    end *= F;
    end += old * 1.0f;
    if (prev) prev->Rotate(F);
    return 0;
}

// orig 0x420A90 (the empty statements: see the note before operator/)
inline void Matrix::operator*=(const Matrix &b)
{
    EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100
    MatrixV t = MulV(b);
    Assign(t);
}

// orig 0x40F6B0: raises the model's mesh by h. The loop runs the template's object count times over the same model,
// so the offset is applied that many times.
// model is read in the loop and hoisted into its guard; a local copy before the loop loads it before the count test.
void TrackSection::SetHeight(float h)
{
    height = h;
    for (int i = 0; i < tmpl->nobjects; i++) {
        Mesh *mesh = model->mesh;
        for (int v = 0; v < mesh->nverts; v++) mesh->verts[v].pos.y = h + mesh->verts[v].pos.y;
        mesh->CalcNormals();
        model->Prepare();
    }
}

// orig 0x40F710: attaches this section behind other (both links must be free) and moves it there, and the
// sections behind it with it. Returns 0.
int TrackSection::Attach(TrackSection *other)
{
    if (next || other->prev) return 0;
    next = other;
    other->prev = this;
    pos = pos + (other->ends[1] + other->pos);
    if (prev) prev->Propagate();
    return 0;
}

// orig 0x40F790: moves each section along the prev chain to the end of the one it is attached behind. Original bug,
// kept: the early stop is the wrong way round, it asks whether the one in front starts at this one's end, which doesn't
// happen on a normal track, so the whole chain is always walked. Recursive: VC6 turns the tail call into the loop.
// Written as a loop (do-while, for, while), s and &s->pos came out in the other registers.
void TrackSection::Propagate()
{
    if (next->pos == pos + ends[1]) return;
    pos = next->pos + next->ends[1];
    if (prev) prev->Propagate();
}

// orig 0x40F820: rotates each section along the prev chain by m (its rotation and its end point) and moves it to the
// end of the one it is attached behind (the early stop is wrong as in Propagate).
// The product goes through a named matrix (its address is passed again, not the returned one). The order of the
// transform's sums follows the code before it: the end point inline (as 0x409590) or through a reference ordered
// y's and z's terms differently; only the reference to pos gives the original's. In the merged file the
// comparison's sum must go through Plus (operator+ as an out-of-line declaration), or the products are reordered.
void TrackSection::Rotate(const Matrix &m)
{
    TrackSection *s = this;
    do {
        Vec3 &p = s->pos;
        if (s->next->pos == p.Plus(s->ends[1])) return;
        Matrix t = s->rot * m;
        s->rot = t;
        p = s->next->pos + s->next->ends[1];
        s->ends[1].MulInline(m);
        s = s->prev;
    } while (s);
}

// orig 0x40F940
int TrackSection::UploadTextures(Device *dev)
{
    if (!dev) return 0;
    tmpl->textures->UploadAll(dev);
    return 1;
}

// ---- sky (orig 0x40F970)
// Matching decompilation: the sky dome and the sun (orig 0x40F970-0x40FF7F).

#include "image.h"
#include "texture.h"
struct Material {
    char pad00[0x14];
    Texture *texture;       // +0x14
    char pad18[0x20 - 0x18];
    Vec3 color;             // +0x20
    char pad2c[0x3C - 0x2C];
    int flags;              // +0x3C
    Material();                                             // orig 0x45BE90
    void SetAlphaMode(int mode);                            // orig 0x45BF80
    ~Material();                                            // orig 0x45BEF0
    void SetShade(int shade);                               // orig 0x45BF70
    void SetBlend(int src, int dst);                        // orig 0x45BF90
};
// The 3DS file loader (0x58 bytes)
struct Loader3DS : SceneLoader {
    char pad48[0x58 - 0x48];
    Loader3DS(const char *file, const char *texpath);       // orig 0x4640F0
    struct Node *FindByName(const char *name);              // orig 0x464250
    void SetFrame(float t);                                 // orig 0x464350
};
#include "lensflare.h"
extern FlareRecord g_sun_flares[8];

// The sky dome (ar.dat/sky/sky.3ds, its texture replaced by the picture for the time of day and weather, g_sky_names;
// the original's messages call the dome the ad)
struct Sky {
    SceneLoader *loader;    // +0x00
    CameraNode *camera;     // +0x04
    Scene *scene;           // +0x08
    Texture *tex;           // +0x0C the sky picture
    Sky(const char *picture);
    ~Sky();
    void UploadPicture(Device *dev);
    void Render(Device *dev, CameraNode *view);
};
// The sun and its lens flare
struct Sun {
    CameraNode *camera;     // +0x00
    Scene *scene;           // +0x04
    LensFlare *flare;       // +0x08
    Vec3 dir;               // +0x0C
    Sun(Device *dev, Node *occluder);
    ~Sun();
    void Render(Device *dev, CameraNode *view);
};

// orig 0x40F970: loads the dome, lowers it by 1.8, replaces its texture with the sky picture (every face unshaded),
// welds the mesh and makes the sky camera. The old texture is deleted, but its pointer stays in tex until the new one
// is stored. Original bug, kept: when the scene can't be loaded, scene, camera and tex are never set, and Render and
// the destructor use them.
// The explicit `if (tex)` before the delete (which tests again) makes the new texture's pointer win a register over the
// material slot's; without it the frame came out 4 bytes smaller.
Sky::Sky(const char *picture)
{
    loader = new Loader3DS("ar.dat/sky/sky.3ds", "ar.dat/sky/");
    if (!loader || loader->failed) {
        cout << "ad phailed" << endl;
    } else {
        Scene *sc = loader->GetScene();
        scene = sc;
        ObjectNode *obj = loader->GetObject(0);
        obj->pos = obj->pos - Vec3(0, 1.8f, 0);
        Mesh *mesh = obj->mesh;
        Material *mat = mesh->faces[0].material;
        tex = mat->texture;
        if (tex) delete tex;
        tex = new Texture(picture, 0x10, 1);
        if (!tex || tex->IsError()) cout << "SKYFILE DOWNLOAD PHAILED!" << endl;
        mat->texture = tex;
        for (int i = 0; i < mesh->nfaces; i++) mesh->faces[i].material->SetShade(0);
        mesh->Weld(0.01f);
        camera = new CameraNode;
        camera->AttachTo(sc);
        camera->SetNear(0.0001f);
        camera->SetFar(1000.0f);
    }
}

// orig 0x40FB90: deletes the loader and the picture (only if there is a loader)
Sky::~Sky()
{
    if (loader) {
        delete loader;
        loader = 0;
        delete tex;
        tex = 0;
    }
}

// orig 0x40FBC0
void Sky::UploadPicture(Device *dev)
{
    if (loader) {
        if (tex) tex->Upload(dev);
    } else {
        cout << "Vannuu! Aaa, no AD." << endl;
    }
}

// orig 0x40FC00: the sky camera takes the view's rotation and zoom and a small parallax offset
void Sky::Render(Device *dev, CameraNode *view)
{
    camera->rot.Copy(view->rot);
    camera->pos = (view->pos * 0.00142f).DivNT(20.0f);
    camera->SetZoom(view->GetZoom());
    dev->SetState(8, 0);
    scene->Update();
    scene->Cull(camera);
    scene->Draw(dev, camera);
    dev->Frame(1);
    dev->SetState(8, 1);
}

// orig 0x40FCE0: its own scene and camera (far 10000) and the lens flare (occlusion picked in occluder)
Sun::Sun(Device *dev, Node *occluder)
{
    scene = new Scene;
    camera = new CameraNode;
    camera->AttachTo(scene);
    camera->SetFar(10000.0f);
    flare = new LensFlare(occluder);
    flare->AttachTo(scene);
    flare->Load(g_sun_flares, 8, dev);
    dir.x = 1.0f;
    dir.y = 0.25f;
    dir.z = 0;
    flare->pos = Vec3(3000.0f, 700.0f, 0);
}

// orig 0x40FE00 (nothing is freed)
Sun::~Sun() {}

// orig 0x40FE10: places the flare 9000 units from the view along the sun's direction, flushes the world, then draws
// the sun's scene with the view's rotation, position and zoom, z-writes off
void Sun::Render(Device *dev, CameraNode *view)
{
    flare->pos = view->pos + dir * 9000.0f;
    dev->Frame(1);
    camera->rot.Copy(view->rot);
    camera->pos = view->pos;
    camera->SetZoom(view->GetZoom());
    dev->SetState(8, 0);
    scene->Update();
    scene->Cull(camera);
    scene->Draw(dev, camera);
    dev->SetState(8, 1);
}

// orig 0x40FF20 (cdecl, unreferenced): copies src's tightly packed rows into dst, which advances by its pitch
void CopyPackedRows(Image *dst, const Image *src)
{
    int row = dst->bytes_pp * dst->width;
    int pitch = dst->pitch;
    unsigned char *s = src->pixels;
    unsigned char *d = dst->pixels;
    for (int y = dst->height; y > 0; y--) {
        memcpy(d, s, row);
        d += pitch;
        s += row;
    }
}

// ---- trackgeo (orig 0x40FF80)
// Matching decompilation: two global Vec3 arrays and the x/z line helpers (orig 0x40FF80-0x41016F).

// The arrays' start-up code comes first in the file (orig 0x40FF80-0x41003F): per array a dynamic
// initialiser, the EH vector constructor iterator over it, the atexit registration and the vector destructor.
Vec3 g_avg_camera_history[17];            // 0x5B4AA0 the last positions GameMain averages to smooth the camera (it uses 16)
Vec3 g_floor_lookups[24];            // 0x5B3BA8 the ground-height lookup's cache

// orig 0x410040 (cdecl): the signed distance of p from the line a-b in the x/z plane; for a line along x or z,
// the distance on the other axis
// The original multiplies p->z by 1.0, the program-wide float constant (0x4751E8, VC6's __real@4@3fff8000000000000000,
// 171 references in ar.bin); VC6 folds every literal, cast, division and constant-expression form of it. A stand-in:
// kOne is declared here and defined nowhere; symbols.tsv maps it to 0x4751E8, so the link resolves it to the constant
// (tools/matching/objalias.py) and the code is the original's. p->z read into a local first gives the operand order
// (fld p->z, fmul the constant); as p->z * kOne VC6 loads the global first.
extern const float kOne;                                    // orig 0x4751E8: the float constant 1.0
float LineDistXZ(const Vec3 *p, const Vec3 *a, const Vec3 *b)
{
    if (a->x == b->x) return (float)fabs(a->x - p->x);
    if (a->z == b->z) return (float)fabs(a->z - p->z);
    float k = (b->z - a->z) / (b->x - a->x);
    float pz = p->z;
    return (a->z - k * a->x + k * p->x - pz * kOne) / (float)sqrt(k * k + 1.0f);
}

// orig 0x4100C0 (cdecl): the foot of the perpendicular from p on the line a-b in the x/z plane (y = 0)
Vec3 ProjectXZ(const Vec3 *p, const Vec3 *a, const Vec3 *b)
{
    if (a->x == b->x) return Vec3(a->x, 0, p->z);
    if (a->z == b->z) return Vec3(p->x, 0, a->z);
    float k = (b->z - a->z) / (b->x - a->x);
    float m = -1.0f / k;
    float c = a->z - k * a->x;
    float x = (p->z - m * p->x - c) / (k - m);
    return Vec3(x, 0, x * k + c);
}

// ---- height (orig 0x410170)
// Matching decompilation: the ground height under a car and the projection debug line (orig 0x410170-0x410BBF).

// A global of this file nothing refers to, with an empty inline constructor and destructor: its start-up code comes
// first in this part (orig 0x410170-0x4101AF). Its type is unknown: an empty class (one byte; the same start-up code
// as a Vec3) sits where its name puts it, in the alignment slack before g_route (0x49E294).
struct EmptyObject {
    EmptyObject() {}
    ~EmptyObject() {}
};
EmptyObject g_empty_obj_9E294;      // 0x49E294

extern TrackSection *g_sections[];  // 0x5B3CC8
extern int g_section_count;         // 0x47B5AC

extern int g_offroad;               // 0x5B4B78 the last height worked out in full was the verge's
struct TrackLine {
    float x, y, z;      // +0x00
    int section;        // +0x0C
    int unused[3];      // +0x10
    float dist;         // +0x1C
};
struct TrackPoint {
    TrackLine line[6];
};
float g_spline_t_pows[3];         // 0x49E288 the B-spline's t, t^2, t^3
TrackPoint g_route[5920];    // 0x49E298 (0x115800 bytes up to 0x5B3A98), 40 points per section

// orig 0x4101B0 (cdecl): the ground height at (x, z) for the current car. While the car is held on the road and its
// section is a straight one that Place never bent, the section's height; else a 24-entry cache; else a uniform cubic
// B-spline over the line-0 heights around the two nearest track points. Off the road the verge rises with the section's
// slope; on it the car's on-road and hint counters are set from the distance to the centre line. Original bug, kept:
// g_offroad is one for all cars and isn't set on an early return, so another car's look-up can switch the player's
// slowdown on the verge on or off. The four corners of a car's drawn shadow count as look-ups too (ShadowMat::Draw), so
// its counters and g_offroad come out otherwise with the software renderer, which draws none. Original bug, kept: next
// is cut to the table's end, not the track's, so at a shorter track's last point an empty entry (height 0) goes into
// the spline. What it took:
// - the query point is a temporary (its slot is reused by the (a - p) and (b - p) temporaries);
// - the section indices lo / 40 and hi / 40 are variables: the original keeps them in ebp and ebx (four registers
//   saved, 0 in ebx before that) and addresses g_sections[] by index;
// - the swap starts from hi (t = hi; hi = lo; lo = t), which puts lo in edi and hi in esi;
// - the heights are loaded in the order hi, lo, prev; next's is read once, from memory, inside the sum;
// - VC6 sorts the four terms of h, and those inside the last bracket, by their shape, so their order doesn't matter;
//   inside the first two brackets it does, and the last one needs its parentheses;
// - each cache store takes the entry's address with a post-increment, then tests the index;
// - pt is constructed, Vec3 pt(x, 0, z);
// - the steep verge adds its second product in a statement of its own;
// - the off-road result is a variable of its own (y; the plain branch sets y = h): the original keeps it on the FPU
//   stack into the cache store, and the on-road path then keeps its own epilogue.
float GroundHeight(float x, float z)
{
    if (g_racers[g_car_current]->on_road > 0 && g_sections[g_racers[g_car_current]->section]->placed == 0)
        return g_sections[g_racers[g_car_current]->section]->height - 3.55f;
    int ci = g_height_cache_i;
    for (int n = 0; n < 24; n++) {
        float dx = g_floor_lookups[ci].x - x;
        float dz = g_floor_lookups[ci].z - z;
        if (dx < 0) dx = -dx;
        if (dz < 0) dz = -dz;
        if (dx < 0.00001f && dz < 0.00001f) return g_floor_lookups[ci].y;
        if (--ci < 0) ci = 23;
    }
    Vec3 p = g_racers[g_car_current]->NearestOnLine(&Vec3(x, 0, z));
    Vec3 a(&g_racers[g_car_current]->nearest[0]);
    Vec3 b(&g_racers[g_car_current]->nearest[1]);
    float dlo = (a - p).LenXZ();
    float dhi = (b - p).LenXZ();
    int lo = g_racers[g_car_current]->nearest_idx[0];
    int hi = g_racers[g_car_current]->nearest_idx[1];
    if (hi < lo) {
        int t = hi;
        hi = lo;
        lo = t;
        float f = dlo;
        dlo = dhi;
        dhi = f;
    }
    int prev = lo - 1;
    int next = hi + 1;
    if (prev < 0) prev = 0;
    if (next > 5919) next = 5919;
    g_spline_t_pows[0] = dlo / (dhi + dlo);
    g_spline_t_pows[1] = g_spline_t_pows[0] * g_spline_t_pows[0];
    g_spline_t_pows[2] = g_spline_t_pows[1] * g_spline_t_pows[0];
    float yh = g_route[hi].line[0].y, yl = g_route[lo].line[0].y, yp = g_route[prev].line[0].y;
    float h = (3.0f * yl - yp - 3.0f * yh + g_route[next].line[0].y) * g_spline_t_pows[2] +
              (3.0f * yp - 6.0f * yl + 3.0f * yh) * g_spline_t_pows[1] + (3.0f * yh - 3.0f * yp) * g_spline_t_pows[0] +
              (4.0f * yl + yp + yh);
    h = h / 6.0f - 3.55f;
    if (g_racers[g_car_current]->on_road > 0) {
        Vec3 *c = &g_floor_lookups[g_height_cache_i++];
        c->x = x;
        c->y = h;
        c->z = z;
        if (g_height_cache_i >= 24) g_height_cache_i = 0;
        return h;
    }
    Vec3 pt(x, 0, z);
    Vec3 line[2];
    int sl = lo / 40, sh = hi / 40;
    line[0] = g_sections[sl]->pos + g_sections[sl]->pts[lo % 40] * g_sections[sl]->rot;
    line[1] = g_sections[sh]->pos + g_sections[sh]->pts[hi % 40] * g_sections[sh]->rot;
    float d = LineDistXZ(&pt, &line[0], &line[1]);
    if (d < 0) d = -d;
    TrackSection *s = g_sections[sl];
    float y;
    if (d > s->road_width * 0.9f) {
        y = (d - s->road_width * 0.5f) * s->verge_slope + h;
        y += (d - s->road_width * 0.9f) * (s->verge_slope + s->verge_slope);
        g_offroad = 1;
    } else if (d > s->road_width * 0.5f) {
        y = (d - s->road_width * 0.5f) * s->verge_slope + h;
        g_offroad = 1;
    } else {
        if (d < s->road_width * 0.15f) g_racers[g_car_current]->on_road = 30;
        else if (d < s->road_width * 0.2f) g_racers[g_car_current]->on_road = 20;
        else if (d < s->road_width * 0.3f) g_racers[g_car_current]->on_road = 10;
        else if (d < s->road_width * 0.4f) g_racers[g_car_current]->on_road = 3;
        if (d > s->road_width * 0.15f && d < s->road_width * 0.25f) g_racers[g_car_current]->hint = 15;
        else if (d > s->road_width * 0.1f && d < s->road_width * 0.35f) g_racers[g_car_current]->hint = 4;
        y = h;
        g_offroad = 0;
    }
    Vec3 *c = &g_floor_lookups[g_height_cache_i++];
    c->x = x;
    c->y = y;
    c->z = z;
    if (g_height_cache_i >= 24) g_height_cache_i = 0;
    return y;
}

// orig 0x410830 (cdecl, not called anywhere): finds the two section centre points nearest to pos (x/z) and, when
// the second is within 4000, draws a yellow vertical line 40 high at the foot of pos on the line through them.
// The two vertices are a local static (destroyed at exit by orig 0x410BA0). What it took:
// - w is declared and initialised in the loop: pos + pts[k] * rot is built in its slot.
// - The far case returns early, so p belongs to the function's own block and gets its own slot (in a sibling
//   block it would share w's).
// - The distances are a float[2] (best[0] gets the lower slot); each new w is copied into nearest[] after its
//   distance is taken, and best[1] = best[0] comes before nearest[1] = nearest[0].
void Debug_Nearest(Device *dev, CameraNode *cam, const Matrix *obj, Vec3 pos)
{
    float best[2];
    best[0] = 9999999.0f;
    best[1] = 9999999.0f;
    Vec3 nearest[2];
    for (int i = 0; i < g_section_count; i++) {
        for (int k = 0; k < 40; k++) {
            Vec3 w = g_sections[i]->pos + g_sections[i]->pts[k] * g_sections[i]->rot;
            float d = (w - pos).LenXZ();
            if (d < best[0]) {
                best[1] = best[0];
                nearest[1] = nearest[0];
                best[0] = (w - pos).LenXZ();
                nearest[0] = w;
            } else if (d < best[1]) {
                best[1] = (w - pos).LenXZ();
                nearest[1] = w;
            }
        }
    }
    if (best[1] > 4000.0f) return;
    Vec3 p = ProjectXZ(&pos, &nearest[0], &nearest[1]);
    dev->SetCameraMatrix(&cam->world);
    Perspective(dev, cam->zoom, 1.0f, cam->znear, cam->zfar);
    dev->SetObjectMatrix(obj);
    static GVertex marker_vtx[2];
    marker_vtx[0].pos = p;
    marker_vtx[1].pos.x = p.x;
    marker_vtx[1].pos.y = p.y + 40.0f;
    marker_vtx[1].pos.z = p.z;
    marker_vtx[0].c.r = 1.0f;
    marker_vtx[0].c.g = 1.0f;
    marker_vtx[0].c.b = 0;
    marker_vtx[1].c.r = 1.0f;
    marker_vtx[1].c.g = 1.0f;
    marker_vtx[1].c.b = 0;
    dev->Begin(2);
    dev->Vertex(&marker_vtx[0]);
    dev->Vertex(&marker_vtx[1]);
    dev->Vertex(0);
}

// ---- track (orig 0x410BC0)
// Matching decompilation: the track maths, off-track scenery and lane table builder (orig 0x410BC0-0x411AEF).

// The x/z length as a free function: right after the members are written it reloads z (the member LenXZ keeps it
// on the FPU stack)
inline float LenXZ(const Vec3 &v) { return (float)sqrt(v.x * v.x + v.z * v.z); }

// A kind of off-track scenery (0x21C bytes)
struct SceneryKind {
    char file[0x100];       // +0x000 e.g. "ar.dat/offside/house1.3ds"
    char texpath[0x100];    // +0x100 "ar.dat/textures/"
    int unused200;          // +0x200 (1 for the two signs)
    int orient;             // +0x204 1: turned to face along the road
    float spread;           // +0x208 random part of the distance from the middle of the road (x20, times the chaos number)
    float base;             // +0x20C fixed part (x20)
    float weight;           // +0x210 how often the scenery picks it
    float yoffs;            // +0x214 height above the road (x20)
    float raise;            // +0x218 the model's own height offset (x10)
};
extern SceneryKind g_scenery_kinds[14];
extern float g_chaos_seed;              // 0x47B5B0

// The track generator's random numbers, a chaotic sequence in [0, 1): GameMain seeds it with the mission's track seed,
// for a random race (seed 317) from the time-stamp counter. The scenery, the traffic and the rain use it too
inline float Chaos()
{
    g_chaos_seed = (float)fmod(g_chaos_seed, 100.0) * 1.7313767671585083f;
    return (float)fmod(g_chaos_seed, 1.0);
}

// Defined here (0x5B3B98): the file's start-up code at orig 0x410BC0-0x410BFF constructs and registers its
// (empty, inline) constructor and destructor
Vec3 g_track_across;                   // across the road at the last median lookup, from line 3 to line 2 (y = 0)

// Off-track scenery: a node with a loaded 3DS object (0x144 bytes, vtable 0x475A44)
struct Scenery : Node {
    Node *root;             // +0x134 the loaded scene's root (a child of this node)
    SceneLoader *loader;    // +0x138
    int attached;           // +0x13C
    int failed;             // +0x140
    Scenery(int kind, GVec at, GVec dir, float unused);
    virtual ~Scenery();
    int IsOk();
    int Failed();
    int UploadTextures(Device *dev);
};

extern int g_track_count;           // 0x5B4B94
extern int g_cur_section;        // 0x5B4BFC

// orig 0x410C00 (cdecl): the point on the median (half way between lines 2 and 3) at percent of the way through
// section (by line 2's distance), between the table points around it; the direction across the road, from line 3 to line 2
// (y = 0) goes to g_track_across. One Vec3 serves line 2 and then line 3. The target is computed from section
// itself: through the loop index the compiler shares their addresses.
Vec3 MidpointAt(int section, float percent)
{
    float target = (g_route[section * 40 + 39].line[2].dist - g_route[section * 40].line[2].dist) * percent * 0.01f
                   + g_route[section * 40].line[2].dist;
    int i;
    for (i = section * 40; i < (section + 1) * 40; i++)
        if (target < g_route[i].line[2].dist) break;
    i--;
    if (i < 0) i = 0;
    float frac;
    if (i >= g_track_count - 1)
        frac = 0;
    else
        frac = (target - g_route[i].line[2].dist) / (g_route[i + 1].line[2].dist - g_route[i].line[2].dist);
    Vec3 p;
    p.x = g_route[i].line[2].x;
    p.y = g_route[i].line[2].y;
    p.z = g_route[i].line[2].z;
    if (++i < g_track_count) {
        Vec3 b;
        b.x = g_route[i].line[2].x;
        b.y = g_route[i].line[2].y;
        b.z = g_route[i].line[2].z;
        p.Blend(b, frac);
    }
    Vec3 mid(&p);
    p.x = g_route[i - 1].line[3].x;
    p.y = g_route[i - 1].line[3].y;
    p.z = g_route[i - 1].line[3].z;
    if (i < g_track_count) {
        Vec3 b;
        b.x = g_route[i].line[3].x;
        b.y = g_route[i].line[3].y;
        b.z = g_route[i].line[3].z;
        p.Blend(b, frac);
    }
    g_track_across = mid - p;
    g_track_across.y = 0;
    return (p + mid) * 0.5f;
}

// orig 0x410DF0 (cdecl): the direction across the road at MidpointAt's last point (scenery is moved along it, away from
// the road)
Vec3 TrackAcross()
{
    return Vec3(&g_track_across);
}

// orig 0x410E20 (cdecl; name unknown): empty, called twice by the Scenery constructor
void Unknown410E20() {}

// orig 0x410E30: loads the kind's 3DS file and places it at a chaotic distance along dir from at, the middle of the
// road (dir is flipped on an odd random number); kinds with orient 1 face along the road. The last argument (the game
// passes the ground height) is not read. A failed load prints a message and leaves failed set.
// The kind index's step comes before the temporary's address once Chaos() is in parentheses. The reference r puts &rot
// (edi) before the ScaleMatrix call as in the original; used for every access it changes the register allocation, so
// only the assignment and Row(0) go through it.
// - at and dir are GVecs by value (EH states 0 and 1).
// - fwd is assigned member by member (integer copies), last member first.
// - ScaleMatrix's result is a MathMatrix, whose destructor is out of line (the folded 0x409480) and, like the matrix
//   functions, non-throwing: fwd gets no EH state.
// - The message ends with endl, as in car.cpp's CloneSkinned.
Scenery::Scenery(int kind, GVec at, GVec dir, float unused)
{
    root = 0;
    loader = 0;
    failed = 1;
    loader = new Loader3DS(g_scenery_kinds[kind].file, g_scenery_kinds[kind].texpath);
    if (!loader || loader->failed) {
        cout << "Could not load: " << g_scenery_kinds[kind].file << endl;
        return;
    }
    root = loader->GetScene();
    root->AttachTo(this);
    for (int i = 0; i < loader->ObjectCount(); i++) {
        loader->GetObject(i)->mesh->Weld(0.001f);
        loader->GetObject(i)->mesh->Scale(10.0f);
        loader->GetObject(i)->pos.y += g_scenery_kinds[kind].raise * 10.0f;
        loader->GetObject(i)->mesh->CalcNormals();
        loader->GetObject(i)->Prepare();
    }
    if (Race_Rand() & 1) dir.Set(dir * -1.0f);
    // (Chaos()) in parentheses (a macro's, perhaps): VC6 then schedules the index step as the original
    pos = at + dir * (((Chaos()) * g_scenery_kinds[kind].spread + g_scenery_kinds[kind].base) * 20.0f);
    Unknown410E20();
    pos.y += g_scenery_kinds[kind].yoffs * 20.0f;
    Unknown410E20();
    if (g_scenery_kinds[kind].orient == 1) {
        Vec3 fwd;
        fwd.z = -dir.x;
        fwd.y = dir.y;
        fwd.x = dir.z;
        Matrix &r = rot;
        r = ScaleMatrix(1.0f, 1.0f, 1.0f);
        rot.Row(2) = fwd;
        rot.Row(1) = Vec3(0, 1.0f, 0);
        r.Row(0) = Cross(rot.Row(1), rot.Row(2));
    }
    failed = 0;
}

// orig 0x411170
Scenery::~Scenery() {}

// orig 0x411180 (not called anywhere)
int Scenery::IsOk()
{
    return !failed;
}

// orig 0x411190
int Scenery::Failed()
{
    return failed;
}

// orig 0x4111A0 (not called anywhere): uploads the object's textures to the device
int Scenery::UploadTextures(Device *dev)
{
    if (!dev) return 0;
    loader->textures->UploadAll(dev);
    return 1;
}

// orig 0x4111D0 (cdecl, called once by game main at race load): the lane table. For each section's 40 centre points
// (section position + point * rotation): the six lines at -9.2, -6, -2.9, +2.9, +6, +9.2 (x20) along the normalised x/z
// perpendicular of the step from the previous point, placed at the step's midpoint, the height blended between this
// section's and the next one's by a half sine, and the distance so far (x0.05). The first step starts at pos - pts[0] *
// rot (a minus, as in the original). The blend restarts per section and is clamped at 0, so it covers 0..0.9625.
// Original bug, kept: for a point equal to the one before, the previous step is taken without turning it, so the lines
// would lie along the road. In the game only the first point has a step of 0, and there the fallback applies.
// - prev and prev_step are the prologue's first vector and the zero vector: separate locals there swap their slots
//   with the loop's (VC6 weighs a slot by its references; p, assigned six times, outweighs a fresh prev).
// - The clamped blend t and the height y are two floats (one variable puts k and its x12 copy in swapped slots).
// - The lanes index g_route directly and store x, y, z in that order: through a TrackLine pointer the loop pointer
//   is based on z instead of y.
void Track_Build()
{
    Vec3 cur, perp, step;
    Vec3 prev = g_sections[0]->pos - g_sections[0]->pts[0] * g_sections[0]->rot;
    cur.Set(prev);
    Vec3 prev_step;
    prev_step.x = 0;
    prev_step.y = 0;
    prev_step.z = 0;
    perp.Set(prev_step);
    step.Set(perp);
    float acc = 0;
    for (int sec = 0; sec < g_section_count; sec++) {
        for (int k = 0; k < 40; k++) {
            prev = cur;
            cur = g_sections[sec]->pos + g_sections[sec]->pts[k] * g_sections[sec]->rot;
            prev_step = step;
            perp = cur - prev;
            step = perp;
            float z = perp.z;
            perp.z = -perp.x;
            perp.x = z;
            if (LenXZ(perp) == 0) {
                perp = prev_step;
                if (perp.LenXZ() == 0) {
                    perp.x = 0;
                    perp.y = 0;
                    perp.z = -1.0f;
                }
            }
            perp.NormaliseMul();
            acc = (prev - cur).LenXZ() / 20.0f + acc;
            float t = (k - 0.5f) / 40.0f;
            if (t < 0) t = 0;
            float h0 = g_sections[sec]->height;
            float h1 = sec < g_section_count - 1 ? g_sections[sec + 1]->height : g_sections[sec]->height;
            float y = ((float)sin((t - 0.5f) * 3.1415927f) + 1.0f) * (h1 - h0) * 0.5f + h0;
            Vec3 p;
            p = (cur + prev) * 0.5f - perp * 9.2f * 20.0f;
            g_route[sec * 40 + k].line[0].x = p.x;
            g_route[sec * 40 + k].line[0].y = y;
            g_route[sec * 40 + k].line[0].z = p.z;
            g_route[sec * 40 + k].line[0].section = sec;
            g_route[sec * 40 + k].line[0].unused[0] = 0;
            g_route[sec * 40 + k].line[0].unused[1] = 3;
            g_route[sec * 40 + k].line[0].unused[2] = 0;
            g_route[sec * 40 + k].line[0].dist = acc;
            p = (cur + prev) * 0.5f - perp * 6.0f * 20.0f;
            g_route[sec * 40 + k].line[1].x = p.x;
            g_route[sec * 40 + k].line[1].y = y;
            g_route[sec * 40 + k].line[1].z = p.z;
            g_route[sec * 40 + k].line[1].section = sec;
            g_route[sec * 40 + k].line[1].unused[0] = 0;
            g_route[sec * 40 + k].line[1].unused[1] = 3;
            g_route[sec * 40 + k].line[1].unused[2] = 0;
            g_route[sec * 40 + k].line[1].dist = acc;
            p = (cur + prev) * 0.5f - perp * 2.9f * 20.0f;
            g_route[sec * 40 + k].line[2].x = p.x;
            g_route[sec * 40 + k].line[2].y = y;
            g_route[sec * 40 + k].line[2].z = p.z;
            g_route[sec * 40 + k].line[2].section = sec;
            g_route[sec * 40 + k].line[2].unused[0] = 0;
            g_route[sec * 40 + k].line[2].unused[1] = 3;
            g_route[sec * 40 + k].line[2].unused[2] = 0;
            g_route[sec * 40 + k].line[2].dist = acc;
            p = (cur + prev) * 0.5f + perp * 2.9f * 20.0f;
            g_route[sec * 40 + k].line[3].x = p.x;
            g_route[sec * 40 + k].line[3].y = y;
            g_route[sec * 40 + k].line[3].z = p.z;
            g_route[sec * 40 + k].line[3].section = sec;
            g_route[sec * 40 + k].line[3].unused[0] = 0;
            g_route[sec * 40 + k].line[3].unused[1] = 3;
            g_route[sec * 40 + k].line[3].unused[2] = 0;
            g_route[sec * 40 + k].line[3].dist = acc;
            p = (cur + prev) * 0.5f + perp * 6.0f * 20.0f;
            g_route[sec * 40 + k].line[4].x = p.x;
            g_route[sec * 40 + k].line[4].y = y;
            g_route[sec * 40 + k].line[4].z = p.z;
            g_route[sec * 40 + k].line[4].section = sec;
            g_route[sec * 40 + k].line[4].unused[0] = 0;
            g_route[sec * 40 + k].line[4].unused[1] = 3;
            g_route[sec * 40 + k].line[4].unused[2] = 0;
            g_route[sec * 40 + k].line[4].dist = acc;
            p = (cur + prev) * 0.5f + perp * 9.2f * 20.0f;
            g_route[sec * 40 + k].line[5].x = p.x;
            g_route[sec * 40 + k].line[5].y = y;
            g_route[sec * 40 + k].line[5].z = p.z;
            g_route[sec * 40 + k].line[5].section = sec;
            g_route[sec * 40 + k].line[5].unused[0] = 0;
            g_route[sec * 40 + k].line[5].unused[1] = 3;
            g_route[sec * 40 + k].line[5].unused[2] = 0;
            g_route[sec * 40 + k].line[5].dist = acc;
        }
    }
}

// orig 0x411900 (cdecl, not called anywhere): draws the six lane lines of the current car's section as blue segments
// between its table points, at the fixed height 10. The two vertices are a local static (destroyed at exit by
// orig 0x411AD0). The Vec3 is declared first in the loop: otherwise the constant stores are moved out of it.
void Debug_DrawLaneLines(Device *dev, CameraNode *cam, const Matrix *obj)
{
    dev->SetCameraMatrix(&cam->world);
    Perspective(dev, cam->zoom, 1.0f, cam->znear, cam->zfar);
    dev->SetObjectMatrix(obj);
    static GVertex v[2];
    for (int pt = 0; pt < 39; pt++) {
        for (int ln = 0; ln < 6; ln++) {
            Vec3 p;
            p.y = 10.0f;
            v[0].pos.y = 10.0f;
            v[1].pos.y = 10.0f;
            v[0].c.r = 0;
            v[0].c.g = 0;
            v[0].c.b = 1.0f;
            v[1].c.r = 0;
            v[1].c.g = 0;
            v[1].c.b = 1.0f;
            p.x = g_route[g_cur_section * 40 + pt].line[ln].x;
            p.z = g_route[g_cur_section * 40 + pt].line[ln].z;
            v[0].pos.x = p.x;
            v[0].pos.z = p.z;
            p.x = g_route[g_cur_section * 40 + pt + 1].line[ln].x;
            p.z = g_route[g_cur_section * 40 + pt + 1].line[ln].z;
            v[1].pos.x = p.x;
            v[1].pos.z = p.z;
            dev->Begin(2);
            dev->Vertex(&v[0]);
            dev->Vertex(&v[1]);
            dev->Vertex(0);
        }
    }
}

// ---- traffic (orig 0x411AF0)
// Matching decompilation: the traffic cars' file (orig 0x411AF0-0x415A57, one object in the original, the functions in
// its order).

extern int g_frame_no;              // 0x5B4B8C
extern int g_cur_computer;          // 0x5B4BE8
extern Node *g_race_scene;          // 0x5B4BE0
extern struct Texture *g_chrome_tex;    // 0x5B4BA4
extern int g_software;              // 0x5B4BA0 1 = software renderer
extern float g_track_length;        // 0x5B4C08
extern int g_duel;                  // 0x5B4B6C race mode with an opponent
extern int g_duel_player_car;       // 0x5B4B74 the car the player chose in a duel (the opponent drives the other one)
extern int g_traffic_level;            // 0x5B4B9C
extern int g_player_wrecked;        // 0x5B4B84 the player's car is wrecked: no more control
extern int g_player_car;            // 0x5B4B70 the player's car model (0 and 1 cruise at 35)
const GameConfig *GetConfig();                              // orig 0x428260 (cdecl)

int Car_SetEnvMap(int on, CarSpec *spec, void *tex);        // orig 0x408210
float SideDelta(const Vec3 *p, const Vec3 *d, const Vec3 *c);   // orig 0x411FB0

// The race positions: one record per car, sorted by key (the distance along the track, 0..0xFFFF).
struct RankRec {
    int index;          // the car
    int key;
};
RankRec g_placing_recs[32];     // 0x5B41D8
RankRec *g_sorted_pointers[32];    // 0x5B3A98 the sorted order
RankRec *g_sorted_scratch[32];   // 0x5B3B18
extern RankRec **g_rank_tmp; // 0x47F8DC the scratch array of the sort
extern int g_place_order[32];        // 0x5B4158 car index per race position

// orig 0x411AF0 (cdecl): two-pass LSD radix sort (the low byte of the key, then key >> 8), ascending and stable,
// through the scratch array; the result is g_sorted_pointers. The loops walk pointers (indexed loops compare addresses
// instead of counting down), and the prefix sums run on the pointer p, not on pos[k].
void RankSort()
{
    int cnt[256];
    RankRec **pos[256];
    RankRec **p, **tmp;
    RankRec *r;
    int i, k;
    for (i = 0, p = g_sorted_pointers, r = g_placing_recs; i < 32; i++) *p++ = r++;
    memset(cnt, 0, sizeof cnt);
    for (i = 0, p = g_sorted_pointers; i < 32; i++) cnt[(*p++)->key & 0xFF]++;
    tmp = g_rank_tmp;
    pos[0] = tmp;
    p = tmp;
    for (k = 0; k < 255; k++) pos[k + 1] = p += cnt[k];
    for (i = 0, p = g_sorted_pointers; i < 32; i++, p++) *pos[(*p)->key & 0xFF]++ = *p;
    memset(cnt, 0, sizeof cnt);
    for (i = 0, p = tmp; i < 32; i++) cnt[(*p++)->key >> 8]++;
    p = pos[0] = g_sorted_pointers;
    for (k = 0; k < 255; k++) pos[k + 1] = p += cnt[k];
    for (i = 0, p = tmp; i < 32; i++, p++) *pos[(*p)->key >> 8]++ = *p;
}

// orig 0x411C50 (cdecl): the race positions of all 32 cars (position 0 = furthest behind)
void RankAll(TrafficCar **cars)
{
    int i;
    for (i = 0; i < 32; i++) {
        g_placing_recs[i].index = i;
        g_placing_recs[i].key = (int)(cars[i]->dist / g_track_length * 65535.0f);
        if (g_placing_recs[i].key < 0) g_placing_recs[i].key = 0;
        if (g_placing_recs[i].key > 0xFFFF) g_placing_recs[i].key = 0xFFFF;
    }
    RankSort();
    for (i = 0; i < 32; i++) {
        g_place_order[i] = g_sorted_pointers[i]->index;
        cars[g_place_order[i]]->rank = i;
    }
}

// orig 0x411CD0 (not called anywhere): jump to track distance d; the next nearest-point search visits every section
void TrafficCar::SetDist(float d)
{
    search_all = 2;
    dist = d;
}

// orig 0x411CF0. The Duel opponent (index 0) gets line 5 and distance 50 (155 in the race, the player 150); every other
// car picks its carriageway by rand() (odd: oncoming, from the last section), its cruise speed by the chaos sequence
// (base + 0..5) and its line by rand() % 3. When the player's car is neither 0 nor 1 the opponent's cruise speed is
// left as it was. GameMain's race set-up then replaces every distance, line and section, the player's and the Duel
// opponent's direction (always 1), and a cruise speed below 1.
TrafficCar::TrafficCar(CarSpec *c, int idx, int base, int type)
{
    car = c;
    blink = 0;
    unused1c8 = 0;
    mouse_x = 0;
    opponent = 0;
    search_all = 2;
    index = idx;
    crashed = 0;
    base_speed = base;
    car_type = type;
    lane_t = 0;
    dir.x = 0;
    dir.y = 0;
    dir.z = 0;
    if (idx == 0 && g_duel != 0) {
        point = section = prev_point = prev_section = 0;
        computer = 1;
        opponent = 1;
        dist = 50.0f;
        unused20 = 0;
        unused24 = 0;
        heading = 1.0f;
        if (g_duel_player_car == 0 || g_duel_player_car == 1) cruise = 44.0f;
        speed = 0;
        line_target = 5.0f;
        line = 5.0f;
    } else {
        float ln;
        if (rand() & 1) {
            computer = 1;
            dist = 0;
            point = section = prev_point = prev_section = g_section_count - 1;
            unused20 = 0;
            unused24 = 0;
            heading = -1.0f;
            float u = Chaos();
            cruise = (float)(fmod(u * 5.0f, 5.0) + base);
            speed = 0;
            ln = (float)(rand() % 3);
        } else {
            point = section = prev_point = prev_section = 0;
            computer = 1;
            dist = 0;
            unused20 = 0;
            unused24 = 0;
            heading = 1.0f;
            float u = Chaos();
            cruise = (float)(fmod(u * 5.0f, 5.0) + base);
            speed = 0;
            ln = rand() % 3 + 3.0f;
        }
        line_target = ln;
        line = ln;
    }
    q_section = -1;
    q_point = -1;
    pos_line = 0;
    q_dist = -1.0f;
    pos_dist = -1.0f;
}

// orig 0x411F50 (not called)
TrafficCar::~TrafficCar() {}

// orig 0x411FB0 (cdecl): which side of the line through p with direction d the point c is on: the distance from c of p
// moved to the left of d (-d.z, d.x) minus that of p moved to the right, so positive when c is on the right; 0 when
// equal (a NaN comes back as NaN)
float SideDelta(const Vec3 *p, const Vec3 *d, const Vec3 *c)
{
    float ax = p->x + d->z - c->x;
    float az = p->z - d->x - c->z;
    float d1 = (float)sqrt(ax * ax + az * az);
    float bx = p->x - d->z - c->x;
    float bz = p->z + d->x - c->z;
    float d2 = (float)sqrt(bx * bx + bz * bz);
    if (d1 < d2) return d2 - d1;
    if (d1 > d2) return d2 - d1;
    return 0;
}

// orig 0x412030: the two table points on the car's target line nearest to p in x/z, searched in the sections around the
// car's own (all of them while search_all is set). Returns the foot of p on the line through them (y = 0); when the
// second is more than 4000 away, the second point, and search_all is set for the next search. Original bug, kept: with
// search_all every section is visited, but in each only the points point-2 to point+2, unless the car is near its
// section's start or end. No test of the section range before the loops: the compiler sends an empty range straight to
// the far case.
Vec3 TrafficCar::NearestOnLine(const Vec3 *p)
{
    int line = (int)line_target;
    float pt_dist[2];
    pt_dist[0] = 9999999.0f;
    pt_dist[1] = 9999999.0f;
    int lo, hi, j_lo, j_hi;
    if (point <= 2) {
        lo = section - 1;
        hi = section + 1;
        j_lo = 0;
        j_hi = 40;
    } else if (point > 37) {
        lo = section;
        hi = section + 2;
        j_lo = 0;
        j_hi = 40;
    } else {
        lo = section;
        hi = section + 1;
        j_lo = point - 2;
        j_hi = point + 3;
    }
    nearest_idx[0] = 0;
    nearest_idx[1] = 0;
    if (lo < 0) lo = 0;
    if (hi > g_section_count) hi = g_section_count;
    if (search_all) {
        lo = 0;
        hi = g_section_count;
    }
    for (int s = lo; s < hi; s++) {
        for (int j = j_lo; j < j_hi; j++) {
            int idx = s * 40 + j;
            Vec3 q;
            q.x = g_route[idx].line[line].x;
            q.y = 0;
            q.z = g_route[idx].line[line].z;
            float d = (q - *p).LenXZ();
            if (d < pt_dist[0]) {
                pt_dist[1] = pt_dist[0];
                nearest[1] = nearest[0];
                nearest_idx[1] = nearest_idx[0];
                pt_dist[0] = (q - *p).LenXZ();
                nearest[0] = q;
                nearest_idx[0] = idx;
            } else if (d < pt_dist[1]) {
                pt_dist[1] = (q - *p).LenXZ();
                nearest[1] = q;
                nearest_idx[1] = idx;
            }
        }
    }
    if (pt_dist[1] > 4000.0f) {
        search_all = 2;
        return Vec3(&nearest[1]);
    }
    return ProjectXZ(p, &nearest[0], &nearest[1]);
}

// orig 0x4122F0: the track distance (along the centre points, the same for all six lines) of the point on the car's
// target line nearest to p. Original bug, kept: near the end of the last section the search reads one section past the
// track. And the two distances start from section starts' (plus 1), so where only one point is nearer, as next to a
// section's start, pt[1] is used without a value
float TrafficCar::TrackDist(const Vec3 *p)
{
    int line = (int)line_target;
    float pt_dist[2];               // the two nearest track points: distance, position, index
    pt_dist[0] = 9999999.0f;
    pt_dist[1] = 9999999.0f;
    Vec3 pt[2];
    int pt_idx[2];
    pt_idx[0] = 0;
    pt_idx[1] = 0;
    int lo = 0, hi = g_section_count;
    int j_lo = 0, j_hi = 40;
    if (search_all) {
        for (int s = 0; s < g_section_count; s++) {
            Vec3 q;
            q.x = g_route[s * 40].line[line].x;
            q.y = 0;
            q.z = g_route[s * 40].line[line].z;
            float d = (q - *p).LenXZ();
            if (d < pt_dist[0]) {
                pt_dist[1] = pt_dist[0];                pt_dist[0] = (q - *p).LenXZ();                hi = lo;                lo = s;
            } else if (d < pt_dist[1]) {
                pt_dist[1] = (q - *p).LenXZ();                hi = s;
            }
        }
    } else {
        Vec3 q;
        if (point <= 2) {
            hi = section;
            lo = section - 1;
        } else if (point > 37) {
            lo = section;
            hi = section + 1;
        } else {
            lo = section;
            hi = section;
            j_lo = point - 2;
            j_hi = point + 3;
        }
        if (lo < 0) lo = 0;
        if (hi > g_section_count) hi = g_section_count;
        q.x = g_route[section * 40].line[line].x;
        q.y = 0;
        q.z = g_route[section * 40].line[line].z;
        pt_dist[0] = (q - *p).LenXZ();
        q.x = g_route[lo * 40].line[line].x;
        q.z = g_route[lo * 40].line[line].z;
        pt_dist[1] = (q - *p).LenXZ();
        if (pt_dist[1] < pt_dist[0]) {
            float t = pt_dist[0];            pt_dist[0] = pt_dist[1];            pt_dist[1] = t;
        }
        q.x = g_route[hi * 40].line[line].x;
        q.z = g_route[hi * 40].line[line].z;
        if ((q - *p).LenXZ() < pt_dist[1]) pt_dist[1] = (q - *p).LenXZ();
    }
    pt_dist[1] += 1.0f;
    pt_dist[0] += 1.0f;
    if (lo > hi) {
        int t = hi;
        hi = lo;
        lo = t;
    }
    for (int s = lo; s <= hi; s++) {
        for (int j = j_lo; j < j_hi; j++) {
            int idx = s * 40 + j;
            Vec3 q;
            q.x = g_route[idx].line[line].x;
            q.y = 0;
            q.z = g_route[idx].line[line].z;
            float d = (q - *p).LenXZ();
            if (d < pt_dist[0]) {
                pt_dist[1] = pt_dist[0];
                pt[1] = pt[0];
                pt_idx[1] = pt_idx[0];
                pt_dist[0] = (q - *p).LenXZ();
                pt[0] = q;
                pt_idx[0] = idx;
            } else if (d < pt_dist[1]) {
                pt_dist[1] = (q - *p).LenXZ();
                pt[1] = q;
                pt_idx[1] = idx;
            }
        }
    }
    if (pt_dist[1] >= 9999999.0f) return 0.0f;
    Vec3 foot = ProjectXZ(p, &pt[0], &pt[1]);
    if (pt_idx[0] > pt_idx[1]) {
        Vec3 t(&pt[1]);
        pt[1] = pt[0];
        pt[0] = t;
        int ti = pt_idx[1];        pt_idx[1] = pt_idx[0];        pt_idx[0] = ti;
    }
    float r = (g_route[pt_idx[1]].line[1].dist - g_route[pt_idx[0]].line[1].dist)
              * (pt[0] - foot).LenXZ() / (pt[0] - pt[1]).LenXZ() + g_route[pt_idx[0]].line[1].dist;
    if (r == 0.0f) r = speed * heading + dist;      // original bug, kept: 20 steps on, not one (one unit of dist is 20 world units)
    return r;
}

// orig 0x412960: the distance along the track for the car's position, kept (right after TrackDist, as in the original)
float TrafficCar::UpdateDist() { return dist = TrackDist(&car->car.node.pos); }

// orig 0x412980: the position on line ln at track distance d (between the two table points around it, y = 0),
// cached on (d, ln); also refreshes PointAt's and SectionAt's cache. Not throw(): the result flag is set (the
// callers below still see it as not throwing, see Update). The next point is built member by
// member (z is copied as an integer) and reached with ++i (its address is computed afresh).
Vec3 TrafficCar::LinePosAt(float d, int ln)
{
    if (d == pos_dist && pos_line == ln) return Vec3(&pos_cache);
    int lo = 0, hi = g_track_count - 1;
    while (hi - lo > 4) {
        int mid = (hi + lo) / 2;
        if (d < g_route[mid].line[ln].dist) hi -= (hi - lo) >> 1;
        else lo += (hi - lo) >> 1;
    }
    int i;
    for (i = lo; i <= hi; i++)
        if (d < g_route[i].line[ln].dist) break;
    i--;
    if (i < 0) i = 0;
    q_point = i % 40;
    q_section = i / 40;
    float frac;
    if (i >= g_track_count - 1)
        frac = 0;
    else
        frac = (d - g_route[i].line[ln].dist) / (g_route[i + 1].line[ln].dist - g_route[i].line[ln].dist);
    Vec3 p(g_route[i].line[ln].x, 0, g_route[i].line[ln].z);
    if (++i < g_track_count) {
        Vec3 b;
        b.x = g_route[i].line[ln].x;
        b.y = 0;
        b.z = g_route[i].line[ln].z;
        p.Blend(b, frac);
    }
    pos_line = ln;
    q_dist = d;
    pos_dist = d;
    pos_cache = p;
    return Vec3(&p);
}

// orig 0x412B50: the point (0..39 within its section) at track distance d on line 1, cached on d. A binary search
// narrows [lo, hi], then a scan with its own index (scanning with lo swaps the registers of lo and hi).
int TrafficCar::PointAt(float d)
{
    if (d == q_dist) return q_point;
    int lo = 0, hi = g_track_count - 1;
    while (hi - lo > 4) {
        int mid = (hi + lo) / 2;
        if (d < g_route[mid].line[1].dist) hi -= (hi - lo) >> 1;
        else lo += (hi - lo) >> 1;
    }
    int i;
    for (i = lo; i <= hi; i++)
        if (d < g_route[i].line[1].dist) break;
    i--;
    if (i < 0) i = 0;
    q_point = i % 40;
    q_section = i / 40;
    q_dist = d;
    return q_point;
}

// orig 0x412C20: as PointAt, but returns the section
int TrafficCar::SectionAt(float d)
{
    if (d == q_dist) return q_section;
    int lo = 0, hi = g_track_count - 1;
    while (hi - lo > 4) {
        int mid = (hi + lo) / 2;
        if (d < g_route[mid].line[1].dist) hi -= (hi - lo) >> 1;
        else lo += (hi - lo) >> 1;
    }
    int i;
    for (i = lo; i <= hi; i++)
        if (d < g_route[i].line[1].dist) break;
    i--;
    if (i < 0) i = 0;
    q_point = i % 40;
    q_section = i / 40;
    q_dist = d;
    return q_section;
}

// orig 0x412CF0: a traffic car (not the Duel's opponent) that has left the window around the player's car (traffic
// level 1: 700 either side, 2: 350, otherwise 1300; not below 5 nor past the end of its line) comes back at the
// window's edge and on the carriageway picked by v % 4, on the line picked by (v >> 2) % 3, with its body and controls
// reset and a new cruise speed. Original bug, kept: Update calls it with dist -99999, and then v is negative and so are
// both remainders: cases 1 and 2 can't come, and the car may get a line of the other carriageway (Update puts one below
// 0 on line 1). The sum v converts line_target again instead of using ln (VC6 sorts a sum's terms by their shape: with
// the local it came out as (frame - t) + (ln + r), the original's (ln - t) + (frame + r)); no grouping, statement
// split, cast or unused read changed it. Every new distance along the track in redundant parentheses, d = (...); then
// VC6 keeps case 2's copy of the shared "from the low edge" tail as the original (one or three of the four give 813 or
// 816 bytes, two 878 or, as none, other code of the right size).
void TrafficCar::Recycle()
{
    if (computer == 0 || opponent != 0) return;
    float behind = -1300.0f;
    if (g_traffic_level == 1) behind = -700.0f;
    else if (g_traffic_level == 2) behind = -350.0f;
    float lo = behind + g_racers[1]->dist;
    if (lo < 5.0f) lo = 5.0f;
    float ahead = 1300.0f;
    if (g_traffic_level == 1) ahead = 700.0f;
    else if (g_traffic_level == 2) ahead = 350.0f;
    float hi = ahead + g_racers[1]->dist;
    int ln = (int)line_target;
    float end = g_route[g_track_count - 1].line[ln].dist - 5.0f;
    if (hi > end) hi = end;
    if (dist <= hi && dist >= lo) return;
    int v = (int)line_target - (int)(dist * -100.0f) + g_frame_no + Race_Rand();
    float d;
    int k = v % 4;
    if (k == 0) {
        heading = 1.0f;
        line = line_target = (v >> 2) % 3 + 3.0f;
        d = (hi - Chaos() * 39.0f - 1.0f);
    } else if (k == 1) {
        heading = 1.0f;
        line = line_target = (v >> 2) % 3 + 3.0f;
        d = (Chaos() * 39.0f + lo + 1.0f);
    } else if (k == 2) {
        heading = -1.0f;
        line = line_target = (float)((v >> 2) % 3);
        d = (Chaos() * 39.0f + lo + 1.0f);
    } else {
        heading = -1.0f;
        line = line_target = (float)((v >> 2) % 3);
        d = (hi - Chaos() * 39.0f - 1.0f);
    }
    crashed = 0;
    dist = d;
    if (attached != 0) {
        attached = 0;
        car->car.node.Detach();
    }
    car->car.node.pos.y = 2.7f;
    car->car.prev_pos.y = 2.7f;
    car->car.front_mid.y = 0;
    car->car.rear_mid.y = 0;
    car->car.front_mid_prev.y = car->car.front_mid.y;
    car->car.rear_mid_prev.y = car->car.rear_mid.y;
    float u = Chaos();
    cruise = (float)(fmod(u * 5.0f, 5.0) + base_speed);
    speed = 10.0f;
    ResetControls();
    search_all = 3;
    lane_t = 0;
    if (car->envmap != 0) Car_SetEnvMap(0, car, g_chrome_tex);
}

// orig 0x412FE0: the indicator lights of the traffic cars (not of the Duel's opponent). A 21-frame cycle: on for frames
// 1-10 (right when moving to a higher line, left when moving to a lower one, both after a crash), off for 11-21.
// Original bug, kept: oncoming cars (heading -1) drive the other way, so theirs flash on the wrong side. With the
// software renderer nothing is attached or detached, but the counter runs.
void TrafficCar::UpdateIndicators()
{
    if (opponent != 0 || computer == 0) return;
    int t = ++blink;
    if (t > 10) {
        if (g_software != 1) {
            car->indicator_left->Detach();
            car->indicator_right->Detach();
        }
    } else if (g_software != 1) {
        if (line < line_target) {
            car->indicator_left->Detach();
            car->indicator_right->AttachTo(&car->car.node);
        } else if (line > line_target) {
            car->indicator_left->AttachTo(&car->car.node);
            car->indicator_right->Detach();
        } else if (crashed != 0) {
            car->indicator_right->AttachTo(&car->car.node);
            car->indicator_left->AttachTo(&car->car.node);
        }
    }
    if (t > 20) blink = 0;
}

// orig 0x4130C0. LinePosAt, PointAt and SectionAt are compiled above it in this file, so VC6 counts their calls here as
// not throwing (no EH state stores, and the mid-point sum temporaries need not stay live up to the calls, so the camera
// temporary shares their slot).
void TrafficCar::Update(Keyboard *keyboard, int unused, Node *camera, float player_dist)
{
    if (car->car.drift.LenXZ() > 20.0f) {
        car->car.drift.NormalizeLen();
        car->car.drift = car->car.drift * 20.0f;
    }
    if (line_target < 0 || line < 0) {
        if (heading < 0) {
            line = 1.0f;
            line_target = 1.0f;
        } else {
            line = 4.0f;
            line_target = 4.0f;
        }
    }
    UpdateIndicators();
    if (computer == 0 && g_frame_no >= 0) {
        KeyDrive(keyboard);
    } else {
        CarSpec *spec = car;
        Vec3 mid_f = (spec->car.wheels[0].ppos + spec->car.wheels[1].ppos) * 0.5f;
        Vec3 mid_r = (spec->car.wheels[2].ppos + spec->car.wheels[3].ppos) * 0.5f;
        float dd = dist - player_dist;
        if (dd < 0) dd = -dd;
        if (line_target < 3.0f && Fe_GetDetail() > 0) dd = 160.0f;
        int just_attached = 0;
        int became_nearby = 0;
        if (dd >= 130.0f) {
            if (attached != 0) {
                spec->car.node.Detach();
                attached = 0;
                if (spec->envmap != 0) Car_SetEnvMap(0, spec, g_chrome_tex);
            }
        } else if (attached == 0) {
            spec->car.node.AttachTo(g_race_scene);
            attached = 1;
            just_attached = 1;
        }
        if (line_target < 3.0f && dd < 128.0f) dd = 128.0f;
        if (dd >= 122.0f) {
            if (nearby != 0) {
                nearby = 0;
                if (spec->envmap != 0) Car_SetEnvMap(0, spec, g_chrome_tex);
            }
        } else {
            if (just_attached && opponent == 0 && search_all == 0) {
                dist = -99999.0f;
                Recycle();
                return;
            }
            if (nearby == 0 && attached != 0 && !just_attached) {
                nearby = 1;
                became_nearby = 1;
            }
        }
        camera->pos - car->car.node.pos;   // without effect, but the original's own: it computes the difference too

        if (g_cur_computer != 0 && (attached == 0 || dd >= 122.0f)) {
            // rail mode: the car slides along its line. Original bug, kept: a step is speed / (7 * the table points'
            // distance), but 40 points make every section, whatever its length, so a car changes its real speed from one
            // kind of section to the next and when it changes to physics, where a step is speed / 20
            float d = dist;
            point = PointAt(d);
            section = SectionAt(d);
            int idx = point + section * 40;
            if (idx <= 0) idx = 0;
            if (idx >= g_track_count - 2) idx = g_track_count - 2;
            float step = (g_route[idx + 1].line[(int)line_target].dist - g_route[idx].line[(int)line_target].dist) * 7.0f;
            if (step < 0) return;
            car->car.prev_pos = car->car.node.pos;
            // d is not updated: the new dist reaches LinePosAt through a compiler temporary (it lives across the
            // (int) conversion's __ftol call). `dist = d = ...` gives the same code but merges that temporary into d,
            // and the heavier d is packed into dd's slot instead of became_nearby's.
            dist += speed / step * heading;
            Vec3 pos = LinePosAt(dist, (int)line);
            car->car.node.pos = pos;
            car->car.node.pos.y = GroundHeight(car->car.node.pos.x, car->car.node.pos.z) + 2.7f;
            if (attached != 0) {
                if (line != line_target) {
                    Vec3 c = LinePosAt(dist, (int)line_target);
                    lane_t += 0.02f;
                    if (lane_t >= 1.0f) lane_t = 1.0f;
                    pos.Blend(c, lane_t);
                    if (lane_t == 1.0f) {
                        lane_t = 0;
                        line = line_target;
                    }
                    car->car.node.pos = pos;
                    car->car.node.pos.y = GroundHeight(car->car.node.pos.x, car->car.node.pos.z) + 2.7f;
                }
                Vec3 dv = car->car.node.pos - car->car.prev_pos;
                dv.NormalizeLen();
                float len = (float)sqrt(dv.x * dv.x + dv.z * dv.z);
                if (len != 0 && len < 100.0f) {
                    dv.y = 0;
                    if (just_attached) {
                        dir.Blend(dv, 1.0f);
                        dir.NormalizeLen();
                    } else {
                        dir.Blend(dv, 0.1f);
                        dir.NormalizeLen();
                    }
                    // wheels spun by the distance moved
                    float spin = (car->car.node.pos - car->car.prev_pos).LenXZ() * 180.0f / (3.14159265f * (car->car.wheels[0].diameter * 0.5f))
                                 * (3.14159265f / 180.0f);
                    for (int k = 0; k < 4; k++) {
                        car->car.wheels[k].spin = spin + car->car.wheels[k].spin;
                        car->car.wheels[k].node.rot.Copy(MatrixFromEuler(car->car.wheels[k].spin, 0, 0));
                    }
                    car->car.node.rot.SetScale(1.0f, 1.0f, 1.0f);
                    car->car.node.rot.Row(2) = dir;
                    car->car.node.rot.Row(1) = Vec3(0, 1.0f, 0);
                    car->car.node.rot.Row(0) = Cross(car->car.node.rot.Row(1), car->car.node.rot.Row(2));
                    car->car.wheels[0].ppos = car->car.wheels[0].node.pos * car->car.node.rot;
                    car->car.wheels[1].ppos = car->car.wheels[1].node.pos * car->car.node.rot;
                    car->car.wheels[2].ppos = car->car.wheels[2].node.pos * car->car.node.rot;
                    car->car.wheels[3].ppos = car->car.wheels[3].node.pos * car->car.node.rot;
                    car->car.wheels[0].pprev = car->car.wheels[0].ppos;
                    car->car.wheels[1].pprev = car->car.wheels[1].ppos;
                    car->car.wheels[2].pprev = car->car.wheels[2].ppos;
                    car->car.wheels[3].pprev = car->car.wheels[3].ppos;
                    for (int i = 0; i < 7; i++) car->car.normal_hist[i] = Vec3(0, 1.0f, 0);
                    car->car.wheels[0].ppos.Set(car->car.wheels[0].ppos + pos);
                    car->car.wheels[1].ppos.Set(car->car.wheels[1].ppos + pos);
                    car->car.wheels[2].ppos.Set(car->car.wheels[2].ppos + pos);
                    car->car.wheels[3].ppos.Set(car->car.wheels[3].ppos + pos);
                }
            } else {
                // original bug, kept: lane_t stays where a lane change was, so the car's next one starts part of the way over
                line = line_target;
            }
            car->car.drift = Vec3(0, -0.5f, 0);
        } else {
            // near cars: full physics
            Vec3 pos(0, 0, 0);
            Vec3 dv(0, 0, 0);
            if (became_nearby) {
                // rebuild the physics state from the rail
                car->car.prev_pos.y = car->car.node.pos.y = GroundHeight(car->car.node.pos.x, car->car.node.pos.z) + 2.7f;
                car->car.drift.y = 0;
                float hy = car->car.node.pos.y;
                // original bug, kept: speed is in world units, but one unit of dist is 20 of them, so this looks 20
                // steps back instead of one: on a bend the car, its wheels and its first movement point along an older
                // chord
                Vec3 a = LinePosAt(dist - heading * speed, (int)line);
                dv = LinePosAt(dist, (int)line);
                car->car.node.pos = dv;
                dv.y = hy;
                car->car.node.pos.y = hy;
                // original bug, kept: a's y is 0, so the car's height counts in this length: the direction, the car's
                // forward row, comes out shorter than 1 (0.90 at speed 10, 99 up), and a car with speed 0 is turned to
                // +x
                pos = dv - a;
                float len = pos.Length();
                if (len == 0) {
                    pos.x = pos.y = pos.z = 0;
                } else {
                    pos *= 1.0f / len;
                    if (pos.Length() <= 0) pos.x = pos.y = pos.z = 0;
                    if (pos.Length() > 2) pos.x = pos.y = pos.z = 0;
                }
                pos.y = 0;
                if (line != line_target) {
                    Vec3 c = LinePosAt(dist, (int)line_target);
                    // original bug, kept: c's y is 0 and nothing sets the height again (the rail above does), so in the
                    // middle of a lane change the car starts its physics at (1 - lane_t) of its height
                    dv.Blend(c, lane_t);
                    if (lane_t >= 1.0f) {
                        lane_t = 0;
                        line = line_target;
                    }
                    car->car.node.pos = dv;
                }
                float dl = (float)sqrt(pos.x * pos.x + pos.z * pos.z);
                if (dl > 100.0f || dl == 0) pos = Vec3(1.0f, 0, 0);
                dl = (float)sqrt(pos.x * pos.x + pos.z * pos.z);
                if (dl != 0 && dl < 100.0f) {
                    car->car.node.rot.SetScale(1.0f, 1.0f, 1.0f);
                    car->car.node.rot.Row(2) = pos;
                    car->car.node.rot.Row(1) = Vec3(0, 1.0f, 0);
                    car->car.node.rot.Row(0) = Cross(car->car.node.rot.Row(1), car->car.node.rot.Row(2));
                    car->car.wheels[0].ppos = car->car.wheels[0].node.pos * car->car.node.rot;
                    car->car.wheels[1].ppos = car->car.wheels[1].node.pos * car->car.node.rot;
                    car->car.wheels[2].ppos = car->car.wheels[2].node.pos * car->car.node.rot;
                    car->car.wheels[3].ppos = car->car.wheels[3].node.pos * car->car.node.rot;
                    car->car.wheels[0].ppos.Set(car->car.wheels[0].ppos + dv);
                    car->car.wheels[1].ppos.Set(car->car.wheels[1].ppos + dv);
                    car->car.wheels[2].ppos.Set(car->car.wheels[2].ppos + dv);
                    car->car.wheels[3].ppos.Set(car->car.wheels[3].ppos + dv);
                    float sp = speed;
                    car->car.prev_pos = car->car.node.pos - pos * sp;
                    car->car.wheels[0].pprev = car->car.wheels[0].ppos - pos * sp;
                    car->car.wheels[1].pprev = car->car.wheels[1].ppos - pos * sp;
                    car->car.wheels[2].pprev = car->car.wheels[2].ppos - pos * sp;
                    car->car.wheels[3].pprev = car->car.wheels[3].ppos - pos * sp;
                    car->car.last_move = Vec3(0, 0, 0);
                    car->car.front_mid_prev = (car->car.wheels[0].node.pos + car->car.wheels[1].node.pos) * 0.5f;
                    car->car.rear_mid_prev = (car->car.wheels[2].node.pos + car->car.wheels[3].node.pos) * 0.5f;
                    car->car.unused7258 = 0;
                    car->car.ground_push = Vec3(0, 0, 0);
                    for (int i = 0; i < 7; i++) car->car.normal_hist[i] = Vec3(0, 1.0f, 0);
                    car->car.drift = car->car.node.pos - car->car.prev_pos;
                    car->car.drift.Set(car->car.drift * 0.7f);
                    if (car->car.drift.LenXZ() > 5.0f) {
                        car->car.drift.NormalizeLen();
                        car->car.drift = car->car.drift * 5.0f;
                    }
                    car->car.drift.y -= 0.5f;
                    ResetControls();
                }
            }
            // direction smoothing
            pos = car->car.node.pos - car->car.prev_pos;
            pos.NormalizeLen();
            float dl = (float)sqrt(pos.x * pos.x + pos.z * pos.z);
            if (dl != 0 && dl < 100.0f) {
                if (became_nearby) {
                    dir.Blend(pos, 1.0f);
                    dir.NormalizeLen();
                } else {
                    dir.Blend(pos, 0.1f);
                    dir.NormalizeLen();
                }
            }
            // speed control
            float moved = (car->car.prev_pos - car->car.node.pos).LenXZ();
            float push = 0, brake = 0;
            if (moved < speed - 0.25f) {
                push = 0.15f;
                if (opponent != 0) push = 0.35f;
            } else if (moved > speed + 0.25f) {
                brake = 0.05f;
            }
            // lane change
            if (line != line_target) {
                lane_t += 0.02f;
                if (lane_t >= 1.0f) {
                    lane_t = 0;
                    line = line_target;
                }
            }
            // steering towards the look-ahead point, with a weave
            Vec3 fwd = mid_f - mid_r;
            fwd.NormalizeLen();
            float ud = UpdateDist();
            Vec3 aim = LinePosAt(heading * 10.0f + ud, (int)line);
            if (line != line_target) {
                Vec3 c = LinePosAt(heading * 10.0f + ud, (int)line_target);
                aim.Blend(c, lane_t);
            }
            if (line_target < 5.0f) {
                aim.x += (float)sin((speed * 0.02815f + cruise * 0.1525f + dist) * 0.02f) * 15.0f;
                aim.z += (float)cos((speed * 0.02225f + cruise * 0.2122f + dist) * 0.02f) * 15.0f;
            } else {
                aim.x += (float)sin((speed * 0.02115f + cruise * 0.2425f + dist) * 0.02f) * 25.0f;
                aim.z += (float)cos((speed * 0.02925f + cruise * 0.5252f + dist) * 0.02f) * 25.0f;
            }
            float steer = SideDelta(&car->car.node.pos, &fwd, &aim);
            steer *= 0.5f;
            car->car.PhysicsStep(steer, push, brake, 0);
        }
    }
}

// orig 0x4148D0: the keyboard controller of the player's car (flags: nonzero = pressed). It measures the speed, keeps
// the engine sound looping at a speed-dependent pitch, integrates the keys into the target speed (ctl_a), steering
// (ctl_b) and brake (ctl_c), sets the brake lights and calls the physics step. ctl_c never gets there: the physics
// step's brake is passed as 0. Braking lowers ctl_a and, while that is above 5, takes 0.3 off the push (with the mouse
// and the gamepad too, not with the joystick or the wheel). When nothing is pressed only a forward target speed falls:
// after braking to a stop and into reverse (ctl_a below 0) the car goes on reversing until it is accelerated, with the
// mouse and the gamepad too.
void TrafficCar::ControlDigital(float left, float right, float accel, float brake)
{
    float sp = (car->car.prev_pos - car->car.node.pos).LenXZ();
    speed = sp;
    if (!g_wav_bank[1]->IsPlaying()) {
        g_wav_bank[1]->SetVolume(0.5f);
        g_wav_bank[1]->SetLoop(1);
        g_wav_bank[1]->Play();
    }
    if (accel != 0 && brake == 0 && g_player_wrecked == 0) {
        g_wav_bank[1]->SetVolume(0.9f);
        ctl_a += 0.12f;
        ctl_c = 0;
    } else {
        g_wav_bank[1]->SetVolume(0.5f);
    }
    g_wav_bank[1]->SetFrequency((int)((float)fmod(sp * 1000.0f, 5000.0) + sp * 200.0f + 5000.0f));
    if (ctl_a > 5.0f && ctl_a > sp * 2.1) ctl_a *= 0.5f;
    if (brake != 0 && sp > 0.3f && ctl_a >= 0 && g_player_wrecked == 0) {
        ctl_c += 0.003f;
        ctl_a -= GetConfig()->Value4();
        if (ctl_a < 0) ctl_a = 0;
        car->rear_lights->elems[0].size = 20.0f;
        car->rear_lights->elems[1].size = 20.0f;
    } else {
        car->rear_lights->elems[0].size = 10.0f;
        car->rear_lights->elems[1].size = 10.0f;
        if (brake != 0 && g_player_wrecked == 0) {
            ctl_c -= 0.1f;
            if (ctl_c < 0) ctl_c = 0;
            ctl_a -= 0.02f;
        }
    }
    if (sp < 8.0f) {
        if (left != 0 || (right != 0 && g_player_wrecked == 0)) {   // original bug, kept: a wrecked player still steers left
            float k = 0.05f - 0.04f * (sp * 0.125f);   // with sp * 0.125f * 0.04f the constants are folded
            if (left != 0) ctl_b -= k;
            if (right != 0) ctl_b += k;
        }
    }
    if (GetConfig()->Value5() < sp) {
        if (left != 0 && g_player_wrecked == 0) ctl_b -= 0.01f / (sp / (GetConfig()->Value5() - 1.0f));
        if (right != 0 && g_player_wrecked == 0) ctl_b += 0.01f / (sp / (GetConfig()->Value5() - 1.0f));
    } else {
        if (left != 0 && g_player_wrecked == 0) ctl_b -= 0.01f;
        if (right != 0 && g_player_wrecked == 0) ctl_b += 0.01f;
    }
    if (ctl_b > 0.75f) ctl_b = 0.75f;
    if (ctl_b < -0.75f) ctl_b = -0.75f;
    if (GetConfig()->Value1() < sp) {
        // original bug, kept: ctl_b is signed, so a turn to the right slows the car and one to the left speeds it up
        float v = ctl_a - GetConfig()->Value2() * ctl_b;
        ctl_a = v;
        if (g_offroad != 0) {
            if (v > 9.0f) ctl_a = v - 0.25f;
            else if (v > 5.0f) ctl_a = v - 0.15f;
        }
    }
    if (g_player_car == 0 || g_player_car == 1) cruise = 35.0f;
    if (cruise < ctl_a) ctl_a = cruise;
    if (ctl_c > 1.0f) ctl_c = 1.0f;
    if (ctl_b > 0) {
        if (right == 0) {
            ctl_b -= 0.05f;
            if (ctl_b < 0) ctl_b = 0;
        }
    } else if (ctl_b < 0) {
        if (left == 0) {
            ctl_b += 0.05f;
            if (ctl_b > 0) ctl_b = 0;
        }
    }
    if ((ctl_a > 0 && accel == 0) || g_player_wrecked != 0) {
        ctl_a -= 0.05f;
        if (ctl_a < 0) ctl_a = 0;
    }
    if ((ctl_c > 0 && brake == 0) || g_player_wrecked != 0) {
        ctl_c -= 0.1f;
        if (ctl_c < 0) ctl_c = 0;
    }
    float push;
    if (ctl_a < 0) {
        push = sp + ctl_a;
    } else {
        push = ctl_a - sp;
        if (ctl_a > 5.0f) {
            push = push / ((ctl_a - 4.6666665f) * 3.0f);
            if (brake != 0) push -= 0.3f;
        }
    }
    int rev = 0;
    if (ctl_a < 0) {
        push = -push;
        rev = 1;
    }
    if (ctl_a < -5.0f) {
        push = 0;
        rev = 1;
        ctl_a = -5.0f;
    }
    reverse = rev;
    car->car.PhysicsStep(ctl_b, push, 0, rev);
}

// orig 0x414FB0: keyboard driving of the player's car: the cursor keys (scan codes) left, right, up, down.
void TrafficCar::KeyDrive(Keyboard *keyboard)
{
    const char *st = keyboard->keys;
    ControlDigital(st[0x4B], st[0x4D], st[0x48], st[0x50]);
}

// orig 0x415000: the mouse controller: the left button accelerates, the right one brakes, and x - 320 steers through a
// cubic curve (flattened above GameConfig::Value5's speed); the mouse x is kept in mouse_x. The centre is 320 in every
// video mode, also for the software driver's 320x240, and the menu's Mouse::Clip (x below 0x24F) is only undone by
// ~Mouse: if Windows keeps that limit in the race, a turn to the right reaches 0.45 where one to the left reaches 0.75.
// Neither was tried in the running game
void TrafficCar::ControlMouse(Mouse *m)
{
    float sp = (car->car.prev_pos - car->car.node.pos).LenXZ();
    speed = sp;
    if (!g_wav_bank[1]->IsPlaying()) {
        g_wav_bank[1]->SetVolume(0.5f);
        g_wav_bank[1]->SetLoop(1);
        g_wav_bank[1]->Play();
    }
    if ((m->GetButtons() & 1) && !(m->GetButtons() & 2) && g_player_wrecked == 0) {
        g_wav_bank[1]->SetVolume(0.9f);
        ctl_a += 0.12f;
        ctl_c = 0;
    } else {
        g_wav_bank[1]->SetVolume(0.5f);
    }
    g_wav_bank[1]->SetFrequency((int)((float)fmod(sp * 1000.0f, 5000.0) + sp * 200.0f + 5000.0f));
    if (ctl_a > 5.0f && ctl_a > sp * 2.1) ctl_a *= 0.5f;
    if ((m->GetButtons() & 2) && sp > 0.3f && ctl_a >= 0 && g_player_wrecked == 0) {
        ctl_c += 0.003f;
        ctl_a -= GetConfig()->Value4();
        if (ctl_a < 0) ctl_a = 0;
        car->rear_lights->elems[0].size = 20.0f;
        car->rear_lights->elems[1].size = 20.0f;
    } else {
        car->rear_lights->elems[0].size = 10.0f;
        car->rear_lights->elems[1].size = 10.0f;
        if ((m->GetButtons() & 2) && g_player_wrecked == 0) {
            ctl_c -= 0.1f;
            if (ctl_c < 0) ctl_c = 0;
            ctl_a -= 0.02f;
        }
    }
    float st = (m->GetX() - 320) * (1.0f / 320);
    if (g_player_wrecked != 0) st = 0;
    float t;
    if (GetConfig()->Value5() < sp) {
        t = st / ((sp - GetConfig()->Value5()) / 10.0f + 1.0f);
        t = t * t * t;
    } else {
        t = st * st * st;
    }
    float v = t * 0.75f;
    ctl_b = v;
    mouse_x = m->GetX();
    if (v > 0.75f) ctl_b = 0.75f;
    if (ctl_b < -0.75f) ctl_b = -0.75f;
    if (GetConfig()->Value1() < sp) {
        // original bug, kept: ctl_b is signed, so a turn to the right slows the car and one to the left speeds it up
        float v = ctl_a - GetConfig()->Value2() * ctl_b;
        ctl_a = v;
        if (g_offroad != 0) {
            if (v > 9.0f) ctl_a = v - 0.25f;
            else if (v > 5.0f) ctl_a = v - 0.15f;
        }
    }
    if (g_player_car == 0 || g_player_car == 1) cruise = 35.0f;
    if (cruise < ctl_a) ctl_a = cruise;
    if (ctl_c > 1.0f) ctl_c = 1.0f;
    if ((ctl_a > 0 && !(m->GetButtons() & 1)) || g_player_wrecked != 0) {
        ctl_a -= 0.05f;
        if (ctl_a < 0) ctl_a = 0;
    }
    if ((ctl_c > 0 && !(m->GetButtons() & 2)) || g_player_wrecked != 0) {
        ctl_c -= 0.1f;
        if (ctl_c < 0) ctl_c = 0;
    }
    float push;
    if (ctl_a < 0) {
        push = sp + ctl_a;
    } else {
        push = ctl_a - sp;
        if (ctl_a > 5.0f) {
            push = push / ((ctl_a - 4.6666665f) * 3.0f);
            if (m->GetButtons() & 2) push -= 0.3f;
        }
    }
    int rev = 0;
    if (ctl_a < 0) {
        push = -push;
        rev = 1;
    }
    if (ctl_a < -5.0f) {
        push = 0;
        rev = 1;
        ctl_a = -5.0f;
    }
    reverse = rev;
    car->car.PhysicsStep(ctl_b, push, 0, rev);
}

// orig 0x415550: clears the player controller's state and the car's ground-normal history (all up)
void TrafficCar::ResetControls()
{
    ctl_a = 0;
    ctl_b = 0;
    ctl_c = 0;
    for (int i = 0; i < 7; i++) car->car.normal_hist[i] = Vec3(0, 1.0f, 0);
}

// orig 0x415590: the joystick controller. Input device 4 turns the axes into the keyboard controller's four flags
// (original bug, kept: all four thresholds are +0.2, so a centred stick steers left and accelerates); otherwise Y
// accelerates (negative) or brakes (positive) in proportion, and X steers (cubed for device 2). Unlike with the keys
// and the mouse, the target speed doesn't fall when nothing accelerates, a wrecked car still steers (and drives on at
// that speed), and the verge doesn't slow the car down (g_offroad isn't looked at)
void TrafficCar::ControlJoystick(Joystick *joy)
{
    if (Fe_GetInputDevice() == 4) {
        float left = 0, right = 0, accel = 0, brake = 0;
        if (joy->GetX() < 0.2f) left = 1.0f;
        if (joy->GetX() > 0.2f) right = 1.0f;
        if (joy->GetY() < 0.2f) accel = 1.0f;
        if (joy->GetY() > 0.2f) brake = 1.0f;
        ControlDigital(left, right, accel, brake);
        return;
    }
    float sp = (car->car.prev_pos - car->car.node.pos).LenXZ();
    speed = sp;
    if (!g_wav_bank[1]->IsPlaying()) {
        g_wav_bank[1]->SetVolume(1.0f);
        g_wav_bank[1]->SetLoop(1);
        g_wav_bank[1]->Play();
    }
    if (joy->GetY() < 0 && g_player_wrecked == 0) {
        ctl_a += (float)(joy->GetY() * -0.12f);    // without the cast: ctl_a - y * 0.12f
        ctl_c = 0;
    }
    g_wav_bank[1]->SetFrequency((int)((float)fmod(sp * 1000.0f, 5000.0) + sp * 200.0f + 5000.0f));
    if (ctl_a > 5.0f && ctl_a > sp * 2.5) ctl_a *= 0.5f;
    if (joy->GetY() > 0 && sp > 0.3f && ctl_a >= 0 && g_player_wrecked == 0) {
        ctl_c += joy->GetY() * 0.01f;
        ctl_a -= joy->GetY() * 0.3f;
        if (ctl_a < 0) ctl_a = 0;
        car->rear_lights->elems[0].size = 20.0f;
        car->rear_lights->elems[1].size = 20.0f;
    } else {
        car->rear_lights->elems[0].size = 10.0f;
        car->rear_lights->elems[1].size = 10.0f;
        if (joy->GetY() > 0) {
            ctl_c -= joy->GetY() * 0.1f;
            if (ctl_c < 0) ctl_c = 0;
            ctl_a -= joy->GetY() * 0.02f;
        }
    }
    if (Fe_GetInputDevice() == 2) {
        float x = joy->GetX();
        x = joy->GetX() * x;
        ctl_b = joy->GetX() * x * 0.75f;
    } else {
        ctl_b = joy->GetX() * 0.75f;
    }
    if (ctl_b != 0 && ctl_a > 5.0f) {
        ctl_a -= ctl_b;     // signed as well: a turn to the left speeds the car up
        if (ctl_a < 5.0f) ctl_a = 5.0f;
    }
    if (g_player_car == 0 || g_player_car == 1) cruise = 35.0f;
    if (cruise < ctl_a) ctl_a = cruise;
    if (ctl_c > 1.0f) ctl_c = 1.0f;
    float push;
    if (ctl_a < 0) {
        push = sp + ctl_a;
    } else {
        push = ctl_a - sp;
        if (ctl_a > 5.0f) push = push / ((ctl_a - 4.6666665f) * 3.0f);
    }
    int rev = 0;
    if (ctl_a < 0) {
        push = -push;
        rev = 1;
    }
    if (ctl_a < -5.0f) {
        push = 0;
        rev = 1;
        ctl_a = -5.0f;
    }
    reverse = rev;
    car->car.PhysicsStep(ctl_b, push, 0, rev);
}

// orig 0x415A50 (not called anywhere; name and class unknown): returns its argument
int TrafficCar::Unknown415A50(int v)
{
    return v;
}

// ---- rain (orig 0x415A60)
// Matching decompilation: the rain (orig 0x415A60-0x415DEF).

extern int g_frame_no;              // 0x5B4B8C


// The rain: its drop count (game main's 4-byte object)
struct Rain {
    int count;
    Rain();
    ~Rain();
    void Show(Device *dev, CameraNode *cam, const Matrix *unused);
};

// orig 0x415A60
Rain::Rain()
{
    count = 400;
}

// orig 0x415A70
Rain::~Rain() {}

// orig 0x415A80: count random screen-space streaks, drawn as alpha-blended lines. Each drop takes
// four chaos steps; afterwards the generator is reseeded from the frame counter. The last argument (game main passes
// the camera's world matrix) is not read. The two vertices are a local static (destroyed at exit by orig 0x415DD0).
void Rain::Show(Device *dev, CameraNode *cam, const Matrix *unused)
{
    dev->SetCameraMatrix(&cam->world);
    Perspective(dev, cam->zoom, 1.0f, cam->znear, cam->zfar);
    dev->SetState(2, 0);
    Material mat;
    mat.SetBlend(4, 5);
    dev->SetMaterial(&mat);
    static GVertex drop_line_v[2];
    for (int i = 0; i < count; i++) {
        float a = Chaos();
        float b = Chaos();
        drop_line_v[0].pos = Vec3(Chaos() * 639.0f, b * 480.0f - 40.0f, (80.0f - a * 79.0f) * 20.0f);
        drop_line_v[1].pos = drop_line_v[0].pos + Vec3(0, a * 70.0f, 0);
        drop_line_v[0].c.r = 0.4f;
        drop_line_v[0].c.g = 0.4f;
        drop_line_v[0].c.b = 0.4f;
        drop_line_v[1].c.r = 0.6f;
        drop_line_v[1].c.g = 0.6f;
        drop_line_v[1].c.b = 0.6f;
        float d = Chaos() * 0.1f;
        drop_line_v[0].c.a = d + 0.1f;
        drop_line_v[1].c.a = d + 0.2f;
        dev->Begin(2);
        dev->Vertex(&drop_line_v[0]);
        dev->Vertex(&drop_line_v[1]);
        dev->Vertex(0);
    }
    float s = (float)fmod(g_chaos_seed, 100.0);
    g_chaos_seed = (float)fmod(s * 1.7313767671585083f, 1.0) * 9499.482421875f + g_frame_no;
    dev->SetState(2, 1);
}

// ---- collide (orig 0x415DF0)
// Matching decompilation: car-versus-car collision (orig 0x415DF0).

// Collide's products: a matrix with an inline empty constructor and destructor (EH states, no calls)
struct HullProduct : Matrix {
    HullProduct() {}
    ~HullProduct() {}
    HullProduct operator*(const Matrix &b) const throw();   // orig 0x409740
};
// Collide's matrices: an inline constructor, the out-of-line non-throwing destructor (the folded 0x409480)
struct HullMatrix : Matrix {
    HullMatrix() {}
    ~HullMatrix() throw();
    HullProduct operator*(const Matrix &b) const throw();   // orig 0x409740
};
HullMatrix TranslationH(const Vec3 &t);                     // orig 0x4098E0
HullProduct Translation(const Vec3 &t);                          // orig 0x4098E0 (the same code, folded)

// A point in the x-y plane times a matrix, inline (Hud_CourseMap's player point). A full three-term body compiles the
// same here (p.z is 0).
inline void Vec3::TimesMatrixXY(const Matrix &a)
{
    Set(Vec3(x * a.m[0][0] + y * a.m[1][0] + a.m[3][0], x * a.m[0][1] + y * a.m[1][1] + a.m[3][1],
             x * a.m[0][2] + y * a.m[1][2] + a.m[3][2]));
}

// The point-times-matrix of 0x409590 as an inline member: through `this` and a reference its terms get the ids that
// order each row x, y, z as in the original (written out with p's fields the rows ran z, y, x)
inline void Vec3::TimesMatrixInline(const Matrix &a)
{
    Vec3 t;
    t.Set(x * a.m[0][0] + y * a.m[1][0] + z * a.m[2][0] + a.m[3][0],
          x * a.m[0][1] + y * a.m[1][1] + z * a.m[2][1] + a.m[3][1],
          x * a.m[0][2] + y * a.m[1][2] + z * a.m[2][2] + a.m[3][2]);
    Set(t);
}

// orig 0x415DF0: a's hull pushed out of b's footprint; both cars moved apart, their drift and ground normals blended,
// damage added. 2 for a hard hit, 1 for a touch, 0 for none.
// The length as `float l2 = x*x + z*z; float len = (float)sqrt(l2);`. LenXZ() gave the same code except where a reload
// of b issues around the `b->car_type == 6` test, a tie decided by how many float symbols the length step creates (also
// matching: two copies of len or of k, sqrtf through dx and dz). More on the spelling:
// - Vectors are copied through Set (the copy constructor calls it, as in the limiters' part); the transform goes
//   through Set(x, y, z) into a block-local vector. Unary minus and the matrices' destructor are non-throwing (no EH
//   state stores around them, nor between the destructor calls at the returns).
// - The products and the position's translation are HullProducts, with an inline empty destructor (no EH state for these
//   temporaries, as in the original), while m, tn and tp are HullMatrix; the product is copied with the inline
//   Matrix::Copy. With a HullMatrix temporary VC6 pushes all four products' arguments before the first call.
// - `d -= 4; d += d; d += d;` (the original doubles twice; `* 2 * 2` is folded to `* 4`); the first coach test re-tests
//   a in its else branch; the parent through a local (its world matrix's address is taken right after the test).
// - car_type read where it is tested (a->car_type == 6), not through locals.
// The third parameter is unused: game main passes 1 at both of its calls.
// An original bug, probably: the first test below reads base_speed == 6, which no car has (GameMain gives 0, 10, 12, 15 or
// 20); the later ones read car_type, where 6 is the coach. So the first special case for a coach never runs.
int Cars_Collide(TrafficCar *a, TrafficCar *b, int unused)
{
    if (a->line_target < 3.0f) return 0;
    if (b->line_target < 3.0f) return 0;
    HullMatrix m;
    CarSpec *sa = a->car;
    Node *par = sa->car.node.parent;
    if (!par) return 0;
    Vec3 push(0, 0, 0);
    Vec3 best(0, 0, 0);
    push.x; best.x;   // no code: their x field symbols made here, so LenXZ squares x first
    const Matrix &world = par->world;
    HullMatrix tn = TranslationH(sa->car.node.pivot.NegNT());
    HullMatrix tp = TranslationH(sa->car.node.pivot);
    m.Copy(tn * sa->car.node.rot * tp * Translation(sa->car.node.pos) * world);
    int i;
    for (i = 0; i < 12; i++) {
        Vec3 p = sa->car.hull[i].pos;
        p.TimesMatrixInline(m);
        p.y = 0;
        push = g_sections[g_cur_section]->limiter->PushOut(b, p);
        if (push.LenXZ() > best.LenXZ()) best = push;
    }
    best.y = 0;
    Vec3 dir = best * 1.0f;
    Vec3 da = dir;
    Vec3 db = dir;
    if (a->base_speed == 6 && b->base_speed != 6) {
        da.Set(da * 0.5f);
        db.Set(db * 1.5f);
    } else if (a->base_speed != 6 && b->base_speed == 6) {
        da.Set(da * 1.5f);
        db.Set(db * 0.5f);
    }
    // sb read after the speed split
    CarSpec *sb = b->car;
    // b's wheels through a pointer, a's indexed, and the updates in the original's order (a's ppos, b's ppos, a's
    // pprev, b's pprev): VC6 then steps a pointer through each car's wheels, as the original (either change alone, or
    // both cars through pointers, stays longer)
    Wheel *wbs = sb->car.wheels;
    for (i = 0; i < 4; i++) {
        Wheel &wa = sa->car.wheels[i];
        Wheel &wb = wbs[i];
        wa.ppos.Set(wa.ppos + da);
        wb.ppos.Set(wb.ppos - db);
        wa.pprev.Set(wa.pprev + da);
        wb.pprev.Set(wb.pprev - db);
    }
    sa->car.node.pos.Set(sa->car.node.pos + da);
    sa->car.front_mid.Set(sa->car.front_mid + da);
    sa->car.rear_mid.Set(sa->car.rear_mid + da);
    sb->car.node.pos.Set(sb->car.node.pos - db);
    sb->car.front_mid.Set(sb->car.front_mid - db);
    sb->car.rear_mid.Set(sb->car.rear_mid - db);
    sa->car.prev_pos.Set(sa->car.prev_pos + da);
    sa->car.front_mid_prev.Set(sa->car.front_mid_prev + da);
    sa->car.rear_mid_prev.Set(sa->car.rear_mid_prev + da);
    sb->car.prev_pos.Set(sb->car.prev_pos - db);
    sb->car.front_mid_prev.Set(sb->car.front_mid_prev - db);
    sb->car.rear_mid_prev.Set(sb->car.rear_mid_prev - db);
    float l2 = best.x * best.x + best.z * best.z;
    float len = (float)sqrt(l2);
    if (len != 0) {
        float k = len * 0.2f;
        if (k > 0.4f) k = 0.4f;
        Vec3 tmp = sa->car.drift;
        float t = k;
        if (a->car_type == 6) t = k * 0.2f;
        sa->car.drift.LerpOut(sa->car.drift, sb->car.drift, t);
        t = k;
        if (b->car_type == 6) t = k * 0.2f;
        sb->car.drift.LerpOut(sb->car.drift, tmp, t);
        if (a->hit_phase == 0 || b->hit_phase == 0) {
            Vec3 n = sa->car.node.pos - sb->car.node.pos;
            n.Normalize();
            k *= 0.5f;
            if (k > 0.15f) k = 0.15f;
            // b's history through a pointer, a's indexed: VC6 then steps a pointer through each array (esi, edi), as
            // the original; both indexed it stepped b's and reached a's through the bases' difference
            Vec3 *hb = sb->car.normal_hist;
            for (i = 0; i < 7; i++) {
                t = k;
                if (a->car_type == 6) t = k * 0.2f;
                sa->car.normal_hist[i].LerpOut(sa->car.normal_hist[i], n * 1.0f, t);
                t = k;
                if (b->car_type == 6) t = k * 0.2f;
                hb[i].LerpOut(hb[i], n.NegNT() * 1.0f, t);
            }
        }
        a->hit_phase++;
        if (a->hit_phase >= 32) a->hit_phase = 0;
    }
    if (len > 0.2f) {
        // Original bug, kept: above 4 the damage starts again from 0 (4 * (d - 4)), so a push of 2.7 to 3.3 does less
        // damage than one of 2.6. At the road's edge (in GameMain) the same term is added to the plain length
        float d = len * 1.5f;
        if (d > 4.0f) {
            d -= 4.0f;
            d += d;
            d += d;
        }
        if (a->opponent || b->opponent) d *= 0.1f;
        a->damage += d;
        b->damage += d;
    }
    if (len > 4.0f) {
        a->hit_hard = 1;
        b->hit_hard = 1;
        return 2;
    }
    if (len != 0) return 1;
    return 0;
}

// orig 0x420B10: this = a + (b - a) * t (the empty statements: see the note before operator/; the three extra ones set
// the file's label counter so that GameMain keeps the original's `mov esi,dev` after the GameTimer construction and the
// jump over its second copy: 1-6 extra give that, 0 and 7 merge the two)
inline void Vec3::LerpOut(const Vec3 &a, const Vec3 &b, float t)
{
    do { } while (0); do { } while (0); do { } while (0);
    EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100 EMPTY100
    x = (b.x - a.x) * t + a.x;
    y = (b.y - a.y) * t + a.y;
    z = (b.z - a.z) * t + a.z;
}

// ---- gamemain (orig 0x416720)
// Matching decompilation: game main's file (orig 0x416720-0x420BDF): the front end's queries, Hud_CourseMap (orig
// 0x416760: the race's track map; its static's atexit destructor is orig 0x417AB0), GameMain (orig 0x417AC0: the
// start-up, the menu, the race set-up, the race loop and the exit; its function-local statics' atexit destructors are
// orig 0x4207F0-0x420840, and its deletes emit SaveData's scalar deleting destructor, orig 0x420BC0), and the small
// functions at the end (out-of-line helpers of the vector and matrix classes, SectionTemplate's constructor and
// destructor, Light's destructor, a sprite's rotation). Built with /Ox /Oa /GX (no /Gf: identical strings have separate
// copies); GameMain alone assumes aliasing (#pragma optimize("a", off)).
#undef GetObject            // windows.h's GetObjectA would rename SceneLoader::GetObject

// The length of (x, y, z), its components passed by value
inline float Len3(float x, float y, float z) { return (float)sqrt(x * x + y * y + z * z); }

struct Device;
// A light node (GameMain's two lights, sun and light2, are the directional ones below)
struct Light : Node {
    char pad134[0x14C - 0x134];
    Vec3 color;             // +0x14C
    Light();                                                // orig 0x460310 (lights3dge.cpp)
    virtual ~Light() {}                                     // orig 0x420B70 (its ??_G with the vtable 0x475C0C: 0x420B50)
    void SetIntensity(float i);                             // orig 0x460490
};
// A directional light (lights3dge.cpp): game main's sun and its second scene's light. The original builds both with
// DirLight's constructor (0x460380, which stores DirLight's vtable 0x477324) and destroys the local one with 0x420B70
// directly: three calls and the unwind path. Both destructors are written inline, empty: VC6 drops DirLight's vtable
// store in ~DirLight as dead (Light's follows at once), so ~DirLight's copy has ~Light's bytes and the linker folds the
// two (lights3dge.cpp's DirLight ??_G at 0x460420 likewise stores only Light's vtable). Game main calls ~DirLight (out
// of line, its allowance used up); that copy comes first and needs Light's vtable, whose ??_G calls ~Light out of line,
// so the copies run ~DirLight, ??_GLight, ~Light: with ~DirLight's dropped by the fold, the original's ??_GLight,
// ~Light. An implicit ~DirLight is generated at game main's unwind path, after ??_GSaveData
struct DirLight : Light {
    DirLight();                                             // orig 0x460380
    ~DirLight() {}                                          // folded with ~Light (0x420B70)
};
struct SceneLoader;
struct ObjectNode;
struct TexCache;
struct Texture;
struct Device;

// orig 0x420B80: the corner basis as a rotation by angle (game main turns the speedometer's hand with it). The two
// rows go through Vec2 temporaries: their second components pass through the stack. Inline, defined after the light
// classes and before SaveData's ??_G is first needed (game main's deletes), so its copy follows ~Light and precedes
// ??_GSaveData, the original's order (in the class, it comes before ~DirLight's; after game main, after ??_GSaveData)
inline void SpriteElem::SetRotation(float angle)
{
    float s = (float)sin(angle);
    float c = (float)cos(angle);
    axis[0] = Vec2(-c, -s);
    axis[1] = Vec2(-s, c);
}

extern int g_d3d_ok; // 0x47B5A8: d3d.vd made a device at start-up; starts at 1, so it is never 0
#include "alibi.h"

// orig 0x416720 (the front end's "Voodoo" option)
int Game_GetVoodooAvailable()
{
    return g_voodoo_ok;
}

// orig 0x416730
int Game_GetD3DAvailable()
{
    return g_d3d_ok;
}

// orig 0x416740: a track's best time, 0 without save data
float Game_GetBestTime(int track)
{
    if (g_save_data) return g_save_data->BestTime(track);
    return 0;
}

// ---- Hud_CourseMap and GameMain (orig 0x416760, 0x417AC0) -------------------------------------------------------------------------------------
// The declarations below are the parts of the other systems Hud_CourseMap and GameMain use.

void SetGameConfig(GameConfig *c);                          // orig 0x428250
int PassThrough(int v);                                     // orig 0x40BA40
int Music_Menu(int on);                                     // orig 0x40BB70
char *Cd_Root();                                            // orig 0x429120
struct Device;
struct Image;
struct FeScreen {
    void *display;          // +0x00
    Keyboard *keyboard;     // +0x04
    Joystick *joystick;     // +0x08
    Image *back;            // +0x0C
    Mouse *mouse;           // +0x10
    FeScreen();                                             // orig 0x4210E0
    ~FeScreen();                                            // orig 0x421100
    int Create();                                           // orig 0x421130
    int ShowIntro();                                        // orig 0x421230
    int Stub();                                             // orig 0x421250
    int ShowLogo();                                         // orig 0x421260
    int TouchTimer();                                       // orig 0x421500
    int FreeBack();                                         // orig 0x4217E0
    int Loading(float progress);                            // orig 0x421810
    int RunMenu(int driver, int track, int car, int car_variant, int input, int options);  // orig 0x421930
    int CloseDisplay();                                     // orig 0x421970
};
void App_SetPalette(const unsigned char *pal);              // orig 0x42CB00
int App_SetDither(int on);                                  // orig 0x42CB40
struct Texture;
struct Scene;
struct ObjectNode;
int CarModel_Prepare(ObjectNode **parts, SceneLoader *loader, int unused, Texture *envtex, unsigned int flags,
                     int model);                            // orig 0x4082B0 (the model is unused too)
struct Device;
struct TrafficCar;
// A car's wheel as seen from the CarSpec: wheel k at spec + k * 0x1BAC (its fields from spec + 0x1B4)
struct CarWheel {
    char pad00[0x1B4];
    Vec3 node_pos;          // +0x1B4
    char pad1c0[0x1CC - 0x1C0];
    Matrix rot;             // +0x1CC
    char pad20c[0x290 - 0x20C];
    Vec3 ppos;              // +0x290
    Vec3 pprev;             // +0x29C
    char pad2a8[0x2CC - 0x2A8];
    float diameter;         // +0x2CC
    char pad2d0[0x2D4 - 0x2D0];
    float spin;             // +0x2D4
    char pad2d8[0x2EC - 0x2D8];
    int contact;            // +0x2EC
    char pad2f0[0x1BAC - 0x2F0];
};
struct HullPoint {
    Vec3 pos;
    char pad0c[0x20 - 0x0C];
};
// The car's physics body as game main sees it (CarSpec + 0x28)
struct CarBody {
    char pad00[0x18];
    Node *parent;          // +0x18 (spec +0x40)
    char pad1c[0x58 - 0x1C];
    Vec3 pos;               // +0x58 (spec +0x80)
    Vec3 pivot;             // +0x64 (spec +0x8C)
    Matrix rot;             // +0x70 (spec +0x98)
    char padb0[0x7008 - 0xB0];
    Vec3 drift;             // +0x7008 (spec +0x7030)
    HullPoint hull[12];    // +0x7014 (spec +0x703C)
    Vec3 prev_pos;          // +0x7194 (spec +0x71BC)
    Vec3 last_move;         // +0x71A0 (spec +0x71C8)
    char pad71ac[0x71B8 - 0x71AC];
    Vec3 normal_hist[7];    // +0x71B8 (spec +0x71E0)
    char pad720c[0x724C - 0x720C];
    Vec3 ground_push;       // +0x724C (spec +0x7274)
    int unused7258;         // +0x7258 (spec +0x7280)
    Vec3 front_mid;         // +0x725C (spec +0x7284)
    Vec3 rear_mid;          // +0x7268
    Vec3 front_mid_prev;    // +0x7274
    Vec3 rear_mid_prev;     // +0x7280
    char pad728c[0x7290 - 0x728C];
};
struct CarVan1 : CarSpec { CarVan1(); };                    // orig 0x407BF0
struct CarVan2 : CarSpec { CarVan2(); };                    // orig 0x407EE0
struct CarHatch1 : CarSpec { CarHatch1(); };                // orig 0x407050
struct CarHatch2 : CarSpec { CarHatch2(); };                // orig 0x407900
struct CarSaloon1 : CarSpec { CarSaloon1(); };              // orig 0x406A70
struct CarSaloon2 : CarSpec { CarSaloon2(); };              // orig 0x406D60
struct CarCoach : CarSpec { CarCoach(); };                  // orig 0x406780
struct CarPorsche : CarSpec { CarPorsche(); };              // orig 0x407330
struct CarCoupe : CarSpec { CarCoupe(); };                  // orig 0x407620
int CarSpec_Build(TexCache *cache, CarSpec *spec, ObjectNode **parts, int no_lights, SpriteElem *m5,
                  SpriteElem *m6, SpriteElem *m7, int model, const char *skin);  // orig 0x408700
#define ROW(mat, k) (*(Vec3 *)(mat).m[k])
// The car's wheels, 0x1BAC apart, as offsets from the CarSpec's start (see CarWheel)
#define WHEEL3(c, k) (((CarWheel *)g_car_array[c])[k])
// The same through a CarSpec pointer
#define CAR_BODY(s) (*(CarBody *)&(s)->car)
#define CAR_WHEEL(s, k) (((CarWheel *)(s))[k])
struct SectionDesc {
    char model[0x100];      // +0x000
    char texpath[0x100];    // +0x100
    int number;             // +0x200 the section's number, 1-8 as in g_seq (not read)
    int curved;             // +0x204
    float width;            // +0x208
    float slope;            // +0x20C the verge's rise per 20 units from the road's edge (three times that beyond 0.9 of the road's width)
    float obj_min;          // +0x210 the scenery's range along the section, in percent
    float obj_max;          // +0x214
    float obj_density;      // +0x218 objects / 8
    float unused21c;        // +0x21C 0.3 for some; nothing reads it
};
struct SeqRow {
    int index;              // +0x00 the row's number (not read)
    char seq[4];            // +0x04 the templates of the sequence, 0 ends it
    float weight;           // +0x08
};
#include "particles.h"
#include "font3d.h"
#include "error3dge.h"
#include "params.h"
int Music_InGame(int on);                                   // orig 0x40BC90
int Sfx_Load();                                             // orig 0x40BDC0
struct Scene;
#define g_start_anim g_anims[0]
#define g_end_anim g_anims[1]
extern SectionDesc g_section_desc[8];
extern SeqRow g_seq[7];
Scenery *g_trackside_list[1184];                        // 0x49CE70
TrackSection *g_sections[151];                 // 0x5B3CC8
inline void FreeSave(SaveData *d) { delete d; }  // the late deletes: VC6 calls ??_GSaveData there (a second-round expansion)
// The track records one line at a time (g_route as 0x20-byte records)
struct TrackRec {
    float f[7];
    float dist;             // +0x1C
};
#define g_track_lines ((TrackRec *)g_route)
Matrix FromAxisAngleM(const Vec3 &axis, float angle);       // orig 0x45E220 (game main's: a plain matrix)
MathMatrix TranslationMath(const Vec3 &t);                  // orig 0x4098E0 (game main's: a MathMatrix)
struct Vec3i : Vec3 { Vec3i(float a, float b, float c) { x = a; y = b; z = c; } };

extern int g_section_count; // 0x47B5AC
// A sky file name (an array of this struct: 8-aligned in .data, as in the original)
struct SkyName {
    char file[80];
};
extern SkyName g_sky_names[9];
extern float g_chaos_seed; // 0x47B5B0
extern int g_rand_seed; // 0x47B5B4
extern const char g_porsche_tex[5][48] = {     // 0x4753B8 [colour + 5 * model]
    "ar.dat/car/porsche4.bmp",
    "ar.dat/car/porsche2.bmp",
    "ar.dat/car/porsche.bmp",
    "ar.dat/car/porsche3.bmp",
    "ar.dat/car/porsche5.bmp",
};
extern const char g_coupe_tex[5][48] = {       // 0x4754A8 [colour]; indexed [variant - 5 * car] for a Duel's opponent, which has the other car
    "ar.dat/car/coupe.bmp",
    "ar.dat/car/coupe2.bmp",
    "ar.dat/car/coupe7.bmp",
    "ar.dat/car/coupe3.bmp",
    "ar.dat/car/coupe4.bmp",
};
extern const char g_van2_tex[2][48] = {"ar.dat/textures/van2a.bmp", "ar.dat/textures/van2b.bmp"};      // 0x475598
extern const char g_bus_tex[8][48] = {       // 0x4755F8
    "ar.dat/textures/bus1.bmp",
    "ar.dat/textures/bus2.bmp",
    "ar.dat/textures/bus5.bmp",
    "ar.dat/textures/bus6.bmp",
    "ar.dat/textures/bus7.bmp",
    "ar.dat/textures/bus8.bmp",
    "ar.dat/textures/bus9.bmp",
    "ar.dat/textures/bus10.bmp",
};
extern const char g_volvo_tex[3][48] = {"ar.dat/car/volvo2.bmp", "ar.dat/car/volvo3.bmp", "ar.dat/car/volvo4.bmp"};     // 0x475778
extern const char g_carmap_tex[3][48] = {"ar.dat/car/carmap2.bmp", "ar.dat/car/carmap2b.bmp", "ar.dat/car/carmap2c.bmp"};    // 0x475808
extern const char g_audi_tex[3][48] = {"ar.dat/car/audi.bmp", "ar.dat/car/audix2.bmp", "ar.dat/car/audix3.bmp"};      // 0x475898
extern const char g_golf_tex[3][48] = {"ar.dat/car/golf.bmp", "ar.dat/car/golf2.bmp", "ar.dat/car/golf3.bmp"};      // 0x475928
CarSpec *g_car_array[32];    // 0x49CDF0
extern const char g_driver_names[4][16] = {   // 0x4759B8 "d3d.vd", "voodoo.vd", ... (the float constants after it,
    "d3d.vd",                                   // 0x4759F8, are this object's own: 100, 10, 999999, 200)
    "voodoo.vd",
    "soft.vd",
    "soft.vd",
};
extern unsigned int g_sky_colours[10]; // 0x47B890 0x00RRGGBB by sky (9 skies; the last value is the float 1.0)
// The length of (x, 0, z), its components passed by value
__forceinline float LenXZF(float x, float z) { return (float)sqrt(x * x + z * z); }
__forceinline float LenXZF(const Vec3 &v) { return (float)sqrt(v.x * v.x + v.z * v.z); }
// One message: 0 (the function returns) on WM_QUIT
#define PUMP_ONE(m) \
    if (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) { \
        if (!GetMessage(&m, 0, 0, 0)) return 0; \
        TranslateMessage(&m); \
        DispatchMessage(&m); \
    }
#define TELL_LAUNCHER(l, msg) \
    if (PassThrough(l)) SendMessage((HWND)PassThrough(l), msg, 0, 0)
// One message during a race's set-up and tear-down: WM_QUIT leaves the enclosing loop (while the sections are built only
// that one, and the set-up goes on without the rest of them; nothing in the game posts WM_QUIT)
#define PUMP_BREAK(m) \
    if (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) { \
        if (!GetMessage(&m, 0, 0, 0)) break; \
        TranslateMessage(&m); \
        DispatchMessage(&m); \
    }
// The game's own two random generators seeded from the time-stamp counter. Original bug, kept: the runtime's rand(),
// which picks the other cars' types and directions, is never seeded, so these are the same at every start
#define SEED_FROM_TSC() \
    __int64 tsc; \
    __asm { rdtsc } \
    __asm { lea edi, tsc } \
    __asm { mov [edi], eax } \
    __asm { mov [edi+4], edx } \
    g_chaos_seed = tsc * 0.0011131f; \
    __int64 tsc2; \
    __asm { rdtsc } \
    __asm { lea edi, tsc2 } \
    __asm { mov [edi], eax } \
    __asm { mov [edi+4], edx } \
    g_rand_seed = (int)tsc2 & 0xFFFF
// A car's physics body
#define BODY3(c) (*(CarBody *)&g_car_array[c]->car)

struct CarSpec;
struct ShadowMat;
void Sfx_Free();                                            // orig 0x40C1A0
int Font3D_Printf(Font3D *font, Device *dev, int x, int y, const char *fmt, ...);    // orig 0x429030
int Hud_CourseMap(Device *dev, int debug, int debug_car, Font3D *font);   // orig 0x416760
int g_place_order[32];        // 0x5B4158 car indices by distance
extern int g_view; // 0x47B5B8 the camera view 0..3 (F1)

// GameMain (orig 0x417AC0, below the track map): the whole program: start-up, the menu and one race (F1 starts the same
// one again). After the race it tells the launcher, which starts ar.bin again with /nologo for the menu. The track
// map's edge fade: 40 inside, down to 0 at the border (x 4..176, y 84..456)
inline float EdgeFade(float x, float y)
{
    float fy = 40.0f;
    float fx = 40.0f;
    if (x < 44.0f) fx = x - 4.0f;
    if (x > 136.0f) fx = 176.0f - x;
    if (y < 124.0f) fy = y - 84.0f;
    if (y > 416.0f) fy = 456.0f - y;
    float f = fx;
    if (fy < fx) f = fy;
    return f;
}

// orig 0x416760: the track map along the left edge of the screen (line 3, the inner line of the player's carriageway,
// rotated so the player's way points up) with a square for the player and in a Duel the opponent; with debug set, which
// never happens, for every car, and a column of the debug car's state. 0 (after a log line) when the track's last point
// has x or z 0. About the spelling:
// - up is a named local nobody reads (its EH state is in the original's table); SetCross's u and the
//   zero vector o are block locals, so they get no EH state, and SetCross is non-throwing.
// - The player's point is looked up again for the map origin (not through at).
// Dir's two differences in parentheses (a marker on each constructor argument, so dir.z = 0 waits for the x and y
// stores, as the original's) and m.m[0][0] mentioned once after the matrix is built ((void), no code: it numbers the
// field there; with the markers alone the strip loop's vx * m.m[0][0] loads m.m[0][0] first).
int Hud_CourseMap(Device *dev, int debug, int debug_car, Font3D *font)
{
    float sx = 300.0f / g_track_lines[(g_track_count - 1) * 6 + 3].f[0];
    float sz = 300.0f / g_track_lines[(g_track_count - 1) * 6 + 3].f[2];
    if (sx < 0) sx *= -1.0f;
    if (sz < 0) sz *= -1.0f;
    float s = sx;
    if (sz < sx) s = sz;
    if (s < 0.004f) s = 0.004f;
    int at = g_racers[1]->point + g_racers[1]->section * 40;
    int ahead = at + 40;
    if (ahead > g_track_count - 1) ahead = g_track_count - 1;
    // the differences in parentheses: a marker on each argument, so z = 0 is stored after x and y
    Vec3i dir((g_track_lines[ahead * 6 + 3].f[0] - g_track_lines[at * 6 + 3].f[0]), (g_track_lines[ahead * 6 + 3].f[2] - g_track_lines[at * 6 + 3].f[2]), 0);
    dir.NormalizeLS();
    Vec3i up(0, -1.0f, 0);
    Vec3 side;
    {
        Vec3i u(0, -1.0f, 0);
        Vec3i o(0, 0, 0);
        side.SetCrossNT(dir - o, u - o);
    }
    side.NormalizeLS();
    float angle = (float)acos(dir.y * -1.0f);
    MatrixV m;
    m.Set(ScaleMatrix(1.0f, 1.0f, 1.0f));
    m = FromAxisAngleM(side, -angle);
    // The player's point read into locals first, as the markers' cx/cz
    float px = g_track_lines[(g_racers[1]->point + g_racers[1]->section * 40) * 6 + 3].f[0];
    float pz = g_track_lines[(g_racers[1]->point + g_racers[1]->section * 40) * 6 + 3].f[2];
    Vec3 p(px * s, pz * s, 0);   // built here: its EH state store then waits for the Set call below, as the original's
    // The rotated point built by Vec3's three-float constructor (all three sums on the FPU stack, then stored x, y, z;
    // its arguments are evaluated z first), here and for the strip's points.
    {   // a block of its own (the function's local static below has the original's scope number with it)
        p.TimesMatrixXY(m);
    }
    p.z = 0.05f;
    p.x *= -1.0f;                  // the flip and the offset as statements of their own: VC6 turns
    p.x *= -1.0f;                  // `x * -1.0f + 90.0f` into 90 - x, the original multiplies (y's
    p.y *= -1.0f;                  // flip after x's second)
    p.x += 90.0f;
    p.y += 320.0f;
    Material mat;
    mat.SetBlend(4, 5);
    if (Fe_GetDriver() == 1) {
        mat.SetBlend(1, 0);
        mat.flags |= 2;
    }
    dev->SetMaterial(&mat);
    dev->SetState(2, 0);
    static GVertex pos_point;
    int step = (int)(g_track_count * 0.00390625f);      // 0 below 256 points, and then the loop doesn't end; the game's tracks have 760 or more
    if (g_track_lines[(g_track_count - 1) * 6 + 3].f[0] == 0 || g_track_lines[(g_track_count - 1) * 6 + 3].f[2] == 0) {
        cout << "Warning! ZERO!" << endl;
        return 0;
    }
    (void)m.m[0][0];    // no code: numbers the field here, which keeps the strip's vx * m.m[0][0] vx-first
    int n = 0;
    dev->Begin(3);
    int i;
    for (i = 0; i < g_track_count; i += step) {
        float vy = s * g_track_lines[i * 6 + 3].f[2];
        pos_point.pos.z = 0;
        pos_point.c.r = 0.7f;
        pos_point.c.g = 0.7f;
        pos_point.c.b = 0.7f;
        float vx = s * g_track_lines[i * 6 + 3].f[0];
        pos_point.pos.x = vx;
        pos_point.pos.y = vy;
        pos_point.pos.Set(Vec3(vy * m.m[1][0] + vx * m.m[0][0] + m.m[3][0], vx * m.m[0][1] + vy * m.m[1][1] + m.m[3][1],
                               vx * m.m[0][2] + vy * m.m[1][2] + m.m[3][2]));
        pos_point.pos.z = 0.05f;
        pos_point.pos.x *= -1.0f;
        pos_point.pos.x += p.x;
        float my = pos_point.pos.y;     // through a local
        pos_point.pos.y = my + p.y;
        if (pos_point.pos.x > 4.0f && pos_point.pos.x < 176.0f && pos_point.pos.y > 84.0f && pos_point.pos.y < 456.0f) {
            pos_point.c.a = (EdgeFade(pos_point.pos.x, pos_point.pos.y) / 40.0f) * 0.6f;   // parenthesised: two products, not one folded constant
            dev->Vertex(&pos_point);
            n++;
        } else if (n > 1) {
            dev->Vertex(0);
            dev->Begin(3);
            n = 0;
        }
    }
    if (n < 2) {
        pos_point.pos.x = 1.0f;
        pos_point.pos.y = 1.0f;
        pos_point.pos.z = 1.0f;
        pos_point.c.a = 0;
        dev->Vertex(&pos_point);
        dev->Vertex(&pos_point);
    }
    dev->Vertex(0);
    for (i = 31; i >= 0; i--) {
        float cx = g_track_lines[(g_racers[i]->point + g_racers[i]->section * 40) * 6 + 3].f[0];
        float cz = g_track_lines[(g_racers[i]->point + g_racers[i]->section * 40) * 6 + 3].f[2];
        float size = -2.0f;
        int draw = 1;
        if (debug && i == debug_car) {
            pos_point.c.r = 1.0f;
            pos_point.c.g = 1.0f;
            pos_point.c.b = 1.0f;
            size = 4.0f;
        } else if (g_duel && i == 0) {
            pos_point.c.r = 0;
            pos_point.c.g = 0;
            pos_point.c.b = 1.0f;
            size = 3.0f;
        } else if (i == 1) {
            pos_point.c.r = 1.0f;
            pos_point.c.g = 0;
            pos_point.c.b = 0;
            size = 3.0f;
        } else {
            draw = debug;
            float fi = (float)i;
            float r = (float)fmod(fi * 5.5555f, 0.6f);
            float g = (float)fmod(fi * 3.3333f, 0.6f);
            pos_point.c.b = (float)fmod(fi * 8.8888f, 0.6f);
            pos_point.c.r = r;
            pos_point.c.g = g;
        }
        double sx = cx * s;         // both scaled once, kept on the FPU stack for the products (as the original)
        double sz = cz * s;         // doubles: the conversions add temps, which renumber the products
        Vec3 c;                     // after the products' scaling: its construction is an EH barrier
        c.z = 0.05f;
        float y = sz * m.m[1][1] + sx * m.m[0][1] + m.m[3][1];
        float x = sz * m.m[1][0] + sx * m.m[0][0] + m.m[3][0];
        c.x = x * -1.0f;
        c.x += p.x;
        c.y = y + p.y;
        if (c.x > 4.0f && c.x < 176.0f && c.y > 84.0f && c.y < 456.0f && draw) {
            pos_point.c.a = (EdgeFade(c.x, c.y) / 40.0f);    // redundant parentheses
            dev->Begin(3);
            float h = -size;
            pos_point.pos = c + Vec3i(h, h, 0);
            dev->Vertex(&pos_point);
            pos_point.pos = c + Vec3i(size, h, 0);
            dev->Vertex(&pos_point);
            pos_point.pos = c + Vec3i(size, size, 0);
            dev->Vertex(&pos_point);
            pos_point.pos = c + Vec3i(h, size, 0);
            dev->Vertex(&pos_point);
            pos_point.pos = c + Vec3i(h, h, 0);
            dev->Vertex(&pos_point);
            dev->Vertex(0);
        }
    }
    dev->SetState(2, 1);
    if (debug) {
        // Each value through buf: itoa as a statement of its own, then buf printed (the original reloads buf's address
        // for every print)
        char buf[16];
        dev->Frame(1);
        Font3D_Printf(font, dev, 0x19A, 0x32, "Car: ");
        itoa(debug_car, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x32, buf);
        Font3D_Printf(font, dev, 0x19A, 0x46, "curblock: ");
        itoa(g_racers[debug_car]->section, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x46, buf);
        Font3D_Printf(font, dev, 0x19A, 0x5A, "curclock: ");
        itoa(g_racers[debug_car]->point, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x5A, buf);
        Font3D_Printf(font, dev, 0x19A, 0x6E, "distance: ");
        itoa((int)g_racers[debug_car]->dist, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x6E, buf);
        Font3D_Printf(font, dev, 0x19A, 0x6E, "distance: ");
        itoa((int)g_racers[debug_car]->dist, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x6E, buf);
        Font3D_Printf(font, dev, 0x19A, 0x82, "dir: ");
        itoa((int)g_racers[debug_car]->heading, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x82, buf);
        Font3D_Printf(font, dev, 0x19A, 0x96, "haste: ");
        itoa((int)g_racers[debug_car]->cruise, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x96, buf);
        Font3D_Printf(font, dev, 0x19A, 0xAA, "speed: ");
        itoa((int)g_racers[debug_car]->speed, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0xAA, buf);
        Font3D_Printf(font, dev, 0x19A, 0xBE, "lane: ");
        itoa((int)g_racers[debug_car]->line, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0xBE, buf);
        Font3D_Printf(font, dev, 0x19A, 0xD2, "intlane: ");
        itoa((int)g_racers[debug_car]->line_target, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0xD2, buf);
        Font3D_Printf(font, dev, 0x19A, 0xE6, "interpol: ");
        itoa((int)(g_racers[debug_car]->lane_t * 100.0f), buf, 10);
        Font3D_Printf(font, dev, 0x226, 0xE6, buf);
        Font3D_Printf(font, dev, 0x19A, 0xFA, "islinked: ");
        itoa(g_racers[debug_car]->attached, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0xFA, buf);
        Font3D_Printf(font, dev, 0x19A, 0x10E, "isaid: ");
        itoa(g_racers[debug_car]->nearby, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x10E, buf);
        Font3D_Printf(font, dev, 0x19A, 0x122, "computer: ");
        itoa(g_racers[debug_car]->computer, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x122, buf);
        Font3D_Printf(font, dev, 0x19A, 0x136, "competitor: ");
        itoa(g_racers[debug_car]->opponent, buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x136, buf);
        Font3D_Printf(font, dev, 0x19A, 0x14A, "drivet: ");
        itoa((int)(g_racers[debug_car]->ctl_a * 1000.0f), buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x14A, buf);
        Font3D_Printf(font, dev, 0x19A, 0x15E, "drives: ");
        itoa((int)(g_racers[debug_car]->ctl_b * 1000.0f), buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x15E, buf);
        Font3D_Printf(font, dev, 0x19A, 0x172, "driveb: ");
        itoa((int)(g_racers[debug_car]->ctl_c * 1000.0f), buf, 10);
        Font3D_Printf(font, dev, 0x226, 0x172, buf);
    }
    return 1;
}

// orig 0x417AC0: GameMain (its notes above EdgeFade)
#pragma optimize("a", off)     // game main alone assumes aliasing (the rest of the file: /Oa)
int AppInfo::GameMain()
{
    int launcher = (int)FindWindow("Autobahn Racing", 0);
    int batch;   // the race loop's scenery batch: declared here for its dead read in the scenery set-up
    if (!launcher) return 0;
    App_Show(1);
    GameConfig *config = new GameConfig("ar.dat/conf.txt");
    if (!config) {
        TELL_LAUNCHER(launcher, WM_USER);
        return 0;
    }
    SetGameConfig(config);
    g_player_wrecked = 0;
    g_save_data = new SaveData(argv[0]);
    if (!g_save_data) {
        TELL_LAUNCHER(launcher, WM_USER);
        return 0;
    }
    if (g_save_data->no_save) cout << "Warning : Could not load config file." << endl;
    int nologo = 0;
    // strcmp, not memcmp: against a constant string VC6 expands strcmp as repe cmpsb over its length + 1 (8 here), the
    // original's; memcmp(argv[1], "/nologo", 8) gives two dwords (repe cmpsd) under every switch
    if (argc == 2 && strcmp(argv[1], "/nologo") == 0) nologo = 1;
    SEED_FROM_TSC();
    Driver *drv = new Driver("voodoo.vd");
    if (drv) {
        if (drv->IsValid() && drv->GetDefaultDevice()) g_voodoo_ok = 1;
        delete drv;
    }
    drv = new Driver("d3d.vd");
    App_Show(1);
    if (drv) {
        if (drv->IsValid()) {
            if (drv->GetDefaultDevice()) g_d3d_ok = 1;
            App_Show(1);
        }
        delete drv;
        App_Show(1);
    }
    Joystick joystick;
    Mouse mouse;
    Keyboard keyboard;
    FeScreen fe;
    if (!fe.Create()) {
        cout << "Menu bad." << endl;
        TELL_LAUNCHER(launcher, WM_USER);
        return 0;
    }
    Music_Menu(1);
    fe.keyboard = &keyboard;
    fe.joystick = &joystick;
    fe.mouse = &mouse;
    if (!nologo && !g_intro_done && fe.ShowIntro() && fe.Stub() && fe.TouchTimer()) fe.ShowLogo();
    g_intro_done = 1;
    int res = fe.RunMenu(g_save_data->driver, g_save_data->track, g_save_data->car, g_save_data->car_variant,
                         g_save_data->input, g_save_data->options);
    if (res == -1) {
        fe.CloseDisplay();
        Music_Menu(0);
        if (g_save_data) delete g_save_data;
        TELL_LAUNCHER(launcher, WM_USER);
        return 0x13D;
    }
    g_save_data->driver = Fe_GetDriver();
    g_save_data->track = Fe_GetTrack();
    g_save_data->car = Fe_GetCar();
    g_save_data->car_variant = Fe_GetCarVariant();
    g_save_data->input = Fe_GetInputDevice();
    g_save_data->options = (Fe_GetOption3() << 1 | Fe_GetMusic()) << 2 | Fe_GetDetail();
    // a local static nothing reads (orig 0x47FC74, its literal 0x47FCE8); no other use of the name is known
    static char *save_file = "AUTO5819.DAT";
    if (res == 1) g_duel = 1;
    else if (res == 2) g_duel = 0;
    if (Fe_GetDriver() >= 2) g_software = 1;
    g_traffic_level = Fe_GetTraffic();
    fe.FreeBack();
    fe.Loading(0.1f);
    MSG msg;
    PUMP_ONE(msg);
    char path[256];
    strcpy(path, Cd_Root());
    Fe_GetMissionLength();
    g_section_count = Fe_GetSectionCount();
    g_track_count = g_section_count * 40;
    // an original bug: a random race can have weather 3 (mainmenu.cpp), so 3 by day (the clear dawn sky, without sun or
    // rain), 6 at dawn or dusk (the clear night sky) and 9 at night: past the end of g_sky_names
    static int sky_dome_index = Fe_GetTimeOfDay() * 3 + Fe_GetWeather();
    const char *skyname = g_sky_names[sky_dome_index].file;
    Fe_GetTimeOfDay();
    Fe_GetTrackSeed();
    if (Fe_GetWeather() == 2) config->weather = 1;
    Texture *chrome = new Texture("ar.dat/chrome.jpg", 0x10, 3);
    g_chrome_tex = chrome;
    Texture *stophalo = new Texture("ar.dat/flare/stophalo.bmp", 0x10, 3);
    Texture *tunglow = new Texture("ar.dat/flare/tunglow.bmp", 0x10, 3);
    ObjectNode **w_van1 = new ObjectNode *[5];
    ObjectNode **w_van2 = new ObjectNode *[5];
    ObjectNode **w_hatch1 = new ObjectNode *[5];
    ObjectNode **w_hatch2 = new ObjectNode *[5];
    ObjectNode **w_saloon1 = new ObjectNode *[5];
    ObjectNode **w_saloon2 = new ObjectNode *[5];
    ObjectNode **w_coach = new ObjectNode *[5];
    ObjectNode **w_porsche = new ObjectNode *[5];
    ObjectNode **w_coupe = new ObjectNode *[5];
    SceneLoader *models[9];
    SceneLoader *van1 = new Loader3DS("ar.dat/car/van1.3ds", "ar.dat/car/");
    models[0] = van1;
    SceneLoader *van2 = new Loader3DS("ar.dat/car/van2.3ds", "ar.dat/car/");
    models[1] = van2;
    SceneLoader *hatch1 = new Loader3DS("ar.dat/car/hatch1.3ds", "ar.dat/car/");
    models[2] = hatch1;
    SceneLoader *hatch2 = new Loader3DS("ar.dat/car/hatch2.3ds", "ar.dat/car/");
    models[3] = hatch2;
    SceneLoader *saloon1 = new Loader3DS("ar.dat/car/saloon1.3ds", "ar.dat/car/");
    models[4] = saloon1;
    SceneLoader *saloon2 = new Loader3DS("ar.dat/car/saloon2.3ds", "ar.dat/car/");
    models[5] = saloon2;
    SceneLoader *coach = new Loader3DS("ar.dat/car/coach.3ds", "ar.dat/car/");
    models[6] = coach;
    SceneLoader *porsche = new Loader3DS("ar.dat/car/porsche.3ds", "ar.dat/car/");
    models[7] = porsche;
    SceneLoader *coupe = new Loader3DS("ar.dat/car/coupe.3ds", "ar.dat/car/");
    models[8] = coupe;
    // A string nothing uses (orig 0x47FE80): only its literal is left
    char *unused_key = "AijbinG ogkoKAGOk NAGEJGn iuIOVJIOA JVIOVNOAIEVMOI";
    CarModel_Prepare(w_van1, van1, g_software, 0, 3, 0);
    CarModel_Prepare(w_van2, van2, g_software, 0, 3, 1);
    CarModel_Prepare(w_hatch1, hatch1, g_software, 0, 1, 2);
    CarModel_Prepare(w_hatch2, hatch2, g_software, 0, 1, 3);
    CarModel_Prepare(w_saloon1, saloon1, g_software, 0, 1, 4);
    CarModel_Prepare(w_saloon2, saloon2, g_software, 0, 0, 5);
    CarModel_Prepare(w_coach, coach, g_software, 0, 0, 6);
    CarModel_Prepare(w_porsche, porsche, g_software, chrome, 10, 7);
    CarModel_Prepare(w_coupe, coupe, g_software, chrome, 10, 8);
    g_cur_car = 0;
    g_5B4C14 = 1;
    int tick = 0;
    int variant = 2;
    for (int i = 0; i < 32; i++) {
        int type = rand() % 7;
        if (++tick > 5) {
            tick = 0;
            fe.Loading(i * 0.0125f + 0.1f);
        }
        const char *tex = 0;
        if (i == 1) {
            if (Fe_GetCar() == 0) {
                type = 7;
                variant = Fe_GetCarVariant();
            }
            if (Fe_GetCar() == 1) {
                type = 8;
                variant = Fe_GetCarVariant();
            }
            tex = g_porsche_tex[variant + Fe_GetCar() * 5];     // for car 1 on into g_coupe_tex, the table behind it
            g_player_car = Fe_GetCar();
        }
        if (g_duel && i == 0) {
            if (Fe_GetCar() == 0) {
                type = 8;
                variant = 0;
            }
            if (Fe_GetCar() == 1) {
                type = 7;
                variant = 0;
            }
            tex = g_coupe_tex[variant - Fe_GetCar() * 5];       // for car 1 back into g_porsche_tex
            g_duel_player_car = Fe_GetCar();
        }
        SpriteElem *tun = new SpriteElem(tunglow);
        SpriteElem *halo = new SpriteElem(stophalo);
        int cls = 0;
        switch (type) {
        case 0:
            g_car_array[i] = new CarVan1;
            CarSpec_Build(van1->textures, g_car_array[i], w_van1, g_software, tun, halo, tun, 0, 0);
            cls = 10;
            break;
        case 1:
            tex = g_van2_tex[i & 1];
            g_car_array[i] = new CarVan2;
            CarSpec_Build(van1->textures, g_car_array[i], w_van2, g_software, tun, halo, tun, 1, tex);
            cls = 10;
            break;
        case 2:
            tex = g_audi_tex[i % 3];
            g_car_array[i] = new CarHatch1;
            CarSpec_Build(van1->textures, g_car_array[i], w_hatch1, g_software, tun, halo, tun, 2, tex);
            cls = 15;
            break;
        case 3:
            tex = g_golf_tex[i % 3];
            g_car_array[i] = new CarHatch2;
            CarSpec_Build(van1->textures, g_car_array[i], w_hatch2, g_software, tun, halo, tun, 3, tex);
            cls = 15;
            break;
        case 4:
            tex = g_carmap_tex[i % 3];
            g_car_array[i] = new CarSaloon1;
            CarSpec_Build(van1->textures, g_car_array[i], w_saloon1, g_software, tun, halo, tun, 4, tex);
            cls = 20;
            break;
        case 5:
            tex = g_volvo_tex[i % 3];
            g_car_array[i] = new CarSaloon2;
            CarSpec_Build(van1->textures, g_car_array[i], w_saloon2, g_software, tun, halo, tun, 5, tex);
            cls = 20;
            break;
        case 6:
            tex = g_bus_tex[i & 7];
            g_car_array[i] = new CarCoach;
            CarSpec_Build(van1->textures, g_car_array[i], w_coach, g_software, tun, halo, tun, 6, tex);
            cls = 12;
            break;
        case 7:
            g_car_array[i] = new CarPorsche;
            CarSpec_Build(van1->textures, g_car_array[i], w_porsche, g_software, tun, halo, tun, 7, tex);
            g_car_array[i]->envmap = 1;
            break;
        case 8:
            g_car_array[i] = new CarCoupe;
            CarSpec_Build(van1->textures, g_car_array[i], w_coupe, g_software, tun, halo, tun, 8, tex);
            g_car_array[i]->envmap = 1;
            break;
        default:
            cout << "NO SUCH CAR TYPE: " << i << endl;
            TELL_LAUNCHER(launcher, WM_USER);
            return 0;
        }
        g_racers[i] = new TrafficCar(g_car_array[i], i, cls, type);
    }
    Scene scene1;
    ShadowMat shadow(van1->textures);
    int esc_prev = 0;
    PUMP_ONE(msg);
    ((Node *)&CAR_BODY(g_car_array[0]))->AttachTo(&scene1);
    // Original bug, kept: scene1 is only a child of scene2 and never drawn itself, so this ambient light and fog have no
    // effect; the race has no fog.
    scene1.ambient.Copy(Vec3i(0.5f, 0.5f, 0.6f));
    scene1.fog_mode = 1;
    scene1.fog.Copy(Vec3i(0.1f, 0.1f, 0.2f));
    Light *sun = new DirLight;
    sun->SetIntensity(1.0f);
    sun->AttachTo(&scene1);
    sun->pos.Copy(Vec3i(4500.0f, 340.0f, -2550.0f));
    // original bug, kept: a directional light, but turned from this fixed place towards the player's car in every frame, so
    // its direction changes as the car drives by, and it isn't the drawn sun's (sun.dir below)
    sun->SetTarget((Node *)&CAR_BODY(g_car_array[1]));
    sun->color.Copy(Vec3i(1.0f, 1.0f, 1.0f));
    for (g_cur_car = 0; g_cur_car < 32; g_cur_car++) {
        for (int k = 0; k < 4; k++) {
            WHEEL3(g_cur_car, k).ppos.y = 5.0f;
            WHEEL3(g_cur_car, k).pprev.Copy(WHEEL3(g_cur_car, k).ppos);
        }
        BODY3(g_cur_car).pos.Copy((WHEEL3(g_cur_car, 0).ppos + WHEEL3(g_cur_car, 1).ppos + WHEEL3(g_cur_car, 2).ppos +
                                   WHEEL3(g_cur_car, 3).ppos) * 0.25f);
        // Copy written out (the original expands it here; GameMain's inline budget is spent by now, so Copy would be a
        // call): references to both vectors keep their offsets from the car's base, as the expanded Copy does
        Vec3 &pp = BODY3(g_cur_car).prev_pos;
        const Vec3 &p = BODY3(g_cur_car).pos;
        pp.x = p.x;
        pp.y = p.y;
        pp.z = p.z;
    }
    g_cur_car = 0;
    PUMP_ONE(msg);
    PUMP_ONE(msg);
    int first = 1;
    while (!g_restart) {
        if (keyboard.keys[1] && !first) break;
        first = 0;
        for (int h = 0; h < 16; h++) {
            Vec3 &ch = g_avg_camera_history[h];
            ch.x = 0;
            ch.y = 0;
            ch.z = 0;
        }
        Scene *scene2 = new Scene;
        g_race_scene = scene2;
        scene1.AttachTo(scene2);
        CameraNode camera;
        camera.AttachTo(scene2);
        camera.SetFar(2560.0f);
        camera.SetNear(1.0f);
        camera.pos.y = 1.0f;
        DirLight light2;
        light2.SetIntensity(1.0f);
        light2.AttachTo(scene2);
        light2.pos.Set(GVec(0.0f, 100.0f, 3512.0f));
        // original bug, kept: neither node's world position is worked out yet (both 0), so LookAtNode falls back to +x; as
        // the light is directional and has no target, its direction stays that, and neither this position nor the one set
        // from the sun's direction below matters
        light2.LookAtNode(&camera);
        light2.LookAtNode(&camera);
        if (Fe_GetTimeOfDay() == 2) {
            light2.color.Set(GVec(0.2f, 0.2f, 0.2f));
        } else {
            light2.color.Set(GVec(1.0f, 0.8f, 0.8f));
        }
        PUMP_BREAK(msg);
        float hand_t = 0.0f;            // only counted up, never read

        char num[16], text[16];
        MSG msg2;
        char line[128];
        g_start_anim = new Loader3DS("ar.dat/anims/strtanim.3ds", "ar.dat/textures/");
        g_end_anim = new Loader3DS("ar.dat/anims/endanim.3ds", "ar.dat/textures/");
        if (!g_start_anim || g_start_anim->failed) {
            cout << "could not open start anim" << endl;
            TELL_LAUNCHER(launcher, WM_USER);
            return 0;
        }
        if (!g_end_anim || g_end_anim->failed) {
            cout << "could not open end anim" << endl;
            TELL_LAUNCHER(launcher, WM_USER);
            return 0;
        }
        float total_weight = 0.0f;
        for (int w = 0; w < 14; w++) total_weight += g_scenery_kinds[w].weight;
        int nobj = 0;
        if (Fe_GetTrackSeed() == 317.0f) {
            SEED_FROM_TSC();
        } else {
            g_chaos_seed = Fe_GetTrackSeed();
            g_rand_seed = (int)Fe_GetTrackSeed() & 0xFFFF;
        }
        int type = 0;
        // The sequence position and the exit section as two ints: the original keeps sub with race_ms and exit_section
        // by limit.
        int sub, exit_section;
        sub = 0;
        exit_section = 0;
        float curve = 0.0f;
        fe.Loading(0.5f);
        for (int t = 0; t < 8; t++) {
            g_course_defs[t].loader = (SceneLoader *)new Loader3DS(g_section_desc[t].model,
                                                                         g_section_desc[t].texpath);
            g_course_defs[t].object = g_course_defs[t].loader->GetObject(0);
            g_course_defs[t].scene = g_course_defs[t].loader->GetScene();   // the accessor
            g_course_defs[t].nobjects = g_course_defs[t].loader->ObjectCount();
            g_course_defs[t].textures = g_course_defs[t].loader->textures;
            SectionTemplate_Prepare(&g_course_defs[t]);
        }
        for (int i2 = 0; i2 < g_section_count; i2++) {
            PUMP_BREAK(msg);
            if (keyboard.keys[1]) {
                g_restart = 1;
                break;
            }
            if (++tick > 5) {
                tick = 0;
                fe.Loading((float)(i2 * 0.2 / g_section_count) + 0.7f);
            }
            if (!g_seq[type].seq[sub]) {
                float r = Chaos();
                int row = 0;
                if (r > 0.0f) {
                    while (1) {
                        r -= g_seq[row].weight;
                        if (r <= 0.0f) break;
                        row++;
                    }
                    if (row > 6) row = 6;
                }
                type = row;
                sub = 0;
                if (i2 >= g_section_count - 6) {
                    if (g_seq[row].seq[2]) {
                        if (!exit_section) {
                            exit_section = i2;
                            type = 4;
                        }
                    } else if (i2 >= g_section_count - 4 && !exit_section) {
                        exit_section = i2;
                        type = 4;
                    }
                }
            }
            g_sections[i2] = new TrackSection;
            g_sections[i2]->Init(&g_course_defs[g_seq[type].seq[sub] - 1], g_seq[type].seq[sub] - 1, i2);
            if (g_sections[i2]->IsFailed()) {
                TELL_LAUNCHER(launcher, WM_USER);
                return 0;
            }
            if (g_section_desc[g_seq[type].seq[sub] - 1].curved) {
                float bx = (Chaos() + 1.0f) * 0.15f;
                float bz = Chaos() - 0.5f;
                bz += bz;
                if (curve < -1.5f && bz < 0.0f) bz = -bz;
                if (curve > 1.5f && bz > 0.0f) bz = -bz;
                g_sections[i2]->bend.Assign(bx, 0.0f, bz);
                g_sections[i2]->bend.Normalize();
                curve += g_sections[i2]->bend.z / g_sections[i2]->bend.x;
            }
            g_sections[i2]->road_width = g_section_desc[g_seq[type].seq[sub] - 1].width * 20.0f;
            g_sections[i2]->verge_slope = g_section_desc[g_seq[type].seq[sub] - 1].slope / 20.0f;
            if (type == 6) g_sections[i2]->has_rain = 0;
            else g_sections[i2]->has_rain = 1;
            g_sections[i2]->AttachTo(scene2);
            g_sections[i2]->attached = 1;
            if (i2 > 0) g_sections[i2]->Attach(g_sections[i2 - 1]);
            sub++;
        }
        if (g_restart) break;
        PUMP_BREAK(msg);
        Sky sky(skyname);
        Rain rain;
        PUMP_BREAK(msg);
        float prev_h = 0.0f;
        for (i2 = g_section_count - 1; i2 >= 0; i2--) {   // i2 again: one counter for the three loops
            Vec3 &bend = g_sections[i2]->bend;   // SetHeight in both branches (VC6 folds the then-branch's call into the else's)
            if (LenXZF(bend.x, bend.z) != 0.0f) {
                float h = Chaos() * 200.0f - 100.0f;
                if (i2 < 6) h = 0.0f;
                g_sections[i2]->Place(bend, h, prev_h);
                prev_h = h;
                g_sections[i2]->SetHeight(h);
            } else
                g_sections[i2]->SetHeight(prev_h);
            // (no braces on this else: VC6 numbers the scopes; the numbers are in the local statics' names, so in .bss)
        }
        PUMP_BREAK(msg);
        for (i2 = 0; i2 < g_section_count; i2++) {   // i2 again (above)
            if (g_sections[i2]->limiter) {   // no count > 0 test: the for's own entry test (the original stores j = 0 first)
                for (int j = 0; j < g_sections[i2]->limiter->count; j++) {
                    float mx = g_sections[i2]->limiter->pts[j].x;
                    if (mx != 31337.0f) {
                        g_sections[i2]->limiter->pts[j] *= g_sections[i2]->rot;
                        g_sections[i2]->limiter->pts[j] += g_sections[i2]->pos;
                    }
                }
            }
        }
        Track_Build();
        fe.Loading(0.9f);
        for (int i5 = 0; i5 < g_section_count; i5++) {
            if (g_section_desc[g_sections[i5]->type].obj_min != g_section_desc[g_sections[i5]->type].obj_max &&
                g_section_desc[g_sections[i5]->type].obj_density > 0.0f) {
                for (int j = 0; j < (int)(g_section_desc[g_sections[i5]->type].obj_density * 8.0f); j++) {
                    float r = Chaos() * total_weight;
                    int k;
                    for (k = 0; k < 14; k++) {
                        r -= g_scenery_kinds[k].weight;
                        if (r <= 0.0f) break;
                    }
                    if (k >= 14) k = 13;
                    float t = ((float)j / (g_section_desc[g_sections[i5]->type].obj_density * 8.0f) * 0.8f + 0.1f) *
                                  (g_section_desc[g_sections[i5]->type].obj_max -
                                   g_section_desc[g_sections[i5]->type].obj_min) +
                              g_section_desc[g_sections[i5]->type].obj_min;
                    Vec3 pos = MidpointAt(i5, t);
                    Vec3 dir = TrackAcross();
                    dir.Normalize();
                    g_trackside_list[nobj] = new Scenery(k, pos, dir, GroundHeight(pos.x, pos.z));
                    if (!g_trackside_list[nobj] || g_trackside_list[nobj]->Failed()) {
                        TELL_LAUNCHER(launcher, WM_USER);
                        return 0;
                    }
                    g_trackside_list[nobj]->AttachTo(scene2);
                    g_trackside_list[nobj]->attached = 1;
                    nobj++;
                }
            }
        }
        g_scenery_count = nobj;
        batch;   // dead read, no code (a stand-in): batch's symbol numbered here orders g_attach_lo's loads as the original
        fe.Loading(0.93f);
        for (int i6 = 1; i6 < g_section_count; i6++) {
            for (int j = 0; j < g_sections[i6]->tmpl->nobjects; j++) {
                // The entry test reads the list through ml, the loop through m: VC6 then shares no *m between them and
                // tests it in memory, reloading it in the body, as the original. && instead of an if keeps the scope
                // count (an if takes two scope numbers): the local statics after these loops keep their names.
                Material **ml = g_sections[i6]->GetModel()->mesh->ListMaterials(), **m = ml;
                if (*ml)
                    do (*m)->texture && ((*m)->texture = g_sections[0]->tmpl->textures->Add((*m)->texture)); while (*++m);
            }
        }
        fe.Loading(0.95f);
        for (i6 = 0; i6 < g_scenery_count; i6++) {   // i6 again: one counter for both material loops
            for (int j = 0; j < g_trackside_list[i6]->loader->ObjectCount(); j++) {
                Material **ml = g_trackside_list[i6]->loader->GetObject(j)->mesh->ListMaterials(), **m = ml;
                if (*ml)
                    do (*m)->texture && ((*m)->texture = g_sections[0]->tmpl->textures->Add((*m)->texture)); while (*++m);
            }
        }
        fe.Loading(1.0f);
        for (int a = 0; a < 2; a++) {
            for (int j = 0; j < g_anims[a]->ObjectCount(); j++) {
                Material **ml = g_anims[a]->GetObject(j)->mesh->ListMaterials(), **m = ml;
                if (ml && *ml)   // (an if here: this loop had one more)
                    do if ((*m)->texture) (*m)->texture = g_sections[0]->tmpl->textures->Add((*m)->texture); while (*++m);
            }
        }
        for (int c = 1; c < 9; c++) {
            SceneLoader *l = models[c];
            for (int j = 0; j < l->ObjectCount(); j++) {
                Material **ml = l->GetObject(j)->mesh->ListMaterials(), **m = ml;
                if (*ml)
                    do (*m)->texture && ((*m)->texture = ((TexCache *)van1->textures)->Add((*m)->texture)); while (*++m);
            }
        }
        Music_Menu(0);
        fe.CloseDisplay();
        App_Show(1);
        Driver driver(g_driver_names[Fe_GetDriver()]);
        App_Show(1);
        if (!driver.IsValid()) {
            cout << "could not open vd" << endl;
            TELL_LAUNCHER(launcher, WM_USER);
            return 0;
        }
        Device *dev = driver.GetDefaultDevice();
        if (!dev) {
            cout << "vd had no devices" << endl;
            TELL_LAUNCHER(launcher, WM_USER);
            return 0;
        }
        Device *dev2 = driver.GetDefaultDevice();
        if (dev2) dev = dev2;
        App_Show(1);
        App_SetDither(0);
        if (g_software) {
            dev->SetState(1, 0);
            Image pal("ar.dat/paletti.bmp");
            if (pal.IsError() || pal.format != 8) {
                cout << "Can't open palette!" << endl;
                TELL_LAUNCHER(launcher, WM_USER);
                return 0;
            }
            App_SetPalette(pal.palette);
        }
        if (Fe_GetDriver() == 2) {
            if (!dev->Open(320, 240)) {
                cout << "could not open video mode" << endl;
                TELL_LAUNCHER(launcher, WM_USER);
                return 0;
            }
        } else if (!dev->Open(640, 480)) {
            cout << "could not open video mode" << endl;
            TELL_LAUNCHER(launcher, WM_USER);
            return 0;
        }
        if (Fe_GetTimeOfDay() == 0) {
            if (g_software) dev->SetState(1, 0);
            scene2->ambient.Set(GVec(0.5f, 0.45f, 0.4f));
        } else if (Fe_GetTimeOfDay() == 1) {
            if (g_software) dev->SetState(1, 0);
            scene2->ambient.Set(GVec(0.4f, 0.35f, 0.3f));
        } else {
            scene2->ambient.Set(GVec(0.3f, 0.3f, 0.4f));
        }
        chrome->Upload(dev);
        ((TexCache *)van1->textures)->UploadAll(dev);
        g_sections[0]->UploadTextures(dev);
        sky.UploadPicture(dev);
        tunglow->Upload(dev);
        stophalo->Upload(dev);
        Sun sun(dev, scene2);
        sun.dir.Set(g_sections[g_section_count - 1]->pos - g_sections[0]->pos);
        sun.dir.Normalize();
        sun.dir.y = 0.2f;
        sun.dir.Normalize();
        Vec3 lightdir = g_sections[g_section_count - 1]->pos - g_sections[0]->pos;
        lightdir.Normalize();
        lightdir.y = 0.2f;
        lightdir.Normalize();
        light2.pos.Set(lightdir * 3150.0f);
        light2.pos.y *= 0.02f;
        lightdir.x *= -1.0f;    // not read again
        lightdir.z *= -1.0f;
        PUMP_BREAK(msg);
        g_smoke = new DamageSmoke("ar.dat/particle/smoke.tga", 0x28, dev);
        g_smoke->Init(0.7f);
        g_smoke->AttachTo(scene2);
        g_smoke->pos.Assign(0.0f, 0.0f, 0.0f);
        g_smoke->Setup(dev, g_software);
        Font3D font1("ar.dat/font/mittari.tga", "0123456789", 8, 1);
        if (font1.NotReady()) Fatal3DGE("[FONT: Init failed]");
        font1.texture->Upload(dev);
        Font3D *font2;
        if (Fe_GetDriver() == 2) font2 = new Font3D("ar.dat/menu/fontlo.tga", "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!'#@$\x9c_&/()=+'-\x8f\x8e\x99\x86\x84\x94^*,.;:<>|\xcf", 8, 0);
        else font2 = new Font3D("ar.dat/menu/font.tga", "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!'#@$\x9c_&/()=+'-\x8f\x8e\x99\x86\x84\x94^*,.;:<>|\xcf", 8, 0);
        if (font2->NotReady()) Fatal3DGE("[FONT2: Init failed]");
        font2->texture->Upload(dev);
        if (Fe_GetDriver() == 2) font2->small_hash = 1;
        Texture *speedo = new Texture("ar.dat/overlay/speedo.tga", 0x11, 1);
        Texture *hand = new Texture("ar.dat/overlay/hand01.tga", 0x11, 1);
        speedo->Upload(dev);
        hand->Upload(dev);
        g_speedo = new SpriteElem(speedo);
        g_hand = new SpriteElem(hand);
        g_speedo->material->SetBlend(4, 5);
        g_hand->material->SetBlend(4, 5);
        PUMP_BREAK(msg);
        Node camtarget;
        camtarget.pos.Assign(0.0f, 0.0f, 0.0f);
        camtarget.AttachTo(scene2);
        camera.SetTarget(&camtarget);
        Params params;
        {
            dev->SetClearColor(GVec((g_sky_colours[sky_dome_index] >> 16 & 0xFF) * 0.003921569f,
                                         (g_sky_colours[sky_dome_index] >> 8 & 0xFF) * 0.003921569f,
                                         (g_sky_colours[sky_dome_index] & 0xFF) * 0.003921569f));
        }
        g_global_timing.ElapsedMs();
    // original bug, kept: a restart (F1 at the end) doesn't reset the computer cars' speed, and cruise only below 1, so they
    // start as fast as they ended the last race (on a wreck car 0 gets speed 0, which is the opponent in a Duel)
    restart:
        {
            int race_ms = 0;
            int f1_prev = 0;
            g_global_timing.ElapsedMs();
            int wrongway = 0;
            float fade = 0.0f;
            int fadein = 1;
            int ended = 0;
            camtarget.pos.Assign(0.0f, 0.0f, 0.0f);
            camtarget.AttachTo(scene2);
            camera.SetTarget(&camtarget);
            g_race_state = 0;
            g_player_wrecked = 0;
            for (g_cur_car = 0; g_cur_car < 32; g_cur_car++) {
                g_car_current = g_cur_car;
                float lane = (float)(g_cur_car % 3);
                if (g_racers[g_cur_car]->heading == 1.0f) lane += 3.0f;
                float limit = 1450.0f;
                if (g_traffic_level == 1) limit = 850.0f;
                else if (g_traffic_level == 2) limit = 500.0f;
                if (limit > g_track_lines[(g_track_count - 1) * 6 + (int)lane].dist)
                    limit = g_track_lines[(g_track_count - 1) * 6 + (int)lane].dist;
                g_racers[g_cur_car]->node.AttachTo(scene2);
                g_racers[g_cur_car]->node.SetTarget((Node *)&CAR_BODY(g_racers[g_cur_car]->car));
                g_racers[g_cur_car]->envmap_scroll = 0;
                float d = Chaos() * limit;
                if (d > 140.0f && d < 300.0f) d += 100.0f;
                if (g_cur_car == 0 && g_duel) {
                    d = 155.0f;
                    g_racers[0]->heading = 1.0f;
                    lane = 5.0f;
                }
                if (g_cur_car == 1) {
                    d = 150.0f;
                    g_racers[1]->heading = 1.0f;
                    lane = 5.0f;
                }
                g_racers[g_cur_car]->dist = d;
                g_racers[g_cur_car]->prev_dist = d;
                g_racers[g_cur_car]->line = lane;
                g_racers[g_cur_car]->line_target = lane;
                g_racers[g_cur_car]->crashed = 0;
                camtarget.pos.Set(g_racers[g_cur_car]->LinePosAt(d, (int)lane));
                camtarget.pos.y = GroundHeight(camtarget.pos.x, camtarget.pos.z) + 2.5f;
                Object_CalcAngleNormals(g_racers[g_cur_car]->car->body);
                for (int k = 0; k < 4; k++) {
                    WHEEL3(g_cur_car, k).ppos.Set(WHEEL3(g_cur_car, k).node_pos * BODY3(g_cur_car).rot);
                    WHEEL3(g_cur_car, k).ppos += camtarget.pos;
                    WHEEL3(g_cur_car, k).pprev.Set(WHEEL3(g_cur_car, k).ppos);
                }
                g_racers[g_cur_car]->hit_hard = 0;
                g_racers[g_cur_car]->hit_phase = 0;
                g_racers[g_cur_car]->calm_frames = 0;
                BODY3(g_cur_car).pos.Set((WHEEL3(g_cur_car, 0).ppos + WHEEL3(g_cur_car, 1).ppos +
                                          WHEEL3(g_cur_car, 2).ppos + WHEEL3(g_cur_car, 3).ppos) * 0.25f);
                BODY3(g_cur_car).prev_pos.Set(BODY3(g_cur_car).pos);
                BODY3(g_cur_car).front_mid.Set((WHEEL3(g_cur_car, 0).ppos + WHEEL3(g_cur_car, 1).ppos) * 0.5f);
                BODY3(g_cur_car).rear_mid.Set((WHEEL3(g_cur_car, 2).ppos + WHEEL3(g_cur_car, 3).ppos) * 0.5f);
                BODY3(g_cur_car).front_mid_prev.Set(BODY3(g_cur_car).front_mid);
                BODY3(g_cur_car).rear_mid_prev.Set(BODY3(g_cur_car).rear_mid);
                ((Node *)&BODY3(g_cur_car))->AttachTo(scene2);
                g_racers[g_cur_car]->ResetControls();
                g_racers[g_cur_car]->prev_section = g_racers[g_cur_car]->SectionAt(g_racers[g_cur_car]->TrackDist(&BODY3(g_cur_car).pos));
                g_racers[g_cur_car]->prev_point = 0;
                g_racers[g_cur_car]->section = g_racers[g_cur_car]->prev_section;
                g_racers[g_cur_car]->point = 0;
                g_racers[g_cur_car]->attached = 1;
                BODY3(g_cur_car).drift.Assign(0.0f, -0.5f, 0.0f);
                for (int h2 = 0; h2 < 7; h2++) BODY3(g_cur_car).normal_hist[h2].Assign(0.0f, 1.0f, 0.0f);
                g_racers[g_cur_car]->unused40 = 0;
                g_racers[g_cur_car]->damage = 0.0f;
                g_racers[g_cur_car]->search_all = 2;
                if (g_racers[g_cur_car]->cruise < 1.0f) {
                    float r = Chaos();
                    g_racers[g_cur_car]->cruise = (float)fmod(r * 5.0f, 5.0) + g_racers[g_cur_car]->base_speed;
                }
                g_racers[g_cur_car]->on_road = (Race_Rand() & 0x3F) + 0x14;
                g_racers[g_cur_car]->hint = (Race_Rand() & 0x3F) + 0x14;
                if (g_cur_car == 1 || g_duel && g_cur_car == 0) {
                    g_racers[g_cur_car]->on_road = 15;
                    g_racers[g_cur_car]->hint = 15;
                    BODY3(g_cur_car).prev_pos.Set(BODY3(g_cur_car).pos);
                    Vec3 p0 = g_racers[g_cur_car]->LinePosAt(g_racers[g_cur_car]->dist, 5);
                    BODY3(g_cur_car).prev_pos.Set(p0);
                    p0.Set(g_racers[g_cur_car]->LinePosAt(g_racers[g_cur_car]->dist + 0.5f, 5));
                    BODY3(g_cur_car).pos.Set(p0);
                    BODY3(g_cur_car).pos.y = GroundHeight(BODY3(g_cur_car).pos.x, BODY3(g_cur_car).pos.z) + 9.0f;
                    BODY3(g_cur_car).prev_pos.y = BODY3(g_cur_car).pos.y;
                    g_racers[g_cur_car]->nearby = 1;
                    p0.y = BODY3(g_cur_car).pos.y;
                    Vec3 dir = BODY3(g_cur_car).pos - BODY3(g_cur_car).prev_pos;
                    dir.Normalize();
                    BODY3(g_cur_car).pos.Set(BODY3(g_cur_car).prev_pos);
                    float len = (float)sqrt(dir.z * dir.z + dir.x * dir.x);   // z first: VC6 loads the right square first
                    if (len != 0.0f && len < 100.0f) {
                        WHEEL3(g_cur_car, 0).pprev.Set(WHEEL3(g_cur_car, 0).ppos);
                        WHEEL3(g_cur_car, 1).pprev.Set(WHEEL3(g_cur_car, 1).ppos);
                        WHEEL3(g_cur_car, 2).pprev.Set(WHEEL3(g_cur_car, 2).ppos);
                        WHEEL3(g_cur_car, 3).pprev.Set(WHEEL3(g_cur_car, 3).ppos);
                        BODY3(g_cur_car).rot.SetScale(1.0f, 1.0f, 1.0f);
                        ROW(BODY3(g_cur_car).rot, 2).Set(dir);
                        ROW(BODY3(g_cur_car).rot, 1).Set(GVec(0.0f, 1.0f, 0.0f));
                        ROW(BODY3(g_cur_car).rot, 0).Set(Cross(ROW(BODY3(g_cur_car).rot, 1), ROW(BODY3(g_cur_car).rot, 2)));
                        WHEEL3(g_cur_car, 0).ppos.Set(WHEEL3(g_cur_car, 0).node_pos * BODY3(g_cur_car).rot);
                        WHEEL3(g_cur_car, 1).ppos.Set(WHEEL3(g_cur_car, 1).node_pos * BODY3(g_cur_car).rot);
                        WHEEL3(g_cur_car, 2).ppos.Set(WHEEL3(g_cur_car, 2).node_pos * BODY3(g_cur_car).rot);
                        WHEEL3(g_cur_car, 3).ppos.Set(WHEEL3(g_cur_car, 3).node_pos * BODY3(g_cur_car).rot);
                        WHEEL3(g_cur_car, 0).ppos += p0;
                        WHEEL3(g_cur_car, 1).ppos += p0;
                        WHEEL3(g_cur_car, 2).ppos += p0;
                        WHEEL3(g_cur_car, 3).ppos += p0;
                        WHEEL3(g_cur_car, 0).pprev.Set(WHEEL3(g_cur_car, 0).ppos);
                        WHEEL3(g_cur_car, 1).pprev.Set(WHEEL3(g_cur_car, 1).ppos);
                        WHEEL3(g_cur_car, 2).pprev.Set(WHEEL3(g_cur_car, 2).ppos);
                        WHEEL3(g_cur_car, 3).pprev.Set(WHEEL3(g_cur_car, 3).ppos);
                        BODY3(g_cur_car).prev_pos.Set(BODY3(g_cur_car).pos);
                        BODY3(g_cur_car).last_move.Set(GVec(0.0f, 0.0f, 0.0f));
                        BODY3(g_cur_car).front_mid_prev.Set(BODY3(g_cur_car).front_mid);
                        BODY3(g_cur_car).rear_mid_prev.Set(BODY3(g_cur_car).rear_mid);
                        BODY3(g_cur_car).unused7258 = 0;
                        BODY3(g_cur_car).ground_push.Assign(0.0f, 1.0f, 0.0f);
                        g_racers[g_cur_car]->ResetControls();
                    }
                }
            }
            g_cur_car = 1;
            // original bug, kept: camtarget is still at car 31's place, the loop's last, not at the player's, so the
            // first frame is seen from there, and in the next 15 or so the averaged camera stands on that side of the
            // car
            camera.pos.Set(camtarget.pos);
            camera.SetTarget(0);
            for (int h3 = 0; h3 < 16; h3++) g_avg_camera_history[h3].Set(camera.pos);
            camera.SetTarget((Node *)&CAR_BODY(g_car_array[g_cur_car]));
            g_track_length = g_track_lines[(g_track_count - 1) * 6].dist;   // line 0's distance
            g_racers[g_cur_car]->computer = 0;
            g_scene_5B4C04 = scene2;
            Cd_Root();
            if (!Music_InGame(1)) cout << "could not init game music" << endl;
            if (!Sfx_Load()) cout << "could not init game sounds" << endl;
            g_race_state = 0;
            GameTimer race_timer;
            batch = 0;
            int waiting = 1;
            int space_prev = 0;
            for (;;) {
                // all waiting messages, at most 5 in a row, before each frame
                if (PeekMessage(&msg2, 0, 0, 0, PM_NOREMOVE)) {
                    int n = 0;
                    while (PeekMessage(&msg2, 0, 0, 0, PM_NOREMOVE)) {
                        if (n++ >= 5) break;
                        if (!GetMessage(&msg2, 0, 0, 0)) {
                            n = -1;
                            break;
                        }
                        TranslateMessage(&msg2);
                        DispatchMessage(&msg2);
                    }
                    if (n == -1) break;
                    continue;
                }
                if (keyboard.Key(1) && !esc_prev && !ended) {
                    g_race_state = 1;
                    ended = 1;
                } else if (g_race_state != 0 && g_race_state != 4) {
                    ended = 1;
                }
                esc_prev = keyboard.Key(1);
                g_cur_car = 1;
                g_car_current = g_cur_car;
                g_cur_computer = g_racers[g_cur_car]->computer;
                g_racers[g_cur_car]->prev_dist = g_racers[g_cur_car]->dist;
                g_global_timing.ElapsedMs();
                int cheat = keyboard.keys[0x2A] && keyboard.keys[0x18] && keyboard.keys[0x19];
                g_cheat = cheat;
                if (g_debug_hud) {
                    if (keyboard.keys[0x1F] && !g_debug_key_prev) {
                        if (++g_debug_car >= 32) g_debug_car = 0;
                    }
                    g_debug_key_prev = keyboard.keys[0x1F];
                }
                if (waiting) {
                    int start = 0;
                    if (Fe_GetInputDevice() == 1) {
                        if (mouse.GetButtons() & 1) start = 1;
                    } else if (Fe_GetInputDevice() >= 2) {
                        if (joystick.GetY() < -0.5f) start = 1;
                    } else if (keyboard.keys[0x48]) {
                        start = 1;
                    }
                    if (!keyboard.keys[0x39] && space_prev || start) {
                        waiting = 0;
                        g_frame_no = 0;
                        race_timer.Start();
                        g_global_timing.Start();
                        g_global_timing.ElapsedMs();
                    }
                    space_prev = keyboard.keys[0x39];
                }
                dev->Frame(0);
                if (g_software) {
                    dev->ClearAll();
                } else {
                    dev->SetClearColor(GVec((g_sky_colours[sky_dome_index] >> 16 & 0xFF) * 0.003921569f,
                                             (g_sky_colours[sky_dome_index] >> 8 & 0xFF) * 0.003921569f,
                                             (g_sky_colours[sky_dome_index] & 0xFF) * 0.003921569f));
                    dev->ClearAll();
                    sky.Render(dev, &camera);
                }
                // the sections from two behind to one ahead are taken out of the scene beyond 2560 from the player and
                // put back within it (those further ahead stay in it from the set-up and are only culled); the same for
                // this frame's eighth of the scenery at 3260 (the last count % 8 pieces are never tested). Original bug,
                // kept: a restart (F1) doesn't put back the sections passed in the last race, so there the road ahead is
                // missing until it is the next section, for most kinds from about 2000 instead of 2560
                g_cur_car = 1;
                g_car_current = g_cur_car;
                g_cur_computer = g_racers[g_cur_car]->computer;
                g_racers[g_cur_car]->section = g_racers[g_cur_car]->SectionAt(g_racers[g_cur_car]->dist);
                g_racers[g_cur_car]->point = g_racers[g_cur_car]->PointAt(g_racers[g_cur_car]->dist);
                g_attach_lo = g_racers[g_cur_car]->section - 2;
                g_attach_hi = g_racers[g_cur_car]->section + 2;
                if (g_attach_lo < 0) g_attach_lo = 0;
                if (g_attach_hi > g_section_count) g_attach_hi = g_section_count;
                for (int s1 = g_attach_lo; s1 < g_attach_hi; s1++) {
                    float d = LenXZF(BODY3(g_cur_car).pos - g_sections[s1]->pos);
                    float d2 = LenXZF(BODY3(g_cur_car).pos - (g_sections[s1]->pos + g_sections[s1]->ends[1]));
                    if (d2 < d) d = d2;
                    if (d > 2560.0f) {
                        if (g_sections[s1]->attached) {
                            g_sections[s1]->attached = 0;
                            g_sections[s1]->Detach();
                        }
                    } else if (!g_sections[s1]->attached) {
                        g_sections[s1]->attached = 1;
                        g_sections[s1]->AttachTo(scene2);
                    }
                }
                g_attach_lo = batch * (g_scenery_count >> 3);
                g_attach_hi = (batch + 1) * (g_scenery_count >> 3);
                if (g_attach_hi > g_scenery_count) g_attach_hi = g_scenery_count;
                for (int s2 = g_attach_lo; s2 < g_attach_hi; s2++) {
                    if (LenXZF(BODY3(g_cur_car).pos - g_trackside_list[s2]->pos) > 3260.0f) {
                        if (g_trackside_list[s2]->attached) {
                            g_trackside_list[s2]->attached = 0;
                            g_trackside_list[s2]->Detach();
                        }
                    } else if (!g_trackside_list[s2]->attached) {
                        g_trackside_list[s2]->attached = 1;
                        g_trackside_list[s2]->AttachTo(scene2);
                    }
                }
                if (++batch >= 8) batch = 0;
                scene2->Update();
                scene2->Cull(&camera);
                scene2->Draw(dev, &camera);
                if (g_software != 1) {
                    for (int s3 = 0; s3 < 32; s3++) {
                        if (g_racers[s3]->attached) {
                            g_car_current = s3;
                            shadow.Draw(dev, g_car_array[s3], s3, &camera);
                        }
                    }
                    if (g_software != 1 && Fe_GetTimeOfDay() != 2 && Fe_GetWeather() < 2) sun.Render(dev, &camera);
                }
                if (!waiting) {
                    if (keyboard.keys[0x2A] && !g_horn_sound->IsPlaying()) g_horn_sound->Play();
                    if (keyboard.keys[0x3B] && !f1_prev) {
                        if (ended) {
                            if (g_race_state == 3) {
                                if (g_wav_bank[1]->IsPlaying()) g_wav_bank[1]->Stop();
                                if (g_wav_bank[0]->IsPlaying()) g_wav_bank[0]->Stop();
                                g_racers[0]->ResetControls();   // not the player's car, which is 1; no effect, as the restart calls it for every car
                                g_racers[0]->speed = 0.0f;
                                goto restart;
                            }
                        } else if (++g_view > 3) {
                            g_view = 0;
                        }
                    }
                    f1_prev = keyboard.keys[0x3B];
                }
                RankAll(g_racers);
                g_car_current = 1;
                float player_dist = g_racers[1]->UpdateDist();
                g_smoke->Update();
                g_smoke->emit = 0;
                // the camera: 1 chase high, 2 chase side, 3 rear view, 0 the driver's (ahead of the car's position, at
                // height 14). Each view has three EH states (fwd, sum, dir), as in the original's unwind map: the
                // swing's statement and view 0's turn call nothing that may throw while their temporaries live (unary
                // minus, Lerp's out-of-line copy and += as non-throwing declarations of the same functions); with the
                // throwing ones GameMain had 22 more states (127 against 105), each a destructor funclet. The original
                // stores only dir's state in each view, so SetScale and the sum's += are non-throwing here too
                // (SetScaleNT, AddNT)
                if (g_view == 1) {
                    camera.SetTarget(0);
                    Vec3 fwd = GVec(0.0f, 0.0f, 1.0f) * BODY3(g_cur_car).rot;
                    camera.rot.SetScaleNT(1.0f, 1.0f, 1.0f);
                    ROW(camera.rot, 2).Set(Normalized(fwd));
                    ROW(camera.rot, 1).Set(GVec(0.0f, 1.0f, 0.0f));
                    ROW(camera.rot, 0).Set(Cross(ROW(camera.rot, 1), ROW(camera.rot, 2)));
                    for (int h = 1; h < 16; h++) g_avg_camera_history[h - 1].Set(g_avg_camera_history[h]);
                    g_avg_camera_history[15].Set(BODY3(g_cur_car).pos);
                    GVec sum(0.0f, 0.0f, 0.0f);
                    for (int h2 = 0; h2 < 16; h2++) sum.AddNT(g_avg_camera_history[h2]);
                    camera.pos.Set(sum * 0.0625f);
                    Vec3 dir = camera.pos - BODY3(g_cur_car).pos;
                    dir.y = 0.0f;
                    float len = LenXZF(dir);
                    if (len < 5.0f || g_racers[g_cur_car]->reverse) {
                        float f = len * 0.2f;
                        if (g_racers[g_cur_car]->reverse) f = 0.0f;
                        float a = g_frame_no * 0.03f;
                        dir.LerpOutNT(Normalized(fwd.NegNT()) + GVec((float)sin(a), 0.0f, (float)cos(a)) * 0.1f, dir, f);
                    }
                    dir.y = 0.0f;
                    dir.Normalize();
                    GVec off(0.0f, 0.0f, LenXZF(BODY3(g_cur_car).pos - BODY3(g_cur_car).prev_pos) - 58.0f);
                    off *= camera.rot;
                    off.y = 0.0f;
                    camera.pos.Set(BODY3(g_cur_car).pos + dir * 38.0f + GVec(0.0f, 28.0f, 0.0f) + off);
                } else if (g_view == 2) {
                    camera.SetTarget(0);
                    Vec3 fwd = GVec(0.0f, 0.0f, 1.0f) * BODY3(g_cur_car).rot;
                    camera.rot.SetScaleNT(1.0f, 1.0f, 1.0f);
                    ROW(camera.rot, 2).Set(Normalized(fwd));
                    ROW(camera.rot, 1).Set(GVec(0.0f, 1.0f, 0.0f));
                    ROW(camera.rot, 0).Set(Cross(ROW(camera.rot, 1), ROW(camera.rot, 2)));
                    for (int h = 1; h < 16; h++) g_avg_camera_history[h - 1].Set(g_avg_camera_history[h]);
                    g_avg_camera_history[15].Set(BODY3(g_cur_car).pos);
                    GVec sum(0.0f, 0.0f, 0.0f);
                    for (int h2 = 0; h2 < 16; h2++) sum.AddNT(g_avg_camera_history[h2]);
                    camera.pos.Set(sum * 0.0625f);
                    Vec3 dir = camera.pos - BODY3(g_cur_car).pos;
                    dir.y = 0.0f;
                    float len = LenXZF(dir);
                    if (len < 5.0f || g_racers[g_cur_car]->reverse) {
                        float f = len * 0.2f;
                        if (g_racers[g_cur_car]->reverse) f = 0.0f;
                        float a = g_frame_no * 0.03f;
                        dir.LerpOutNT(Normalized(fwd.NegNT()) + GVec((float)sin(a), 0.0f, (float)cos(a)) * 0.1f, dir, f);
                    }
                    dir.y = 0.0f;
                    dir.Normalize();
                    GVec off(-32.0f, 0.0f, LenXZF(BODY3(g_cur_car).pos - BODY3(g_cur_car).prev_pos) - 68.0f);
                    off *= camera.rot;
                    camera.pos.Set(BODY3(g_cur_car).pos + dir * 40.0f + GVec(0.0f, 14.0f, 0.0f) + off);
                } else if (g_view == 3) {
                    camera.SetTarget(0);
                    Vec3 fwd = GVec(0.0f, 0.0f, 1.0f) * BODY3(g_cur_car).rot;
                    camera.rot.SetScaleNT(1.0f, 1.0f, 1.0f);
                    ROW(camera.rot, 2).Set(Normalized(fwd.NegNT()));
                    ROW(camera.rot, 1).Set(GVec(0.0f, 1.0f, 0.0f));
                    ROW(camera.rot, 0).Set(Cross(ROW(camera.rot, 1), ROW(camera.rot, 2)));
                    for (int h = 1; h < 16; h++) g_avg_camera_history[h - 1].Set(g_avg_camera_history[h]);
                    g_avg_camera_history[15].Set(BODY3(g_cur_car).pos);
                    GVec sum(0.0f, 0.0f, 0.0f);
                    for (int h2 = 0; h2 < 16; h2++) sum.AddNT(g_avg_camera_history[h2]);
                    camera.pos.Set(sum * 0.0625f);
                    Vec3 dir = camera.pos - BODY3(g_cur_car).pos;
                    dir.y = 0.0f;
                    float len = LenXZF(dir);
                    if (len < 5.0f || g_racers[g_cur_car]->reverse) {
                        float f = len * 0.2f;
                        if (g_racers[g_cur_car]->reverse) f = 0.0f;
                        float a = g_frame_no * 0.03f;
                        dir.LerpOutNT(Normalized(fwd.NegNT()) + GVec((float)sin(a), 0.0f, (float)cos(a)) * 0.1f, dir, f);
                    }
                    dir.y = 0.0f;
                    dir.Normalize();
                    GVec off(32.0f, 0.0f, -68.0f - LenXZF(BODY3(g_cur_car).pos - BODY3(g_cur_car).prev_pos));
                    off *= camera.rot;
                    off.y = 0.0f;
                    camera.pos.Set(BODY3(g_cur_car).pos - dir * 44.0f + GVec(0.0f, 14.0f, 0.0f) + off);
                } else {
                    camera.SetTarget(0);
                    Vec3 fwd = Normalized(BODY3(g_cur_car).pos - BODY3(g_cur_car).prev_pos);
                    fwd.AddNT(GVec(0.0f, 0.0f, 1.0f) * BODY3(g_cur_car).rot);
                    camera.rot.SetScaleNT(1.0f, 1.0f, 1.0f);
                    ROW(camera.rot, 2).Set(Normalized(fwd));
                    ROW(camera.rot, 1).Set(GVec(0.0f, 1.0f, 0.0f));
                    ROW(camera.rot, 0).Set(Cross(ROW(camera.rot, 1), ROW(camera.rot, 2)));
                    // original bug, kept: this view averages its own last places, not the car's as the others do.
                    // Between about 0.2 and 4.2 units a step the average is now behind the car, now ahead of it, and
                    // the camera jumps between 33 and 3 units (and the step) ahead of the car; slower, it stays at the
                    // near place, faster, at the far one
                    for (int h = 1; h < 16; h++) g_avg_camera_history[h - 1].Set(g_avg_camera_history[h]);
                    g_avg_camera_history[15].Set(camera.pos);
                    GVec sum(0.0f, 0.0f, 0.0f);
                    for (int h2 = 0; h2 < 16; h2++) sum.AddNT(g_avg_camera_history[h2]);
                    camera.pos.Set(sum * 0.0625f);
                    Vec3 dir = camera.pos - BODY3(g_cur_car).pos;
                    dir.y = 0.0f;
                    float len = LenXZF(dir);
                    if (len < 5.0f || g_racers[g_cur_car]->reverse) {
                        float f = len * 0.2f;
                        if (g_racers[g_cur_car]->reverse) f = 0.0f;
                        float a = g_frame_no * 0.03f;
                        dir.LerpOutNT(Normalized(fwd.NegNT()) + GVec((float)sin(a), 0.0f, (float)cos(a)) * 0.1f, dir, f);
                    }
                    dir.y = 0.0f;
                    dir.Normalize();
                    GVec off(0.0f, 0.0f, LenXZF(BODY3(g_cur_car).pos - BODY3(g_cur_car).prev_pos) + 18.0f);
                    off *= camera.rot;
                    camera.pos.Set(BODY3(g_cur_car).pos + dir * -15.0f + GVec(0.0f, 14.0f, 0.0f) + off);
                }
                if (g_race_state == 3 && ended) g_view = 1;
                for (int c1 = 0; c1 < 32; c1++) g_racers[c1]->hit_hard = 0;
                // each car: its section, lights, controls, lane changes and braking against the cars within 40,
                // collisions, cruise speed and the track edge (the counter is the set-up's i, not a new one: the
                // original's slots and reloads)
                for (i = 0; i < 32; i++) {
                    g_car_current = i;
                    g_cur_computer = g_racers[i]->computer;
                    if (g_racers[i]->search_all > 0) g_racers[i]->search_all--;
                    if (g_racers[i]->on_road > 0) g_racers[i]->on_road--;
                    if (g_racers[i]->hint > 0) g_racers[i]->hint--;
                    g_racers[i]->prev_section = g_racers[i]->section;
                    g_racers[i]->prev_point = g_racers[i]->point;
                    g_racers[i]->section = g_racers[i]->SectionAt(g_racers[i]->dist);
                    g_racers[i]->point = g_racers[i]->PointAt(g_racers[i]->dist);
                    g_cur_section = g_racers[i]->section;
                    g_cur_point = g_racers[i]->point;
                    if (i != 1) {
                        // head and tail lights by the distance from the player
                        float dd = g_racers[i]->dist - g_racers[1]->dist;
                        if (g_racers[i]->heading == 1.0f) {
                            float ahead = 1.0f;
                            float behind = 1.0f;
                            if (dd > 10.0f) {
                                ahead = 1.0f - (dd - 10.0f) * 0.1f;   // directly
                                if (ahead < 0.0f) ahead = 0.0f;
                            }
                            if (dd < -10.0f) {
                                behind = 1.0f - (-dd - 10.0f) * 0.1f;
                                if (behind < 0.0f) behind = 0.0f;
                            }
                            g_racers[i]->car->front_lights->elems[0].size = ahead * 10.0f;
                            g_racers[i]->car->front_lights->elems[1].size = ahead * 10.0f;
                            g_racers[i]->car->rear_lights->elems[0].size = behind * 10.0f;
                            g_racers[i]->car->rear_lights->elems[1].size = behind * 10.0f;
                        } else {
                            float ahead = 1.0f;
                            float behind = 1.0f;
                            if (dd > 10.0f) {
                                ahead = 1.0f - (dd - 10.0f) * 0.1f;   // directly
                                if (ahead < 0.0f) ahead = 0.0f;
                            }
                            if (dd < -10.0f) {
                                behind = 1.0f - (-dd - 10.0f) * 0.1f;
                                if (behind < 0.0f) behind = 0.0f;
                            }
                            g_racers[i]->car->front_lights->elems[0].size = behind * 10.0f;
                            g_racers[i]->car->front_lights->elems[1].size = behind * 10.0f;
                            g_racers[i]->car->rear_lights->elems[0].size = ahead * 10.0f;
                            g_racers[i]->car->rear_lights->elems[1].size = ahead * 10.0f;
                        }
                    }
                    if (g_racers[i]->attached && g_racers[i]->nearby && !CAR_WHEEL(g_racers[i]->car, 0).contact &&
                        !CAR_WHEEL(g_racers[i]->car, 1).contact && !CAR_WHEEL(g_racers[i]->car, 2).contact &&
                        !CAR_WHEEL(g_racers[i]->car, 3).contact)
                        CAR_BODY(g_racers[i]->car).drift *= 0.97f;
                    if (CAR_BODY(g_racers[i]->car).drift.y > 0.0f) CAR_BODY(g_racers[i]->car).drift.y = 0.0f;
                    if (!waiting) {
                        if (Fe_GetInputDevice() == 1 && !g_racers[i]->computer) g_racers[i]->ControlMouse(&mouse);
                        else if (Fe_GetInputDevice() >= 2 && !g_racers[i]->computer) g_racers[i]->ControlJoystick(&joystick);
                        else g_racers[i]->Update(&keyboard, 0, &camera, player_dist);
                    }
                    TrafficCar *ai = g_racers[i];
                    int lp = ai->rank;
                    if (lp >= 32 || lp < 0) {
                        cout << "LISTPOS ERROR - " << i << ": " << lp << endl;
                        TELL_LAUNCHER(launcher, WM_USER);
                        return 0;
                    }
                    int lo = lp;
                    int hi = lp;    // set with lo: the original keeps it in a register through lo's loop
                    while (lo >= 0 && (float)fabs(ai->dist - g_racers[g_place_order[lo]]->dist) < 40.0f) lo--;
                    if (lo < 0) lo = 0;
                    while (hi < 32 && (float)fabs(ai->dist - g_racers[g_place_order[hi]]->dist) < 40.0f) hi++;
                    if (hi >= 32) hi = 31;
                    if (ai->opponent) ai->unused40--;
                    int blocked = 0;
                    for (int j = lo; j < hi; j++) {
                        int oj = g_place_order[j];
                        float dd = g_racers[oj]->dist - g_racers[i]->dist;
                        if (g_racers[i]->heading != g_racers[oj]->heading) continue;
                        if (i == oj) continue;
                        if (dd > 0.0f && dd < 40.0f &&
                            (g_racers[i]->line == g_racers[oj]->line || g_racers[i]->line_target == g_racers[oj]->line_target) &&
                            g_racers[i]->line == g_racers[i]->line_target) {
                            // a car ahead on the same lane: change lanes when one is free (the Duel opponent changes
                            // without looking whether it is, and doesn't brake). Original bugs, kept: for oncoming
                            // cars, whose dist falls, dd > 0 is the car behind; below, k is a place but is compared
                            // with i, a car. And hi is exclusive but is cut to 31, so the car furthest along the track
                            // is never among these neighbours
                            int changed = 0;
                            if (dd < 32.0f) {
                                unsigned int occupied = 0;
                                if (!g_racers[i]->opponent) {
                                    for (int k = lo; k < hi; k++) {
                                        if (k == i) continue;
                                        float dq = g_racers[g_place_order[k]]->dist - g_racers[i]->dist;
                                        if (dq < 0.0f) dq = -dq;
                                        if (k <= i || dq < 12.0f) {
                                            float f = (float)fabs(g_racers[g_place_order[k]]->speed - g_racers[i]->speed) * 0.033333335f;
                                            if (f > 1.0f) f = 1.0f;
                                            f *= 0.6f;
                                            if (f < 0.2f) f = 0.2f;
                                            f *= 40.0f;
                                            if (dq < f)
                                                occupied |= (1 << (int)g_racers[g_place_order[k]]->line_target) |
                                                            (1 << (int)g_racers[g_place_order[k]]->line);
                                        }
                                    }
                                }
                                int tl = (int)g_racers[i]->line_target;
                                if (tl == 0) {
                                    if (!(occupied & 2)) {
                                        g_racers[i]->line_target = 1.0f;
                                        changed = 1;
                                    }
                                } else if (tl == 1) {
                                    int a = 0, b = 2;
                                    if (Race_Rand() & 8) {
                                        a = 2;
                                        b = 0;
                                    }
                                    if (!(occupied & (1 << a))) {
                                        g_racers[i]->line_target = (float)a;
                                        changed = 1;
                                    } else if (!(occupied & (1 << b))) {
                                        g_racers[i]->line_target = (float)b;
                                        changed = 1;
                                    }
                                } else if (tl == 2) {
                                    if (!(occupied & 2)) {
                                        g_racers[i]->line_target = 1.0f;
                                        changed = 1;
                                    }
                                }
                                int tl2 = (int)g_racers[i]->line_target;
                                if (tl2 == 3) {
                                    if (!(occupied & 0x10)) {
                                        g_racers[i]->line_target = 4.0f;
                                        changed = 1;
                                    }
                                } else if (tl2 == 4) {
                                    int a = 5, b = 3;
                                    if (Race_Rand() & 8) {
                                        a = 3;
                                        b = 5;
                                    }
                                    if (!(occupied & (1 << a))) {
                                        g_racers[i]->line_target = (float)a;
                                        changed = 1;
                                    } else if (!(occupied & (1 << b))) {
                                        g_racers[i]->line_target = (float)b;
                                        changed = 1;
                                    }
                                } else if (tl2 == 5) {
                                    if (!(occupied & 0x10)) {
                                        g_racers[i]->line_target = 4.0f;
                                        changed = 1;
                                    }
                                }
                            }
                            if (waiting) continue;
                            if (!changed && !g_racers[i]->opponent) {
                                // no lane change: brake behind the car ahead (for oncoming cars: the one behind).
                                // Original bug, kept: without a lower limit; behind a standing car the speed becomes -1
                                // (-0.75 after the step toward the cruise speed below, which a crashed car doesn't
                                // take), with which a car that only follows its line (see Update) creeps backwards
                                float ds = g_racers[i]->speed - g_racers[g_place_order[j]]->speed;
                                if (ds < 0.0f) ds = 0.0f;
                                ds *= 0.033333335f;
                                if (ds > 1.0f) ds = 1.0f;
                                ds *= 0.6f;
                                if (ds < 0.1f) ds = 0.1f;
                                ds *= 40.0f;
                                if (dd < ds) {
                                    g_racers[i]->speed -= ds * 0.65f;
                                    // g_racers[i] named first and the limit written twice (VC6 shares it): the original
                                    // reloads g_racers[i] before g_place_order[j]; with a lim local it loaded them the
                                    // other way round
                                    if (g_racers[i]->speed < g_racers[g_place_order[j]]->speed - 1.0f) g_racers[i]->speed = g_racers[g_place_order[j]]->speed - 1.0f;
                                    else blocked = 1;
                                }
                            }
                        } else if (waiting) {
                            continue;
                        }
                        // collisions between attached cars closer than 160 on the right lanes
                        if (dd < 0.0f) dd = -dd;
                        int cur = g_cur_car;
                        if (dd < 160.0f && g_racers[g_place_order[j]]->line_target > 2.0f && g_racers[i]->line_target > 2.0f &&
                            g_racers[i]->nearby) {
                            oj = g_place_order[j];
                            int ok = 1;
                            if (g_duel && (oj == 0 || i == 0)) {
                                if ((g_racers[1]->dist) - 20.0f > g_racers[0]->dist) ok = 0;
                            }
                            Node *parent = BODY3(i).parent;
                            if (g_racers[i]->attached && parent && g_racers[oj]->nearby && ok &&
                                LenXZF(CAR_BODY(g_racers[oj]->car).pos - BODY3(i).pos) < 160.0f) {
                                MathMatrix world;
                                GVec z1(0.0f, 0.0f, 0.0f);
                                GVec z2(0.0f, 0.0f, 0.0f);
                                const Matrix &pw = parent->world;   // dead code of the original's: Cars_Collide builds this matrix itself
                                MathMatrix tn = TranslationMath(BODY3(i).pivot.NegNT());
                                MathMatrix tp = TranslationMath(BODY3(i).pivot);
                                world.Set(tn * BODY3(i).rot * tp * TranslationMath(BODY3(i).pos) * pw);
                                if (i != oj) {
                                    int c = Cars_Collide(g_racers[oj], g_racers[i], 1);
                                    if (c > 0) {
                                        g_racers[i]->crashed = 1;
                                        g_racers[oj]->crashed = 1;
                                        if (c > 1 && (oj == cur || i == cur) && !g_crash_sounds[0]->IsPlaying() &&
                                            !g_crash_sounds[1]->IsPlaying() && !g_crash_sounds[2]->IsPlaying() &&
                                            !g_crash_sounds[3]->IsPlaying()) {
                                            int k = Race_Rand() & 3;
                                            if (k == 0) {
                                                if (!g_crash_sounds[0]->IsPlaying()) {
                                                    g_crash_sounds[0]->SetLoop(0);
                                                    g_crash_sounds[0]->Play();
                                                }
                                            } else if (k == 1) {
                                                if (!g_crash_sounds[1]->IsPlaying()) {
                                                    g_crash_sounds[1]->SetLoop(0);
                                                    g_crash_sounds[1]->Play();
                                                }
                                            } else if (k == 2) {
                                                if (!g_crash_sounds[2]->IsPlaying()) {
                                                    g_crash_sounds[2]->SetLoop(0);
                                                    g_crash_sounds[2]->Play();
                                                }
                                            } else if (k == 3) {
                                                if (!g_crash_sounds[3]->IsPlaying()) {
                                                    g_crash_sounds[3]->SetLoop(0);
                                                    g_crash_sounds[3]->Play();
                                                }
                                            }
                                        }
                                    } else {
                                        c = Cars_Collide(g_racers[i], g_racers[oj], 1);
                                        if (c > 0) {
                                            g_racers[i]->crashed = 1;
                                            g_racers[oj]->crashed = 1;
                                            if (c > 1 && (oj == cur || i == cur) && !g_crash_sounds[0]->IsPlaying() &&
                                                !g_crash_sounds[1]->IsPlaying() && !g_crash_sounds[2]->IsPlaying() &&
                                                !g_crash_sounds[3]->IsPlaying()) {
                                                int k = Race_Rand() & 3;
                                                if (k == 0) {
                                                    if (!g_crash_sounds[0]->IsPlaying()) {
                                                        g_crash_sounds[0]->SetLoop(0);
                                                        g_crash_sounds[0]->Play();
                                                    }
                                                } else if (k == 1) {
                                                    if (!g_crash_sounds[1]->IsPlaying()) {
                                                        g_crash_sounds[1]->SetLoop(0);
                                                        g_crash_sounds[1]->Play();
                                                    }
                                                } else if (k == 2) {
                                                    if (!g_crash_sounds[2]->IsPlaying()) {
                                                        g_crash_sounds[2]->SetLoop(0);
                                                        g_crash_sounds[2]->Play();
                                                    }
                                                } else if (k == 3) {
                                                    if (!g_crash_sounds[3]->IsPlaying()) {
                                                        g_crash_sounds[3]->SetLoop(0);
                                                        g_crash_sounds[3]->Play();
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (waiting) continue;
                    if (!blocked || g_racers[i]->opponent) {
                        // toward the cruise speed
                        if (g_racers[i]->crashed && i != 1 && !g_racers[i]->opponent) g_racers[i]->cruise = 0.0f;
                        if (g_racers[i]->speed < g_racers[i]->cruise && (!g_racers[i]->crashed || g_racers[i]->opponent))
                            g_racers[i]->speed += 0.25f;
                        if (g_racers[i]->speed > g_racers[i]->cruise) g_racers[i]->speed -= 0.25f;
                    }
                    // the track edge: the furthest push-back of the 12 hull points moves the car, damages it and tilts
                    // its up vectors
                    Node *parent = BODY3(i).parent;
                    if (g_racers[i]->attached && g_racers[i]->nearby && parent) {
                        MathMatrix world;
                        GVec probe(0.0f, 0.0f, 0.0f);
                        GVec best(0.0f, 0.0f, 0.0f);
                        probe.x;   // no code: creates probe.x's field symbol here, so the push loop squares x first
                        // pw bound before tn: VC6 then steps parent to its world matrix (add esi,0xb0) before tn's
                        // first call, as the original; bound after tp it came two calls later
                        const Matrix &pw = parent->world;
                        MathMatrix tn = TranslationMath(BODY3(i).pivot.NegNT());
                        MathMatrix tp = TranslationMath(BODY3(i).pivot);
                        world.Set(tn * BODY3(i).rot * tp * TranslationMath(BODY3(i).pos) * pw);
                        for (int k = 0; k < 12; k++) {
                            // pt, saved, dir and animpos below are built by Vec3's copy constructor (which calls Set):
                            // a local counts as constructed only after the call, so its EH state is stored where the
                            // original's is; pt's *= through the non-throwing Matrix overload (the same 0x409590): no
                            // state store for pt
                            Vec3 pt(BODY3(i).hull[k].pos);
                            pt *= (const Matrix &)world;
                            Vec3 saved(BODY3(i).pos);
                            BODY3(i).pos.Set(pt);
                            probe.Set(g_sections[g_cur_section]->limiter->Push((Node *)&BODY3(i), pt.x, pt.z));   // g_cur_section read in place
                            BODY3(i).pos.Set(saved);
                            if (probe.LenXZInline() > best.LenXZInline()) best.Set(probe);
                        }
                        for (int k2 = 0; k2 < 4; k2++) WHEEL3(i, k2).ppos.AddNT(best);
                        BODY3(i).pos.AddNT(best);
                        BODY3(i).front_mid.AddNT(best);
                        BODY3(i).rear_mid.AddNT(best);
                        float len = best.LenXZInline();
                        if (len > 0.1f) {
                            if (g_racers[i]->ctl_a > 2.0f) g_racers[i]->ctl_a -= 0.3f;
                            g_racers[i]->damage += len;
                            if (len > 4.0f) {
                                len = (len - 4.0f) + (len - 4.0f);
                                len = len + len;
                                g_racers[i]->damage += len;
                            }
                        }
                        // original bug, kept: over 4, len is now the extra damage, 4 * (len - 4), so a push just above 4 tilts
                        // the car far less than one just below (f 0.04 at 4.1, 0.35 at 4 and again from about 4.9)
                        if (len != 0.0f) {
                            float f = len * 0.2f;
                            if (f > 0.9f) f = 0.9f;
                            Vec3 dir(best);
                            dir.Normalize();
                            f *= 0.5f;
                            if (f > 0.35f) f = 0.35f;
                            for (int k3 = 0; k3 < 7; k3++)
                                CAR_BODY(g_racers[i]->car).normal_hist[k3].LerpOut(CAR_BODY(g_racers[i]->car).normal_hist[k3], dir, f);
                        }
                    }
                    g_racers[i]->Recycle();
                }
                // the Duel opponent's cruise speed from its distance to the player
                g_cur_car = 1;
                g_car_current = g_cur_car;
                g_cur_computer = g_racers[g_cur_car]->computer;
                if (g_duel && !waiting) {
                    g_racers[0]->crashed = 0;
                    if (g_racers[1]->dist - 50.0f > g_racers[0]->dist) {
                        g_racers[0]->cruise += 0.5f;
                        if (g_racers[0]->cruise > 50.0f) g_racers[0]->cruise = 50.0f;
                    } else if (g_racers[1]->dist - 10.0f > g_racers[0]->dist) {
                        g_racers[0]->cruise += 0.2f;
                        float m = g_racers[1]->speed + 3.0f;
                        if (m < g_racers[0]->cruise) g_racers[0]->cruise = m;
                    } else if (g_racers[0]->dist < g_racers[1]->dist) {
                        float m = g_racers[1]->speed + 2.0f;
                        if (m + 0.2f < g_racers[0]->cruise) g_racers[0]->cruise -= 0.2f;
                        else if (m - 0.2f > g_racers[0]->cruise) g_racers[0]->cruise += 0.2f;
                    }
                    if (g_racers[1]->dist + 60.0f < g_racers[0]->dist) {
                        float m = g_racers[1]->speed - 5.0f;
                        if (m < 10.0f) m = 10.0f;
                        else if (m > 15.0f) m = 15.0f;
                        if (m + 0.3f < g_racers[0]->cruise) g_racers[0]->cruise -= 0.8f;
                        else if (m - 0.3f > g_racers[0]->cruise) g_racers[0]->cruise += 0.3f;
                    } else if (g_racers[1]->dist + 10.0f < g_racers[0]->dist) {
                        float m = g_racers[1]->speed - 3.0f;
                        if (m < 15.0f) m = 15.0f;
                        else if (m > 35.0f) m = 35.0f;
                        if (m + 0.3f < g_racers[0]->cruise) g_racers[0]->cruise -= 0.2f;
                        else if (m - 0.3f > g_racers[0]->cruise) g_racers[0]->cruise += 0.2f;
                    } else if (g_racers[0]->dist > g_racers[1]->dist) {
                        float m = g_racers[1]->speed - 3.0f;
                        if (m < 15.0f) m = 15.0f;
                        else if (m > 40.0f) m = 40.0f;
                        if (m + 0.3f < g_racers[0]->cruise) g_racers[0]->cruise -= 0.2f;
                        else if (m - 0.3f > g_racers[0]->cruise) g_racers[0]->cruise += 0.2f;
                    }
                }
                // the cars near the player get the chrome map, scrolled as they move
                for (int c2 = 0; c2 < 32; c2++) {
                    if (g_racers[1]->dist - 20.0f < g_racers[c2]->dist && g_racers[1]->dist + 35.0f > g_racers[c2]->dist &&
                        g_racers[c2]->line > 2.5f) {
                        if (!g_car_array[c2]->envmap) {
                            if (g_software != 1) {
                                g_racers[c2]->node.SetTarget((Node *)&CAR_BODY(g_racers[c2]->car));
                                Car_SetEnvMap(1, g_car_array[c2], g_chrome_tex);
                            } else {
                                g_racers[c2]->node.SetTarget(0);
                                Car_SetEnvMap(0, g_car_array[c2], g_chrome_tex);
                            }
                        }
                    } else if (g_car_array[c2]->envmap) {
                        g_racers[c2]->node.SetTarget(0);
                        Car_SetEnvMap(0, g_car_array[c2], g_chrome_tex);
                    }
                    if (g_car_array[c2]->envmap) {
                        g_racers[c2]->node.pos.Set(camera.pos);
                        Object_EnvMapUV(&CAR_BODY(g_racers[c2]->car).rot, &(CAR_BODY(g_racers[c2]->car).pos * 8.0f),
                                        g_racers[c2]->car->body, &g_racers[c2]->node, 1,
                                        (float)(g_racers[c2]->envmap_scroll += (CAR_BODY(g_racers[c2]->car).prev_pos -
                                                                         CAR_BODY(g_racers[c2]->car).pos).Length() * 9.0e-5f));
                        // (Length(): the inline call is expanded before g_racers[c2] is loaded, as the original)
                    }
                }
                if (g_software != 1 && Fe_GetWeather() == 2 && g_sections[g_racers[g_cur_car]->section]->has_rain) {
                    dev->Frame(1);
                    rain.Show(dev, &camera, &camera.world);
                }
                if (g_racers[g_cur_car]->damage >= 300.0f) {
                    g_smoke->pos.Set(BODY3(g_cur_car).pos);
                    g_smoke->emit = 1;
                }
                // the race's end (g_race_state): 7 the player past the exit, 5 200 past it (only if a frame's step
                // jumps over the 200, as 7 comes first), 6 the opponent past it in a Duel, 3 wrecked, 2 back at the
                // start, 1 ESC; 4 (a wrong exit) has a text but is never set. After a wreck the race loop shows its
                // text itself and the end animation below is left out, so that animation's own text and slower fade for
                // state 3 are never reached
                float exit_dist = g_track_lines[(exit_section * 40 + 10) * 6].dist;
                if (exit_dist + 200.0f <= g_racers[g_cur_car]->dist && !ended) {
                    ended = 1;
                    g_race_state = 5;
                }
                if (g_racers[g_cur_car]->dist > exit_dist && !ended) {
                    ended = 1;
                    g_race_state = 7;
                }
                if (g_racers[0]->dist > exit_dist && g_duel && !ended) {
                    ended = 1;
                    g_race_state = 6;
                }
                if (g_racers[1]->damage >= 500.0f && !ended) {
                    g_race_state = 3;
                    g_player_wrecked = 1;
                    ended = 1;
                }
                if (g_racers[g_cur_car]->dist < 100.0f) {    // original bug, kept: without !ended, so it can replace a 1, 3 or 6
                    ended = 1;
                    g_race_state = 2;
                }
                g_racers[g_cur_car]->UpdateDist();
                int exit_m = (int)((exit_dist - g_racers[g_cur_car]->dist) * 1.5f);
                // the player's lane: the nearest of lanes 3 to 5, the target the next nearest
                int sec = g_racers[g_cur_car]->SectionAt(g_racers[g_cur_car]->dist);
                int pt = g_racers[g_cur_car]->PointAt(g_racers[g_cur_car]->dist);
                float lane_d[6];   // indexed by the lane, 3 to 5
                int ln = 3;
                while (1) {
                    if (ln >= 6) break;
                    GVec p(g_track_lines[(pt + sec * 40) * 6 + ln].f[0], 0.0f, g_track_lines[(pt + sec * 40) * 6 + ln].f[2]);
                    lane_d[ln] = LenXZF(p - CAR_BODY(g_racers[g_cur_car]->car).pos);
                    ln++;
                }
                if (lane_d[3] < lane_d[4] && lane_d[3] < lane_d[5]) {
                    g_racers[g_cur_car]->line = 3.0f;
                    if (lane_d[4] < lane_d[5]) g_racers[g_cur_car]->line_target = 4.0f;
                    else g_racers[g_cur_car]->line_target = 5.0f;
                } else if (lane_d[4] < lane_d[3] && lane_d[4] < lane_d[5]) {
                    g_racers[g_cur_car]->line = 4.0f;
                    if (lane_d[3] < lane_d[5]) g_racers[g_cur_car]->line_target = 3.0f;
                    else g_racers[g_cur_car]->line_target = 5.0f;
                } else if (lane_d[5] < lane_d[4] && lane_d[5] < lane_d[3]) {
                    g_racers[g_cur_car]->line = 5.0f;
                    if (lane_d[3] < lane_d[4]) g_racers[g_cur_car]->line_target = 3.0f;
                    else g_racers[g_cur_car]->line_target = 4.0f;
                }
                // two wheels off the ground for 4.5 s: back on lane 5, with damage
                int airborne = 0;
                for (int w = 0; w < 4; w++)
                    if (!waiting && !CAR_WHEEL(g_racers[g_cur_car]->car, w).contact) airborne++;
                if (!waiting && airborne >= 2) {
                    TrafficCar *pl = g_racers[g_cur_car];
                    if (pl->grounded_ms + 4500 < (int)race_timer.ElapsedMs() && !ended) {
                        pl->damage += 50.0f;
                        if (g_racers[g_cur_car]->damage <= 500.0f) {
                            g_car_current = g_cur_car;
                            BODY3(g_cur_car).prev_pos.Set(BODY3(g_cur_car).pos);
                            Vec3 p1 = g_racers[g_cur_car]->LinePosAt(g_racers[g_cur_car]->dist, 5);
                            BODY3(g_cur_car).prev_pos.Set(p1);
                            p1.Set(g_racers[g_cur_car]->LinePosAt(g_racers[g_cur_car]->dist + 0.5f, 5));
                            BODY3(g_cur_car).pos.Set(p1);
                            g_car_current = g_cur_car;
                            BODY3(g_cur_car).pos.y = GroundHeight(BODY3(g_cur_car).pos.x, BODY3(g_cur_car).pos.z) + 2.5f;
                            BODY3(g_cur_car).prev_pos.y = BODY3(g_cur_car).pos.y;
                            p1.y = GroundHeight(BODY3(g_cur_car).pos.x, BODY3(g_cur_car).pos.z) + 2.5f;
                            Vec3 fwd = BODY3(g_cur_car).pos - BODY3(g_cur_car).prev_pos;
                            fwd.Normalize();
                            BODY3(g_cur_car).pos.Set(BODY3(g_cur_car).prev_pos);
                            float len = (float)sqrt(fwd.z * fwd.z + fwd.x * fwd.x);   // z first: VC6 loads the right square first
                            if (len != 0.0f && len < 100.0f) {
                                WHEEL3(g_cur_car, 0).pprev.Set(WHEEL3(g_cur_car, 0).ppos);
                                WHEEL3(g_cur_car, 1).pprev.Set(WHEEL3(g_cur_car, 1).ppos);
                                WHEEL3(g_cur_car, 2).pprev.Set(WHEEL3(g_cur_car, 2).ppos);
                                WHEEL3(g_cur_car, 3).pprev.Set(WHEEL3(g_cur_car, 3).ppos);
                                BODY3(g_cur_car).rot.SetScale(1.0f, 1.0f, 1.0f);
                                ROW(BODY3(g_cur_car).rot, 2).Set(fwd);
                                ROW(BODY3(g_cur_car).rot, 1).Set(GVec(0.0f, 1.0f, 0.0f));
                                ROW(BODY3(g_cur_car).rot, 0).Set(Cross(ROW(BODY3(g_cur_car).rot, 1), ROW(BODY3(g_cur_car).rot, 2)));
                                WHEEL3(g_cur_car, 0).ppos.Set(WHEEL3(g_cur_car, 0).node_pos * BODY3(g_cur_car).rot);
                                WHEEL3(g_cur_car, 1).ppos.Set(WHEEL3(g_cur_car, 1).node_pos * BODY3(g_cur_car).rot);
                                WHEEL3(g_cur_car, 2).ppos.Set(WHEEL3(g_cur_car, 2).node_pos * BODY3(g_cur_car).rot);
                                WHEEL3(g_cur_car, 3).ppos.Set(WHEEL3(g_cur_car, 3).node_pos * BODY3(g_cur_car).rot);
                                WHEEL3(g_cur_car, 0).ppos += p1;
                                WHEEL3(g_cur_car, 1).ppos += p1;
                                WHEEL3(g_cur_car, 2).ppos += p1;
                                WHEEL3(g_cur_car, 3).ppos += p1;
                                BODY3(g_cur_car).drift.Assign(0.0f, 0.0f, 0.0f);
                                WHEEL3(g_cur_car, 0).pprev.Set(WHEEL3(g_cur_car, 0).ppos);
                                WHEEL3(g_cur_car, 1).pprev.Set(WHEEL3(g_cur_car, 1).ppos);
                                WHEEL3(g_cur_car, 2).pprev.Set(WHEEL3(g_cur_car, 2).ppos);
                                WHEEL3(g_cur_car, 3).pprev.Set(WHEEL3(g_cur_car, 3).ppos);
                                BODY3(g_cur_car).prev_pos.Set(BODY3(g_cur_car).pos);
                                BODY3(g_cur_car).last_move.Set(GVec(0.0f, 0.0f, 0.0f));
                                BODY3(g_cur_car).front_mid_prev.Set(BODY3(g_cur_car).front_mid);
                                BODY3(g_cur_car).rear_mid_prev.Set(BODY3(g_cur_car).rear_mid);
                                BODY3(g_cur_car).unused7258 = 0;
                                BODY3(g_cur_car).ground_push.Assign(0.0f, 0.0f, 0.0f);
                                BODY3(g_cur_car).drift.Assign(0.0f, -0.5f, 0.0f);
                                for (int h4 = 0; h4 < 7; h4++) BODY3(g_cur_car).normal_hist[h4].Assign(0.0f, 1.0f, 0.0f);
                                g_racers[g_cur_car]->ResetControls();
                            }
                        }
                    }
                } else
                    g_racers[g_cur_car]->grounded_ms = (int)race_timer.ElapsedMs();
                // (no braces on this else: VC6 numbers the scopes; the numbers are in the local statics' names, so in .bss)
                // the HUD: metres to the exit, messages, car condition, the Duel opponent's distance or the clock
                if (exit_m < 0) exit_m = 0;
                itoa(exit_m, num, 10);
                strcpy(text, "0");
                int width = 6;
                if (Fe_GetDriver() == 2) width = 5;
                for (int z1 = 0; z1 < width - (int)strlen(num); z1++) strcat(text, "0");
                strcat(text, num);
                if (Fe_GetDriver() == 2) {
                    Font3D_Printf(font2, dev, 20, 10, "Distance to exit:");
                    Font3D_Printf(&font1, dev, 170, 10, text);
                    Font3D_Printf(font2, dev, 280, 10, "m");
                } else {
                    Font3D_Printf(font2, dev, 100, 10, "Distance to exit:");
                    Font3D_Printf(&font1, dev, 290, 10, text);
                    Font3D_Printf(font2, dev, 440, 10, "meters");
                }
                if (g_frame_no < 140 && (g_frame_no & 0x10) && !waiting) {
                    int w = font2->TextWidth("Let's go!") / 2;
                    if (Fe_GetDriver() == 2) Font3D_Printf(font2, dev, 160 - w, 120, "Let's go!");
                    else Font3D_Printf(font2, dev, 320 - w, 240, "Let's go!");
                }
                if (g_race_state == 3 && ended) {
                    int cx = 320;
                    int cy = 240;
                    if (Fe_GetDriver() == 2) {
                        cx = 160;
                        cy = 120;
                    }
                    if (g_frame_no & 8)
                        { int w = font2->TextWidth("Player Wrecked the Vehicle") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "Player Wrecked the Vehicle"); }
                    { int w = font2->TextWidth("Press F1 to Try Again") >> 1; Font3D_Printf(font2, dev, cx - w, cy + 30, "Press F1 to Try Again"); }
                }
                if (airborne < 2 || g_racers[g_cur_car]->grounded_ms + 3500 >= (int)race_timer.ElapsedMs()) {
                    if (g_racers[g_cur_car]->prev_dist - 0.35f > g_racers[g_cur_car]->dist && (g_frame_no & 0x10)) {
                        if (wrongway > 4) {
                            int w = font2->TextWidth("Going the Wrong Way") / 2;
                            if (Fe_GetDriver() == 2) Font3D_Printf(font2, dev, 160 - w, 120, "Going the Wrong Way");
                            else Font3D_Printf(font2, dev, 320 - w, 240, "Going the Wrong Way");
                        }
                        wrongway++;
                    } else
                        wrongway = 0;
                    // (no braces on this else: VC6 numbers the scopes; the numbers are in the local statics' names, so
                    // in .bss)
                }
                if (waiting) {
                    if (g_frame_no & 0x10) {
                        int w = font2->TextWidth("Press Space to Start") / 2;
                        if (Fe_GetDriver() == 2) Font3D_Printf(font2, dev, 160 - w, 114, "Press Space to Start");
                        else Font3D_Printf(font2, dev, 320 - w, 234, "Press Space to Start");
                    }
                } else if (g_view == 3 && (g_frame_no & 0x10)) {
                    int w = font2->TextWidth("Rear View") / 2;
                    if (Fe_GetDriver() == 2) Font3D_Printf(font2, dev, 160 - w, 114, "Rear View");
                    else Font3D_Printf(font2, dev, 320 - w, 234, "Rear View");
                }
                int cond = 100 - (int)(g_racers[g_cur_car]->damage / 5.0f);
                if (cond < 0) cond = 0;
                itoa(cond, text, 10);
                if (Fe_GetDriver() != 2) strcpy(num, "_ ("); else strcpy(num, "");   // the if/else gives the original's lea before the test (the ternary loaded it after); its three scopes (VC6 numbers the if, each unbraced branch, each braced block) are offset by three unbraced else branches elsewhere in this function, so the local statics keep their names (?EGI, ?EPJ)
                if (g_racers[g_cur_car]->damage == 0.0f) strcat(num, "Mint");
                else if (g_racers[g_cur_car]->damage <= 100.0f) strcat(num, "Good");
                else if (g_racers[g_cur_car]->damage <= 200.0f) strcat(num, "Scratched");
                else if (g_racers[g_cur_car]->damage <= 300.0f) strcat(num, "Damaged");
                else if (g_racers[g_cur_car]->damage <= 400.0f) strcat(num, "Oh Dear!");
                else if (g_racers[g_cur_car]->damage <= 499.0f) strcat(num, "Disaster!");
                else strcat(num, "Wrecked!");
                if (Fe_GetDriver() != 2) strcat(num, ")");
                else strcat(num, "");
                if (g_duel) {
                    if (Fe_GetDriver() == 2) {
                        Font3D_Printf(font2, dev, 10, 215, "Car Condition:");
                        Font3D_Printf(font2, dev, 132, 215, num);
                    } else {
                        Font3D_Printf(font2, dev, 10, 444, "Car Condition:");
                        Font3D_Printf(font2, dev, 208 - font2->TextWidth(text), 444, text);
                        Font3D_Printf(font2, dev, 208, 444, num);
                    }
                    int cm = (int)((exit_dist - g_racers[0]->dist) * 1.5f);
                    if (cm < 0) cm = 0;
                    itoa(cm, num, 10);
                    strcpy(text, "0");
                    int width2 = 6;
                    if (Fe_GetDriver() == 2) width2 = 5;
                    int z2 = 0;
                    while (1) {
                        if (z2 >= width2 - (int)strlen(num)) break;
                        strcat(text, "0");
                        z2++;
                    }
                    strcat(text, num);
                    if (Fe_GetDriver() == 2) {
                        Font3D_Printf(font2, dev, 20, 40, "Computer to exit:");
                        Font3D_Printf(&font1, dev, 170, 40, text);
                        Font3D_Printf(font2, dev, 280, 40, "m");
                    } else {
                        Font3D_Printf(font2, dev, 100, 40, "Computer to exit:");
                        Font3D_Printf(&font1, dev, 290, 40, text);
                        Font3D_Printf(font2, dev, 440, 40, "meters");
                    }
                } else {
                    if (!ended) race_ms = (int)race_timer.ElapsedMs();
                    if (Fe_GetDriver() == 2) {
                        Font3D_Printf(font2, dev, 10, 200, "Time:");
                        if (waiting) Font3D_Printf(font2, dev, 80, 200, Race_FormatTime(0.0f));
                        else Font3D_Printf(font2, dev, 80, 200, Race_FormatTime(race_ms * 0.001f));
                    } else {
                        Font3D_Printf(font2, dev, 10, 420, "Time:");
                        if (waiting) Font3D_Printf(font2, dev, 110, 420, Race_FormatTime(0.0f));
                        else Font3D_Printf(font2, dev, 110, 420, Race_FormatTime(race_ms * 0.001f));
                    }
                    if (Fe_GetDriver() == 2) {
                        Font3D_Printf(font2, dev, 10, 185, "Car Condition:");
                        Font3D_Printf(font2, dev, 132, 185, num);
                    } else {
                        Font3D_Printf(font2, dev, 10, 396, "Car Condition:");
                        Font3D_Printf(font2, dev, 168 - font2->TextWidth(text), 396, text);
                        Font3D_Printf(font2, dev, 168, 396, num);
                    }
                    if (Fe_GetDriver() == 2) {
                        Font3D_Printf(font2, dev, 10, 215, "Best:");
                        Font3D_Printf(font2, dev, 80, 215, Race_FormatTime(g_save_data->best_time[Fe_GetTrack()]));
                    } else {
                        Font3D_Printf(font2, dev, 10, 444, "Best:");
                        Font3D_Printf(font2, dev, 110, 444, Race_FormatTime(g_save_data->best_time[Fe_GetTrack()]));
                    }
                }
                if (g_software != 1) {
                    dev->Frame(1);
                    Hud_CourseMap(dev, g_debug_hud, g_debug_car, font2);
                }
                dev->Frame(1);
                // the speedometer: the dial, then the hand turned by the speed
                dev->SetState(2, 0);
                g_speedo->SetRotation(0.0f);
                dev->SetMaterial(g_speedo->material);
                if (Fe_GetDriver() == 2) g_speedo->Draw(dev, (float *)&GVec(246.0f, 166.0f, 1.0f), 64.0f);
                else g_speedo->Draw(dev, (float *)&GVec(522.0f, 372.0f, 1.0f), 96.0f);
                float hand = LenXZF(CAR_BODY(g_racers[g_cur_car]->car).pos - CAR_BODY(g_racers[g_cur_car]->car).prev_pos) * 0.035f;
                if (hand > 1.0f) hand = 1.0f;
                float rot = hand * 1.7f * 3.0f - 2.45f;   // 1.7f * 3.0f folds to 0x40A33334 (5.1f is 0x40A33333)
                g_hand->SetRotation(rot);
                hand_t += 0.003f;
                dev->SetMaterial(g_hand->material);
                if (Fe_GetDriver() == 2) g_hand->Draw(dev, (float *)&GVec(246.0f, 166.0f, 1.0f), 32.0f);
                else g_hand->Draw(dev, (float *)&GVec(522.0f, 372.0f, 1.0f), 48.0f);
                dev->SetState(2, 1);
                // fade in at the start, out when the race has ended
                if (fadein && fade < 1.0f) fade += 0.01f;
                else fadein = 0;
                if (ended) {
                    if (fade <= 0.0f) {
                        g_restart = 1;
                        dev->Frame(2);
                        break;
                    }
                    fade -= 0.01f;
                    fadein = 0;
                }
                if (!g_software && (fadein || ended) && fade >= 0.0f && fade <= 1.0f) {
                    dev->Frame(1);
                    static Material fmat;
                    fmat.color.Set(GVec(1.0f, 1.0f, 1.0f));
                    fmat.SetShade(0);
                    fmat.SetAlphaMode(1);
                    fmat.SetBlend(0, 2);
                    dev->SetMaterial(&fmat);
                    dev->SetState(2, 0);
                    static GVertex fade_quad[4];
                    for (int q = 0; q < 4; q++) {
                        ((Vec3 *)&fade_quad[q].c)->Set(GVec(fade, fade, fade));
                        fade_quad[q].c.a = fade;
                    }
                    fade_quad[0].pos.Set(GVec(0.0f, 0.0f, 1.0f));
                    fade_quad[1].pos.Set(GVec(640.0f, 0.0f, 1.0f));
                    fade_quad[2].pos.Set(GVec(640.0f, 480.0f, 1.0f));
                    fade_quad[3].pos.Set(GVec(0.0f, 480.0f, 1.0f));
                    dev->DrawPolygon(fade_quad, 4);
                    dev->SetState(2, 1);
                    dev->Frame(1);
                }
                for (int c3 = 0; c3 < 32; c3++) {
                    if (g_racers[c3]->hit_hard == 0) {
                        g_racers[c3]->calm_frames++;
                        if (g_racers[c3]->calm_frames > 5) {
                            g_racers[c3]->hit_phase = 0;
                            g_racers[c3]->calm_frames = 0;
                        }
                        g_racers[c3]->hit_hard = 0;
                    }
                }
                dev->Frame(2);
                g_frame_no++;
            }
            if (g_wav_bank[1]->IsPlaying()) g_wav_bank[1]->Stop();
            if (g_wav_bank[0]->IsPlaying()) g_wav_bank[0]->Stop();
            if (g_race_state != 3) {
                // the end animation: the player's car (the opponent's if it won) under the animation's DummyCar
                fadein = 1;
                ended = 0;
                fade = 0.0f;
                float anim_t = 600.0f;
                CameraNode *anim_cam = g_start_anim->GetCamera(0);
                Scene *anim_scene = g_start_anim->scene;
                if (!anim_cam) cout << "anim has no camera!" << endl;
                if (!anim_scene) cout << "anim has no scene!" << endl;
                anim_cam->SetFar(2560.0f);
                anim_cam->SetNear(1.0f);
                Node *dummy = g_start_anim->FindByName("DummyCar");
                if (!dummy) {
                    cout << "NO DUMMYCAR IN ANIM!" << endl;
                    TELL_LAUNCHER(launcher, WM_USER);
                    return 0;
                }
                if (g_race_state == 6) g_cur_car = 0;
                ((Node *)&CAR_BODY(g_racers[g_cur_car]->car))->AttachTo(dummy);
                CAR_BODY(g_racers[g_cur_car]->car).pos.Assign(0.0f, -18.0f, 0.0f);
                CAR_BODY(g_racers[g_cur_car]->car).prev_pos.Set(CAR_BODY(g_racers[g_cur_car]->car).pos);
                CAR_BODY(g_racers[g_cur_car]->car).rot.Set(dummy->rot);
                int new_record = 0;
                if ((g_save_data->best_time[Fe_GetTrack()] == 0.0f ||
                     g_save_data->best_time[Fe_GetTrack()] > race_ms * 0.001f) &&
                    g_race_state == 7) {
                    // original bugs, kept: 0 after a Duel, whose clock never runs; and a time trial with random settings
                    // counts for the mission that was on the screen
                    g_save_data->best_time[Fe_GetTrack()] = race_ms * 0.001f;
                    new_record = 1;
                }
                Vec3 animpos(dummy->pos);
                for (;;) {
                    if (PeekMessage(&msg2, 0, 0, 0, PM_NOREMOVE)) {
                        int n = 0;
                        while (PeekMessage(&msg2, 0, 0, 0, PM_NOREMOVE)) {
                            if (n++ >= 5) break;
                            if (!GetMessage(&msg2, 0, 0, 0)) {
                                n = -1;
                                break;
                            }
                            TranslateMessage(&msg2);
                            DispatchMessage(&msg2);
                        }
                        if (n == -1) break;
                        continue;
                    }
                    if (keyboard.keys[1] && !esc_prev) {
                        fadein = 0;
                        ended = 1;
                    }
                    esc_prev = keyboard.keys[1];
                    if (keyboard.keys[0x3B]) goto restart;
                    g_global_timing.ElapsedMs();
                    animpos.Set(dummy->pos);
                    g_start_anim->SetFrame(anim_t);
                    if (g_software) anim_t += 2.6f;
                    else anim_t += 1.3f;
                    dev->Frame(0);
                    if (g_software) {
                        dev->ClearAll();
                    } else {
                        dev->SetClearColor(GVec((g_sky_colours[sky_dome_index] >> 16 & 0xFF) * 0.003921569f,
                                                (g_sky_colours[sky_dome_index] >> 8 & 0xFF) * 0.003921569f,
                                                (g_sky_colours[sky_dome_index] & 0xFF) * 0.003921569f));
                        dev->Clear(2);
                        sky.Render(dev, anim_cam);
                    }
                    // the wheels turn by the distance the dummy moved
                    float spin = LenXZF(animpos - dummy->pos) * 180.0f /
                                 ((CAR_WHEEL(g_racers[g_cur_car]->car, 0).diameter * 0.5f) * 3.1415927f) * 0.017453292f;
                    for (int w = 0; w < 4; w++) {
                        CAR_WHEEL(g_racers[g_cur_car]->car, w).spin += spin;
                        CAR_WHEEL(g_racers[g_cur_car]->car, w).rot.Set(EulerRotation(CAR_WHEEL(g_racers[g_cur_car]->car, w).spin, 0.0f, 0.0f));
                    }
                    if (!g_software)
                        Object_EnvMapUV(&CAR_BODY(g_racers[g_cur_car]->car).rot, &CAR_BODY(g_racers[g_cur_car]->car).pos,
                                        g_racers[g_cur_car]->car->body, anim_cam, 1, 0.0f);
                    anim_scene->Update();
                    anim_scene->Cull(anim_cam);
                    anim_scene->Draw(dev, anim_cam);
                    switch (g_race_state) {
                    case 1: {
                        int cx = 320;
                        int cy = 240;
                        if (Fe_GetDriver() == 2) {
                            cx = 160;
                            cy = 120;
                        }
                        { int w = font2->TextWidth("Player Aborted Game") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "Player Aborted Game"); }
                        break;
                    }
                    case 2: {
                        int cx = 320;
                        int cy = 240;
                        if (Fe_GetDriver() == 2) {
                            cx = 160;   // cx first as in the other cases
                            cy = 120;
                        }
                        { int w = font2->TextWidth("Player Got Lost") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "Player Got Lost"); }
                        break;
                    }
                    case 3: {
                        int cx = 320;
                        int cy = 240;
                        if (Fe_GetDriver() == 2) {
                            cx = 160;
                            cy = 120;
                        }
                        { int w = font2->TextWidth("Player Wrecked the Vehicle") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "Player Wrecked the Vehicle"); }
                        break;
                    }
                    case 4: {
                        int cx = 320;
                        int cy = 240;
                        if (Fe_GetDriver() == 2) {
                            cx = 160;
                            cy = 120;
                        }
                        { int w = font2->TextWidth("Player Took Wrong Exit") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "Player Took Wrong Exit"); }
                        break;
                    }
                    case 5: {
                        int cx = 320;
                        int cy = 240;
                        if (Fe_GetDriver() == 2) {
                            cx = 160;
                            cy = 120;
                        }
                        { int w = font2->TextWidth("Player Missed Exit") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "Player Missed Exit"); }
                        break;
                    }
                    case 6: {
                        int cx = 320;
                        int cy = 240;
                        if (Fe_GetDriver() == 2) {
                            cx = 160;
                            cy = 120;
                        }
                        { int w = font2->TextWidth("Better Luck Next Time!") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "Better Luck Next Time!"); }
                        { int w = font2->TextWidth("Winner: Computer") >> 1; Font3D_Printf(font2, dev, cx - w, cy + 10, "Winner: Computer"); }
                        break;
                    }
                    case 7:
                        if (g_duel) {
                            int cx = 320;
                            int cy = 240;
                            if (Fe_GetDriver() == 2) {
                                cx = 160;
                                cy = 120;
                            }
                            { int w = font2->TextWidth("CONGRATULATIONS!") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "CONGRATULATIONS!"); }
                            { int w = font2->TextWidth("Winner: Player") >> 1; Font3D_Printf(font2, dev, cx - w, cy + 10, "Winner: Player"); }
                        } else {
                            int cx = 320;
                            int cy = 240;
                            if (Fe_GetDriver() == 2) {
                                cx = 160;
                                cy = 120;
                            }
                            { int w = font2->TextWidth("You Made It To The Exit!") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "You Made It To The Exit!"); }
                            strcpy(line, "Your Time: ");
                            strcat(line, Race_FormatTime(race_ms * 0.001f));
                            { int w = font2->TextWidth(line) >> 1; Font3D_Printf(font2, dev, cx - w, cy + 10, line); }
                            if (new_record) {
                                { int w = font2->TextWidth("You Set the New Track Record!") >> 1; Font3D_Printf(font2, dev, cx - w, cy + 30, "You Set the New Track Record!"); }
                            } else {
                                strcpy(line, "Best Time:");
                                strcat(line, Race_FormatTime(g_save_data->best_time[Fe_GetTrack()]));
                                { int w = font2->TextWidth(line) >> 1; Font3D_Printf(font2, dev, cx - w, cy + 30, line); }
                            }
                        }
                        break;
                    default: {
                        int cx = 320;
                        int cy = 240;
                        if (Fe_GetDriver() == 2) {
                            cx = 160;
                            cy = 120;
                        }
                        { int w = font2->TextWidth("Error condition") >> 1; Font3D_Printf(font2, dev, cx - w, cy - 10, "Error condition"); }
                        break;
                    }
                    }
                    {
                        int cx = 320;
                        int cy = 240;
                        if (Fe_GetDriver() == 2) {
                            cx = 160;
                            cy = 120;
                        }
                        { int w = font2->TextWidth("Press F1 to Try Again") >> 1; Font3D_Printf(font2, dev, cx - w, cy + 50, "Press F1 to Try Again"); }
                        { int w = font2->TextWidth("Press ESC for Menu") >> 1; Font3D_Printf(font2, dev, cx - w, cy + 70, "Press ESC for Menu"); }
                    }
                    if (fadein && fade < 1.0f) fade += 0.1f;
                    else fadein = 0;
                    if (ended) {
                        if (fade <= 0.0f) {
                            g_restart = 1;
                            dev->Frame(2);
                            break;
                        }
                        fadein = 0;
                        if (g_race_state == 3) fade -= 0.01f;
                        else fade -= 0.1f;
                    }
                    if (anim_t > 1300.0f) ended = 1;
                    if (!g_software && (fadein || ended) && fade >= 0.0f && fade <= 1.0f) {
                        dev->Frame(1);
                        dev->SetState(2, 0);
                        static GVertex finish_vs[4];
                        static Material end_material;
                        end_material.color.Set(GVec(1.0f, 1.0f, 1.0f));
                        end_material.SetShade(0);
                        end_material.SetAlphaMode(1);
                        end_material.SetBlend(0, 2);
                        for (int q = 0; q < 4; q++) {
                            ((Vec3 *)&finish_vs[q].c)->Set(GVec(fade, fade, fade));
                            finish_vs[q].c.a = fade;
                        }
                        finish_vs[0].pos.Set(GVec(0.0f, 0.0f, 0.001f));
                        finish_vs[1].pos.Set(GVec(640.0f, 0.0f, 0.001f));
                        finish_vs[2].pos.Set(GVec(640.0f, 480.0f, 0.001f));
                        finish_vs[3].pos.Set(GVec(0.0f, 480.0f, 0.001f));
                        dev->SetState(8, 0);
                        dev->SetMaterial(&end_material);
                        dev->DrawPolygon(finish_vs, 4);
                        dev->SetState(8, 1);
                        dev->SetState(2, 1);
                    }
                    if (g_software != 1 && Fe_GetWeather() == 2) rain.Show(dev, &camera, &camera.world);
                    dev->Frame(2);
                }
            }
            // after the last race (F1's goto restart, for another try, skips this)
            if (g_save_data) FreeSave(g_save_data);
            g_save_data = 0;
            Sfx_Free();
            Music_InGame(0);
            dev->texmgr->ReleaseAll();
            // original bug, kept: camera, light2, camtarget and scene1 are still its children; their destructors detach
            // them later through the freed scene
            delete scene2;
            PUMP_BREAK(msg);
            dev->Close();
            App_Show(1);
            PUMP_BREAK(msg);
        }
    }
    if (g_save_data) FreeSave(g_save_data);
    g_save_data = 0;
    TELL_LAUNCHER(launcher, WM_USER + 1);
    return 0;
}
#pragma optimize("", on)

// orig 0x420850
SectionTemplate::SectionTemplate() {}

// orig 0x420870
SectionTemplate::~SectionTemplate() {}

// orig 0x420890: zero vectors, results that are not above 0 and results longer than 2 become (0, 0, 0)
void Vec3::Normalize()
{
    float l = Len3(x, y, z);
    if (l == 0) {
        x = y = z = 0;
    } else {
        *this *= 1.0f / l;
        if (Len3(x, y, z) <= 0) x = y = z = 0;
        if (Len3(x, y, z) > 2) x = y = z = 0;
    }
}

// orig 0x420960 (cdecl): 1 if c is nearer to the point a + (dz, -dx) than to a + (-dz, dx), (dx, dz) = a - b, in
// the x/z plane; the smallest margin seen is kept in g_push_margin. Used by TrackLimiter::PushOut 0x40D180.
int SideTest(const Vec3 *a, const Vec3 *b, const Vec3 *c)
{
    float dz = a->z - b->z;
    float px = dz + a->x - c->x;
    float dx = a->x - b->x;
    float pz = a->z - dx - c->z;
    float d1 = (float)sqrt(pz * pz + px * px);
    float qx = a->x - dz - c->x;
    float qz = dx + a->z - c->z;
    float d2 = (float)sqrt(qz * qz + qx * qx);
    if (d1 < d2) {
        if (d2 - d1 < g_push_margin) g_push_margin = d2 - d1;
        return 1;
    }
    return 0;
}

// orig 0x420A00: the out-of-line copy of a Vec2 envmap calls (game main expands the inline assignment)
void Vec2::AssignOut(const Vec2 &b)
{
    u = b.u;
    v = b.v;
}

// orig 0x420A20
float Vec3::Dot(const Vec3 &o) const
{
    return x * o.x + y * o.y + z * o.z;
}

// ---- The file-scope initialised data, in the original's order (orig 0x47B5A8-0x47F8DF). VC6 emits an object's
// file-scope initialised globals first, in definition order, then each function's initialised statics and
// literals; these are defined here, after the functions, and declared extern where they were.
int g_d3d_ok = 1;                // 0x47B5A8: meant for "d3d.vd made a device", but nothing sets it to 0 (original bug, kept)
int g_section_count = 16;         // 0x47B5AC
float g_chaos_seed = 59.528442f;          // 0x47B5B0
int g_rand_seed = 1;             // 0x47B5B4
int g_view = 1;                  // 0x47B5B8 the camera view 0..3 (F1)
SkyName g_sky_names[9] = {      // 0x47B5C0
    {"ar.dat/sky/daync.jpg"},
    {"ar.dat/sky/daysc.jpg"},
    {"ar.dat/sky/daymc.jpg"},
    {"ar.dat/sky/dawnnc.jpg"},
    {"ar.dat/sky/dawnsc.jpg"},
    {"ar.dat/sky/dawnmc.jpg"},
    {"ar.dat/sky/nightnc.jpg"},
    {"ar.dat/sky/nightsc.jpg"},
    {"ar.dat/sky/nightmc.jpg"},
};
unsigned int g_sky_colours[10] = {0x4C638D, 0x415357, 0x395451, 0x361202, 0x7E3723, 0x50251F, 0, 0x10101, 0x10101, 0x3F800000};    // 0x47B890 0x00RRGGBB by sky
SceneryKind g_scenery_kinds[14] = {   // 0x47B8B8
    {"ar.dat/offside/house1.3ds", "ar.dat/textures/", 0, 0, 8.0f, 45.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/house2.3ds", "ar.dat/textures/", 0, 0, 8.0f, 45.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/house3.3ds", "ar.dat/textures/", 0, 0, 8.0f, 45.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/house4.3ds", "ar.dat/textures/", 0, 0, 8.0f, 45.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/church1.3ds", "ar.dat/textures/", 0, 0, 15.0f, 45.0f, 1.0f, 0, 24.0f},
    {"ar.dat/offside/church3.3ds", "ar.dat/textures/", 0, 0, 15.0f, 45.0f, 1.0f, 0, 24.0f},
    {"ar.dat/offside/office6.3ds", "ar.dat/textures/", 0, 0, 25.0f, 43.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/office3.3ds", "ar.dat/textures/", 0, 0, 25.0f, 43.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/office4.3ds", "ar.dat/textures/", 0, 0, 25.0f, 43.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/office5.3ds", "ar.dat/textures/", 0, 0, 25.0f, 43.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/office7.3ds", "ar.dat/textures/", 0, 0, 25.0f, 43.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/office8.3ds", "ar.dat/textures/", 0, 0, 25.0f, 43.0f, 2.0f, 0, 28.0f},
    {"ar.dat/offside/bigsign1.3ds", "ar.dat/textures/", 1, 1, 0, 0, 2.0f},
    {"ar.dat/offside/bigsign2.3ds", "ar.dat/textures/", 1, 1, 0, 15.0f, 2.0f},
};
SectionDesc g_section_desc[8] = {               // 0x47D640
    {"ar.dat/sections/straigh2.3ds", "ar.dat/textures/", 1, 1, 26.0f, 10.0f, 0, 100.0f, 0.7f, 0.3f},
    {"ar.dat/sections/tunn_in.3ds", "ar.dat/textures/", 2, 0, 26.0f, 10.0f, 0, 100.0f, 0.7f},
    {"ar.dat/sections/bridge.3ds", "ar.dat/textures/", 3, 0, 26.0f, 10.0f, 0, 30.0f, 0.7f, 0.3f},
    {"ar.dat/sections/tunn_out.3ds", "ar.dat/textures/", 4, 0, 26.0f, 10.0f, 70.0f, 100.0f, 0.7f},
    {"ar.dat/sections/exit_in.3ds", "ar.dat/textures/", 5, 0, 26.0f, 10.0f, 0, 100.0f, 0.7f},
    {"ar.dat/sections/junction.3ds", "ar.dat/textures/", 6, 0, 26.0f, 10.0f, 0, 100.0f, 0, 0.3f},
    {"ar.dat/sections/exit_out.3ds", "ar.dat/textures/", 7, 0, 26.0f, 10.0f, 0, 100.0f, 0.7f},
    {"ar.dat/sections/tun_str2.3ds", "ar.dat/textures/", 8, 1, 26.0f, 10.0f},
};
SeqRow g_seq[7] = {                             // 0x47E740
    {0, "\x01", 0.5f},
    {1, "\x04", 0.1f},
    {2, "\x02", 0.1f},
    {3, "\x02\x01\x04", 0.05f},
    {4, "\x05\x06\x07", 0.05f},
    {5, "\x03", 0.1f},
    {6, "\x02\x08\x04", 0.1f},
};
// LimitPoint, not Vec3 (Vec3 has constructors here; the original holds the points as static data)
LimitPoint g_limit_points1[25] = {   // 0x47E798 (then 4 bytes to the next)
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, -0.5f}, {10.0f, 0.0f, -0.5f}, {20.0f, 0.0f, -0.5f},
    {30.0f, 0.0f, -0.5f}, {40.0f, 0.0f, -0.5f}, {50.0f, 0.0f, -0.5f}, {60.0f, 0.0f, -0.5f},
    {70.0f, 0.0f, -0.5f}, {80.0f, 0.0f, -0.5f}, {90.0f, 0.0f, -0.5f}, {100.0f, 0.0f, -0.5f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -25.0f}, {10.0f, 0.0f, -25.0f}, {20.0f, 0.0f, -25.0f},
    {30.0f, 0.0f, -25.0f}, {40.0f, 0.0f, -25.0f}, {50.0f, 0.0f, -25.0f}, {60.0f, 0.0f, -25.0f},
    {70.0f, 0.0f, -25.0f}, {80.0f, 0.0f, -25.0f}, {90.0f, 0.0f, -25.0f}, {100.0f, 0.0f, -25.0f},
    {31337.0f, 317.0f, 0.0f}
};
LimitPoint g_limit_points2[51] = {   // 0x47E8C8 (then 4 bytes to the next)
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, -0.5f}, {10.0f, 0.0f, -0.5f}, {20.0f, 0.0f, -0.5f},
    {30.0f, 0.0f, -0.5f}, {40.0f, 0.0f, -0.5f}, {50.0f, 0.0f, -0.5f}, {60.0f, 0.0f, -0.5f},
    {70.0f, 0.0f, -0.5f}, {80.0f, 0.0f, -0.5f}, {90.0f, 0.0f, -0.5f}, {100.0f, 0.0f, -0.5f},
    {31337.0f, 1.0f, 0.0f}, {44.0f, 0.0f, -42.5f}, {44.0f, 0.0f, -32.0f}, {44.0f, 0.0f, -22.0f},
    {44.0f, 0.0f, -12.0f}, {60.0f, 0.0f, -12.0f}, {70.0f, 0.0f, -12.0f}, {80.0f, 0.0f, -12.0f},
    {90.0f, 0.0f, -12.0f}, {100.0f, 0.0f, -12.0f}, {100.0f, 0.0f, -22.0f}, {100.0f, 0.0f, -32.0f},
    {100.0f, 0.0f, -42.5f}, {31337.0f, 2.0f, 0.0f}, {40.0f, 0.0f, 42.5f}, {40.0f, 0.0f, 32.5f},
    {40.0f, 0.0f, 22.5f}, {40.0f, 0.0f, 12.0f}, {60.0f, 0.0f, 12.0f}, {70.0f, 0.0f, 12.0f},
    {80.0f, 0.0f, 12.0f}, {90.0f, 0.0f, 12.0f}, {100.0f, 0.0f, 12.0f}, {100.0f, 0.0f, 22.0f},
    {100.0f, 0.0f, 32.0f}, {100.0f, 0.0f, 42.5f}, {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -25.0f},
    {10.0f, 0.0f, -25.0f}, {20.0f, 0.0f, -25.0f}, {30.0f, 0.0f, -25.0f}, {40.0f, 0.0f, -25.0f},
    {50.0f, 0.0f, -25.0f}, {60.0f, 0.0f, -25.0f}, {70.0f, 0.0f, -25.0f}, {80.0f, 0.0f, -25.0f},
    {90.0f, 0.0f, -25.0f}, {100.0f, 0.0f, -25.0f}, {31337.0f, 317.0f, 0.0f}
};
LimitPoint g_limit_points3[41] = {   // 0x47EB30 (then 4 bytes to the next)
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, -0.5f}, {10.0f, 0.0f, -0.5f}, {20.0f, 0.0f, -0.5f},
    {30.0f, 0.0f, -0.5f}, {40.0f, 0.0f, -0.5f}, {50.0f, 0.0f, -0.5f}, {60.0f, 0.0f, -0.5f},
    {70.0f, 0.0f, -0.5f}, {80.0f, 0.0f, -0.5f}, {90.0f, 0.0f, -0.5f}, {100.0f, 0.0f, -0.5f},
    {31337.0f, 1.0f, 0.0f}, {40.0f, 0.0f, -42.5f}, {40.0f, 0.0f, -30.0f}, {40.0f, 0.0f, -17.5f},
    {50.0f, 0.0f, -17.5f}, {60.0f, 0.0f, -17.5f}, {60.0f, 0.0f, -30.0f}, {60.0f, 0.0f, -42.5f},
    {31337.0f, 2.0f, 0.0f}, {40.0f, 0.0f, 42.5f}, {40.0f, 0.0f, 30.0f}, {40.0f, 0.0f, 17.5f},
    {50.0f, 0.0f, 17.5f}, {60.0f, 0.0f, 17.5f}, {60.0f, 0.0f, 30.0f}, {60.0f, 0.0f, 42.5f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -25.0f}, {10.0f, 0.0f, -25.0f}, {20.0f, 0.0f, -25.0f},
    {30.0f, 0.0f, -25.0f}, {40.0f, 0.0f, -25.0f}, {50.0f, 0.0f, -25.0f}, {60.0f, 0.0f, -25.0f},
    {70.0f, 0.0f, -25.0f}, {80.0f, 0.0f, -25.0f}, {90.0f, 0.0f, -25.0f}, {100.0f, 0.0f, -25.0f},
    {31337.0f, 317.0f, 0.0f}
};
LimitPoint g_limit_points4[51] = {   // 0x47ED20 (then 4 bytes to the next)
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, -0.5f}, {10.0f, 0.0f, -0.5f}, {20.0f, 0.0f, -0.5f},
    {30.0f, 0.0f, -0.5f}, {40.0f, 0.0f, -0.5f}, {50.0f, 0.0f, -0.5f}, {60.0f, 0.0f, -0.5f},
    {70.0f, 0.0f, -0.5f}, {80.0f, 0.0f, -0.5f}, {90.0f, 0.0f, -0.5f}, {100.0f, 0.0f, -0.5f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -42.5f}, {0.0f, 0.0f, -32.5f}, {1.0f, 0.0f, -22.5f},
    {2.0f, 0.0f, -12.0f}, {10.0f, 0.0f, -12.0f}, {20.0f, 0.0f, -12.0f}, {30.0f, 0.0f, -12.0f},
    {40.0f, 0.0f, -12.0f}, {55.0f, 0.0f, -12.0f}, {55.0f, 0.0f, -22.0f}, {55.0f, 0.0f, -32.0f},
    {55.0f, 0.0f, -42.5f}, {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, 42.5f}, {0.0f, 0.0f, 32.5f},
    {0.0f, 0.0f, 22.5f}, {2.0f, 0.0f, 12.0f}, {10.0f, 0.0f, 12.0f}, {20.0f, 0.0f, 12.0f},
    {30.0f, 0.0f, 12.0f}, {40.0f, 0.0f, 12.0f}, {55.0f, 0.0f, 12.0f}, {55.0f, 0.0f, 22.0f},
    {55.0f, 0.0f, 32.0f}, {55.0f, 0.0f, 42.5f}, {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -25.0f},
    {10.0f, 0.0f, -25.0f}, {20.0f, 0.0f, -25.0f}, {30.0f, 0.0f, -25.0f}, {40.0f, 0.0f, -25.0f},
    {50.0f, 0.0f, -25.0f}, {60.0f, 0.0f, -25.0f}, {70.0f, 0.0f, -25.0f}, {80.0f, 0.0f, -25.0f},
    {90.0f, 0.0f, -25.0f}, {100.0f, 0.0f, -25.0f}, {31337.0f, 317.0f, 0.0f}
};
LimitPoint g_limit_points5[37] = {   // 0x47EF88 (then 4 bytes to the next)
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, -0.5f}, {10.0f, 0.0f, -0.5f}, {20.0f, 0.0f, -0.5f},
    {30.0f, 0.0f, -0.5f}, {40.0f, 0.0f, -0.5f}, {50.0f, 0.0f, -0.5f}, {60.0f, 0.0f, -0.5f},
    {70.0f, 0.0f, -0.5f}, {80.0f, 0.0f, -0.5f}, {90.0f, 0.0f, -0.5f}, {100.0f, 0.0f, -0.5f},
    {31337.0f, 1.0f, 0.0f}, {30.0f, 0.0f, -12.5f}, {47.5f, 0.0f, -12.75f}, {65.0f, 0.0f, -13.0f},
    {87.5f, 0.0f, -13.25f}, {100.0f, 0.0f, -13.5f}, {31337.0f, 2.0f, 0.0f}, {30.0f, 0.0f, 12.5f},
    {47.5f, 0.0f, 12.75f}, {65.0f, 0.0f, 13.0f}, {87.5f, 0.0f, 13.25f}, {100.0f, 0.0f, 13.5f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -25.0f}, {10.0f, 0.0f, -25.0f}, {20.0f, 0.0f, -25.0f},
    {30.0f, 0.0f, -25.0f}, {40.0f, 0.0f, -25.0f}, {50.0f, 0.0f, -25.0f}, {60.0f, 0.0f, -25.0f},
    {70.0f, 0.0f, -25.0f}, {80.0f, 0.0f, -25.0f}, {90.0f, 0.0f, -25.0f}, {100.0f, 0.0f, -25.0f},
    {31337.0f, 317.0f, 0.0f}
};
LimitPoint g_limit_points6[49] = {   // 0x47F148 (then 4 bytes to the next)
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, -0.5f}, {10.0f, 0.0f, -0.5f}, {20.0f, 0.0f, -0.5f},
    {30.0f, 0.0f, -0.5f}, {40.0f, 0.0f, -0.5f}, {50.0f, 0.0f, -0.5f}, {60.0f, 0.0f, -0.5f},
    {70.0f, 0.0f, -0.5f}, {80.0f, 0.0f, -0.5f}, {90.0f, 0.0f, -0.5f}, {100.0f, 0.0f, -0.5f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -11.0f}, {10.0f, 0.0f, -11.0f}, {20.0f, 0.0f, -11.0f},
    {30.0f, 0.0f, -11.0f}, {40.0f, 0.0f, -11.0f}, {50.0f, 0.0f, -11.0f}, {60.0f, 0.0f, -11.0f},
    {70.0f, 0.0f, -11.0f}, {80.0f, 0.0f, -11.0f}, {90.0f, 0.0f, -11.0f}, {100.0f, 0.0f, -11.0f},
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, 11.0f}, {10.0f, 0.0f, 11.0f}, {20.0f, 0.0f, 11.0f},
    {30.0f, 0.0f, 11.0f}, {40.0f, 0.0f, 11.0f}, {50.0f, 0.0f, 11.0f}, {60.0f, 0.0f, 11.0f},
    {70.0f, 0.0f, 11.0f}, {80.0f, 0.0f, 11.0f}, {90.0f, 0.0f, 11.0f}, {100.0f, 0.0f, 11.0f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -25.0f}, {10.0f, 0.0f, -25.0f}, {20.0f, 0.0f, -25.0f},
    {30.0f, 0.0f, -25.0f}, {40.0f, 0.0f, -25.0f}, {50.0f, 0.0f, -25.0f}, {60.0f, 0.0f, -25.0f},
    {70.0f, 0.0f, -25.0f}, {80.0f, 0.0f, -25.0f}, {90.0f, 0.0f, -25.0f}, {100.0f, 0.0f, -25.0f},
    {31337.0f, 317.0f, 0.0f}
};
LimitPoint g_limit_points7[25] = {   // 0x47F398 (then 4 bytes to the next)
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, -0.5f}, {10.0f, 0.0f, -0.5f}, {20.0f, 0.0f, -0.5f},
    {30.0f, 0.0f, -0.5f}, {40.0f, 0.0f, -0.5f}, {50.0f, 0.0f, -0.5f}, {60.0f, 0.0f, -0.5f},
    {70.0f, 0.0f, -0.5f}, {80.0f, 0.0f, -0.5f}, {90.0f, 0.0f, -0.5f}, {100.0f, 0.0f, -0.5f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -25.0f}, {10.0f, 0.0f, -25.0f}, {20.0f, 0.0f, -25.0f},
    {30.0f, 0.0f, -25.0f}, {40.0f, 0.0f, -25.0f}, {50.0f, 0.0f, -25.0f}, {60.0f, 0.0f, -25.0f},
    {70.0f, 0.0f, -25.0f}, {80.0f, 0.0f, -25.0f}, {90.0f, 0.0f, -25.0f}, {100.0f, 0.0f, -25.0f},
    {31337.0f, 317.0f, 0.0f}
};
LimitPoint g_limit_points8[49] = {   // 0x47F4C8 (then 4 bytes to the next)
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, -0.5f}, {10.0f, 0.0f, -0.5f}, {20.0f, 0.0f, -0.5f},
    {30.0f, 0.0f, -0.5f}, {40.0f, 0.0f, -0.5f}, {50.0f, 0.0f, -0.5f}, {60.0f, 0.0f, -0.5f},
    {70.0f, 0.0f, -0.5f}, {80.0f, 0.0f, -0.5f}, {90.0f, 0.0f, -0.5f}, {100.0f, 0.0f, -0.5f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -12.0f}, {10.0f, 0.0f, -12.0f}, {20.0f, 0.0f, -12.0f},
    {30.0f, 0.0f, -12.0f}, {40.0f, 0.0f, -12.0f}, {50.0f, 0.0f, -12.0f}, {60.0f, 0.0f, -12.0f},
    {70.0f, 0.0f, -12.0f}, {80.0f, 0.0f, -12.0f}, {90.0f, 0.0f, -12.0f}, {100.0f, 0.0f, -12.0f},
    {31337.0f, 2.0f, 0.0f}, {0.0f, 0.0f, 12.0f}, {10.0f, 0.0f, 12.0f}, {20.0f, 0.0f, 12.0f},
    {30.0f, 0.0f, 12.0f}, {40.0f, 0.0f, 12.0f}, {50.0f, 0.0f, 12.0f}, {60.0f, 0.0f, 12.0f},
    {70.0f, 0.0f, 12.0f}, {80.0f, 0.0f, 12.0f}, {90.0f, 0.0f, 12.0f}, {100.0f, 0.0f, 12.0f},
    {31337.0f, 1.0f, 0.0f}, {0.0f, 0.0f, -25.0f}, {10.0f, 0.0f, -25.0f}, {20.0f, 0.0f, -25.0f},
    {30.0f, 0.0f, -25.0f}, {40.0f, 0.0f, -25.0f}, {50.0f, 0.0f, -25.0f}, {60.0f, 0.0f, -25.0f},
    {70.0f, 0.0f, -25.0f}, {80.0f, 0.0f, -25.0f}, {90.0f, 0.0f, -25.0f}, {100.0f, 0.0f, -25.0f},
    {31337.0f, 317.0f, 0.0f}
};
LimitTable g_limit_tables[8] = {     // 0x47F718
    {0, (Vec3 *)g_limit_points1},
    {1, (Vec3 *)g_limit_points2},
    {2, (Vec3 *)g_limit_points3},
    {3, (Vec3 *)g_limit_points4},
    {4, (Vec3 *)g_limit_points5},
    {5, (Vec3 *)g_limit_points6},
    {6, (Vec3 *)g_limit_points7},
    {7, (Vec3 *)g_limit_points8},
};
FlareRecord g_sun_flares[8] = {     // 0x47F758, the first "ar.dat/sun/01.tga"
    {"ar.dat/sun/01.tga", 22.0f, 0.75f, 0.060000002f},
    {"ar.dat/sun/02.tga", 21.0f, -0.725f, 0.1f},
    {"ar.dat/sun/glow.tga", 200.0f, 1.0f, 0, 1},
    {"ar.dat/sun/03.tga", 32.0f, 0.4f, 0.060000002f},
    {"ar.dat/sun/04.tga", 23.0f, 0.15f, 0.080000006f},
    {"ar.dat/sun/05.tga", 21.0f, 0.05f, 0.120000005f},
    {"ar.dat/sun/06.tga", 23.0f, -0.1f, 0.14f},
    {"ar.dat/sun/07.tga", 25.0f, -0.65f, 0.120000005f},
};
float g_unused_47F8D8 = 0.75f;              // 0x47F8D8 nothing refers to
RankRec **g_rank_tmp = g_sorted_scratch;        // 0x47F8DC the scratch array of the sort
