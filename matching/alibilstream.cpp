// Matching decompilation: ALIBI's archive streams (platform library, /Ox /Ow: aliasing assumed across calls, as the
// directory reader shows; orig 0x431E90-0x43393C): the 1 KB XOR key stream that ar.dat's directory and members are
// scrambled with, a block cipher for entries with flag 1, of which the game's ar.dat has none (a Feistel network on two
// 32-bit halves, its S-boxes built from GF(2^8) powers at first use: Matthew Kwan's ICE in its 8-round form, public
// domain) and its global key. The game's own asset format; no disc or serial check. Visual C++ 6.0 SP4, compared with
// ar.bin by tools/matching/cmpfn.py.
#include <windows.h>
#include <string.h>
#include <fstream.h>
#include "listnode.h"
#include "lstream.h"

// The XOR key stream (1 KB, from a password)
struct XorKey {
    unsigned char *key;
    XorKey();
    ~XorKey();
    int Generate(const char *str, int len);
    int Encrypt(const unsigned char *src, unsigned char *dst, int n);
    int Decrypt(const unsigned char *src, unsigned char *dst, int n);
};

// The built-in password: an initialised global, defined before the stream header (orig 0x484458, the first of this
// object's .data)
char g_ls_password[] = "98ru91nb98fH98ufkfQkRAnf09i09kmvVnSjzAc9iu28rir09akdnBCn289ua9f09aRFnf029ur09akQRtanmzlkAvjb983ur9jaopVAkfmlzrWknlRzxc90i3r09uqtARankfnQdf";

// orig 0x431E90: the key from the built-in password
XorKey::XorKey()
{
    key = new unsigned char[0x400];
    if (key) {
        const char *pw = g_ls_password;
        Generate(pw, strlen(pw));
    }
}

// orig 0x431ED0: wiped before it is freed
XorKey::~XorKey()
{
    unsigned char *k = key;
    if (k) {
        memset(k, 0, 0x400);
        delete k;
        key = 0;
    }
}

// orig 0x431F00: the identity table, then 7 rounds over it: each byte mixed with the round and a password character,
// and added into the byte 0x13D further on
int XorKey::Generate(const char *str, int len)
{
    int j = 0;
    if (!str || !len) return 0;
    int i;
    for (i = 0; i < 0x400; i++) key[i] = i;
    for (int r = 0; r < 7; r++)
        for (i = 0; i < 0x400; i++) {
            key[i] = (key[i] + r + 0x11) * str[j];
            key[(i + 0x13D) & 0x3FF] += str[len - 1 - j] + key[i];
            if (++j >= len) j = 0;
        }
    return 1;
}

// orig 0x431FC0
int XorKey::Encrypt(const unsigned char *src, unsigned char *dst, int n)
{
    if (!key || !src || !dst || !n) return 0;
    int k = 0;
    for (int i = 0; i < n; i++) {
        dst[i] = src[i] ^ key[k];
        if (++k >= 0x400) k = 0;
    }
    return 1;
}

// orig 0x432020: the same
int XorKey::Decrypt(const unsigned char *src, unsigned char *dst, int n)
{
    if (!key || !src || !dst || !n) return 0;
    int k = 0;
    for (int i = 0; i < n; i++) {
        dst[i] = src[i] ^ key[k];
        if (++k >= 0x400) k = 0;
    }
    return 1;
}

// The block cipher's key: its subkeys (three 20-bit words each)
struct CipherKey {
    int rounds;             // +0x00 the cipher's level: 16 rounds each
    int nsub;               // +0x04 the number of rounds, one subkey each: rounds * 16; 8 for the archive's (rounds < 1)
    unsigned (*sub)[3];     // +0x08
    CipherKey(int r);
    ~CipherKey();
    unsigned char *Encrypt(const unsigned char *in, unsigned char *out);
    unsigned char *Decrypt(const unsigned char *in, unsigned char *out);
    void Schedule(unsigned short *key, int first, const int *rot);
    void SetKey(const unsigned char *key);
};

