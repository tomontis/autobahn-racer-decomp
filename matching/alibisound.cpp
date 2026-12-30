// Matching decompilation: ALIBI's sound (platform library, /Ox /Oa, no /GX: the local streams get no unwind data; orig
// 0x42D740-0x42E9E6): one static DirectSound buffer per wav, read through the archive stream. Visual C++ 6.0 SP4,
// compared with ar.bin by tools/matching/cmpfn.py.
//
// A Sound is a pointer to its record; most of its methods check the record and IsOk() and hand over to an inline method
// of the record (which keeps the record's own early returns apart from the wrapper's, as the original's register saves
// show). The file ends with the out-of-line copies VC6 made of inline functions it did not expand, in the order of
// their first unexpanded call: SoundRec::LoadWav 0x42E500 (Sound(name) calls it), CreateBuffer 0x42E790 and FillBuffer
// 0x42E840 (Load calls them), the stream's complete-object destructor 0x42E930 (Load) and SoundRec::SetVolume 0x42E950
// (Play). FillBuffer's statics (the Lock outputs) are commons, which the linker places after every object's .bss: the
// original's 0x5D4840.
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <string.h>
#include <iostream.h>
#include <fstream.h>
#include "lstream.h"
#include "sound.h"

#include "alibi.h"
HWND AppWin_Create();       // orig 0x42CD10

// The canonical 44-byte wav header
struct WavHeader {
    char riff[4];
    DWORD riff_size;
    char wave[4];
    char fmt[4];
    DWORD fmt_size;
    WORD tag;               // +0x14
    WORD channels;          // +0x16
    DWORD rate;             // +0x18
    DWORD avg;              // +0x1C
    WORD align;             // +0x20
    WORD bits;              // +0x22
    char data[4];           // +0x24 "data"
    DWORD size;             // +0x28
};

// DSBUFFERDESC as DirectX 7 has it (0x24 bytes; VC6's dsound.h is older)
struct BufferDesc {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwBufferBytes;
    DWORD dwReserved;
    LPWAVEFORMATEX lpwfxFormat;
    GUID guid3DAlgorithm;
};

// CTRLPAN | CTRLVOLUME | CTRLFREQUENCY | STATIC | GETCURRENTPOSITION2
#define SOUND_BUFFER_FLAGS 0x100E2

// The shared DirectSound device (0x68 bytes), made by the first sound
struct SoundDevice {
    int error;              // +0x00 1 until DirectSound is up
    LPDIRECTSOUND ds;       // +0x04
    DSCAPS caps;            // +0x08 not read. Original bug, kept: dwSize isn't set before GetCaps, which needs it
    SoundDevice(HWND w)
    {
        error = 1;
        HMODULE lib = LoadLibraryA("DSOUND.DLL");
        if (lib) {
            typedef HRESULT (WINAPI *Create)(LPGUID, LPDIRECTSOUND *, LPUNKNOWN);
            Create create = (Create)GetProcAddress(lib, "DirectSoundCreate");
            if (create) {
                ds = 0;
                // the result in a local: with the comparison written on the call, Sound(name)'s inline budget still
                // expands its first LoadWav (the original calls both)
                HRESULT r = create(0, &ds, 0);
                if (r == DS_OK) {
                    LPDIRECTSOUND d = ds;
                    if (d->SetCooperativeLevel(w, DSSCL_NORMAL) != DS_OK) {
                        if (d) {
                            d->Release();
                            ds = 0;
                        }
                    } else {
                        error = 0;
                        d->GetCaps(&caps);
                    }
                }
            }
        }
    }
};

SoundDevice *g_sound_device;    // 0x5B4F6C

struct Sound;

