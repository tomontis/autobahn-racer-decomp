// Matching decompilation: ALIBI's joystick (platform library, /Ox /Oa; orig 0x42ECF0-0x42F84D): the first DirectInput
// joystick, polled into a button mask and two axes, x and y (there is room for six), of which the game reads only the
// axes, and force-feedback effects, which it never makes. Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py.
#include <windows.h>
#include <dinput.h>
#include <string.h>
#include "image.h"
inline Object::Object() {}
inline Object::~Object() {}

#include "alibi.h"

// A force-feedback effect's interface (vtable 0x476888: the destructor and three pure virtuals; the game makes none)
struct Effect {
    int error;              // +0x04 0: usable
    virtual ~Effect() {}
    virtual void Start() = 0;
    virtual void Stop() = 0;
    virtual int IsPlaying() = 0;
};

// What an effect is made from
struct EffectParams {
    int type;               // +0x00 0 constant force, 1 periodic
    int wave;               // +0x04 periodic: 0 square, 1 sine, 2 triangle, 3 saw up, 4 saw down
    float direction;        // +0x08
    float magnitude;        // +0x0C 0..1
    float duration;         // +0x10
    float frequency;        // +0x14 periodic
};

// DIEFFECT as DirectX 6 has it (0x38 bytes: dwStartDelay at the end; VC6's dinput.h is DirectX 5's)
struct Effect6 {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwDuration;
    DWORD dwSamplePeriod;
    DWORD dwGain;
    DWORD dwTriggerButton;
    DWORD dwTriggerRepeatInterval;
    DWORD cAxes;
    LPDWORD rgdwAxes;
    LPLONG rglDirection;
    LPDIENVELOPE lpEnvelope;
    DWORD cbTypeSpecificParams;
    LPVOID lpvTypeSpecificParams;
    DWORD dwStartDelay;
};

// A DirectInput effect (0x0C bytes, vtable 0x476878)
struct JoyEffect : Effect {
    LPDIRECTINPUTEFFECT effect;  // +0x08
    JoyEffect();
    ~JoyEffect();
    void Start();
    void Stop();
    int IsPlaying();
};

// The DirectInput side (0xAC bytes), one for all
struct JoyState {
    LPDIRECTINPUT dinput;   // +0x00
    LPDIRECTINPUTDEVICE2 device; // +0x04
    int axis[6];            // +0x08
    int button[32];         // +0x20
    int not_ready;          // +0xA0
    int buttons;            // +0xA4 how many
    int force_feedback;     // +0xA8
    JoyState()
    {
        not_ready = 0;
        dinput = 0;
        device = 0;
        axis[0] = 0;
        axis[1] = 0;
        axis[2] = 0;
        axis[3] = 0;
        axis[4] = 0;
        axis[5] = 0;
        buttons = 0;
        force_feedback = 0;
        for (int i = 0; i < 32; i++) button[i] = 0;
    }
    int Init(HINSTANCE inst, HWND wnd);
    HRESULT Acquire();
    HRESULT Unacquire();
    void Poll();
    Effect *CreateEffect(EffectParams *p);
};

// The polled joystick (0x28 bytes), shared by every handle
struct JoyDevice {
    float axis[6];          // +0x00 x, y, z, rx, ry, rz, -1..1; only x and y are ever read from the joystick
    unsigned buttons;       // +0x18 a bit each
    int unavailable;        // +0x1C
    int buttons_count;      // +0x20
    int force_feedback;     // +0x24
    JoyDevice();
    ~JoyDevice();
    void Update();
    Effect *CreateEffect(EffectParams *p);
};

#include "input.h"

static const char *g_joystick_errors[2] = {     // 0x482178 by (error - 600) % 2
    "No errors have occured.", "Unable to initialize joystick object."
};

// The joystick as ALIBI reads it (its own data format: x, y and four buttons)
struct JoyInput {
    LONG x;                 // +0x00
    LONG y;                 // +0x04
    LONG unused[4];
    BYTE button[32];        // +0x18
};