// The S-box generator's constants: the polynomials and the added values for the four tables, by the entry's group
static const int g_cipher_poly[4][4] = {        // 0x476908
    { 0x14D, 0x139, 0x1F9, 0x171 }, { 0x17B, 0x177, 0x13F, 0x187 },
    { 0x169, 0x1BD, 0x1C3, 0x18D }, { 0x18D, 0x1A9, 0x18B, 0x1F9 },
};
static const int g_cipher_add[4][4] = {         // 0x476948
    { 0x83, 0x85, 0x9B, 0xCD }, { 0xCC, 0xA7, 0xAD, 0x41 },
    { 0x4B, 0x2E, 0xD4, 0x33 }, { 0xEA, 0xCB, 0x2E, 0x04 },
};
// where each bit of a table entry goes
static const unsigned g_cipher_perm[32] = {     // 0x476988
    0x1, 0x80, 0x400, 0x2000, 0x80000, 0x200000, 0x1000000, 0x40000000,
    0x8, 0x20, 0x100, 0x4000, 0x10000, 0x800000, 0x4000000, 0x20000000,
    0x4, 0x10, 0x200, 0x8000, 0x20000, 0x400000, 0x8000000, 0x10000000,
    0x2, 0x40, 0x800, 0x1000, 0x40000, 0x100000, 0x2000000, 0x80000000,
};
// the key words' rotations, for each of a schedule's 8 subkeys
static const int g_cipher_rot_a[8] = { 0, 1, 2, 3, 2, 1, 3, 0 };    // 0x476A08
static const int g_cipher_rot_b[8] = { 1, 3, 2, 0, 3, 1, 0, 2 };    // 0x476A28

unsigned g_cipher_sbox[4][0x400];   // 0x5B5634
int g_cipher_sbox_ready = 0;        // 0x5B9634 (zero-initialised: after the uninitialised in .bss)

void Cipher_InitSboxes();
int Cipher_Pow7(int a, int poly);
int Cipher_GfMul(int a, int b, int poly);
unsigned Cipher_PermuteBits(unsigned v);

// orig 0x432080: the S-boxes are built at the first key
CipherKey::CipherKey(int r)
{
    if (!g_cipher_sbox_ready) {
        Cipher_InitSboxes();
        g_cipher_sbox_ready = 1;
    }
    if (r < 1) {
        rounds = 1;
        nsub = 8;
    } else {
        rounds = r;
        nsub = r << 4;
    }
    sub = new unsigned[nsub][3];
}

// orig 0x4320E0: entry i of each table from the GF(2^8) seventh power of (its byte ^ the group's value), the group
// from bits 0 and 9
void Cipher_InitSboxes()
{
    for (int i = 0; i < 0x400; i++) {
        int g = ((i >> 8) & 2) | (i & 1);
        int x = (i >> 1) & 0xFF;
        g_cipher_sbox[0][i] = Cipher_PermuteBits(Cipher_Pow7(g_cipher_add[0][g] ^ x, g_cipher_poly[0][g]) << 24);
        g_cipher_sbox[1][i] = Cipher_PermuteBits(Cipher_Pow7(g_cipher_add[1][g] ^ x, g_cipher_poly[1][g]) << 16);
        g_cipher_sbox[2][i] = Cipher_PermuteBits(Cipher_Pow7(g_cipher_add[2][g] ^ x, g_cipher_poly[2][g]) << 8);
        g_cipher_sbox[3][i] = Cipher_PermuteBits(Cipher_Pow7(g_cipher_add[3][g] ^ x, g_cipher_poly[3][g]));
    }
}

// orig 0x4321B0: a^7 modulo poly, 0 for 0
int Cipher_Pow7(int a, int poly)
{
    if (!a) return 0;
    int t = Cipher_GfMul(a, a, poly);
    t = Cipher_GfMul(a, t, poly);
    t = Cipher_GfMul(t, t, poly);
    return Cipher_GfMul(a, t, poly);
}

// orig 0x4321F0: a * b in GF(2^8) modulo poly
int Cipher_GfMul(int a, int b, int poly)
{
    int r = 0;
    while (b) {
        if (b & 1) r ^= a;
        a <<= 1;
        b >>= 1;
        if (a >= 0x100) a ^= poly;
    }
    return r;
}