// A sound's record (0x38 bytes)
struct SoundRec {
    int error;              // +0x00 0 = ok
    int nbufs;              // +0x04 always 1
    int next_buf;           // +0x08 the buffer the next Play uses
    char *name;             // +0x0C the wav
    SoundDevice *device;    // +0x10
    LPDIRECTSOUNDBUFFER buf[1]; // +0x14 nbufs of them
    int playing;            // +0x18
    int loop;               // +0x1C
    float volume;           // +0x20 0..1
    float pan;              // +0x24 -1..1
    DWORD pos;              // +0x28 where a pause stopped
    int paused;             // +0x2C
    int freq;               // +0x30 Hz
    Sound *owner;           // +0x34
    SoundRec()
    {
        error = 1;
        loop = 0;
        volume = 1.0f;
        pan = 0;
        owner = 0;
        freq = 0;
        pos = 0;
        paused = 0;
        playing = 0;
        device = 0;
        buf[0] = 0;
        next_buf = 0;
        nbufs = 1;
        name = 0;
        if (!g_sound_device) {
            HWND w = App_GetWindow();
            if (!w) w = AppWin_Create();
            g_sound_device = new SoundDevice(w);
        }
    }
    // orig 0x42E500 (its out-of-line copy): the wav into one static buffer (only the "data" tag of the header is
    // checked). A missing file only sets the stream's failbit, which Fail() doesn't test (the original's)
    int LoadWav()
    {
        WavHeader h;
        lstream f(name, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
        if (f.Fail()) return 0;
        f.Read((char *)&h, sizeof h);
        if (f.Fail()) {
            f.Close();
            return 0;
        }
        int stereo = h.channels > 1;
        DWORD size = h.size;
        if ((h.data[0] | 0x20) != 'd' || (h.data[1] | 0x20) != 'a' || (h.data[2] | 0x20) != 't' ||
            (h.data[3] | 0x20) != 'a')
            return 0;
        if (!CreateBuffer(size, h.rate, h.bits, h.align, stereo)) {
            f.Close();
            return 0;
        }
        freq = h.rate;
        if (!FillBuffer(&f, size, sizeof h)) {
            f.Close();
            return 0;
        }
        f.Close();
        return 1;
    }
    // the wav named, into the record's buffers (error stays 1 on any failure)
    int Open(const char *wav)
    {
        error = 1;
        if (!wav || !g_sound_device || g_sound_device->error) return 0;
        if (name) {
            delete name;
            name = 0;
        }
        device = g_sound_device;
        nbufs = 1;
        name = new char[strlen(wav) + 1];
        if (!name) return 0;
        strcpy(name, wav);
        if (!LoadWav()) return 0;
        for (int i = 1; i < nbufs; i++)
            if (device->ds->DuplicateSoundBuffer(buf[0], &buf[i]) == DS_OK && !LoadWav()) return 0;
        loop = 0;
        volume = 1.0f;
        pan = 0;
        error = 0;
        return 1;
    }
    // orig 0x42E790 (its out-of-line copy): the static buffer from explicit parameters; 1 if there is one
    int CreateBuffer(DWORD bytes, DWORD rate, DWORD bits, DWORD align, int stereo)
    {
        PCMWAVEFORMAT fmt;
        memset(&fmt, 0, sizeof fmt);
        fmt.wf.wFormatTag = WAVE_FORMAT_PCM;
        fmt.wf.nChannels = stereo ? 2 : 1;
        fmt.wf.nBlockAlign = (WORD)align;
        fmt.wf.nSamplesPerSec = rate;
        fmt.wf.nAvgBytesPerSec = fmt.wf.nBlockAlign * rate;
        fmt.wBitsPerSample = (WORD)bits;
        BufferDesc d;
        memset(&d, 0, sizeof d);
        d.dwSize = sizeof d;
        d.dwFlags = SOUND_BUFFER_FLAGS;
        d.dwBufferBytes = bytes;
        d.lpwfxFormat = (LPWAVEFORMATEX)&fmt;
        device->ds->CreateSoundBuffer((LPDSBUFFERDESC)&d, &buf[0], 0);
        return buf[0] != 0;
    }
    // orig 0x42E840 (its out-of-line copy): buffer 0 filled with size bytes of the stream (from offset unless it is
    // -1). DirectSoundBuffer::Lock's outputs and the result are statics (commons: the original's 0x5D4840)
    int FillBuffer(lstream *f, DWORD size, long offset)
    {
        static HRESULT hr;
        static void *ptr1;
        static DWORD len1;
        static void *ptr2;
        static DWORD len2;
        if (offset != -1) {
            f->Seek(offset, ios::beg);
            if (f->Fail()) return 0;
        }
        LPDIRECTSOUNDBUFFER b = buf[0];
        hr = b->Lock(0, size, &ptr1, &len1, &ptr2, &len2, DSBLOCK_FROMWRITECURSOR);
        if (hr) return 0;
        if (len1 > 0) {
            f->Read((char *)ptr1, len1);
            if (f->Fail()) return 0;
        }
        if (len2 > 0) {
            f->Read((char *)ptr2, len2);
            if (f->Fail()) return 0;
        }
        hr = b->Unlock(ptr1, len1, ptr2, len2);
        if (hr) return 0;
        return 1;
    }
    // -1..1 (clamped), stopping at the first buffer that fails
    void SetPan(float p)
    {
        if (p > 1.0f) pan = 1.0f;
        else if (p < -1.0f) pan = -1.0f;
        else pan = p;
        long v = (long)(pan * 10000.0f);
        for (int i = 0; i < nbufs; i++)
            if (buf[i]->SetPan(v)) return;
    }
    // a playing buffer is played again with the new flag
    void SetLoop(int on)
    {
        loop = on;
        DWORD flags = 0;
        if (on) flags = DSBPLAY_LOOPING;
        if (playing) buf[0]->Play(0, 0, flags);
    }
    // from the start (a playing sound is stopped and rewound first); the volume rises in 11 steps, but without a wait
    // between them, so nobody hears a fade-in. Original bugs, kept: when the buffer can't be played, the volume stays 0
    // for good; and after a lost buffer is restored, it isn't played again though it counts as playing, nor are its
    // samples loaded again (Restore gives back only the memory), so later it plays whatever is there. The buffer
    // failures share the Restore failure's return (Sound::Play's epilogue copies)
    int Play()
    {
        if (!device) return 0;
        Stop();
        LPDIRECTSOUNDBUFFER b;
        DWORD status;
        if (!buf) goto fail;
        b = buf[next_buf];
        if (!b) goto fail;
        if (b->GetStatus(&status) < 0) status = 0;
        if ((status & DSBSTATUS_PLAYING) == 1) {
            if (nbufs <= 1) goto fail;
            next_buf++;
            if (next_buf >= nbufs) next_buf = 0;
            b = buf[next_buf];
            if (b->GetStatus(&status) >= 0 && (status & DSBSTATUS_PLAYING) == 1) {
                b->Stop();
                b->SetCurrentPosition(0);
            }
        }
        if (!b) goto fail;
        if ((status & DSBSTATUS_BUFFERLOST) && b->Restore() < 0) {
        fail:
            return 0;
        }
        SetPan(pan);
        SetLoop(loop);
        float target = volume;
        // never runs: an inline expansion VC6 still counts against Sound::Play's budget, so SetVolume(0) below is a
        // call to the out-of-line copy as in the original (the dead code leaves nothing)
        if (0) SetLoop(loop);
        SetVolume(0);
        DWORD flags = 0;
        if (loop) flags = DSBPLAY_LOOPING;
        HRESULT hr = b->Play(0, 0, flags);
        if (hr) {
            if (hr != DSERR_BUFFERLOST || b->Restore()) return 0;
        }
        for (int k = 0; k <= 10; k++) SetVolume(k * target * 0.1f);
        playing = 1;
        paused = 0;
        pos = 0;
        return 1;
    }
    // the buffers released and the name freed
    ~SoundRec()
    {
        for (int i = 0; i < nbufs; i++) {
            if (buf[i]) {
                buf[i]->Release();
                buf[i] = 0;
            }
        }
        device = 0;
        if (name) {
            delete name;
            name = 0;
        }
    }
    int Pause()
    {
        if (paused || !playing) return 1;
        int n = nbufs;
        int i;
        for (i = 0; i < n; i++) {
            DWORD status;
            if (buf[i]->GetStatus(&status)) return 0;
            if (!(status & DSBSTATUS_PLAYING)) return 1;
        }
        float vol = volume;
        SetVolumeIn(0);
        for (i = 0; i < nbufs; i++) {
            LPDIRECTSOUNDBUFFER b = buf[i];
            b->Stop();
            b->GetCurrentPosition(&pos, 0);
        }
        paused = 1;
        SetVolumeIn(vol);
        return 1;
    }
    int Resume()
    {
        if (!paused || !playing) return 1;
        LPDIRECTSOUNDBUFFER b = buf[0];
        b->SetCurrentPosition(pos);
        DWORD flags = 0;
        if (loop) flags = DSBPLAY_LOOPING;
        HRESULT hr = b->Play(0, 0, flags);
        if (hr) {
            if (hr != DSERR_BUFFERLOST || b->Restore()) return 0;
        }
        paused = 0;
        return 1;
    }
    int Stop()
    {
        if (playing) {
            playing = 0;
            paused = 0;
            pos = 0;
            if (!device) return 0;
            for (int i = 0; i < nbufs; i++) {
                LPDIRECTSOUNDBUFFER b = buf[i];
                if (b->Stop()) return 0;
                if (b->SetCurrentPosition(0)) return 0;
            }
        }
        return 1;
    }
    // The failed GetStatus clears the flag and returns in place (not `break`): VC6 merges that exit with the one after
    // the loop only after register allocation, so its store still counts for the record (the inlined this) in the
    // allocator's priorities (inside the loop, at twice the weight): record 26 above the stepped pointer 24 and the
    // count 22, the original's edi/ebp/ebx (with `break` the record ranks 20, below both). Sound::IsPlaying matches
    int IsPlaying()
    {
        if (!playing) return 0;
        for (int i = 0; i < nbufs; i++) {
            DWORD status;
            if (buf[i]->GetStatus(&status)) {
                playing = 0;
                return 0;
            }
            if (status & DSBSTATUS_PLAYING) {
                playing = 1;
                return 1;
            }
        }
        playing = 0;
        return 0;
    }
    // 0..1 (clamped) as DirectSound's attenuation, -10000..0. Its out-of-line copy 0x42E950 matches: the original keeps
    // the clamped value on the x87 stack (fld v; fcom 1.0; fstp st(0); fld 1.0; ...; fst v at the join) and squares one
    // 1 - v. Here a copy (v * 1.0f) is clamped and compared itself, the result times 1.0f, and both factors are spelled
    // (1.0f - (v * 1.0f)): the multiplies fold after VC6 has chosen the x87 forms (stand-ins). The two expansions
    // (Sound::SetVolume, Sound::Pause) compare fresh loads (fld v; fcomp): they use SetVolumeIn below
    void SetVolume(float v)
    {
        float x = (v * 1.0f);
        if (x > 1.0f) x = 1.0f; else if (x < 0.0f) x = 0.0f;
        v = (x * 1.0f);
        float a = (1.0f - (v * 1.0f)) * (1.0f - (v * 1.0f));
        long db = (long)((1.0f - a * a) * 10000.0f - 10000.0f);
        for (int i = 0; i < nbufs; i++) buf[i]->SetVolume(db);
        volume = v;
    }
    // The same setter for the inline copies (Sound::Pause's two, Sound::SetVolume's), but its compares read v itself,
    // not the copy: fresh loads (fld v; fld v; fcomp), as the original's expansions have. The out-of-line copy above
    // compares the kept value (fcom), so the two are spelled apart here (a stand-in: the original had one setter)
    void SetVolumeIn(float v)
    {
        float x = (v * 1.0f);
        if (v > 1.0f) x = 1.0f; else if (v < 0.0f) x = 0.0f;
        v = (x * 1.0f);
        float a = (1.0f - (v * 1.0f)) * (1.0f - (v * 1.0f));
        long db = (long)((1.0f - a * a) * 10000.0f - 10000.0f);
        for (int i = 0; i < nbufs; i++) buf[i]->SetVolume(db);
        volume = v;
    }
};

// orig 0x42D740: an empty record (unreferenced)
Sound::Sound()
{
    rec = 0;
    rec = new SoundRec;
    if (rec) rec->owner = this;
}

// orig 0x42D880: and the wav loaded (the record keeps error 1 on any failure)
Sound::Sound(const char *name)
{
    rec = 0;
    rec = new SoundRec;
    if (!rec) return;
    rec->owner = this;
    rec->Open(name);
}

// orig 0x42DAB0
Sound::~Sound()
{
    if (!rec) return;
    delete rec;
    rec = 0;
}

// orig 0x42DB20
int Sound::IsOk()
{
    if (rec) return rec->error == 0;
    return 0;
}

// orig 0x42DB40: 1 without a record
int Sound::IsError()
{
    if (rec) return rec->error;
    return 1;
}

// orig 0x42DB50: another wav into the record (its old buffer is not released; unreferenced): Open, expanding the first
// LoadWav, whose CreateBuffer and FillBuffer stay calls and whose last two exits call the stream's destructor (the
// inline budget)
int Sound::Load(const char *name)
{
    if (rec) return rec->Open(name);
    return 0;
}

// orig 0x42DDA0: from the start (a playing sound is stopped and rewound first); the volume rises in 11 steps, but
// without a wait between them, so nobody hears a fade-in. SetVolume(0) is a call through SoundRec::Play's dead
// expansion; the rec test as its own statement (VC6 then saves ebx and edi only for the inline body, as the original;
// written as ?: it saves them at the entry and every failure shares one epilogue); the buffer failures before the
// Restore test share its return (a goto there): the original copies the return-0 epilogue at the device test, that
// shared return, the Play failure and the end
int Sound::Play()
{
    if (!rec || !IsOk()) return 0;
    return rec->Play();
}

// orig 0x42DFC0: muted, stopped and its position kept (unreferenced: the game stops sounds). The original keeps the
// clamped volume on the FPU stack: the clamp through SoundRec::SetVolumeIn (whose compares read v itself, not the
// copy).
int Sound::Pause()
{
    if (!rec || !IsOk()) return 0;
    return rec->Pause();
}

// orig 0x42E130: a lost buffer is restored but not restarted
int Sound::Resume()
{
    if (!rec || !IsOk()) return 0;
    return rec->Resume();
}

// orig 0x42E1B0: stopped and rewound
int Sound::Stop()
{
    if (!rec || !IsOk()) return 0;
    return rec->Stop();
}

// orig 0x42E220. The clamp through SoundRec::SetVolumeIn, as in Pause
void Sound::SetVolume(float v)
{
    if (!rec || !IsOk()) return;
    rec->SetVolumeIn(v);
}

// orig 0x42E2D0: a playing buffer is played again with the new flag
void Sound::SetLoop(int on)
{
    if (!rec || !IsOk()) return;
    rec->SetLoop(on);
}

// orig 0x42E310: -1..1 (clamped), stopping at the first buffer that fails
void Sound::SetPan(float p)
{
    if (!rec || !IsOk()) return;
    rec->SetPan(p);
}

// orig 0x42E3A0: 100..100000 Hz
void Sound::SetFrequency(int hz)
{
    if (!rec || !IsOk()) return;
    SoundRec *r = rec;
    if (hz < 100) hz = 100;
    else if (hz > 100000) hz = 100000;
    r->freq = hz;
    for (int i = 0; i < r->nbufs; i++) r->buf[i]->SetFrequency(hz);
}

// orig 0x42E400
int Sound::GetLoop()
{
    if (!rec || !IsOk()) return 0;
    return rec->loop;
}

// orig 0x42E420
float Sound::GetVolume()
{
    if (!rec || !IsOk()) return 0;
    return rec->volume;
}

// orig 0x42E440
float Sound::GetPan()
{
    if (!rec || !IsOk()) return 0;
    return rec->pan;
}

// orig 0x42E460: the playing flag brought up to date from the buffers. Original bug, kept: it clears the flag of a
// paused sound too, and Resume then does nothing (the game uses neither Pause nor Resume). Matches with
// SoundRec::IsPlaying's in-place failure exit
int Sound::IsPlaying()
{
    if (!rec || !IsOk()) return 0;
    return rec->IsPlaying();
}

// orig 0x42E4E0
int Sound::GetFrequency()
{
    if (!rec || !IsOk()) return 0;
    return rec->freq;
}
