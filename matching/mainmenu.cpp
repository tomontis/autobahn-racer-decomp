// Matching decompilation: the front end's screen context, menu pages and main menu, one object as in the original (orig
// 0x420D60-0x4248BF: game main's local that holds the display, the input devices and the work image, and its steps; the
// page classes, the results of the menus read by game main, the main menu loop; its .data has the screen's literals
// between the menu's globals and the menu's literals). Visual C++ 6.0 SP4 /Ox /Oa /GX, compared with ar.bin by
// tools/matching/cmpfn.py. No /Gf: the Duel and Time Trial pages' identical file names are separate literals in the
// original.

#include <windows.h>
#undef DrawText                     // windows.h's macro would rename Font::DrawText
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <iostream.h>
#include "image.h"
#include "rect.h"
#include "font.h"
#include "fetimer.h"
#include "input.h"
#include "feinput.h"

// ALIBI's DirectDraw display
struct Display {
    char pad04[0x840 - 4];
    Display(int w, int h, int bpp);                         // orig 0x42FB80 (DirectDraw)
    virtual ~Display();
    virtual void S04(); virtual void S08(); virtual void S0C(); virtual void S10(); virtual void S14();
    virtual void Close();                                   // +0x18
    virtual void S1C();
    virtual void Present(Image *img);                       // +0x20
    int GetWidth();                                         // orig 0x42D710
    int GetHeight();                                        // orig 0x42D720
    int GetFormat();                                        // orig 0x42D730 its pixel format
};
extern FeTimer g_fe_timer;          // 0x5B4CB0

extern Image *g_fe_background;      // 0x5B4CDC the current work image

int ShowIntro(Image *back, Display *display, Input *keyboard);  // orig 0x40B3E0
// The front end's pixel helpers (orig 0x420D60-0x4210DF, the start of this object's code): extern "C", so
// with /GX VC6 treats them as not throwing (their callers store no EH state around the calls)
/* one row of the cross-fade, for the given green and red masks (pa, pb, pd and n set by the caller) */
#define CROSSFADE_ROW(MG, MR) \
    { \
        while (n--) { \
            int ca = *pa; \
            int ar = ca & MR, ag = ca & MG, ab = ca & 0x1F; \
            int cb = *pb; \
            int g = (((cb & MG) - ag) * k >> 8) + ag; \
            int bl = (((cb & 0x1F) - ab) * k >> 8) + ab; \
            int rd = (((cb & MR) - ar) * k >> 8) + ar; \
            *pd = (unsigned short)((g & MG) | (bl & 0x1F) | (rd & MR)); \
            pa++; \
            pb++; \
            pd++; \
        } \
    }

/* orig 0x420D60: dst = from + (to - from) * t over rect r, per 16-bit channel (the three images share dst's pitch).
 * Original bug, kept: at t = 1 the factor is 255/256, so a channel that gets brighter ends one step below to.
 * Used by the logos, the page transitions and the menu items' highlight. Shape: a plain row loop with the row offset
 * inlined in the three row pointers (VC6 walks from's and reaches to and dst by differences); in the pixel loop ca's
 * three masked channels as variables before cb is read, the store through pd and the three increments as statements
 * of their own (`*pd++ =` makes VC6 walk dst's pointer instead) */
extern "C" void Fe_CrossFade(Image *dst, Image *from, Image *to, float t, const Rect *r)
{
    int k = (int)(t * 255.0f);
    int y;
    for (y = r->top; y < r->bottom; y++) {
        int n = r->right - r->left;
        unsigned short *pd = (unsigned short *)(dst->pixels + (dst->width * y + r->left) * dst->bytes_pp);
        unsigned short *pa = (unsigned short *)(from->pixels + (dst->width * y + r->left) * dst->bytes_pp);
        unsigned short *pb = (unsigned short *)(to->pixels + (dst->width * y + r->left) * dst->bytes_pp);
        if (dst->format == 0x10) CROSSFADE_ROW(0x7E0, 0xF800)
        else CROSSFADE_ROW(0x3E0, 0x7C00)
    }
}

/* orig 0x420F90 (unreferenced): the 32-bit image src (B, G, R, A; alpha = opacity) over the 24-bit image dst inside
 * r: d = s + ((d - s) * (255 - a) >> 8) per channel. src is read from its own top-left. Original bugs kept: each row
 * blends one pixel too few, and an empty rect width runs off the images. Shape: a plain row loop (VC6 turns y into
 * a down counter and the row addresses into induction variables), d before s, the pixel loop as x != width - 1 */
extern "C" void Fe_BlendRGBA_over_RGB(Image *dst, Image *src, const Rect *r)
{
    int y;
    for (y = r->top; y < r->bottom; y++) {
        unsigned char *d = dst->pixels + (dst->width * y + r->left) * dst->bytes_pp;
        unsigned char *s = src->pixels + (y - r->top) * src->width * src->bytes_pp;
        int x;
        for (x = 0; x != r->right - r->left - 1; x++) {
            int na = (unsigned char)~s[3];
            *d = (unsigned char)(((*d - *s) * na >> 8) + *s); d++; s++;
            *d = (unsigned char)(((*d - *s) * na >> 8) + *s); d++; s++;
            *d = (unsigned char)(((*d - *s) * na >> 8) + *s); d++; s += 2;
        }
    }
}
#include "alibi.h"
struct Keyboard;
struct Mouse;
struct Joystick;
int MainMenu_Run(Display *display, Keyboard *keyboard, Mouse *mouse, Joystick *joystick, int driver, int track,
                 int car, int car_variant, int input, int options);     // orig 0x422E70

struct FeScreen {
    Display *display;       // +0x00 640x480x16
    Input *keyboard;        // +0x04
    Input *joystick;        // +0x08
    Image *back;            // +0x0C the work image, in the display's pixel format
    Input *mouse;           // +0x10
    FeScreen();
    ~FeScreen();
    int Create();                                           // orig 0x421130
    int ShowIntro();
    int Stub();
    int ShowLogo();                                         // orig 0x421260
    int TouchTimer();
    int ShowCdScreen();                                     // orig 0x421510
    int FreeBack();
    int Loading(float progress);
    int RunMenu(int driver, int track, int car, int car_variant, int input, int options);
    int CloseDisplay();
};

// The front end's message pump: up to five messages per round while any are waiting; 0 on WM_QUIT
inline int PumpMessages(MSG *m)
{
    while (1) {
        if (!PeekMessage(m, 0, 0, 0, PM_NOREMOVE)) return 1;
        int n = 0;
        while (PeekMessage(m, 0, 0, 0, PM_NOREMOVE)) {
            if (n++ >= 5) break;
            if (!GetMessage(m, 0, 0, 0)) {
                n = -1;
                break;
            }
            TranslateMessage(m);
            DispatchMessage(m);
        }
        if (n == -1) return 0;
    }
}

// orig 0x4210E0
FeScreen::FeScreen()
{
    display = 0;
    keyboard = 0;
    mouse = 0;
    joystick = 0;
    back = 0;
    g_fe_background = 0;
}

// orig 0x421100: the display and the work image
FeScreen::~FeScreen()
{
    if (display) {
        delete display;
        display = 0;
    }
    if (back) delete back;
    back = 0;
    g_fe_background = 0;
}