// orig 0x432220: the bits of v moved through the permutation
unsigned Cipher_PermuteBits(unsigned v)
{
    unsigned r = 0;
    const unsigned *p = g_cipher_perm;
    while (v) {
        if (v & 1) r |= *p;
        p++;
        v >>= 1;
    }
    return r;
}

// orig 0x432240: the subkeys are wiped before they are freed. A zeroing double loop: VC6 turns it into rep stosd of
// nsub * 3 words itself (no byte remainder; memset of nsub * 12 bytes keeps one)
CipherKey::~CipherKey()
{
    for (int i = 0; i < nsub; i++)
        for (int j = 0; j < 3; j++) sub[i][j] = 0;
    rounds = 0;
    nsub = 0;
    delete sub;
}

// One round: h spread into two 20-bit words, mixed with the subkey, looked up
inline unsigned Cipher_F(unsigned h, const unsigned *k)
{
    unsigned a = (((h >> 2) & 0xFFC000) | (h & 0xFF003FFF)) >> 14 | (h & 3) << 18;
    unsigned b = (h & 0x3FF00) << 2 | (h & 0x3FF);
    unsigned a2 = k[2] & (a ^ b);
    unsigned b2 = a2 ^ b;
    a2 ^= a;
    a2 ^= k[0];
    b2 ^= k[1];
    return g_cipher_sbox[2][b2 >> 10] | g_cipher_sbox[0][a2 >> 10] | g_cipher_sbox[3][b2 & 0x3FF] |
           g_cipher_sbox[1][a2 & 0x3FF];
}

// orig 0x432280: one 8-byte block (big-endian halves), the subkeys from the first, two rounds a pass. Returns out. L's
// line before r's, and `return out;` (the original leaves out in eax at the end): out is then a live range held in eax
// across the output loop, so the loop's pointer takes ecx, l's start piece edx and the counter esi, the original's
// chain
unsigned char *CipherKey::Encrypt(const unsigned char *in, unsigned char *out)
{
    unsigned l = ((in[0] << 8 | in[1]) << 8 | in[2]) << 8 | in[3];
    unsigned r = ((in[4] << 8 | in[5]) << 8 | in[6]) << 8 | in[7];
    int i;
    for (i = 0; i < nsub; i += 2) {
        l ^= Cipher_F(r, sub[i]);
        r ^= Cipher_F(l, sub[i + 1]);
    }
    for (i = 0; i < 4; i++) {
        out[3 - i] = r;
        out[7 - i] = l;
        r >>= 8;
        l >>= 8;
    }
    return out;
}

// orig 0x432430: the subkeys from the last. One index i for both loops (as in Encrypt): with a separate j the frame
// gets an unused slot and the pointer registers swap. Returns out. With Encrypt's two changes (l first, return out)
unsigned char *CipherKey::Decrypt(const unsigned char *in, unsigned char *out)
{
    unsigned l = ((in[0] << 8 | in[1]) << 8 | in[2]) << 8 | in[3];
    unsigned r = ((in[4] << 8 | in[5]) << 8 | in[6]) << 8 | in[7];
    int i;
    for (i = nsub - 1; i > 0; i -= 2) {
        l ^= Cipher_F(r, sub[i]);
        r ^= Cipher_F(l, sub[i - 1]);
    }
    for (i = 0; i < 4; i++) {
        out[3 - i] = r;
        out[7 - i] = l;
        r >>= 8;
        l >>= 8;
    }
    return out;
}

// orig 0x4325F0: 8 subkeys from the four key words (changed in place): 60 bits each, a word's low bit at a time (it
// comes back inverted at the top), the words in the rotation's order. The output word's address once per bit position j
// (gives i and the key word pointer the original's registers). The subkey cleared with memset (VC6 expands it into the
// same three stores, but then keeps out in its stack slot as the original).
void CipherKey::Schedule(unsigned short *key, int first, const int *rot)
{
    for (int k = 0; k < 8; k++) {
        unsigned *out = sub[first + k];
        int r = rot[k];
        memset(out, 0, 12);
        for (int j = 0; j < 15; j++) {
            unsigned *o = &out[j % 3];
            for (int i = 0; i < 4; i++) {
                unsigned short *w = &key[(i + r) & 3];
                unsigned bit = *w & 1;
                *o = *o << 1 | bit;
                *w = ~bit << 15 | *w >> 1;
            }
        }
    }

}

