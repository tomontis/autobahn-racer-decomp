// d3d.vd: an engine library member of which the driver's link kept only uninitialised data (Visual C++ 6.0 SP4 /O2 /G6,
// a member of vd3dge.lib). One of the four engine objects the original's Rich header counts beyond the driver's kept
// code (analysis/link6_layout.md, "d3d.vd's dropped engine members"). The original has 0x19C bytes of .bss between the
// guard of ~Guard10015A70's static (vdmatinv.cpp, 0x10042A80) and the common block (ClipLinePlane's dist at 0x10042C20)
// that nothing refers to: this member's (0x198 would do as well: the common block starts at a multiple of 16), pulled
// after vdmatinv (vddropped1.cpp's dropped code refers to it, so the linker reaches it after vdmaterial; vdlight and
// vdmaterial have no .bss). Its name and code are unknown.
int g_unused_10042A84[0x67];

int Dropped_Unknown(int a);                                 // vddropped3.cpp
extern int g_unused_10042678[0x102];                        // vdmatinv.cpp: its unreferenced bytes before the guard

// .reloc stand-in (dropped: nothing in d3d.vd calls it). LINK sizes .reloc by every relocation it read, dropped code
// included (each adds 2 bytes to the virtual size; tested): the original's 0x2446 is some 264 relocations more than the
// kept code's. The runtime members pulled by vdstring.cpp's dropped number output have 3 of them, vddropped1.cpp's and
// vdtexture.cpp's dropped functions one each (an absolute address); these 260 stores (one relocation each: vdmatinv's
// 0x102 unreferenced ints and two of this member's) make up the rest.
#define STORE(i) g_unused_10042678[i] = (i) + 1;
#define STORE4(i) STORE(i) STORE((i) + 1) STORE((i) + 2) STORE((i) + 3)
#define STORE16(i) STORE4(i) STORE4((i) + 4) STORE4((i) + 8) STORE4((i) + 12)
#define STORE64(i) STORE16(i) STORE16((i) + 16) STORE16((i) + 32) STORE16((i) + 48)
void UnusedRelocs_10042674()
{
    g_unused_10042A84[0] = Dropped_Unknown(0);
    g_unused_10042A84[1] = 1;
    STORE64(0) STORE64(64) STORE64(128)
    STORE16(192) STORE16(208) STORE16(224)
    STORE4(240) STORE4(244) STORE4(248)
    STORE4(252) STORE(256) STORE(257)
}