static DIOBJECTDATAFORMAT g_joy_objects[6] = {     // 0x482180
    { &GUID_XAxis, 0x00, DIDFT_ABSAXIS | DIDFT_ANYINSTANCE, 0 },
    { &GUID_YAxis, 0x04, DIDFT_ABSAXIS | DIDFT_ANYINSTANCE, 0 },
    { &GUID_Button, 0x18, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0 },
    { &GUID_Button, 0x19, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0 },
    { &GUID_Button, 0x1A, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0 },
    { &GUID_Button, 0x1B, DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0 },
};
static DIDATAFORMAT g_joy_format = {                // 0x4821E0
    sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_ABSAXIS, sizeof(JoyInput), 6, g_joy_objects
};

LPDIRECTINPUTDEVICE g_joy_instance; // 0x5B4F88 the device EnumDevices found
JoyState *g_joy_state;      // 0x5B4F8C
JoyDevice *g_joy_device;    // 0x5B4F90

// orig 0x42ECF0. Original bug, kept: without a joystick error is 1, and (1 - 600) % 2 is -1: the word before the table
const char *Joystick::ErrorText()
{
    if (error) return g_joystick_errors[(error - 600) % 2];
    return g_joystick_errors[0];
}

// orig 0x42ED20: EnumDevices' callback: the device made, then no more
BOOL CALLBACK Joy_EnumDevice(LPCDIDEVICEINSTANCE inst, LPVOID di)
{
    return ((LPDIRECTINPUT)di)->CreateDevice(inst->guidInstance, &g_joy_instance, 0) != DI_OK;
}