// orig 0x421130: the 640x480x16 display and a cleared work image in its pixel format; 0 if one of the two can't be
// allocated. Original bug, kept: a failed display counts as success. If the mode is listed but can't be set, the intro
// and the menu run unseen; if it isn't listed, the format is 0 and the image's buffer has no bytes, and the intro
// writes far past it. The clear is a byte loop, which VC6 /Ox turns into the same rep stos code as memset, with the
// loop's own `bytes > 0` guard. Written as `if (bytes > 0) memset(...)`, the work image's new-expression result went to
// edx and the failure path needed its own xor; with the loop it stays in eax and the failure returns that zero, as in
// the original.
int FeScreen::Create()
{
    display = new Display(640, 480, 16);
    if (!display) return 0;
    back = new Image(640, 480, display->GetFormat());
    if (!back) return 0;
    g_fe_background = back;
    int bytes = back->bytes_pp * back->pixel_count;
    for (int i = 0; i < bytes; i++) back->pixels[i] = 0;
    return 1;
}

// orig 0x421230: the intro sequence on the work image
int FeScreen::ShowIntro()
{
    return ::ShowIntro(back, display, keyboard);
}

// orig 0x421250: always succeeds (a removed step)
int FeScreen::Stub()
{
    char *logo = "ar.dat/total.jpg";        // a removed logo step: only its file name is left (orig 0x481678)
    return 1;
}

// orig 0x421260: the "incagold.jpg" logo, cross-faded in from the work image over 2 s and shown for up to 2.5 s; 0 when
// ESC is released, else 1 (also when the picture can't be read). The pump written out with this function's loop as its
// outer loop (as Fe_Transition; through PumpMessages the pump's calls sit a loop deeper and win the registers), the
// rest of the function inside if (!pic->IsError()) with that case's delete after it (the original's separate copy of it
// before the epilogue), and work assigned inside the SubImage call (the original reads back after the Rect temporary's
// constructor).
int FeScreen::ShowLogo()
{
    int start = (int)g_fe_timer.ElapsedMs();
    Image *pic = new Image("ar.dat/incagold.jpg");
    if (!pic) return 1;
    if (!pic->IsError()) {
        Display *d = display;
        pic->Convert(d->GetFormat());
        pic->Resize(d->GetWidth(), d->GetHeight());
        int prev_esc = 0;
        Image *work;
        Image *copy = (work = back)->SubImage(&Rect(0, 0, 640, 480));
        if (!copy) {
            delete pic;
            return 1;
        }
        float t = 0.0f;
        MSG m;
        for (;;) {
            if (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) {
                int n = 0;
                while (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) {
                    if (n++ >= 5) break;
                    if (!GetMessage(&m, 0, 0, 0)) {
                        n = -1;
                        break;
                    }
                    TranslateMessage(&m);
                    DispatchMessage(&m);
                }
                if (n == -1) {
                    delete copy;
                    delete pic;
                    return 1;
                }
                continue;
            }
            Fe_CrossFade(work, copy, pic, t, &Rect(0, 0, 640, 480));
            t = ((int)g_fe_timer.ElapsedMs() - start) * 0.0005f;
            if (t > 1.0f) t = 1.0f;
            char esc = keyboard->keys[1];
            if (!esc && prev_esc) {
                delete copy;
                delete pic;
                return 0;
            }
            prev_esc = esc;
            d->Present(work);
            if ((int)g_fe_timer.ElapsedMs() > start + 2500) {
                delete copy;
                delete pic;
                return 1;
            }
        }
        delete copy;
        delete pic;
        return 1;
    }
    delete pic;
    return 1;
}

// orig 0x421500: reads the front end's timer and discards it
int FeScreen::TouchTimer()
{
    char *logo = "ar.dat/valussof.jpg";     // a removed logo step: its file name and the timer read are left
    g_fe_timer.ElapsedMs();
    return 1;
}

// orig 0x421510 (no caller): the "cdeng.jpg" screen, shown at once after one frame of the cross-fade, for up to 5 s; 0
// when ESC is released, 2 for SPACE or ENTER, else 1. With ShowLogo's three forms (the pump written out, the body
// inside if (!pic->IsError()), work assigned inside the SubImage call); the key flags declared esc, enter, space (the
// order of their zero stores)
int FeScreen::ShowCdScreen()
{
    int start = (int)g_fe_timer.ElapsedMs();
    Image *pic = new Image("ar.dat/cdeng.jpg");
    if (!pic) return 1;
    if (!pic->IsError()) {
        Display *d = display;
        pic->Convert(d->GetFormat());
        pic->Resize(d->GetWidth(), d->GetHeight());
        int prev_esc = 0, prev_enter = 0, prev_space = 0;
        Image *work;
        Image *copy = (work = back)->SubImage(&Rect(0, 0, 640, 480));
        if (!copy) {
            delete pic;
            return 1;
        }
        float t = 0.0f;
        MSG m;
        for (;;) {
            if (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) {
                int n = 0;
                while (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) {
                    if (n++ >= 5) break;
                    if (!GetMessage(&m, 0, 0, 0)) {
                        n = -1;
                        break;
                    }
                    TranslateMessage(&m);
                    DispatchMessage(&m);
                }
                if (n == -1) break;
                continue;
            }
            Fe_CrossFade(work, copy, pic, t, &Rect(0, 0, 640, 480));
            char *keys = keyboard->keys;
            t = 1.0f;
            char esc = keys[1];
            if (!esc && prev_esc) {
                delete copy;
                delete pic;
                return 0;
            }
            char space = keys[0x39];
            if (!space && prev_space) {
                delete copy;
                delete pic;
                return 2;
            }
            char enter = keys[0x1C];
            if (!enter && prev_enter) {
                delete copy;
                delete pic;
                return 2;
            }
            prev_esc = esc;
            prev_space = space;
            prev_enter = enter;
            d->Present(work);
            if ((int)g_fe_timer.ElapsedMs() > start + 5000) break;
        }
        delete copy;
        delete pic;
        return 1;
    }
    delete pic;
    return 1;
}

// orig 0x4217E0: frees the work image only
int FeScreen::FreeBack()
{
    if (back) {
        delete back;
        back = 0;
    }
    g_fe_background = 0;
    return 0;
}

// orig 0x421810: load.jpg scaled to the display with a progress bar (the pixels' low bytes ORed with 0x0F) from x 177
// to 187 + 254 * progress, y 442-468; 0 if the picture can't be read. Game main calls it from eight places while a race
// loads, two of them in loops
int FeScreen::Loading(float progress)
{
    Image img("ar.dat/load.jpg");
    if (img.IsError()) return 0;
    Display *d = display;
    img.Convert(d->GetFormat());
    img.Resize(d->GetWidth(), d->GetHeight());
    for (int x = 177; x < 187 - (int)(progress * -254.0f); x++)
        for (int y = 442; y < 469; y++) img.pixels[(img.width * y + x) * img.bytes_pp] |= 0x0F;
    d->Present(&img);
    return 1;
}

// One waiting window message handled; returns 0 from the function on WM_QUIT. A macro: each return gets its own
// epilogue (through an inline function VC6 merges them)
#define PUMP_ONE(m) \
    if (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) { \
        if (!GetMessage(&m, 0, 0, 0)) return 0; \
        TranslateMessage(&m); \
        DispatchMessage(&m); \
    }

// orig 0x421930: the main menu with the saved settings; its result (-1: quit)
int FeScreen::RunMenu(int driver, int track, int car, int car_variant, int input, int options)
{
    return MainMenu_Run(display, (Keyboard *)keyboard, (Mouse *)mouse, (Joystick *)joystick, driver, track, car,
                        car_variant, input, options);
}