// orig 0x4326B0: the 8-byte key as four big-endian words, the last pair first. A longer cipher (16 subkeys a level)
// reads 8 bytes a level (the game only makes the one with 8 subkeys)
void CipherKey::SetKey(const unsigned char *key)
{
    unsigned short w[4];
    int i;
    if (nsub == 8) {
        for (i = 3; i >= 0; i--) {
            w[i] = key[0] << 8 | key[1];
            key += 2;
        }
        Schedule(w, 0, g_cipher_rot_a);
        return;
    }
    for (int r = 0; r < rounds; r++) {
        for (i = 3; i >= 0; i--) {
            w[i] = key[0] << 8 | key[1];
            key += 2;
        }
        Schedule(w, r << 3, g_cipher_rot_a);
        Schedule(w, nsub - (r << 3) - 8, g_cipher_rot_b);
    }
}

// orig 0x432770-0x4327AA: its start-up stubs
CipherKey g_lstream_cipher(0);      // 0x5B5608 the archive's (set up, but no member of the game's ar.dat needs it)

// A directory node (no vtable)
struct DirNode {
    DirNode *next;
    DirNode *prev;
    void *data;             // the entry
    DirNode() { next = prev = 0; }
};

// The archive's directory, the last read first
struct DirList {
    DirNode *head;
    DirNode *tail;
    int count;
    DirList() { head = tail = 0; count = 0; }
    ~DirList() { while (head) Remove(head->data); }
    // the node holding data, unlinked and freed. n is taken from head before the test (after it, the destructor's loop
    // comes out differently)
    void Remove(void *data)
    {
        DirNode *n = head;
        if (!head) return;
        for (; n; n = n->next)
            if (n->data == data) break;
        if (!n) return;
        count--;
        // The two clears in every branch: VC6 merges them into one tail, but they count as uses of 0 (its zero
        // register) and keep the links from being reused across the branches; written once after them, VC6 uses
        // immediates and hoists n->prev
        if (n == head) {
            head = n->next;
            n->next = 0;
            n->prev = 0;
        } else if (!n->next) {
            tail = n->prev;
            n->prev->next = 0;
            n->next = 0;
            n->prev = 0;
        } else {
            n->prev->next = n->next;
            n->next->prev = n->prev;
            n->next = 0;
            n->prev = 0;
        }
        delete n;
    }
};

// A listed member (0x24 bytes, vtable 0x476A5C): ListFiles' result
struct FileInfo : ListNode {
    char *name;             // +0x0C
    unsigned stored;        // +0x10 its packed size
    unsigned size;          // +0x14
    unsigned attr;          // +0x18 2 block cipher, 1 deflated
    unsigned char second, minute, hour, day, month;  // +0x1C the entry's local time
    unsigned short year;    // +0x22
    FileInfo()
    {
        name = 0;
        size = 0;
        stored = 0;
        attr = 0;
        year = 0;
        month = 0;
        day = 0;
        hour = 0;
        minute = 0;
        second = 0;
    }
};

// The listing, the last added first
struct FileList {
    ListNode *head;
    ListNode *tail;
    int count;
    FileList() { head = tail = 0; count = 0; }
    ~FileList() { while (head) Remove(head); }
    void Remove(ListNode *n)
    {
        count--;
        // The two clears in every branch: VC6 merges them into one tail, but they count as uses of 0 (its zero
        // register) and keep the links from being reused across the branches; written once after them, VC6 uses
        // immediates and hoists n->prev
        if (n == head) {
            head = n->next;
            n->next = 0;
            n->prev = 0;
        } else if (!n->next) {
            tail = n->prev;
            n->prev->next = 0;
            n->next = 0;
            n->prev = 0;
        } else {
            n->prev->next = n->next;
            n->next->prev = n->prev;
            n->next = 0;
            n->prev = 0;
        }
    }
};

