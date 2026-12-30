// The game's glue to libpng (pngglue.cpp).
#ifndef PNGGLUE_H
#define PNGGLUE_H
struct PngOptions {
    int size;                           /* +0x00 0x18 */
    float gamma;                        /* +0x04 the screen gamma, 0: 1.7 */
    float bg[3];                        /* +0x08 the background colour (0..1, clamped in place; all 0: none) */
    int warnings;                       /* +0x14 */
};
extern "C" {
int PngDecodeMem(const char *name, PngOptions *opts, const unsigned char *data, unsigned size);
unsigned char *PngGetPixels();
int PngGetWidth();
int PngGetHeight();
int PngGetBpp();
int PngGetBits();
int PngGetWarnings();
}
#endif
