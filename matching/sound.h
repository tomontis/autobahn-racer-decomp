// Sound: ALIBI's DirectSound buffer.
#ifndef SOUND_H
#define SOUND_H
struct SoundRec;
struct Sound {
    SoundRec *rec;
    Sound();
    Sound(const char *name);
    ~Sound();
    int IsOk();
    int IsError();
    int Load(const char *name);
    int Play();
    int Pause();
    int Resume();
    int Stop();
    void SetVolume(float v);
    void SetLoop(int on);
    void SetPan(float p);
    void SetFrequency(int hz);
    int GetLoop();
    float GetVolume();
    float GetPan();
    int IsPlaying();
    int GetFrequency();
};
#endif
