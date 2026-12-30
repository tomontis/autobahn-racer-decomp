// The game's glue to the IJG JPEG library (jpegglue.cpp).
#ifndef JPEGGLUE_H
#define JPEGGLUE_H
struct JpegOptions {
    int size;                           /* +0x00 */
    int mode;                           /* +0x04 the save quality; on loading 0 full size, 1 scaled down to fit memlimit, 2 a fast 1/8 preview */
    int memlimit;                       /* +0x08 the KB budget for mode 1 (at least 24) */
    int scale;                          /* +0x0C */
    int warnings;                       /* +0x10 */
};
extern "C" {
int JpegDecodeMem(const char *name, JpegOptions *opts, const unsigned char *data, unsigned size);
int JpegWriteFile(const char *name, int quality, const unsigned char *rgb, int width, int height);
unsigned char *JpegGetPixels();
int JpegGetWidth();
int JpegGetHeight();
int JpegGetBpp();
int JpegGetBits();
int JpegGetScale();
int JpegGetWarnings();
}
#endif