// A directory entry (0x13C bytes; as read, after the key stream and the first 7 words XORed with words 0x48-0x4E)
struct Entry {
    unsigned flags;         // +0x00 1 block cipher, 2 deflated
    unsigned offset;        // +0x04
    unsigned stored;        // +0x08
    unsigned size;          // +0x0C
    unsigned next;          // +0x10 the next entry's offset
    FILETIME time;          // +0x14
    char name[0x104];       // +0x1C
    unsigned key[7];        // +0x120 what the first 7 words are XORed with
};

// orig 0x4327B0-0x432867: its start-up stubs. File-static: VC6 keeps a static global the file never takes the address
// of like a local memory variable (its value in a register of its own, copied to a callee-saved one across a call that
// could change it); an extern one's value is propagated. lstream::ListFiles matched with this one static.
static DirList g_ls_dir;    // 0x5B5628
// orig 0x432870-0x432908: its start-up stubs
FileList g_lstream_files;        // 0x5B5618

fstream *g_ls_archive = 0;  // 0x5B9638 the open archive
char *g_ls_archname = 0;    // 0x5B963C its name
unsigned g_ls_archsize = 0; // 0x5B9640
Entry *g_ls_entry = 0;      // 0x5B9644 the member last opened
XorKey *g_ls_xorkey = 0;    // 0x5B9648
int g_unused_5B964C = 0;    // 0x5B964C nothing refers to it

extern "C" unsigned Zip_Uncompress(const unsigned char *src, unsigned char *dst, unsigned srclen, unsigned dstlen); // orig 0x43951C

// orig 0x432910: the directory chain from start into the list. Original bug, kept: only the archive's end stops it, so an
// entry of a damaged archive that points back makes it run until the memory is used up
int Lstream_ReadDirectory(unsigned start)
{
    if (!g_ls_archive || !g_ls_archname || !g_ls_xorkey) return 0;
    g_ls_archive->seekp(0, ios::end);
    g_ls_archsize = g_ls_archive->tellp();
    unsigned pos = start;
    while (pos < g_ls_archsize) {
        g_ls_archive->seekp(pos, ios::beg);
        unsigned *e = (unsigned *)new unsigned char[0x13C];
        if (!e) return 0;
        g_ls_archive->read((char *)e, 0x13C);
        g_ls_xorkey->Decrypt((unsigned char *)e, (unsigned char *)e, 0x13C);
        e[0] ^= e[0x48];
        e[1] ^= e[0x49];
        e[2] ^= e[0x4A];
        e[3] ^= e[0x4B];
        e[4] ^= e[0x4C];
        e[5] ^= e[0x4D];
        e[6] ^= e[0x4E];
        DirNode *n = new DirNode;
        n->data = e;
        n->prev = 0;
        n->next = g_ls_dir.head;
        if (g_ls_dir.head) g_ls_dir.head->prev = n;
        else g_ls_dir.tail = n;
        pos = ((Entry *)e)->next;
        g_ls_dir.head = n;
        g_ls_dir.count++;
    }
    return 1;
}

// orig 0x432A70: the entry with this name (any case)
Entry *Lstream_FindEntry(const char *name)
{
    if (!name || !strlen(name) || strlen(name) >= 0x104) return 0;
    for (DirNode *n = g_ls_dir.head; n; n = n->next)
        if (!strcmpi(((Entry *)n->data)->name, name)) return (Entry *)n->data;
    return 0;
}

// orig 0x432AD0 (not called). Original bug, kept: in_archive and pos are left unset, though Read and Seek look at them
lstream::lstream()
{
    error = 0;
    keyed = 0;
    data = 0;
    file = 0;
    size = 0;
    data_aux = 0;
}

// orig 0x432B30: the archive member, else the plain file
lstream::lstream(const char *name, int mode, int prot)
{
    error = 0;
    keyed = 0;
    data = 0;
    file = 0;
    size = 0;
    data_aux = 0;
    if (OpenMember(name)) {
        pos = 0;
        in_archive = 1;
    } else {
        in_archive = 0;
        Close();
        file = new fstream(name, mode, prot);
    }
}

// orig 0x432BF0
lstream::~lstream()
{
    Close();
}

