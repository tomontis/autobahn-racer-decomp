# Byte-matching source of ar.bin and d3d.vd

## What this is, and what it isn't (2026-12-29)

The sources here, compiled with the original compilers and linked with Microsoft's runtime libraries, give files identical to
the original `ar.bin` and `d3d.vd` in every byte. Limits of that statement:

- **Two of the game's five programs.** voodoo.vd, soft.vd and autobahn.exe have no matching source.
- **The runtime is Microsoft's**, linked from LIBC.LIB and LIBCI.LIB: 11.6% of ar.bin's code bytes and 35.4% of d3d.vd's.
- **The object files are edited before the link.** The files declare many types and functions differently, so they don't link as they are
  (about 90 names stay unresolved: some 80 in ar.bin, 9 in d3d.vd). `tools/matching/objalias.py` renames symbols, retargets relocations and picks which of several identical functions
  is kept, using the original's addresses (`symbols.tsv`, `symbols_vd.tsv`, `targets.tsv`). It inserts no code, but the layout depends on it.
- **Placeholder code, not the original's:** `vddropped1.cpp`, `vddropped2.cpp`, `vddropped3.cpp`, `vdtexture.cpp`, `dropped.cpp`, `PrintMessage` in `vdexports.cpp`, `FoldPad` in `car.cpp`, `UnreferencedAsin` in `mesh3dge.cpp`, `UnusedNumberOut` in `vdstring.cpp`,
  and the `Unreferenced*`, `UnusedRef_*` functions in `vdbody.cpp`. The linker drops their code; they are there so that headers, `.reloc` and `.bss` come out as in the original.
- **Inline assembly:** 191 instructions in 9 files (pixel doubling and blending, processor identification, the clock counter, rounding), where the original's code looks written in assembly too. The rest is C++ or C.
- **The engine's copyright notice as numbers:** `g_engine_notice` in `alibiapp.cpp` and `vdwindow.cpp`, 395 set bytes nothing refers to, is copied from the original. It is text, lightly
  encrypted, in which Twilight 3D Finland Corp Oy claims the copyright of ALIBI and 3DGE (the comment at the table gives it).
- **The game's constant tables** have the original's values, some written by a script from its bytes (`tools/matching/gendata.py`): `g_towns` and `g_missions` (`mainmenu.cpp`), `g_section_desc`, `g_scenery_kinds`, `g_limit_points1` to `8` and `g_sun_flares` (`game.cpp`), `g_ls_password` and `g_ls_header`, with which `ar.dat` is read (`alibilstream.cpp`), `g_car_light_pos` (`car.cpp`), `g_shared_palette` (`alibiapp.cpp`, `vdwindow.cpp`), and all texts.
- **Filler statements** without code steer the compiler; they aren't logic, and they are noted at or above the function. There are 2,954 empty loops, `do { } while (0)`, in four files: 2,403 in `game.cpp` (1,200 of them in
  `Matrix::operator*=`) and 400 in `car.cpp`, both mostly through the macros `EMPTY10` and `EMPTY100`, 79 in `mesh3dge.cpp` and 72 in `vdbody.cpp`. Of about 370 `goto` most are padding (224 in `load3dskeys.cpp`, 80 in `car.cpp`). Besides these: `if (0)`, `x = x`, and conditions with both arms equal.
- **Statements with code, chosen for the compiler:** reads and stores through `volatile` (`codecs.cpp`, `TrackLimiter` in `game.cpp`, `particles.cpp`, `jidctred.c`), and `throw()` where it only moves the exception states. `TrackLimiter::TrackLimiter` (0x40C670) and
  `Chunk_SwapMatrix` (`load3ds.cpp`) are close to machine code written as C++. `kOne` (`game.cpp`) is declared and defined nowhere; the link leads it to the compiler's own constant 1.0.