// orig 0x42ED50: DirectInput, the first attached joystick (or any) as a Device2 with ALIBI's data format, the axes
// -8192..8192 with a 10% dead zone; acquired. The format has only x and y, so the calls for the other four axes do
// nothing. Its four buttons aren't marked optional, though the game reads none: DirectInput may refuse it for a
// joystick with fewer, which then can't be used at all (not tried). Every failure, the DirectInput one included, goes
// to one `return 0` (VC6 places it after the DirectInput failure, and merges separate ones the same way); the success
// return inside the last test keeps it shared (an `if (... != DI_OK) goto fail;` there gets its own copy of the exit)
int JoyState::Init(HINSTANCE inst, HWND wnd)
{
    HMODULE lib;
    DIDEVCAPS caps;
    DIPROPRANGE range;
    DIPROPDWORD zone;
    typedef HRESULT (WINAPI *CreateFn)(HINSTANCE, DWORD, LPDIRECTINPUT *, LPUNKNOWN);
    CreateFn create;
    not_ready = 1;
    lib = LoadLibraryA("DINPUT.DLL");
    if (!lib) goto fail;
    create = (CreateFn)GetProcAddress(lib, "DirectInputCreateA");
    if (!create) goto fail;
    if (!dinput && create(inst, 0x700, &dinput, 0) != DI_OK) {
        if (dinput) {
            dinput->Release();
            dinput = 0;
        }
        dinput = 0;
        goto fail;
    }
    dinput->EnumDevices(DIDEVTYPE_JOYSTICK, Joy_EnumDevice, dinput, DIEDFL_ATTACHEDONLY);
    if (!g_joy_instance) {
        dinput->EnumDevices(DIDEVTYPE_JOYSTICK, Joy_EnumDevice, dinput, DIEDFL_ALLDEVICES);
        if (!g_joy_instance) goto fail;
    }
    if (g_joy_instance->QueryInterface(IID_IDirectInputDevice2A, (LPVOID *)&device) != DI_OK) goto fail;
    if (g_joy_instance) {
        g_joy_instance->Release();
        g_joy_instance = 0;
    }
    caps.dwSize = sizeof caps;
    device->GetCapabilities(&caps);
    if (device->SetDataFormat(&g_joy_format) != DI_OK) goto fail;
    buttons = caps.dwButtons;
    if (caps.dwFlags & DIDC_FORCEFEEDBACK) {
        force_feedback = 1;
        device->SetCooperativeLevel(wnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND);
    } else {
        force_feedback = 0;
        device->SetCooperativeLevel(wnd, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
    }
    range.diph.dwSize = sizeof range;
    range.diph.dwHeaderSize = sizeof range.diph;
    range.diph.dwObj = DIJOFS_X;
    range.diph.dwHow = DIPH_BYOFFSET;
    range.lMin = -8192;
    range.lMax = 8192;
    device->SetProperty(DIPROP_RANGE, &range.diph);
    range.diph.dwObj = DIJOFS_Y;
    device->SetProperty(DIPROP_RANGE, &range.diph);
    range.diph.dwObj = DIJOFS_Z;
    device->SetProperty(DIPROP_RANGE, &range.diph);
    range.diph.dwObj = DIJOFS_RX;
    device->SetProperty(DIPROP_RANGE, &range.diph);
    range.diph.dwObj = DIJOFS_RY;
    device->SetProperty(DIPROP_RANGE, &range.diph);
    range.diph.dwObj = DIJOFS_RZ;
    device->SetProperty(DIPROP_RANGE, &range.diph);
    zone.diph.dwSize = sizeof zone;
    zone.diph.dwHeaderSize = sizeof zone.diph;
    zone.diph.dwObj = DIJOFS_X;
    zone.diph.dwHow = DIPH_BYOFFSET;
    zone.dwData = 1000;
    device->SetProperty(DIPROP_DEADZONE, &zone.diph);
    zone.diph.dwObj = DIJOFS_Y;
    device->SetProperty(DIPROP_DEADZONE, &zone.diph);
    zone.diph.dwObj = DIJOFS_Z;
    device->SetProperty(DIPROP_DEADZONE, &zone.diph);
    zone.diph.dwObj = DIJOFS_RX;
    device->SetProperty(DIPROP_DEADZONE, &zone.diph);
    zone.diph.dwObj = DIJOFS_RY;
    device->SetProperty(DIPROP_DEADZONE, &zone.diph);
    zone.diph.dwObj = DIJOFS_RZ;
    device->SetProperty(DIPROP_DEADZONE, &zone.diph);
    if (device->Acquire() == DI_OK) {
        not_ready = 0;
        return 1;
    }
fail:
    return 0;
}

// orig 0x42EFD0
HRESULT JoyState::Acquire()
{
    return device->Acquire();
}

// orig 0x42EFE0
HRESULT JoyState::Unacquire()
{
    return device->Unacquire();
}

// orig 0x42EFF0: the joystick read into axis[0..1] and button (reacquired when it was lost). Original bug, kept: after
// a failed read they get whatever the local held, and only DIERR_INPUTLOST is answered, once: if that Acquire fails,
// DIERR_NOTACQUIRED isn't handled later
void JoyState::Poll()
{
    if (device && !not_ready) {
        JoyInput in;
        device->Poll();
        if (device->GetDeviceState(sizeof in, &in) == DIERR_INPUTLOST) device->Acquire();
        axis[0] = in.x;
        axis[1] = in.y;
        for (int i = 0; i < 32; i++) button[i] = in.button[i];
    }
}

// orig 0x42F060: an effect on the x and y axes. Original bugs, kept: dwStartDelay is never set, and guid is left unset
// for an unknown type or wave;
// VC6 then reads it from its home, the dead parameter's slot (where the constant force also lives), so the
// parameters pointer stands in for the GUID
Effect *JoyState::CreateEffect(EffectParams *p)
{
    Effect6 eff;
    DWORD axes[2];
    LONG dir[2];
    DIPERIODIC periodic;
    DICONSTANTFORCE force;
    const GUID *guid;
    switch (p->type) {
    case 0:
        guid = &GUID_ConstantForce;
        force.lMagnitude = (LONG)(p->magnitude * 10000.0f);
        eff.cbTypeSpecificParams = sizeof force;
        eff.lpvTypeSpecificParams = &force;
        break;
    case 1:
        periodic.dwMagnitude = (DWORD)(p->magnitude * 10000.0f);
        periodic.lOffset = 0;
        periodic.dwPhase = 0;
        periodic.dwPeriod = (DWORD)(1.0f / p->frequency * 1000000.0f);
        eff.lpvTypeSpecificParams = &periodic;
        eff.cbTypeSpecificParams = sizeof periodic;
        switch (p->wave) {
        case 1: guid = &GUID_Sine; break;
        case 0: guid = &GUID_Square; break;
        case 2: guid = &GUID_Triangle; break;
        case 3: guid = &GUID_SawtoothUp; break;
        case 4: guid = &GUID_SawtoothDown; break;
        }
        break;
    }
    axes[0] = DIJOFS_X;
    axes[1] = DIJOFS_Y;
    dir[0] = (LONG)((p->direction + 180.0f) * 100.0f);
    dir[1] = 0;
    eff.dwSize = sizeof eff;
    eff.dwFlags = DIEFF_POLAR | DIEFF_OBJECTOFFSETS;
    eff.dwDuration = (DWORD)(p->duration * 1000000.0f);
    eff.dwSamplePeriod = 0;
    eff.dwGain = DI_FFNOMINALMAX;
    eff.dwTriggerButton = DIEB_NOTRIGGER;
    eff.dwTriggerRepeatInterval = 0;
    eff.cAxes = 2;
    eff.rgdwAxes = axes;
    eff.rglDirection = dir;
    eff.lpEnvelope = 0;
    JoyEffect *e = new JoyEffect;
    if (device->CreateEffect(*guid, (LPCDIEFFECT)&eff, &e->effect, 0) < 0) {
        delete e;
        return 0;
    }
    e->error = 0;
    return e;
}

// orig 0x42F210
JoyEffect::JoyEffect()
{
    effect = 0;
}

// orig 0x42F220
JoyEffect::~JoyEffect()
{
    if (effect) {
        effect->Release();
        effect = 0;
    }
}

// orig 0x42F250
void JoyEffect::Start()
{
    if (!error && effect) effect->Start(1, 0);
}

// orig 0x42F270
void JoyEffect::Stop()
{
    if (!error && effect) effect->Stop();
}

// orig 0x42F290
int JoyEffect::IsPlaying()
{
    DWORD status;
    if (!error && effect && effect->GetEffectStatus(&status) >= 0) return status & DIEGES_PLAYING;
    return 0;
}

// orig 0x42F2C0: the DirectInput side made on first use
JoyDevice::JoyDevice()
{
    unavailable = 1;
    if (!g_joy_state) {
        g_joy_state = new JoyState;
        if (!g_joy_state) return;
    }
    if (g_joy_state->Init(GetModuleHandleA(0), App_GetWindow())) {
        unavailable = 0;
        buttons_count = g_joy_state->buttons;
        force_feedback = g_joy_state->force_feedback;
    }
}

// orig 0x42F370
JoyDevice::~JoyDevice()
{
    if (g_joy_state && g_joy_state->device) {
        g_joy_state->device->Release();
        g_joy_state->device = 0;
    }
}

// orig 0x42F3A0: the axes as -1..1 and the buttons as bits (all 0 without a joystick)
void JoyDevice::Update()
{
    if (g_joy_state && g_joy_state->device && !unavailable) {
        g_joy_state->Poll();
        axis[0] = g_joy_state->axis[0] * (1.0f / 8192.0f);
        axis[1] = g_joy_state->axis[1] * (1.0f / 8192.0f);
        axis[2] = g_joy_state->axis[2] * (1.0f / 8192.0f);
        axis[3] = g_joy_state->axis[3] * (1.0f / 8192.0f);
        axis[4] = g_joy_state->axis[4] * (1.0f / 8192.0f);
        axis[5] = g_joy_state->axis[5] * (1.0f / 8192.0f);
        unsigned b = 0;
        for (int i = 0; i < 32; i++)
            if (g_joy_state->button[i]) b |= 1 << i;
        buttons = b;
    } else {
        axis[0] = 0;
        axis[1] = 0;
        axis[2] = 0;
        axis[3] = 0;
        axis[4] = 0;
        axis[5] = 0;
        buttons = 0;
    }
}

// orig 0x42F450
Effect *JoyDevice::CreateEffect(EffectParams *p)
{
    if (g_joy_state && g_joy_state->device) return g_joy_state->CreateEffect(p);
    return 0;
}

// orig 0x42F480: the device made on first use
Joystick::Joystick()
{
    error = 1;
    if (!g_joy_device) {
        g_joy_device = new JoyDevice;
        if (!g_joy_device) return;
    }
    if (!g_joy_device->unavailable) error = 0;
}

// orig 0x42F4E0
Joystick::Joystick(int u)
{
    error = 1;
    if (!g_joy_device) {
        g_joy_device = new JoyDevice;
        if (!g_joy_device) return;
    }
    if (!g_joy_device->unavailable) {
        error = 0;
        user = u;
    }
}

// orig 0x42F550: the device freed with the handle (all handles share it). The delete written out: the pointer copied
// first, then the global tested and destroyed (ecx) and the copy freed (edi), as in the original; a plain delete, a
// test of the copy or the copy taken inside the if give other registers
Joystick::~Joystick()
{
    JoyDevice *d = g_joy_device;
    if (g_joy_device) {
        g_joy_device->~JoyDevice();
        operator delete(d);
    }
    g_joy_device = 0;
}

// orig 0x42F590 (the game's joystick check)
int Joystick::IsAvailable()
{
    if (g_joy_device && !error) return 1;
    return 0;
}

// orig 0x42F5B0
float Joystick::GetX()
{
    if (g_joy_device && !error) {
        g_joy_device->Update();
        return g_joy_device->axis[0];
    }
    return 0;
}

// orig 0x42F5E0
float Joystick::GetY()
{
    if (g_joy_device && !error) {
        g_joy_device->Update();
        return g_joy_device->axis[1];
    }
    return 0;
}

// orig 0x42F610
float Joystick::GetZ()
{
    if (g_joy_device && !error) {
        g_joy_device->Update();
        return g_joy_device->axis[2];
    }
    return 0;
}

// orig 0x42F640
float Joystick::GetRX()
{
    if (g_joy_device && !error) {
        g_joy_device->Update();
        return g_joy_device->axis[3];
    }
    return 0;
}

// orig 0x42F670
float Joystick::GetRY()
{
    if (g_joy_device && !error) {
        g_joy_device->Update();
        return g_joy_device->axis[4];
    }
    return 0;
}

// orig 0x42F6A0
float Joystick::GetRZ()
{
    if (g_joy_device && !error) {
        g_joy_device->Update();
        return g_joy_device->axis[5];
    }
    return 0;
}

// orig 0x42F6D0
unsigned Joystick::GetButtons()
{
    if (g_joy_device && !error) {
        g_joy_device->Update();
        return g_joy_device->buttons;
    }
    return 0;
}

// orig 0x42F700: any of the buttons in mask held
int Joystick::ButtonDown(unsigned mask)
{
    if (g_joy_device && !error) {
        g_joy_device->Update();
        return (g_joy_device->buttons & mask) != 0;
    }
    return 0;
}

// orig 0x42F740-0x42F770: unreferenced stubs; what they were called isn't known
int Joystick::Stub1(int)
{
    return 0;
}

int Joystick::Stub2()
{
    return 0;
}

Joystick *Joystick::Stub3(int)
{
    return this;
}

Joystick *Joystick::Stub4(int)
{
    return this;
}

// orig 0x42F780
int Joystick::ButtonCount()
{
    if (g_joy_device && !error) return g_joy_device->buttons_count;
    return 0;
}

// orig 0x42F7A0
int Joystick::HasForceFeedback()
{
    if (g_joy_device && !error) return g_joy_device->force_feedback;
    return 0;
}

// orig 0x42F7C0
Effect *Joystick::NewEffect(EffectParams *p)
{
    if (g_joy_device && !error) return g_joy_device->CreateEffect(p);
    return 0;
}
