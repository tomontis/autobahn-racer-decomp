// ALIBI's input devices. Needs Object (image.h) before it.
#ifndef INPUT_H
#define INPUT_H
struct Effect;
struct EffectParams;
// The keyboard (vtable 0x4768A4); the state is shared by every instance. Key() is GameMain's: with keys[1] read through it
// VC6 keeps the pointer in eax there, as the original
struct Keyboard : Object {
    char *keys;             // +0x08 the pressed flags by scan code & 0x7F, so the grey keys share the number pad's places
    char Key(int k) { return keys[k]; }
    Keyboard();                                             // orig 0x42F880
    ~Keyboard();
    const char *ErrorText();
    void SetCharCallback(void (*fn)(unsigned char key, unsigned long ch));
    void (*GetCharCallback())(unsigned char key, unsigned long ch);
};
// The mouse (vtable 0x47686C); the state is shared by every instance
struct Mouse : Object {
    Mouse();
    ~Mouse();
    const char *ErrorText();
    void Clip(int left, int top, int right, int bottom);
    unsigned GetButtons();
    void SetPos(int x, int y);
    int GetX();
    int GetY();
    void SetButtonCallback(void (*fn)(int button));
    void (*GetButtonCallback())(int button);
};
// A joystick handle (vtable 0x47689C)
struct Joystick : Object {
    int user;               // +0x08
    Joystick();
    Joystick(int user);
    ~Joystick();
    const char *ErrorText();
    int IsAvailable();
    float GetX();
    float GetY();
    float GetZ();
    float GetRX();
    float GetRY();
    float GetRZ();
    unsigned GetButtons();
    int ButtonDown(unsigned mask);
    int Stub1(int unused);
    int Stub2();
    Joystick *Stub3(int unused);
    Joystick *Stub4(int unused);
    int ButtonCount();
    int HasForceFeedback();
    Effect *NewEffect(EffectParams *p);
};
#endif
