// d3d.vd: an engine library member of which nothing is left in the driver (Visual C++ 6.0 SP4 /O2 /G6, a member of
// vd3dge.lib). The fourth of the engine objects the original's Rich header counts beyond the driver's kept code
// (analysis/link6_layout.md, "d3d.vd's dropped engine members"): no data of it remains, so neither its place in the
// pull order nor its contents are known. vddropped2.cpp's dropped code refers to it.

// Dropped (nothing in d3d.vd calls it); a body no kept function has, so the linker's identical-code folding never picks it
int Dropped_Unknown(int a)
{
    return a * 0x3D3D3D + 0x1D;
}

// Five more dropped functions (nothing refers to them). LINK chooses each folded group's surviving copy through an
// unstable qsort over every function section, dropped ones included (analysis/link6_layout.md, "Fold survivors depend
// on every function section"): with the four members and no more, LIBC's empty __fpclear survives instead of libci's
// ~Iostream_init (0x1000E045 in the original), moving libci's code by a byte. 5, 6, 7, 10, 12-17, 19-23, 28 and 29 more
// keep the original's survivor; the original member's real count is unknown.
int Dropped_Unknown_0(int a)
{
    return a * 4013312 + 256;
}

int Dropped_Unknown_1(int a)
{
    return a * 4013313 + 257;
}

int Dropped_Unknown_2(int a)
{
    return a * 4013314 + 258;
}

int Dropped_Unknown_3(int a)
{
    return a * 4013315 + 259;
}

int Dropped_Unknown_4(int a)
{
    return a * 4013316 + 260;
}
