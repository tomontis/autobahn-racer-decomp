/* Matching decompilation: the front end's ARGB blend helpers (front-end code, a C++ file with C linkage, /Ox /Oa;
 * orig 0x4248C0-0x424AFF: a row blender in C and one in MMX, the CPU check that picks between them, the MMX opacity
 * and a block blend). None of them is referenced in ar.bin. Visual C++ 6.0 SP4, compared with ar.bin by
 * tools/matching/cmpfn.py. */
// A C++ object in the original (its Rich header lists no Visual C++ 6.0 C object); the functions keep C linkage
extern "C" {


typedef struct Image {
    void *vtbl;
    int error;              /* +0x04 */
    int valid;              /* +0x08 */
    int width;              /* +0x0C */
    int height;             /* +0x10 */
    int pixel_count;        /* +0x14 */
    int bytes_pp;           /* +0x18 */
    int pitch;              /* +0x1C */
    int format;             /* +0x20 */
    unsigned int *pixels;   /* +0x24 */
} Image;

typedef void (*BlendRow)(unsigned int *dst, unsigned int *fg, unsigned int *bg, int count);

void Fe_AlphaBlendRow(unsigned int *dst, unsigned int *fg, unsigned int *bg, int count);

unsigned __int64 g_blend_k = 0xFF00FF00FF00FFui64;      /* 0x4819C0 the MMX blender's opacity factor, 4 x 16 bits */
unsigned __int64 g_blend_mask = 0xFF00FF00FF00FFui64;   /* 0x4819C8 4 x 0x00FF */
unsigned char g_blend_opacity = 0xFF;   /* 0x4819D0 */
BlendRow g_blend_row = Fe_AlphaBlendRow;            /* 0x4819D4 the row blender in use (Fe_AlphaBlendRow) */

void Fe_AlphaBlendRowMMX(unsigned int *dst, unsigned int *fg, unsigned int *bg, int count);

/* orig 0x4248C0: dst = fg * a + bg * (255 - a), >> 8 per channel, a = fg's top byte; the result's top byte is 0. One
 * byte variable holds a, then ~a (the original's single spill slot). */
void Fe_AlphaBlendRow(unsigned int *dst, unsigned int *fg, unsigned int *bg, int count)
{
    do {
        unsigned int f = *fg++;
        unsigned int b = *bg++;
        unsigned char a = (unsigned char)(f >> 24);
        unsigned int rb = (f & 0xFF0000) * a | (f & 0xFF) * a;
        unsigned int g = (f & 0xFF00) * a;
        a = ~a;
        rb += (b & 0xFF0000) * a | (b & 0xFF) * a;
        g += (b & 0xFF00) * a;
        *dst++ = (((g ^ rb) & 0xFF0000) ^ rb) >> 8;
    } while (--count);
}

/* orig 0x424970: the MMX blender when the CPU has CPUID and MMX */
void Fe_SelectBlender(void)
{
    int mmx = 0;
    __asm {
        pushfd
        pop eax
        mov ebx, eax
        xor eax, 0x200000
        push eax
        popfd
        pushfd
        pop eax
        cmp eax, ebx
        jne has_cpuid
        xor eax, eax
        jmp done
    has_cpuid:
        mov eax, 1
        cpuid
        test edx, 0x800000
        jz done
        mov mmx, 1
    done:
    }
    if (mmx) g_blend_row = Fe_AlphaBlendRowMMX;
}

/* orig 0x4249C0: per channel (alpha too) a' = (a * k & 0xFFFF) >> 8, out = sat16(fg * a' + bg * (a' ^ mask)) >> 8 */
void Fe_AlphaBlendRowMMX(unsigned int *dst, unsigned int *fg, unsigned int *bg, int count)
{
    __asm {
        mov edi, dst
        mov esi, fg
        mov edx, bg
        mov ecx, count
        movq mm4, g_blend_k
        movq mm6, g_blend_mask
        pxor mm7, mm7
    row:
        movd mm0, [esi]
        movd mm1, [edx]
        movq mm2, mm0
        punpcklbw mm0, mm7
        punpcklbw mm2, mm2
        punpcklbw mm1, mm7
        punpckhwd mm2, mm2
        add esi, 4
        punpckhbw mm2, mm7
        add edx, 4
        pmullw mm2, mm4
        psrlw mm2, 8
        pmullw mm0, mm2
        pxor mm2, mm6
        pmullw mm1, mm2
        paddusw mm0, mm1
        psrlw mm0, 8
        packuswb mm0, mm7
        movd [edi], mm0
        add edi, 4
        dec ecx
        jnz row
        emms
    }
}

/* orig 0x424A30: the MMX blender's opacity (0..1) */
void Fe_SetBlendOpacity(float opacity)
{
    unsigned __int64 t;
    opacity *= 255.0f;
    t = (__int64)opacity;
    g_blend_k = ((t << 16 | t) << 16 | t) << 16 | t;
    g_blend_opacity = (unsigned char)opacity;
}

/* orig 0x424A90: a w x h block of fg at (fx, fy) onto dst at (dx, dy). /Oa keeps both widths in registers across the
 * calls through the pointer. */
void Fe_AlphaBlendRect(Image *dst, Image *fg, int dx, int dy, int fx, int w, int fy, int h)
{
    unsigned int *d = dst->pixels + (dst->width * dy + dx);
    unsigned int *s = fg->pixels + (fg->width * fy + fx);
    do {
        g_blend_row(d, s, d, w);
        d += dst->width;
        s += fg->width;
    } while (--h);
}
}
