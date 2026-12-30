// ALIBI's pixel format conversions (alibiapp.cpp) from src to dst. n counts pixels in the four Pix_8to* and bytes of
// the source in all the others; pal the 256-colour palette.
#ifndef PIXELS_H
#define PIXELS_H
void Pix_8to15(void *dst, void *src, unsigned n, unsigned char *pal);  // orig 0x42D480
void Pix_8to16(void *dst, void *src, unsigned n, unsigned char *pal);  // orig 0x42D4E0
void Pix_8to24(void *dst, void *src, unsigned n, unsigned char *pal);  // orig 0x42D540
void Pix_8to32(void *dst, void *src, unsigned n, unsigned char *pal);  // orig 0x42D590
void Pix_15to16(unsigned *dst, unsigned *src, unsigned n);  // orig 0x42D0E0
void Pix_16to15(unsigned *dst, unsigned *src, unsigned n);  // orig 0x42D110
void Pix_24to32(unsigned char *dst, unsigned char *src, unsigned n);  // orig 0x42D170
void Pix_32to24(unsigned char *dst, unsigned char *src, unsigned n);  // orig 0x42D1C0
void Pix_16to32(unsigned *dst, unsigned short *src, unsigned n);  // orig 0x42D1F0
void Pix_15to32(unsigned *dst, unsigned short *src, unsigned n);  // orig 0x42D240
void Pix_32to16(unsigned short *dst, unsigned *src, unsigned n);  // orig 0x42D2A0
void Pix_32to15(unsigned short *dst, unsigned *src, unsigned n);  // orig 0x42D2F0
void Pix_24to16(void *dst, void *src, unsigned n);  // orig 0x42D350
void Pix_24to15(void *dst, void *src, unsigned n);  // orig 0x42D3A0
void Pix_16to24(unsigned char *dst, unsigned short *src, unsigned n);  // orig 0x42D400
void Pix_15to24(unsigned char *dst, unsigned short *src, unsigned n);  // orig 0x42D440
#endif