// orig 0x432C20: as the constructor (Close clears keyed)
void lstream::Open(const char *name, int mode, int prot)
{
    Close();
    error = 0;
    data = 0;
    file = 0;
    size = 0;
    data_aux = 0;
    if (OpenMember(name)) {
        pos = 0;
        in_archive = 1;
    } else {
        in_archive = 0;
        Close();
        file = new fstream(name, mode, prot);
    }
}

// orig 0x432CA0: from the end it subtracts (the original's)
ostream &lstream::Seek(long off, int dir)
{
    if (in_archive) {
        if (error) return *this;
        if (dir == ios::cur) pos += off;
        else if (dir == ios::end) pos = size - off;
        else pos = off;
        if (pos > size) pos = size;
        return *this;
    }
    if (file) return file->seekp(off, (ios::seek_dir)dir);
    return *this;
}

// orig 0x432D30: istream's three overloads, each written out
istream &lstream::Read(char *buf, int n)
{
    if (in_archive) {
        if (error) return *this;
        if (pos + n > size) n = size - pos;
        memcpy(buf, data + pos, n);
        pos += n;
        return *this;
    }
    if (file) return file->read(buf, n);
    return *this;
}

// orig 0x432DA0: the same
istream &lstream::Read(unsigned char *buf, int n)
{
    if (in_archive) {
        if (error) return *this;
        if (pos + n > size) n = size - pos;
        memcpy(buf, data + pos, n);
        pos += n;
        return *this;
    }
    if (file) return file->read((char *)buf, n);
    return *this;
}

// orig 0x432E10: the same
istream &lstream::Read(signed char *buf, int n)
{
    if (in_archive) {
        if (error) return *this;
        if (pos + n > size) n = size - pos;
        memcpy(buf, data + pos, n);
        pos += n;
        return *this;
    }
    if (file) return file->read((char *)buf, n);
    return *this;
}

// orig 0x432E80
long lstream::Tell()
{
    if (error) return 0;
    if (in_archive) return pos;
    if (file) return file->tellp();
    return 0;
}

// orig 0x432EB0: in the archive the data pointer itself (1 with the error flag; the original's)
int lstream::IsOpen()
{
    if (in_archive) {
        if (error) return 1;
        return (int)data;
    }
    if (file) return file->good();
    return 0;
}

// orig 0x432EF0
char lstream::Fail()
{
    if (in_archive) {
        if (error) return 0;
        return data ? false : true;
    }
    if (file) return file->bad();
    return 1;
}

// 0x28 bytes built into the program, folded into the archive's key (DeriveKey); where they come from isn't known
unsigned char g_ls_header[0x28] = {     // 0x4844E4
    0x98, 0x7C, 0xC7, 0x4A, 0x17, 0x1D, 0x31, 0x3B, 0xC3, 0x3F, 0x1F, 0xF3, 0xDD, 0xD1, 0xC9, 0x34, 0x24, 0x81, 0xB9, 0x7D, 0x59, 0xED, 0x0E, 0x37, 0xB1, 0x1F, 0x07, 0x50, 0x90, 0xDC, 0x81, 0x89, 0x5B, 0x39, 0xC2, 0x7E, 0xAC, 0xF4, 0xC9, 0xD9
};

