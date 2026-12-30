// The learning part is from NeuQuant Neural-Net Quantization Algorithm, Copyright (c) 1994 Anthony Dekker. Altered: a reconstruction.
// Terms: NOTICES.md.
// Matching decompilation: ALIBI's neural-network colour quantiser (platform library, /O2 /Oa like the image file;
// orig 0x438800-0x4394DF: 256 neurons, the state in globals; then the remap onto a fixed palette). The image converter
// uses it to turn 24-bit images into paletted ones. Visual C++ 6.0 SP4, compared with ar.bin by
// tools/matching/cmpfn.py. The algorithm is Anthony Dekker's NeuQuant (1994); its notice: NOTICES.md.

#include <string.h>
#include "image.h"


int g_nq_seed = 1;               // 0x4846E0
int g_nq_freqs[256];                 // 0x5B97A0
int g_nq_net[256][4];           // 0x5B9BA0 three components (with 4 fraction bits while learning) and the index
unsigned char *g_nq_pixels;        // 0x5BABA0
int g_nq_samplefac;                 // 0x5BABA4
int g_nq_size;                    // 0x5BABA8
int g_nq_alpha_decrement;                  // 0x5BABAC
int g_nq_biases[256];                 // 0x5BB3B0
int g_nq_netidx[256];             // 0x5BB7B0 where the search starts for each component-1 value: the middle one of its neurons
int g_nq_radpowers[32];              // 0x5BBFB0

void NeuQuant_Init(unsigned char *, int, int);
void NeuQuant_Learn();                                      // orig 0x438BD0
void NeuQuant_Unbias();
void NeuQuant_WritePalette(unsigned char *);
void NeuQuant_BuildIndex();                                 // orig 0x4389C0
int NeuQuant_Search(int c0, int c1, int c2);                // orig 0x438AD0

// orig 0x438800
void NeuQuant_SRand(int seed)
{
    g_nq_seed = seed;
}

// orig 0x438810: the C library's generator, with its own seed
int NeuQuant_Rand()
{
    g_nq_seed = g_nq_seed * 214013 + 2531011;
    return (g_nq_seed >> 16) & 0x7FFF;
}

// orig 0x438840: the image to 24 bits, then to 8 bits through a palette learnt from its pixels.
// sample isn't read (NeuQuant's sampling factor by its place; the caller passes 6)
void NeuQuant_Quantize(Image *img, int sample)
{
    img->Convert(0x18);
    if (!img->palette) img->palette = new unsigned char[0x300];
    int n = img->pixel_count;
    unsigned char *out = new unsigned char[n];
    unsigned char *p = img->pixels;
    NeuQuant_Init(p, n * 3, 10);
    NeuQuant_Learn();
    NeuQuant_Unbias();
    NeuQuant_WritePalette(img->palette);
    NeuQuant_BuildIndex();
    unsigned char *q = out;
    for (int i = 0; i < n; i++) {
        *q++ = NeuQuant_Search(p[0], p[1], p[2]);
        p += 3;
    }
    delete img->pixels;
    img->pixels = out;
    img->bytes_pp = 1;
    img->format = 8;
}

// orig 0x4388F0: one loop over the neurons (the row, its frequency, its bias). VC6 takes the two fills out of the loop
// as rep stos ahead of it, which is why the original sets the row loop's counter (ebx) and pointer (esi) before the
// fills; separate fill loops put them after. /Oa is needed by Quantize, BuildIndex, Learn and the two Remap functions.
void NeuQuant_Init(unsigned char *picture, int length, int samplefac)
{
    g_nq_pixels = picture;
    g_nq_size = length;
    int i;
    int *p;
    g_nq_samplefac = samplefac;
    for (i = 0; i < 256; i++) {
        p = g_nq_net[i];
        p[0] = p[1] = p[2] = (i << 12) / 256;
        g_nq_freqs[i] = 256;
        g_nq_biases[i] = 0;
    }
}