// orig 0x421970: closes the display and deletes it, a window message handled after each step; 0 when WM_QUIT arrives on
// the way (the display pointer then stays set. Original bug, kept: if that is after the delete, ~FeScreen deletes the
// display a second time). The member is used throughout (a local copy lets VC6 drop the second null test)
int FeScreen::CloseDisplay()
{
    MSG m;
    if (display) {
        App_Show(1);
        PUMP_ONE(m);
        display->Close();
        App_Show(1);
        PUMP_ONE(m);
        if (display) delete display;
        PUMP_ONE(m);
    }
    App_Show(1);
    MSG m2;
    PUMP_ONE(m2);
    display = 0;
    return 1;
}

// ---- the menu pages and the main menu (orig 0x421AE0)
// A menu item: a hot rectangle, highlighted by cross-fading the page's two pictures
struct MenuItem {
    float alpha;            // +0x00 the highlight, 0..1
    float drawn_alpha;      // +0x04 at the last Draw (0.01 at first: forces a draw)
    int x, y, w, h;         // +0x08
    int target;             // +0x18 the page to open or an action code
    int enabled;            // +0x1C
};
// One item's set-up, as plain stores (an inline function compiles to a different store order)
#define MENU_ITEM(k, ax, ay, aw, ah, at) \
    items[k].x = ax; \
    items[k].y = ay; \
    items[k].w = aw; \
    items[k].h = ah; \
    items[k].alpha = 0.0f; \
    items[k].drawn_alpha = 0.01f; \
    items[k].target = at; \
    items[k].enabled = 1
// A menu page (0x150 bytes): a normal and a highlighted picture and up to ten items
struct MenuPage {
    Image *img_normal;      // +0x04
    Image *img_highlight;   // +0x08
    MenuItem items[10];     // +0x0C
    int num_items;          // +0x14C
    virtual void Draw(Image *dst) = 0;
    ~MenuPage() {}                                          // out-of-line copy orig 0x4248B0
    void DrawItem(Image *dst, int i);
    void RestoreBackground(Image *dst);
    void RestoreRect(Image *dst, const Rect *r);
};
struct MainPage : MenuPage {
    MainPage();
    ~MainPage();
    virtual void Draw(Image *dst);
};
struct OptionsPage : MenuPage {
    OptionsPage();
    ~OptionsPage();
    virtual void Draw(Image *dst);
};
// The Duel and Time Trial track pages: Continue, Random Settings, Back, Next Mission, Previous
struct DuelPage : MenuPage {
    DuelPage();
    ~DuelPage();
    virtual void Draw(Image *dst);
};
struct TrialPage : MenuPage {
    TrialPage();
    ~TrialPage();
    virtual void Draw(Image *dst);
};
// The car selection: colours (0..4), models (0..1), Back, Start
struct CarPage : MenuPage {
    Image *car_pic[10];     // +0x150 [colour + 5 * model]
    Image *model_pics[10];  // +0x178 the two model buttons with the cars in a colour: [colour] highlighted (from model
                            // 0's "1" pictures), [5 + colour] normal (from its "2" pictures)
    CarPage();
    ~CarPage();
    virtual void Draw(Image *dst);
    int ShowCar(int colour, int model);
};

// orig 0x421AE0: cross-fades item i's rectangle between the two pictures into dst
void MenuPage::DrawItem(Image *dst, int i)
{
    MenuItem &it = items[i];
    Rect r(it.x, it.y, it.x + it.w, it.y + it.h);
    Fe_CrossFade(dst, img_normal, img_highlight, it.alpha, &r);
}

// orig 0x421B40: the whole normal picture into dst (16-bit pixels, copied in pairs; VC6 turns the loop into rep movsd)
void MenuPage::RestoreBackground(Image *dst)
{
    unsigned int *d = (unsigned int *)dst->pixels;
    unsigned int *s = (unsigned int *)img_normal->pixels;
    int n = img_normal->pixel_count >> 1;
    for (int i = 0; i < n; i++) *d++ = *s++;
}

// orig 0x421B70: a rectangle of the normal picture into dst. Every row's offset and destination computed in the row
// (VC6 makes them induction variables and keeps the pitch, its own temporary, in r's dead slot; a pitch variable of the
// source took a register and pushed the offset to memory), the offset before n (the set-up's register rotation), the
// copy as for (i = n; i; i--) *d++ = *s++ (one n test per row; while (i--) copies the count with lea)
void MenuPage::RestoreRect(Image *dst, const Rect *r)
{
    for (int y = r->top; y < r->bottom; y++) {
        int offset = (dst->width * y + r->left) * dst->bytes_pp;
        int n = (r->right - r->left) >> 1;
        unsigned int *d = (unsigned int *)(dst->pixels + offset);
        if (n > 0) {
            unsigned int *s = (unsigned int *)(img_normal->pixels + offset);
            for (int i = n; i; i--) *d++ = *s++;
        }
    }
}

// orig 0x421C10: Duel, Time Trial, Options, Exit
MainPage::MainPage()
{
    img_normal = new Image("ar.dat/menu/amaina.jpg");
    img_highlight = new Image("ar.dat/menu/amainb.jpg");
    img_normal->Convert(0x10);
    img_highlight->Convert(0x10);
    num_items = 4;
    MENU_ITEM(0, 20, 152, 600, 76, 2);
    MENU_ITEM(1, 20, 228, 600, 76, 3);
    MENU_ITEM(2, 20, 304, 600, 76, 1);
    MENU_ITEM(3, 20, 380, 600, 76, -1);
}

// orig 0x421D70
MainPage::~MainPage()
{
    if (img_normal) delete img_normal;
    if (img_highlight) delete img_highlight;
}

// orig 0x421DD0: redraws the items whose highlight changed since the last call (each page has its own copy)
void MainPage::Draw(Image *dst)
{
    for (int i = 0; i < num_items; i++) {
        if (items[i].alpha != items[i].drawn_alpha) DrawItem(dst, i);
        items[i].drawn_alpha = items[i].alpha;
    }
}

// orig 0x421E20: Graphics, Detail, Controls (cycle their settings), Back
OptionsPage::OptionsPage()
{
    img_normal = new Image("ar.dat/menu/asela.jpg");
    img_highlight = new Image("ar.dat/menu/aselb.jpg");
    img_normal->Convert(0x10);
    img_highlight->Convert(0x10);
    num_items = 4;
    MENU_ITEM(0, 20, 152, 600, 76, 30);
    MENU_ITEM(1, 20, 228, 600, 76, 31);
    MENU_ITEM(2, 20, 304, 600, 76, 32);
    MENU_ITEM(3, 20, 380, 600, 76, -2);
}

// orig 0x421F90
OptionsPage::~OptionsPage()
{
    cout << "########## CLEAN DELETE" << endl;
    if (img_normal) delete img_normal;
    if (img_highlight) delete img_highlight;
}

// orig 0x422010
void OptionsPage::Draw(Image *dst)
{
    for (int i = 0; i < num_items; i++) {
        if (items[i].alpha != items[i].drawn_alpha) DrawItem(dst, i);
        items[i].drawn_alpha = items[i].alpha;
    }
}