- **Stand-in types and names.** Several names stand for one thing of the original, because the compiler treats each differently (constructors inline or not, results destroyed or not, calls that may throw or not). They aren't types of the engine:

  | Real one | Stand-ins |
  |---|---|
  | `Vec3`, three floats | `SVec`, `DVec` (`car.cpp`), `GVec`, `Vec3c`, `Vec3i` (`game.cpp`), `NodeVec3` (`camera3dge.cpp`), `Vec3V` (`vdbody.cpp`) |
  | `Matrix`, 4 x 4 floats | `MathMatrix` (several files), `EnvMatrix`, `MatrixV`, `FrameMatrix`, `HullProduct`, `HullMatrix` (`game.cpp`), `NodeMatrix` (`nodes3dge.cpp`), `MatrixV`, `MathMatrixC`, `RowMatrix` (`vdbody.cpp`) |
  | the function without the ending | `AddNT`, `DivNT`, `LerpOutNT`, `NegNT`, `SetCrossNT`, `SetScaleNT` (declared as not throwing), `MulMayThrow`, `SetMayThrow` (as possibly throwing) |

- **Declarations that don't fit the definition.** Only `objalias.py` joins them, by address: `InverseOf` and `TransposeOf` (0x45E7D0, 0x45E940; the driver's at 0x10015D30) are defined with the pointer to the result written out, while callers get the result by value;
  the constructor `Vec3(float, float, float)` is declared but defined nowhere, and its calls go to `Vec3::Set` (0x409490). Each is noted at its place.
- **3,292 dummy declarations** in 19 files (`extern int pngrtran_decl_1` and so on, `iff_sd_0` in `codecs.cpp`): the old compiler's choices depend on how many names a file has declared. They
  are never defined or used, and their number was found by trying. What the original files declared isn't known.
- **248 compiled functions aren't in the linked programs** (nothing calls them, or the linker kept an identical copy from another file), so comparing the
  programs says nothing about them. `tools/matching/unlinked.py` compares each with the originals; `analysis/unlinked.tsv` lists them:
  - 158 have the original's exact code at a known place, and 4 more except for a reference the tables don't name (checked by hand);
  - 11 are empty functions (a lone `ret`), which would equal any empty function, so this proves nothing about them;
  - 32 give `ar.bin`'s exact code when compiled with the options of `ar.bin`'s own file (31 of them in the driver, which shares that source);
  - 13 are deleting destructors for arrays that the compiler makes by itself, and 27 are the placeholders named above and at their source;
  - 3 differ from the original for a known reason and are marked: `AppInfo::AppInfo` and `Normalize` in `vdimgerr.cpp`, and the loader's deleting
    destructor in `load3dskeys.cpp`.
- **267 functions of `ar.bin` are never used:** nothing in the program calls 172 of them or takes their address, and only unused functions refer to the other 95; they came with the rest of their file or library. `analysis/uncalled.tsv` lists them (written by `tools/matching/uncalled.py`); only some say so in the source.
- **Names are ours**, except in the libraries, where they are the libraries' (`NOTICES.md`; `compress2` is ours). Many variables of both programs, and a few functions of `ar.bin` that hold static ones, got their names so that
  the compiler orders the variables as the original does (in d3d.vd 61: 44 globals, 11 static ones inside functions and the compiler's 6 guards for those; see
  `analysis/link6_layout.md`, `analysis/bss_plan_vd.tsv`), so some are less natural than they could be. A matching build can't show that a name or an
  unused part of a type is right; the wrong ones found so far were corrected on 2026-12-29 and 30, and more may remain. Types and functions used by several files
  are declared in shared headers. About 110 repeated definitions of some 60 types remain, most because the code changes with a shared one; most of the headers name the files with their own form. Shared are, among others, `Vec2`, `Vec3`, `Color`, `Color3`, `Matrix`, `String`, `Material`, `GVertex`, `Box`, `Extent`, `Object`, `Image`, `Texture`, `Mesh`, `Node` and `Device` (`vec2.h` and so on; the driver's `Node` and `Device` in `vdnode.h` and `vddevice.h`).
- **The linker runs with one byte changed** (the name of its runtime DLL), and `tools/matching/stamp.py` writes the original's link time and checksum afterwards.

**Build and check:** `python3 tools/matching/linkbuild.py ar.bin d3d.vd`, then `python3 tools/matching/wholefile.py`.
Each ends with exit code 1 when anything failed or is out of date. What the build needs and how to set it up: `BUILDING.md` in the
project's folder.

**The driver's logo:** `vdlogo.h`, which `vdexports.cpp` includes, isn't part of the published source. `python3 tools/setup.py --game` makes it from your own `d3d.vd`.

**Library code:** the files of zlib, libpng and libjpeg here are reconstructions that follow the libraries' own source closely. What that means, their notices, and which files they are: `NOTICES.md`.
