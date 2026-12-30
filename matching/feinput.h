// Input: an ALIBI input device as the menu's screen sees it: all three kinds (input.h) start with the error; keys is
// the keyboard's alone.
#ifndef FEINPUT_H
#define FEINPUT_H
struct Input {
    int error;              // +0x04
    char *keys;             // +0x08 the keyboard's pressed flags by scan code
    virtual ~Input();
};
#endif