// orig 0x432F30: "<archive>/<member>" (or '\\'): the archive opened (and its directory read) unless it is the one already
// open, the member read, unscrambled and inflated into memory. 0 when name is no archive path or anything fails. An empty
// name sets the error flag and compares an unset counter (the original's).
// The two "new XorKey failed" tests share the second one's return (a goto: the original lays out one epilogue copy
// there); the inflate buffer is a local d. The steps:
// - one size = e->size; return 1; after the compressed/stored if (a shared tail VC6 copies into both paths: the
//   original's else path copies this into a second register for the size store), and sz read inside the compressed
//   branch;
// - the key-stream Decrypt written in both arms of the flags & 1 test (VC6 merges the two calls back into one; the
//   extra block lowers e's register priority 39 -> 31, below sz's 36, so sz takes ebx and e is spilled, as in the
//   original).
int lstream::OpenMember(const char *name)
{
    char path[0x104];
    int i;
    g_ls_entry = 0;
    if (!name || strlen(name) >= 0x104) return 0;
    if (strlen(name)) {
        for (i = 0; i < strlen(name); i++) {
            if (name[i] == '/' || name[i] == '\\') break;
            path[i] = name[i];
        }
        path[i] = 0;
        i++;
    } else {
        strcpy(path, "the lstream header\08\08");
        error = 1;
    }
    if (i >= strlen(name)) return 0;
    int dir = FindHeader(path);
    if (!dir) return 0;
    if (!g_ls_xorkey) {
        g_ls_xorkey = new XorKey;
        if (!g_ls_xorkey) goto nokey;
    }
    if (g_ls_archname && !strcmpi(g_ls_archname, path)) data = 0;
    else {
        if (g_ls_archive) CloseAll();
        if (!g_ls_xorkey) {
            g_ls_xorkey = new XorKey;
            if (!g_ls_xorkey) {
            nokey:
                return 0;
            }
        }
        g_ls_archive = new fstream(path, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
        if (!g_ls_archive || !g_ls_archive->good()) return 0;
        g_ls_archname = new char[0x104];
        if (!g_ls_archname) return 0;
        strcpy(g_ls_archname, path);
        if (!keyed) {
            DeriveKey(g_ls_header, 0x28);
            keyed = 0;
        }
        if (!Lstream_ReadDirectory(dir)) return 0;
    }
    if (strlen(name)) strcpy(path, name + i);
    for (unsigned j = 0; j < strlen(path); j++)
        if (path[j] == '\\') path[j] = '/';
    Entry *e = Lstream_FindEntry(path);
    if (!e) return 0;
    g_ls_entry = e;
    data = 0;
    unsigned stored = e->stored;
    unsigned char *raw = new unsigned char[stored];
    if (!raw) return 0;
    g_ls_archive->seekp(e->offset, ios::beg);
    g_ls_archive->read((char *)raw, stored);
    if (g_ls_archive->good()) {
        if (e->flags & 1) {
            unsigned char *p = raw;
            for (unsigned n = stored >> 3; n; n--) {
                g_lstream_cipher.Decrypt(p, p);
                p += 8;
            }
            g_ls_xorkey->Decrypt(raw, raw, stored);
        } else {
            g_ls_xorkey->Decrypt(raw, raw, stored);
        }
        if (e->flags & 2) {
            unsigned sz = e->size;
            unsigned char *d = new unsigned char[sz];
            data = d;
            if (!d) goto out;
            unsigned r = Zip_Uncompress(raw, d, stored, sz);
            if (!r || r != sz) {
                delete raw;
                delete d;
                data = 0;
                return 0;
            }
            delete raw;
        } else
            data = raw;
        size = e->size;
        return 1;
    }
out:
    delete raw;
    return 0;
}

// orig 0x433370: the file or the member, the key stream and the listing. The key's delete written out (destroyed
// through the global, freed through a copy: the original's ecx and esi; `delete g_ls_xorkey` swaps them; as ~Joystick)
int lstream::Close()
{
    if (!in_archive && file) {
        fstream *f = file;
        f->close();
        delete f;
        file = 0;
    }
    if (data) {
        delete data;
        data = 0;
        data_aux = 0;
    }
    if (g_ls_xorkey) {
        XorKey *k = g_ls_xorkey;
        g_ls_xorkey->~XorKey();
        operator delete(k);
        g_ls_xorkey = 0;
    }
    FileInfo *n = (FileInfo *)g_lstream_files.head;
    in_archive = 0;
    g_ls_entry = 0;
    while (n) {
        FileInfo *next = (FileInfo *)n->next;
        g_lstream_files.Remove(n);
        delete n->name;
        delete n;
        n = next;
    }
    keyed = 0;
    return 1;
}

// orig 0x433460: and the archive. Original bug, kept: g_ls_dir keeps its entries, so the next archive also finds this
// one's
int lstream::CloseAll()
{
    Close();
    if (g_ls_archive) {
        delete g_ls_archive;
        g_ls_archive = 0;
    }
    if (g_ls_archname) {
        delete g_ls_archname;
        g_ls_archname = 0;
    }
    return 1;
}

// orig 0x4334B0: the offset right after the archive's signature (a text preamble up to the first 0 byte, then 8 key
// bytes XOR 8 bytes = "cLib!317"), 0 when it isn't one. Original bug, kept: every pass reads from 0 again, so a file of
// 0x400 bytes or more without a 0 in the first 0x400 loops for ever; and an archive below 0x400 bytes is refused, as
// the short first read's fail state is never cleared
int lstream::FindHeader(const char *path)
{
    fstream f(path, ios::in | ios::nocreate | ios::binary, filebuf::openprot);
    if (!f.good()) return 0;
    unsigned char buf[0x400];
    memset(buf, 1, 0x400);
    int bad = 0, base = 0, i;
    do {
        f.seekp(0, ios::beg);
        f.read((char *)buf, 0x400);
        for (i = 0; i < 0x400; i++)
            if (!buf[i]) {
                base += i + 1;
                goto found;
            }
        if (!f.good()) bad = 1;
        if (f.eof()) bad = 1;
        if (f.tellp() < 0x3FF) bad = 1;
        base += 0x400;
    } while (!bad);
found:
    if (bad) return 0;
    f.seekp(base, ios::beg);
    f.read((char *)buf, 0x10);
    if (!f.good()) return 0;
    for (i = 0; i < 8; i++) buf[i] ^= buf[i + 8];
    buf[8] = 0;
    if (strcmp("cLib!317", (char *)buf)) return 0;
    return f.tellp();
}

// orig 0x433650: the archive key from the 0x28 bytes given (g_ls_header) and the built-in seed
void lstream::DeriveKey(const unsigned char *h, int len)
{
    if (len != 0x28 || !h) return;
    unsigned char k[8] = { 0x7F, 0x2D, 0x1D, 0x3B, 0x44, 0xC7, 0xFE, 0x86 };
    for (int i = 0; i < 0x28; i++) k[i & 7] ^= h[i];
    g_lstream_cipher.SetKey(k);
    keyed = 1;
}

// orig 0x4336D0: the listing of the members (the header entry left out), 0 when nothing is open. The directory walk as
// a while loop that advances d in both paths (before the add, and at the skip with its own end test): the original
// tests each path's d
FileInfo *lstream::ListFiles()
{
    if (!IsOpen()) return 0;
    FileInfo *n = (FileInfo *)g_lstream_files.head;
    while (n) {
        FileInfo *next = (FileInfo *)n->next;
        g_lstream_files.Remove(n);
        delete n->name;
        delete n;
        n = next;
    }
    DirNode *d = g_ls_dir.head;
    while (d) {
        Entry *e = (Entry *)d->data;
        if (!e->name || !strcmpi(e->name, "the lstream header\08\08")) {
            d = d->next;
            if (!d) break;
            continue;
        }
        FileInfo *f = new FileInfo;
        if (!f) return 0;
        f->name = new char[strlen(e->name) + 1];
        if (!f->name) return 0;
        strcpy(f->name, e->name);
        f->stored = e->stored;
        f->size = e->size;
        unsigned a = 0;
        if (e->flags & 1) a = 2;
        if (e->flags & 2) a |= 1;
        f->attr = a;
        FILETIME ft = e->time, lt;
        SYSTEMTIME st;
        FileTimeToLocalFileTime(&ft, &lt);
        FileTimeToSystemTime(&lt, &st);
        f->year = st.wYear;
        f->month = (unsigned char)st.wMonth;
        f->day = (unsigned char)st.wDay;
        f->hour = (unsigned char)st.wHour;
        f->minute = (unsigned char)st.wMinute;
        f->second = (unsigned char)st.wSecond;
        d = d->next;
        if (!f->prev && !f->next) {
            f->prev = 0;
            f->next = g_lstream_files.head;
            if (g_lstream_files.head) g_lstream_files.head->prev = f;
            else g_lstream_files.tail = f;
            g_lstream_files.head = f;
            g_lstream_files.count++;
        }
    }
    return (FileInfo *)g_lstream_files.head;
}
