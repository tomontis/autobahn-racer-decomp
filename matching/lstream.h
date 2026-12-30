// lstream: ALIBI's stream, a file or a member of an archive held in memory (0x68 bytes, vtable 0x476A48 at the ios
// base; an fstream, whose default constructor makes a filebuf that is never used: a plain file goes through a stream of
// its own, file). codecs.cpp has its own (IffCodec::Load's code changes with the declarations before it). Needs
// <fstream.h> before it.
#ifndef LSTREAM_H
#define LSTREAM_H
struct FileInfo;
class lstream : public fstream {
public:
    int in_archive;         // +0x14 the member is held in memory
    unsigned char *data;    // +0x18
    int data_aux;           // +0x1C
    unsigned int pos;       // +0x20
    unsigned int size;      // +0x24
    int keyed;              // +0x28 DeriveKey's
    int error;              // +0x2C set by an empty name, which opens nothing: Tell gives 0 (Seek, Read, IsOpen and Fail look at
                            // it only for an archive's member, where it is never set)
    fstream *file;          // +0x30 the file in plain-file mode
    lstream();
    lstream(const char *name, int mode, int prot);
    virtual ~lstream();
    void Open(const char *name, int mode, int prot);
    ostream &Seek(long off, int dir);
    istream &Read(char *buf, int n);
    istream &Read(unsigned char *buf, int n);
    istream &Read(signed char *buf, int n);
    long Tell();
    int IsOpen();
    char Fail();
    int OpenMember(const char *name);
    int Close();
    int CloseAll();
    int FindHeader(const char *path);
    void DeriveKey(const unsigned char *h, int len);
    FileInfo *ListFiles();
};
#endif
