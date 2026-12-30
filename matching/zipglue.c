/* Matching decompilation: ALIBI's zlib one-shot wrappers (used by the archive reader; built without optimisation:
 * frame pointer, locals in memory, no function alignment; orig 0x4394E0-0x439553). Visual C++ 5.0 Professional
 * (cl/c2 11.00; VC6 gives the same here), compared with ar.bin by tools/matching/cmpfn.py. Without optimisation the
 * locals' stack order follows their names (VC6's symbol table), not their order: destLen in one, len in the other. */

int compress2(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen,
              int mode);       /* zlib, orig 0x439FD0: 2 fastest, 0 default, else best */
int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
                               /* zlib, orig 0x43A0E0 */

/* orig 0x4394E0: not called anywhere: deflate src, srcdestLen bytes, into dst, which has room for as many; the
 * packed size, 0 on an error */
unsigned long Zip_Compress(const unsigned char *src, unsigned char *dst, unsigned long srcdestLen, int mode)
{
    unsigned long destLen = srcdestLen;
    int err = compress2(dst, &destLen, src, srcdestLen, mode);
    if (err) return 0;
    return destLen;
}

/* orig 0x43951C: inflate src into dst of size dstlen; the unpacked size, 0 on an error (the archive reader's).
 * Original bug, kept: a cut-off input gives dstlen, not 0 (see uncompress), so the archive reader takes it as whole */
unsigned long Zip_Uncompress(const unsigned char *src, unsigned char *dst, unsigned long srclen, unsigned long dstlen)
{
    int err;
    unsigned long len = dstlen;
    err = uncompress(dst, &len, src, srclen);
    if (err) return 0;
    return len;
}