// orig 0x438960: drops the fraction bits and records each neuron's index
void NeuQuant_Unbias()
{
    for (int i = 0; i < 256; i++) {
        for (int j = 0; j < 3; j++)
            g_nq_net[i][j] >>= 4;
        g_nq_net[i][3] = i;
    }
}

// orig 0x438990: the palette, components in the order 2, 1, 0 (indexed by i * 3: a pointer stepped by 3 gets
// another bias)
void NeuQuant_WritePalette(unsigned char *map)
{
    for (int i = 0; i < 256; i++) {
        map[i * 3] = g_nq_net[i][2];
        map[i * 3 + 1] = g_nq_net[i][1];
        map[i * 3 + 2] = g_nq_net[i][0];
    }
}

// orig 0x4389C0: sorts the network by component 1 (selection sort) and indexes it by that component
void NeuQuant_BuildIndex()
{
    int previous = 0;
    int start = 0;
    for (int i = 0; i < 256; i++) {
        int *p = g_nq_net[i];
        int smallpos = i;
        int smallval = p[1];
        for (int j = i + 1; j < 256; j++) {
            int *q = g_nq_net[j];
            if (q[1] < smallval) {
                smallpos = j;
                smallval = q[1];
            }
        }
        int *q = g_nq_net[smallpos];
        if (i != smallpos) {
            int t;
            t = q[0]; q[0] = p[0]; p[0] = t;
            t = q[1]; q[1] = p[1]; p[1] = t;
            t = q[2]; q[2] = p[2]; p[2] = t;
            t = q[3]; q[3] = p[3]; p[3] = t;
        }
        if (smallval != previous) {
            g_nq_netidx[previous] = (start + i) >> 1;
            for (int k = previous + 1; k < smallval; k++)
                g_nq_netidx[k] = i;
            previous = smallval;
            start = i;
        }
    }
    g_nq_netidx[previous] = (start + 255) >> 1;
    for (int k = previous + 1; k < 256; k++)
        g_nq_netidx[k] = 255;
}

// orig 0x438AD0: the index of the nearest colour (L1 distance), searching out from the indexed position in both
// directions
int NeuQuant_Search(int c0, int c1, int c2)
{
    int bestd = 1000;
    int best = -1;
    int i = g_nq_netidx[c1];
    int j = i - 1;
    while (i < 256 || j >= 0) {
        if (i < 256) {
            int *p = g_nq_net[i];
            int dist = p[1] - c1;
            if (dist >= bestd) {
                i = 256;
            } else {
                i++;
                if (dist < 0) dist = -dist;
                int a = p[0] - c0;
                if (a < 0) a = -a;
                dist += a;
                if (dist < bestd) {
                    a = p[2] - c2;
                    if (a < 0) a = -a;
                    dist += a;
                    if (dist < bestd) {
                        bestd = dist;
                        best = p[3];
                    }
                }
            }
        }
        if (j >= 0) {
            int *p = g_nq_net[j];
            int dist = c1 - p[1];
            if (dist >= bestd) {
                j = -1;
            } else {
                j--;
                if (dist < 0) dist = -dist;
                int a = p[0] - c0;
                if (a < 0) a = -a;
                dist += a;
                if (dist < bestd) {
                    a = p[2] - c2;
                    if (a < 0) a = -a;
                    dist += a;
                    if (dist < bestd) {
                        bestd = dist;
                        best = p[3];
                    }
                }
            }
        }
    }
    return best;
}

