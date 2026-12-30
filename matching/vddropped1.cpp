// d3d.vd: an engine library member of which the driver's link kept only uninitialised data (Visual C++ 6.0 SP4 /O2 /G6,
// a member of vd3dge.lib). One of the four engine objects the original's Rich header counts beyond the driver's kept
// code (analysis/link6_layout.md, "d3d.vd's dropped engine members"). The original has 0x24 bytes of .bss that nothing
// refers to between the runtime's first-pass objects and vdstring's (its table at 0x1002C65C): this member's, pulled
// before vdstring (vdbody.cpp's dropped UnusedRef_1002C634 refers to it before vdbody's symbol table comes to
// vdstring's). Its name and code are unknown; the function below stands in for its code and refers to the next dropped
// member, which the linker then pulls after vdmaterial.
int g_unused_1002C634[9];

void UnusedRelocs_10042674();                               // vddropped2.cpp

// Dropped (nothing in d3d.vd calls it)
void Dropped_1002C634()
{
    g_unused_1002C634[0] = 0;
    UnusedRelocs_10042674();
}
