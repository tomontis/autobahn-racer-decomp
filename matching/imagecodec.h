// ImageCodec: the base of ALIBI's image codecs. Needs ListNode (listnode.h) before it.
// jpegcodec.cpp and pngcodec.cpp have their own (their options are pointers), codecs.cpp and alibiimage.cpp too.
#ifndef IMAGECODEC_H
#define IMAGECODEC_H
struct Image;
struct ImageCodec : ListNode {
    const char *extensions; // +0x0C
    virtual int Load(Image *image, const char *file, int flags) = 0;
    virtual int Save(Image *image, const char *file, int flags) = 0;
};
#endif