// orig 0x422060
DuelPage::DuelPage()
{
    img_normal = new Image("ar.dat/menu/abahna.jpg");
    img_highlight = new Image("ar.dat/menu/abahnb.jpg");
    img_normal->Convert(0x10);
    img_highlight->Convert(0x10);
    num_items = 5;
    MENU_ITEM(0, 352, 178, 282, 76, 23);
    MENU_ITEM(1, 352, 254, 282, 76, 20);
    MENU_ITEM(2, 352, 330, 282, 76, -2);
    MENU_ITEM(3, 186, 410, 140, 66, 22);
    MENU_ITEM(4, 46, 410, 140, 66, 21);
}

// orig 0x422210
DuelPage::~DuelPage()
{
    if (img_normal) delete img_normal;
    if (img_highlight) delete img_highlight;
}

// orig 0x422270
void DuelPage::Draw(Image *dst)
{
    for (int i = 0; i < num_items; i++) {
        if (items[i].alpha != items[i].drawn_alpha) DrawItem(dst, i);
        items[i].drawn_alpha = items[i].alpha;
    }
}

// orig 0x4222C0
TrialPage::TrialPage()
{
    img_normal = new Image("ar.dat/menu/abahna.jpg");
    img_highlight = new Image("ar.dat/menu/abahnb.jpg");
    img_normal->Convert(0x10);
    img_highlight->Convert(0x10);
    num_items = 5;
    MENU_ITEM(0, 352, 178, 282, 76, 13);
    MENU_ITEM(1, 352, 254, 282, 76, 10);
    MENU_ITEM(2, 352, 330, 282, 76, -2);
    MENU_ITEM(3, 186, 410, 140, 66, 12);
    MENU_ITEM(4, 46, 410, 140, 66, 11);
}

// orig 0x422470
TrialPage::~TrialPage()
{
    if (img_normal) delete img_normal;
    if (img_highlight) delete img_highlight;
}

// orig 0x4224D0
void TrialPage::Draw(Image *dst)
{
    for (int i = 0; i < num_items; i++) {
        if (items[i].alpha != items[i].drawn_alpha) DrawItem(dst, i);
        items[i].drawn_alpha = items[i].alpha;
    }
}

// The car pictures (orig 0x475C18): [colour + 5 * model] "<model><colour>1.jpg", then the same with 2: porsch or coupe,
// r, y, w, g, b
extern const char g_car_pics[20][64] = {
    "ar.dat/menu/porschr1.jpg",
    "ar.dat/menu/porschy1.jpg",
    "ar.dat/menu/porschw1.jpg",
    "ar.dat/menu/porschg1.jpg",
    "ar.dat/menu/porschb1.jpg",
    "ar.dat/menu/couper1.jpg",
    "ar.dat/menu/coupey1.jpg",
    "ar.dat/menu/coupew1.jpg",
    "ar.dat/menu/coupeg1.jpg",
    "ar.dat/menu/coupeb1.jpg",
    "ar.dat/menu/porschr2.jpg",
    "ar.dat/menu/porschy2.jpg",
    "ar.dat/menu/porschw2.jpg",
    "ar.dat/menu/porschg2.jpg",
    "ar.dat/menu/porschb2.jpg",
    "ar.dat/menu/couper2.jpg",
    "ar.dat/menu/coupey2.jpg",
    "ar.dat/menu/coupew2.jpg",
    "ar.dat/menu/coupeg2.jpg",
    "ar.dat/menu/coupeb2.jpg",
};

// orig 0x422520: the ten car pictures, cropped; from model 0's (the first five) also the two model buttons in each
// colour
CarPage::CarPage()
{
    img_normal = new Image("ar.dat/menu/coupew2.jpg");
    img_highlight = new Image("ar.dat/menu/coupew1.jpg");
    img_normal->Convert(0x10);
    img_highlight->Convert(0x10);
    for (int i = 0; i < 10; i++) {
        Image *pic = new Image(g_car_pics[i]);
        Rect r;
        if (i < 5) {
            r.Set(0x83, 0xDE, 0x11A, 0x18C);
            model_pics[i] = pic->SubImage(&r);
            model_pics[i]->Convert(0x10);
        }
        if (pic) delete pic;
        pic = new Image(g_car_pics[i + 10]);
        if (i < 5) {
            r.Set(0x83, 0xDE, 0x11A, 0x18C);
            model_pics[i + 5] = pic->SubImage(&r);
            model_pics[i + 5]->Convert(0x10);
        }
        r.Set(0x132, 0xD4, 0x260, 0x176);
        car_pic[i] = pic->SubImage(&r);
        car_pic[i]->Convert(0x10);
        if (pic) delete pic;
    }
    num_items = 9;
    MENU_ITEM(0, 12, 148, 106, 64, 0x28);
    MENU_ITEM(1, 12, 212, 106, 64, 0x29);
    MENU_ITEM(2, 12, 276, 106, 64, 0x2A);
    MENU_ITEM(3, 12, 340, 106, 64, 0x2B);
    MENU_ITEM(4, 12, 404, 106, 64, 0x2C);
    MENU_ITEM(5, 131, 222, 151, 86, 0x2D);
    MENU_ITEM(6, 131, 308, 151, 88, 0x2E);
    MENU_ITEM(7, 244, 396, 202, 72, -3);
    MENU_ITEM(8, 446, 396, 186, 72, 0x30);
}

// Deletes a picture if there is one (CarPage's destructor calls it for each of its pictures)
inline void FreeImage(Image *p) { if (p) delete p; }

// orig 0x422930. Every delete through FreeImage; written inline in the destructor (every loop and counter form tried),
// VC6 kept this in ebx and the counters in edi, the original the other way round
CarPage::~CarPage()
{
    FreeImage(img_normal);
    FreeImage(img_highlight);
    int i;
    for (i = 0; i < 10; i++) FreeImage(car_pic[i]);
    for (i = 0; i < 10; i++) FreeImage(model_pics[i]);
}

// orig 0x4229D0
void CarPage::Draw(Image *dst)
{
    for (int i = 0; i < num_items; i++) {
        if (items[i].alpha != items[i].drawn_alpha) DrawItem(dst, i);
        items[i].drawn_alpha = items[i].alpha;
    }
}

// orig 0x422A20: the selected car on the normal picture, the model buttons in its colour on both
int CarPage::ShowCar(int colour, int model)
{
    Rect r(0x132, 0xD4, 0x260, 0x176);
    img_normal->Tile(&r, car_pic[colour + 5 * model]);
    r.Set(0x83, 0xDE, 0x11A, 0x18C);
    img_normal->Tile(&r, model_pics[5 + colour]);
    img_highlight->Tile(&r, model_pics[colour]);
    return 1;
}

// orig 0x422AF0: cross-fades from one page to the next in about 713 ms, presenting every step (the main menu passes a
// step of 0.05, unused). Original bug, kept, without effect as nothing in the game posts WM_QUIT: that message only
// ends the fade (in ShowLogo, the logo), so the quit is lost. The pump is written out here, its outer loop being this
// function's own (continue goes back to the first PeekMessage): through PumpMessages the API calls sit one loop deeper,
// VC6 then caches DispatchMessage in a register and tmp goes to memory (the original keeps tmp in ebp, saved first, and
// pushes ebx/esi/edi only before the loop).
void Fe_Transition(Display *display, Image *from, Image *to, float step)
{
    int start = (int)g_fe_timer.ElapsedMs();
    Rect full(0, 0, 640, 480);
    Image *tmp = new Image(640, 480, 0x10);
    MSG m;
    for (;;) {
        if (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) {
            int n = 0;
            while (PeekMessage(&m, 0, 0, 0, PM_NOREMOVE)) {
                if (n++ >= 5) break;
                if (!GetMessage(&m, 0, 0, 0)) {
                    n = -1;
                    break;
                }
                TranslateMessage(&m);
                DispatchMessage(&m);
            }
            if (n == -1) break;
            continue;
        }
        float t = ((int)g_fe_timer.ElapsedMs() - start) * 0.0014025245f;
        if (t > 1.0f) t = 1.0f;
        Fe_CrossFade(tmp, from, to, t, &full);
        display->Present(tmp);
        if (t == 1.0f) break;
    }
    if (tmp) delete tmp;
}

