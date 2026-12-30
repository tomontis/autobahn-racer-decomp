// d3d.vd: the engine library's texture file, of which the driver's link kept only a table (Visual C++ 6.0 SP4 /O2 /G6,
// a member of vd3dge.lib). The original's Rich header counts four more engine objects than the driver's kept code
// needs, all their code dropped by /OPT:REF (analysis/link6_layout.md, "d3d.vd's dropped engine members"). This one
// left ar.bin's textures3dge.cpp g_mip_pixels in .rdata right before vdbase's Binding vtable (0x10017C60; voodoo.vd has
// it too), so the linker pulled it before vdbase: vdbody.cpp's dropped UnusedRef_MipChainPixels refers to it before
// vdbody's symbol table comes to vdbase's. Its code (ar.bin's has the texture constructors, PowerOfTwo and MakeMipmaps)
// is unknown; the function below stands in for whatever read the table.

// the pixels of a full mip chain of a 2^n square: 1, 5, 21, 85, ...
extern const int g_mip_pixels[11] = {1, 5, 21, 85, 341, 1365, 5461, 21845, 87381, 349525, 1398101};

// Dropped (nothing in d3d.vd calls it): a mip chain's pixel count
int MipChainPixels(int log2size)
{
    return g_mip_pixels[log2size];
}