// The learning loop's steps (inline: VC6 expands them into it)
// The nearest neuron's frequency rises and its bias falls; returns the nearest one counting the bias (frequent winners
// lose)
inline int NeuQuant_Contest(int c0, int c1, int c2)
{
    int bestd = 0x7FFFFFFF;
    int bestbiasd = 0x7FFFFFFF;
    int bestpos = -1;
    int bestbiaspos = -1;
    int *b = g_nq_biases;
    int *f = g_nq_freqs;
    int (*n)[4] = g_nq_net;
    for (int i = 0; i < 256; i++) {
        int *m = *n++;
        int dist = m[0] - c0;
        if (dist < 0) dist = -dist;
        int a = m[1] - c1;
        if (a < 0) dist -= a;
        else dist += a;
        a = m[2] - c2;
        if (a < 0) dist -= a;
        else dist += a;
        if (dist < bestd) {
            bestd = dist;
            bestpos = i;
        }
        int biasdist = dist - (*b >> 12);
        if (biasdist < bestbiasd) {
            bestbiasd = biasdist;
            bestbiaspos = i;
        }
        int betafreq = *f >> 10;
        *f++ -= betafreq;
        *b++ += betafreq << 10;
    }
    g_nq_freqs[bestpos] += 64;
    g_nq_biases[bestpos] -= 0x10000;
    return bestbiaspos;
}

// Neuron j towards the colour by alpha / 1024
inline void NeuQuant_AlterSingle(int alpha, int j, int c0, int c1, int c2)
{
    int *m = g_nq_net[j];
    m[0] -= (m[0] - c0) * alpha >> 10;
    m[1] -= (m[1] - c1) * alpha >> 10;
    m[2] -= (m[2] - c2) * alpha >> 10;
}

// The neighbours of neuron j within rad towards the colour, by the radius table
inline void NeuQuant_AlterNeigh(int rad, int j, int c0, int c1, int c2)
{
    int lo = j - rad;
    if (lo < -1) lo = -1;
    int hi = j + rad;
    if (hi > 256) hi = 256;
    int up = j + 1;
    int dn = j - 1;
    int *q = g_nq_radpowers;
    while (up < hi || dn > lo) {
        int a = *++q;
        if (up < hi) {
            int *m = g_nq_net[up++];
            m[0] -= (m[0] - c0) * a >> 18;
            m[1] -= (m[1] - c1) * a >> 18;
            m[2] -= (m[2] - c2) * a >> 18;
        }
        if (dn > lo) {
            int *m = g_nq_net[dn--];
            m[0] -= (m[0] - c0) * a >> 18;
            m[1] -= (m[1] - c1) * a >> 18;
            m[2] -= (m[2] - c2) * a >> 18;
        }
    }
}

// orig 0x438BD0: the learning loop. A sample every step bytes (a prime that doesn't divide the length, times 3); the
// best biased neuron and its neighbours within rad move towards the sample's colour, alpha and the radius shrink every
// delta samples. Original bug, kept: with fewer than 100 samples delta is 0 and they never shrink, so the last samples
// decide the palette. The radius table is built with rr -= d, d += 2 (VC6 doesn't reduce i * i); the network pointer is
// stepped (m = *n++) and the bias and frequency tables walked with pointers; the helpers inline or written out compile
// the same. The second table loop's d = 1 is set before the division (f), not in the for: d is then live across the
// idiv, can't take eax/edx and ranks above rr, which decided the contest's registers (i in edi, the bias value in ebp)
// and the frame.
void NeuQuant_Learn()
{
    int radius = 32 << 6;
    int rad = 32;
    g_nq_alpha_decrement = (g_nq_samplefac - 1) / 3 + 30;
    unsigned char *p = g_nq_pixels;
    unsigned char *lim = g_nq_pixels + g_nq_size;
    int samples = g_nq_size / (3 * g_nq_samplefac);
    int delta = samples / 100;
    int i, d, rr;
    int alpha = 1024;
    for (i = 0, d = 1, rr = rad * rad; i < rad; i++) {
        g_nq_radpowers[i] = (alpha << 8) / (rad * rad) * rr;
        rr -= d;
        d += 2;
    }
    int step;
    if (g_nq_size % 499) step = 3 * 499;
    else if (g_nq_size % 491) step = 3 * 491;
    else if (g_nq_size % 487) step = 3 * 487;
    else step = 3 * 503;
    int counter = 0;
    for (int n = samples; n > 0; n--) {
        int c0 = p[0] << 4;
        int c1 = p[1] << 4;
        int c2 = p[2] << 4;
        int j = NeuQuant_Contest(c0, c1, c2);
        NeuQuant_AlterSingle(alpha, j, c0, c1, c2);
        if (rad) NeuQuant_AlterNeigh(rad, j, c0, c1, c2);
        p += step;
        while (p >= lim)
            p -= g_nq_size;
        if (++counter == delta) {
            counter = 0;
            alpha -= alpha / g_nq_alpha_decrement;
            radius -= radius / 30;
            rad = radius >> 6;
            if (rad > 1) {
                rr = rad * rad;
                d = 1;
                int f = (alpha << 8) / rr;
                for (i = 0; i < rad; i++) {
                    g_nq_radpowers[i] = f * rr;
                    rr -= d;
                    d += 2;
                }
            } else {
                rad = 0;
            }
        }
    }
}