extern int g_fe_mission_len; // 0x48165C the mission's length * 1000
extern int g_fe_section_count; // 0x481660 length / 200 + 4
// A town name (the table is an array of this struct: 8-aligned in .data, as in the original)
struct TownName {
    char name[30];
};
extern TownName g_towns[67];
extern const char *g_fe_from_name; // 0x481664 the start town
extern const char *g_fe_to_name; // 0x481668 the destination ("Angermund")
extern int g_fe_car; // 0x48166C
extern int g_fe_car_variant; // 0x481670 its colour (0..4)
extern int g_fe_music; // 0x481674 options bit 2
// Zero-initialised: VC6 lays these out after the file's uninitialised data, in definition order (the original's
// .bss from 0x5B4CC0; the gap at 0x5B4D00 is a variable nothing refers to)
int g_fe_5B4CC0 = 0;             // 0x5B4CC0
int g_fe_prev_lmb = 0;           // 0x5B4CC4
int g_fe_glide_ok = 0;           // 0x5B4CC8
int g_fe_d3d_ok = 0;             // 0x5B4CCC
int g_fe_5B4CD0 = 0;             // 0x5B4CD0
int g_fe_track_sel = 0;          // 0x5B4CD4 the mission shown on the track pages
int g_fe_ptr_frame = 0;          // 0x5B4CD8
Image *g_fe_background = 0;      // 0x5B4CDC
int g_fe_weather = 0;            // 0x5B4CE0 0 clear, 1 clouds, 2 rain
int g_fe_time_of_day = 0;        // 0x5B4CE4 0 day, 1 dawn or dusk, 2 night
int g_fe_level = 0;              // 0x5B4CE8
int g_fe_traffic = 0;            // 0x5B4CEC 0 light, 1 normal, 2 heavy
int g_fe_driver = 0;             // 0x5B4CF0 0 D3D, 1 Glide, 2 software 320x240, 3 software 640x480
int g_fe_input = 0;              // 0x5B4CF4 0 keyboard, 1 mouse, 2 joystick, 3 steering wheel, 4 gamepad
int g_fe_detail = 0;             // 0x5B4CF8 options bits 0-1
float g_fe_track_seed = 0;        // 0x5B4CFC the seed of the track and its traffic, from the mission table (317: take it from the processor's clock counter)
int g_unused_5B4D00 = 0;         // 0x5B4D00 nothing refers to it
int g_fe_track = 0;              // 0x5B4D04
int g_fe_option3 = 0;            // 0x5B4D08 saved as options bit 3; nothing sets it (always 0)
char g_fe_from_prefix[4] = "";   // 0x5B4D0C (empty)
char g_fe_to_prefix[4] = "";     // 0x5B4D10 (empty)

// orig 0x422C80
int Fe_GetMissionLength()
{
    return g_fe_mission_len;
}

// orig 0x422C90
int Fe_GetSectionCount()
{
    return g_fe_section_count;
}

// orig 0x422CA0
int Fe_GetWeather()
{
    return g_fe_weather;
}

// orig 0x422CB0
int Fe_GetTimeOfDay()
{
    return g_fe_time_of_day;
}

// orig 0x422CC0
int Fe_GetLevel()
{
    return g_fe_level;
}

// orig 0x422CD0
int Fe_GetTraffic()
{
    return g_fe_traffic;
}

// orig 0x422CE0
int Fe_GetDriver()
{
    return g_fe_driver;
}

// orig 0x422CF0
int Fe_GetInputDevice()
{
    return g_fe_input;
}

// orig 0x422D00
int Fe_GetDetail()
{
    return g_fe_detail;
}

// orig 0x422D10
float Fe_GetTrackSeed()
{
    return g_fe_track_seed;
}

// orig 0x422D20
const char *Fe_GetFromName()
{
    return g_fe_from_name;
}

// orig 0x422D30
const char *Fe_GetToName()
{
    return g_fe_to_name;
}

// orig 0x422D40
int Fe_GetCar()
{
    return g_fe_car;
}

// orig 0x422D50: always 0
int Fe_GetZero()
{
    return 0;
}

// orig 0x422D60
int Fe_GetCarVariant()
{
    return g_fe_car_variant;
}

// orig 0x422D70
int Fe_GetTrack()
{
    return g_fe_track;
}

// orig 0x422D80
int Fe_GetMusic()
{
    return g_fe_music;
}

// orig 0x422D90
int Fe_GetOption3()
{
    return g_fe_option3;
}

// orig 0x422DA0: the menu font's alpha: the 8-bit image into the 32-bit one's top bytes. Original bug kept: the size
// check compares rgb's height with alpha's width.
int Fe_MergeAlpha(Image *rgb, Image *alpha)
{
    if (!rgb || !alpha || !rgb->IsOk() || !alpha->IsOk()) return 0;
    if (rgb->width != alpha->width || rgb->height != alpha->width) {
        alpha->Resize(rgb->width, rgb->height);
        if (!rgb->IsOk() || !alpha->IsOk()) return 0;
    }
    if (alpha->format != 9) alpha->Convert(9);
    if (rgb->format != 0x20) rgb->Convert(0x20);
    if (!rgb->IsOk() || !alpha->IsOk()) return 0;
    unsigned char *d = rgb->pixels + 3;
    unsigned char *s = alpha->pixels;
    for (int n = rgb->pixel_count; n > 0; n--) {
        *d = *s;
        d += 4;
        s++;
    }
    return 1;
}
int Game_GetVoodooAvailable();      // orig 0x416720
int Game_GetD3DAvailable();         // orig 0x416730
float Game_GetBestTime(int track);  // orig 0x416740
int Race_Rand();                    // orig 0x40BB40
const char *Race_FormatTime(float t);   // orig 0x40C2C0

// The missions (0x20 bytes each)
struct Mission {
    int from, to;           // +0x00 town indices
    float track_seed;        // +0x08
    int level;              // +0x0C
    int length_km;          // +0x10
    int hour;               // +0x14 0..23
    int weather;            // +0x18
    int traffic;            // +0x1C
};
extern Mission g_missions[32];
extern TownName g_towns[67];
extern int g_driver_count; // 0x4806F0
extern char g_pointer_names[30][30];
extern Image *g_fe_pointer_frames[30];  // 0x5B4C38 the animated mouse pointer (fetimer.cpp's)

