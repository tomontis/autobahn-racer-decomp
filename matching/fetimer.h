// FeTimer: the menu's time-stamp counter timer.
#ifndef FETIMER_H
#define FETIMER_H
struct FeTimer {
    __int64 start;          // +0x00 time-stamp counter at the start
    __int64 rate;           // +0x08 meant as counter cycles per second; on NT it is the performance counter's rate, another clock's (bug)
    FeTimer();
    __int64 ElapsedMs();
    __int64 CyclesPerUs();
};
#endif