unsigned g_remap_spread_table[256];       // 0x5BABB0 v with bit k moved to bit 3k
unsigned g_remap_perm[256];        // 0x5BAFB0 the palette's indices, sorted by key
unsigned g_remap_codes[256];          // 0x5BBBB0 the palette's keys (its components' bits interleaved), sorted

// orig 0x439020: remaps w x h 32-bit pixels to pal's nearest colours: the palette sorted along its interleaved-bit
// keys, each pixel's key found by binary search, the best match among range neighbours below, itself and range - 1
// above (original bugs, kept: on an exact hit the window lies about the search's lower bound, not the hit, so even a
// colour of the palette can get another one; the last sorted entry is never tried); with dither the error carried along
// the row. A pixel whose alpha loses against a random byte becomes 0xFF. The pixel loop guarded and entered as a
// do-while (VC6 gives the dead parameters' slots to the error terms: dst's to the first declared); the row loop a plain
// for (no guard: its set-up stores in the original's order). The rows reached from the loop's values (d = dst + off
// first, then s = src + row * w * 4, off stepped after row): VC6 makes the row pointers its own induction variables,
// with w * 4 computed apart as the original (stepped pointers fold it into one lea, 6 bytes short). D's copy before s's
// (d's temporary and s share eax, as the original) with s's pointer still first in the frame and the row step: its own
// variable (row) puts its increment first, where one running offset for both orders them as their set-up
void Remap_ToPalette(int w, int h, const unsigned char *src, unsigned char *dst, const unsigned char *pal, int range,
                     int dither)
{
    if (!src || !dst || !pal) return;
    for (unsigned v = 0; v < 256; v++) {
        unsigned s = 0;
        for (unsigned k = 0; k < 8; k++)
            s |= ((1 << k) & v) << (k * 2);
        g_remap_spread_table[v] = s;
    }
    for (unsigned i = 0; i < 256; i++) {
        g_remap_perm[i] = i;
        g_remap_codes[i] = (((g_remap_spread_table[pal[i * 3 + 1]] << 1) | g_remap_spread_table[pal[i * 3]]) << 1) |
                         g_remap_spread_table[pal[i * 3 + 2]];
    }
    for (int pass = 256; pass; pass--)
        for (int i = 0; i < 255; i++)
            if (g_remap_codes[i + 1] <= g_remap_codes[i]) {
                unsigned t = g_remap_codes[i];
                g_remap_codes[i] = g_remap_codes[i + 1];
                g_remap_codes[i + 1] = t;
                t = g_remap_perm[i];
                g_remap_perm[i] = g_remap_perm[i + 1];
                g_remap_perm[i + 1] = t;
            }
    {
        int off = 0;
        for (int row = 0; row < h; row++, off += w) {
            int e2 = 0, e1 = 0, e0 = 0;
            if (w > 0) {
                unsigned char *d = dst + off;
                const unsigned char *s = src + row * w * 4;
                int x = w;
                do {
                    int c0 = *s++ - e0;
                    int c1 = *s++ - e1;
                    int c2 = *s++ - e2;
                    int d0 = c0, d1 = c1, d2 = c2;
                    int alpha = *s++;
                    if ((NeuQuant_Rand() & 0xFF) > alpha) {
                        *d++ = 0xFF;
                        continue;
                    }
                    if (c0 < 0) c0 = 0;
                    if (c1 < 0) c1 = 0;
                    if (c2 < 0) c2 = 0;
                    if (c0 > 0xFF) c0 = 0xFF;
                    if (c1 > 0xFF) c1 = 0xFF;
                    if (c2 > 0xFF) c2 = 0xFF;
                    unsigned key = (((g_remap_spread_table[c1] << 1) | g_remap_spread_table[c2]) << 1) | g_remap_spread_table[c0];
                    unsigned lo = 0, hi = 0xFF;
                    while (lo <= hi) {
                        unsigned mid = (hi + lo) >> 1;
                        if (g_remap_codes[mid] == key || mid == lo || mid == hi) break;
                        if (g_remap_codes[mid] > key) hi = mid - 1;
                        else lo = mid + 1;
                    }
                    int start = lo - range;
                    int end = lo + range;
                    unsigned bestd = 0x7FFFFFFF;
                    int best = -1;
                    if (start < 0) start = 0;
                    if (end > 0xFF) end = 0xFF;
                    if (range > 0) {
                        for (unsigned i = start; i < (unsigned)end; i++) {
                            unsigned o = g_remap_perm[i];
                            int k = o * 3;
                            int a = pal[k++] - d2;
                            if (a < 0) a = -a;
                            a <<= 1;
                            if ((unsigned)a >= bestd) continue;
                            int b = pal[k++] - d1;
                            if (b < 0) b = -b;
                            b = a + b * 2;
                            if ((unsigned)b >= bestd) continue;
                            int c = pal[k] - d0;
                            if (c < 0) c = -c;
                            unsigned dist = c + b;
                            if (dist < bestd) {
                                bestd = dist;
                                best = o;
                            }
                            if (bestd < 1) break;
                        }
                    } else {
                        best = g_remap_perm[lo];
                    }
                    int k = best * 3;
                    if (dither) {
                        e2 = pal[k++] - d2;
                        e1 = pal[k++] - d1;
                        e0 = pal[k] - d0;
                        if (e2 > 0x80) e2 = 0x80;
                        if (e1 > 0x80) e1 = 0x80;
                        if (e0 > 0x80) e0 = 0x80;
                        if (e2 < -0x80) e2 = -0x80;
                        if (e1 < -0x80) e1 = -0x80;
                        if (e0 < -0x80) e0 = -0x80;
                    }
                    *d++ = (unsigned char)best;
                } while (--x);
            }
        }
    }
}