// "Continue" on a track page (and WM_QUIT): the mission's settings into the race globals
inline void Fe_SetMission(int track)
{
    g_fe_mission_len = g_missions[track].length_km * 1000;
    g_fe_section_count = g_fe_mission_len / 200 + 4;
    g_fe_weather = g_missions[track].weather;
    int d = 1;
    if (g_missions[track].hour >= 22 || g_missions[track].hour <= 5) d = 2;
    if (g_missions[track].hour > 7 && g_missions[track].hour < 20) d = 0;
    g_fe_time_of_day = d;
    g_fe_level = g_missions[track].level;
    g_fe_traffic = g_missions[track].traffic;
    g_fe_track_seed = g_missions[track].track_seed;
    g_fe_from_name = g_towns[g_missions[track].from].name;
    g_fe_to_name = g_towns[g_missions[track].to].name;
}

// orig 0x422E70: the front end. -1: quit (Exit, ESC on the main page, a missing pointer picture, no mouse object), 0:
// WM_QUIT or no font, 1: start a duel, 2: a time trial. Source shapes found while matching it: the loop is while
// (PumpMessages()) with the WM_QUIT settings after it (the return blocks are laid out in source order); the background
// tile's rectangle is a temporary (an EH state; RestoreRect's temporaries need none: VC6 knows it cannot throw);
// options & 3 is stored before the music bit; each input name has its own DrawText (only the call's tail is shared);
// the mission's traffic and weather are read from the table at each test (a local would let VC6 skip the later tests).
// Original bug, kept: only Exit frees the pointer's 30 pictures; they stay allocated when a race starts and on every
// other way out. The font's picture is never freed, not even by Exit
int MainMenu_Run(Display *display, Keyboard *keyboard, Mouse *mouse, Joystick *joystick, int driver, int track,
                 int car, int variant, int input, int options)
{
    if (!mouse) return -1;
    if (track >= 0) g_fe_track_sel = track;
    g_fe_glide_ok = Game_GetVoodooAvailable();
    Game_GetD3DAvailable();     // original bug, kept: the answer isn't used, Direct3D is always offered
    g_fe_d3d_ok = 1;
    g_fe_5B4CD0 = 1;
    g_fe_prev_lmb = 0;
    g_fe_5B4CC0 = 0;
    MainPage main_page;
    OptionsPage options_page;
    DuelPage duel_page;
    TrialPage trial_page;
    CarPage car_page;
    MenuPage *pages[5] = { &main_page, &options_page, &duel_page, &trial_page, &car_page };
    car_page.ShowCar(variant, car);
    if (driver >= 0) g_fe_driver = driver;      // original bug, kept: a saved Glide isn't tested; without its driver the race ends after loading
    Image work(640, 480, 0x10);
    if (g_fe_background) work.Tile(&Rect(0, 0, 640, 480), g_fe_background);
    for (int i = 0; i < 30; i++) {
        g_fe_pointer_frames[i] = new Image(g_pointer_names[i]);
        if (!g_fe_pointer_frames[i] || g_fe_pointer_frames[i]->IsError() || !g_fe_pointer_frames[i]->pixels) {
            cout << "Pointer " << i << " Bad" << endl;
            return -1;
        }
        g_fe_pointer_frames[i]->Convert(0x11);
    }
    mouse->Clip(0, 0, 0x24F, 0x1AF);
    mouse->SetPos(0x140, 0xF0);
    Image *font_rgb = new Image("ar.dat/menu/sfont1.jpg");
    Image *font_alpha = new Image("ar.dat/menu/sfont2.jpg");
    if (!font_rgb || font_rgb->IsError() || !font_alpha || font_alpha->IsError()) {
        cout << "No font." << endl;
        return 0;
    }
    Fe_MergeAlpha(font_rgb, font_alpha);
    Font font(font_rgb, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!'#@$\x9c%&/()=+'-\x8f\x8e\x99\x86\x84"
              "\x94^*,.;:<>|\xcf", 8, 0);
    delete font_alpha;
    int page = 0;
    int prev_page = 0x63;
    int model = car;
    int colour = variant;
    int model2 = car;
    int prev_esc = 0;
    float phase = 0.0f;
    int force = 0;
    int last_track_page = 0;
    g_fe_detail = options & 3;
    g_fe_music = (options >> 2) & 1;
    g_fe_car_variant = variant;
    g_fe_car = car;
    g_fe_input = input;
    int duel = 0;
    int joy_ok = 0;
    // original bug, kept: without a working joystick a saved choice of the mouse falls back to the keyboard too
    if (!joystick) g_fe_input = 0;
    else if (joystick->IsError()) g_fe_input = 0;
    else if (!joystick->IsAvailable()) g_fe_input = 0;
    else joy_ok = 1;
    int start = (int)g_fe_timer.ElapsedMs();
    char num[16];
    char line[0x80];
    char opt_line[0x80];
    MSG m;
    while (PumpMessages(&m)) {
        char esc = keyboard->keys[1];
        if (!esc && prev_esc) {
            if (page <= 0) return -1;
            page = 0;
        }
        prev_esc = esc;
        Image *copy;
        if (page != prev_page || force) {
            Rect full(0, 0, 640, 480);
            copy = work.SubImage(&full);
            pages[page]->RestoreBackground(&work);
            force = 0;
        } else
            copy = 0;
        prev_page = page;
        int lmb = mouse->GetButtons() & 1;
        mouse->GetButtons();
        int mx = mouse->GetX();
        int my = mouse->GetY();
        float pulse = (float)sin(phase) * 0.15f + 0.85f;
        int hovered = -1;
        MenuPage *pg = pages[page];
        for (int k = 0; k < pg->num_items; k++) {
            MenuItem &it = pg->items[k];
            if (mx > it.x && mx < it.x + it.w && my > it.y && my < it.y + it.h) {
                if (it.enabled) {
                    it.alpha += 0.05f;
                    if (it.alpha > pulse) it.alpha = pulse;
                    hovered = k;
                }
            } else {
                it.alpha -= 0.05f;
                if (it.alpha < 0.0f) it.alpha = 0.0f;
            }
        }
        pg->Draw(&work);
        if (copy) {
            Fe_Transition(display, copy, &work, 0.05f);
            delete copy;
        }
        if (page == 1) {
            if (g_fe_driver == 0) strcpy(opt_line, "Direct3D Accelerated");
            else if (g_fe_driver == 1) strcpy(opt_line, "Voodoo/Glide Accelerated");
            else if (g_fe_driver == 2) strcpy(opt_line, "Software 320x240");
            else if (g_fe_driver == 3) strcpy(opt_line, "Software 640x480");
            font.DrawText(&work, 0x254 - font.TextWidth(opt_line), 0xAB, opt_line);
            if (g_fe_detail == 0) strcpy(opt_line, "High");
            else if (g_fe_detail == 1) strcpy(opt_line, "Normal");
            else if (g_fe_detail == 2) strcpy(opt_line, "Low");
            if (g_fe_music) strcat(opt_line, ", With Music");
            else strcat(opt_line, ", Without Music");
            font.DrawText(&work, 0x254 - font.TextWidth(opt_line), 0xF7, opt_line);
            if (g_fe_input == 0) {
                strcpy(opt_line, "Keyboard");
                font.DrawText(&work, 0x254 - font.TextWidth(opt_line), 0x143, opt_line);
            } else if (g_fe_input == 1) {
                strcpy(opt_line, "Mouse");
                font.DrawText(&work, 0x254 - font.TextWidth(opt_line), 0x143, opt_line);
            } else if (g_fe_input == 2) {
                strcpy(opt_line, "Joystick");
                font.DrawText(&work, 0x254 - font.TextWidth(opt_line), 0x143, opt_line);
            } else if (g_fe_input == 3) {
                strcpy(opt_line, "Steering Wheel");
                font.DrawText(&work, 0x254 - font.TextWidth(opt_line), 0x143, opt_line);
            } else {
                strcpy(opt_line, "Gamepad");
                font.DrawText(&work, 0x254 - font.TextWidth(opt_line), 0x143, opt_line);
            }
        } else if (page == 2 || page == 3) {
            strcpy(line, "Autobahn ");
            itoa(g_fe_track_sel + 1, num, 10);
            strcat(line, num);
            float best = Game_GetBestTime(g_fe_track_sel);
            if (best != 0.0f) {
                strcat(line, " (Best time: ");
                strcat(line, Race_FormatTime(best));
                strcat(line, ")");
            }
            font.DrawText(&work, 0x86, 0x80, line);
            strcpy(line, g_fe_from_prefix);
            strcat(line, g_towns[g_missions[g_fe_track_sel].from].name);
            font.DrawText(&work, 0x86, 0xA4, line);
            strcpy(line, g_fe_to_prefix);
            strcat(line, g_towns[g_missions[g_fe_track_sel].to].name);
            font.DrawText(&work, 0x86, 0xC8, line);
            strcpy(line, "Level ");
            itoa(g_missions[g_fe_track_sel].level, num, 10);
            strcat(line, num);
            font.DrawText(&work, 0x86, 0xEC, line);
            itoa(g_missions[g_fe_track_sel].length_km, num, 10);
            strcpy(line, num);
            strcat(line, " km");
            font.DrawText(&work, 0x86, 0x110, line);
            int h = g_missions[g_fe_track_sel].hour % 12;
            if (h == 0) h = 12;
            itoa(h, num, 10);
            strcpy(line, num);
            if (g_missions[g_fe_track_sel].hour >= 12) strcat(line, " pm");
            else strcat(line, " am");
            font.DrawText(&work, 0x86, 0x134, line);
            if (g_missions[g_fe_track_sel].traffic == 0) strcpy(line, "Light");
            if (g_missions[g_fe_track_sel].traffic == 1) strcpy(line, "Normal");
            if (g_missions[g_fe_track_sel].traffic == 2) strcpy(line, "Heavy");
            font.DrawText(&work, 0x86, 0x158, line);
            if (g_missions[g_fe_track_sel].weather == 0) strcpy(line, "Clear");
            if (g_missions[g_fe_track_sel].weather == 1) strcpy(line, "Clouds");
            if (g_missions[g_fe_track_sel].weather == 2) strcpy(line, "Rain");
            font.DrawText(&work, 0x86, 0x17C, line);
        }
        int dt = (int)g_fe_timer.ElapsedMs() - start;
        g_fe_ptr_frame = (int)(dt * 0.014285714f) % 30;
        Rect pr(mx, my, mx + 0x30, my + 0x30);
        Image *under = work.SubImage(&pr);
        work.Tile(&pr, g_fe_pointer_frames[g_fe_ptr_frame]);
        display->Present(&work);
        work.Tile(&pr, under);
        if (under) delete under;
        if (!lmb && g_fe_prev_lmb && hovered >= 0 && pg->items[hovered].enabled) {
            int t = pg->items[hovered].target;
            if (t == -1) {
                for (int j = 0; j < 30; j++)
                    if (g_fe_pointer_frames[j]) delete g_fe_pointer_frames[j];
                return -1;
            }
            if (t == -2) page = 0;
            else if (t == -3) page = last_track_page;
            else {
                if (t < 5) {
                    page = t;
                    last_track_page = t;
                }
                if (t >= 0x28 && t <= 0x2C) {
                    int c = t - 0x28;
                    if (c != colour) {
                        car_page.ShowCar(c, model);
                        force = 1;
                    }
                    colour = c;
                    g_fe_car_variant = c;
                }
                if (t >= 0x2D && t <= 0x2E) {
                    int md = t - 0x2D;
                    if (md != model2) {
                        car_page.ShowCar(colour, md);
                        force = 1;
                    }
                    model = md;
                    model2 = md;
                    g_fe_car = md;
                }
                if (t == 0x30) {
                    if (duel) return 1;
                    return 2;
                }
                if (t == 10 || t == 20) {
                    g_fe_mission_len = (Race_Rand() % 10 + 10) * 1000;
                    g_fe_section_count = g_fe_mission_len / 200 + 4;
                    g_fe_weather = Race_Rand() % 4;    // an original bug: only 0 to 2 exist (see sky_dome_index in game.cpp)
                    int d = 1;      // original bug, kept: other limits than Fe_SetMission's (missions 4, 16, 19 and 24 get dawn or dusk, not day)
                    if (g_missions[g_fe_track_sel].hour >= 23 || g_missions[g_fe_track_sel].hour <= 5) d = 2;
                    if (g_missions[g_fe_track_sel].hour > 8 && g_missions[g_fe_track_sel].hour < 19) d = 0;
                    g_fe_time_of_day = d;
                    g_fe_level = g_missions[g_fe_track_sel].level;
                    g_fe_traffic = g_missions[g_fe_track_sel].traffic;
                    g_fe_track_seed = 317.0f;
                    g_fe_from_name = g_towns[48].name;
                    g_fe_to_name = g_towns[49].name;
                    g_fe_track = g_fe_track_sel;
                    page = 4;
                    if (t == 10) duel = 0;
                    else duel = 1;
                }
                if (t == 13 || t == 23) {
                    Fe_SetMission(g_fe_track_sel);
                    g_fe_track = g_fe_track_sel;
                    page = 4;
                    if (t == 13) duel = 0;
                    else duel = 1;
                }
                if (t == 11 || t == 21) {
                    if (--g_fe_track_sel < 0) g_fe_track_sel = 31;
                }
                if (t == 12 || t == 22) {
                    if (++g_fe_track_sel > 31) g_fe_track_sel = 0;
                }
                if (t == 30) {
                    g_fe_driver++;
                    if (g_fe_driver == 0 && !g_fe_d3d_ok) g_fe_driver = 1;
                    if (g_fe_driver == 1 && !g_fe_glide_ok) g_fe_driver = 2;
                    if (g_fe_driver >= g_driver_count) g_fe_driver = 0;
                } else if (t == 32) {
                    if (++g_fe_input > joy_ok * 4 && g_fe_input > 1) g_fe_input = 0;
                } else if (t == 31) {
                    if (++g_fe_detail > 2) {
                        g_fe_detail = 0;
                        if (++g_fe_music > 1) g_fe_music = 0;
                    }
                }
            }
        }
        g_fe_prev_lmb = lmb;
        if ((page == 2 || page == 3) && page == prev_page && !force) {
            // original bug, kept: 398 pixels wide, but with a best time the first line takes up to about 405 (from track 10
            // up about 418), so its end is not restored
            pages[page]->RestoreRect(&work, &Rect(0x86, 0x84, 0x214, 0xA0));
            pages[page]->RestoreRect(&work, &Rect(0x86, 0xA8, 0x1A0, 0xC4));
            pages[page]->RestoreRect(&work, &Rect(0x86, 0xCC, 0x1A0, 0xE8));
            pages[page]->RestoreRect(&work, &Rect(0x86, 0xF0, 0xF6, 0x10C));
            pages[page]->RestoreRect(&work, &Rect(0x86, 0x114, 0xEC, 0x130));
            pages[page]->RestoreRect(&work, &Rect(0x86, 0x138, 0xE2, 0x154));
            pages[page]->RestoreRect(&work, &Rect(0x86, 0x15C, 0xF6, 0x178));
            pages[page]->RestoreRect(&work, &Rect(0x86, 0x180, 0xF6, 0x19C));
        }
        if (page == 1 && prev_page == 1 && !force) {
            options_page.RestoreRect(&work, &Rect(0xF0, 0xAE, 0x254, 0xCE));
            options_page.RestoreRect(&work, &Rect(0xDC, 0xFA, 0x254, 0x11A));
            // original bug, kept: 156 pixels wide, but "Steering Wheel" takes 176, so its first 20 are not restored
            options_page.RestoreRect(&work, &Rect(0x1B8, 0x146, 0x254, 0x166));
        }
        phase += 0.05f;
    }
    Fe_SetMission(g_fe_track_sel);
    return 0;
}