// orig 0x4393F0: a 32-bit image and its packed mip levels (halved until a side reaches 0) remapped to pal; the image
// becomes format 0x0B with a copy of the palette. The pixel count read twice where used and the steps in this order.
// The old pixels deleted and replaced through a reference to the member taken there (with img->pixels written out twice
// VC6 reloads out into eax after the delete, the original into ecx; a reference taken before the loop changes nothing)
void Remap_ImageToPalette(Image *img, const unsigned char *pal, int dither)
{
    if (!img || !pal) return;
    if (img->format != 0x20) img->Convert(0x20);
    unsigned char *out = new unsigned char[img->pixel_count];
    int remaining = img->pixel_count;
    int w = img->width;
    int h = img->height;
    unsigned char *src = img->pixels;
    unsigned char *dst = out;
    while (remaining > 0) {
        Remap_ToPalette(w, h, src, dst, pal, 2, dither);
        int n = h * w;
        remaining -= n;
        h >>= 1;
        w >>= 1;
        src += n * 4;
        dst += n;
        if (!w || !h) break;
    }
    unsigned char *&pixels = img->pixels;
    delete pixels;
    pixels = out;
    unsigned char *p = new unsigned char[0x300];
    memcpy(p, pal, 0x300);
    img->palette = p;
    img->bytes_pp = 1;
    img->format = 0x0B;
}