// ---- The file-scope initialised data, in the original's order (orig 0x4806F0-0x481677): VC6 emits an object's
// file-scope initialised globals first, in definition order, then each function's literals; defined here, extern
// where each was.
int g_driver_count = 4;          // 0x4806F0
TownName g_towns[67] = {        // 0x4806F8 (0-31 the missions' starts, 32-63 their ends; 48 and 49 also the random race's; 64-66 unused)
    {"Ahlen"},
    {"Angermund"},
    {"Attendorn"},
    {"Arnsberg"},
    {"Bad Honnef"},
    {"Beckum"},
    {"Betzdorf"},
    {"Bottrop"},
    {"Bochum"},
    {"Bonn"},
    {"Borken"},
    {"Br#hl"},
    {"Dillenburg"},
    {"Dortmund"},
    {"D#sseldorf"},
    {"Duisburg"},
    {"D#ren"},
    {"Elspe"},
    {"Euskirchen"},
    {"Erkelenz"},
    {"Eschweiler"},
    {"Essen"},
    {"Eitorf"},
    {"Gladbach"},
    {"Gelsenkirchen"},
    {"Grevenbroich"},
    {"Hagen"},
    {"Haltern"},
    {"Hamm"},
    {"Hattingen"},
    {"Heiligenhaus"},
    {"Hennef"},
    {"Herborn"},
    {"Herten"},
    {"Hochdahl"},
    {"Iserlohn"},
    {"Krefeld"},
    {"Kerkrade"},
    {"Konigswinter"},
    {"Langenfeldt"},
    {"Leverkusen"},
    {"Lippstadt"},
    {"Mettmann"},
    {"Neuss"},
    {"Oberhausen "},
    {"Oelde"},
    {"Opladen"},
    {"Olpe"},
    {"Portz"},
    {"Remscheid"},
    {"Rheydt"},
    {"Recklinghausen"},
    {"Stolberg"},
    {"Solingen"},
    {"Summersbach"},
    {"Siegburg"},
    {"Siegen"},
    {"Trolsdorf"},
    {"Velbert"},
    {"Wittlaer"},
    {"Wuppertal"},
    {"Wipperfurth"},
    {"Wiehl"},
    {"Wetter"},
    {"Wesel"},
    {"Werne"},
    {""},
};
Mission g_missions[32] = {      // 0x480ED8
    {0, 32, 1.0f, 1, 3, 12},
    {1, 33, 2.0f, 1, 4, 21, 1},
    {2, 34, 3.0f, 1, 5, 16, 0, 1},
    {3, 35, 4.0f, 1, 6, 8, 1, 1},
    {4, 36, 5.0f, 2, 4, 12, 2},
    {5, 37, 6.0f, 2, 5, 20},
    {6, 38, 7.0f, 2, 6, 15, 1, 1},
    {7, 39, 8.0f, 2, 7, 23, 2, 1},
    {8, 40, 9.0f, 3, 4, 12},
    {9, 41, 10.0f, 3, 5, 6, 1},
    {10, 42, 11.0f, 3, 6, 16, 1, 1},
    {11, 43, 12.0f, 4, 6, 12, 2, 1},
    {12, 44, 13.0f, 4, 7, 11, 0, 2},
    {13, 45, 14.0f, 4, 8, 7, 1, 1},
    {14, 46, 15.0f, 5, 8, 10, 1, 1},
    {15, 47, 16.0f, 5, 9, 19},
    {16, 48, 17.0f, 5, 10, 23, 0, 2},
    {17, 49, 18.0f, 6, 12, 15, 1, 2},
    {18, 50, 19.0f, 6, 13, 8, 2, 1},
    {19, 51, 20.0f, 6, 14, 23},
    {20, 52, 21.0f, 7, 15, 14, 1, 1},
    {21, 53, 22.0f, 7, 15, 21, 1, 1},
    {22, 54, 23.0f, 7, 16, 7, 1, 1},
    {23, 55, 24.0f, 8, 18, 8, 0, 2},
    {24, 56, 25.0f, 8, 19, 14, 0, 2},
    {25, 57, 26.0f, 8, 20, 17, 2, 2},
    {26, 58, 27.0f, 9, 21, 5, 1, 1},
    {27, 59, 28.0f, 9, 22, 20, 1},
    {28, 60, 29.0f, 9, 23, 15, 2},
    {29, 61, 30.0f, 10, 20, 15, 1, 1},
    {30, 62, 31.0f, 10, 22, 17, 0, 2},
    {31, 63, 33.0f, 10, 25, 20, 2, 2},
};
char g_pointer_names[30][30] = {    // 0x4812D8 "ar.dat/pointer/point001.tga"...
    "ar.dat/pointer/point001.tga",
    "ar.dat/pointer/point002.tga",
    "ar.dat/pointer/point003.tga",
    "ar.dat/pointer/point004.tga",
    "ar.dat/pointer/point005.tga",
    "ar.dat/pointer/point006.tga",
    "ar.dat/pointer/point007.tga",
    "ar.dat/pointer/point008.tga",
    "ar.dat/pointer/point009.tga",
    "ar.dat/pointer/point010.tga",
    "ar.dat/pointer/point011.tga",
    "ar.dat/pointer/point012.tga",
    "ar.dat/pointer/point013.tga",
    "ar.dat/pointer/point014.tga",
    "ar.dat/pointer/point015.tga",
    "ar.dat/pointer/point016.tga",
    "ar.dat/pointer/point017.tga",
    "ar.dat/pointer/point018.tga",
    "ar.dat/pointer/point019.tga",
    "ar.dat/pointer/point020.tga",
    "ar.dat/pointer/point021.tga",
    "ar.dat/pointer/point022.tga",
    "ar.dat/pointer/point023.tga",
    "ar.dat/pointer/point024.tga",
    "ar.dat/pointer/point025.tga",
    "ar.dat/pointer/point026.tga",
    "ar.dat/pointer/point027.tga",
    "ar.dat/pointer/point028.tga",
    "ar.dat/pointer/point029.tga",
    "ar.dat/pointer/point030.tga",
};
// What the player chose (set by the menus, read through the getters above)
int g_fe_mission_len = 6000;        // 0x48165C the mission's length * 1000
int g_fe_section_count = 12;      // 0x481660 length / 200 + 4
const char *g_fe_from_name = g_towns[0].name;  // 0x481664 the start town
const char *g_fe_to_name = g_towns[1].name;    // 0x481668 the destination ("Angermund")
int g_fe_car = 1;                // 0x48166C
int g_fe_car_variant = 2;        // 0x481670 its colour (0..4)
int g_fe_music = 1;              // 0x481674 options bit 2
