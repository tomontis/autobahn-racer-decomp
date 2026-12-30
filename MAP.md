# Autobahn Racer — map

Made with Ghidra 12.1.4 and later corrected by hand while the functions were matched. "Ported" and `src/` below refer to the C port, which is not part of the
byte-matching release (`UNPUBLISHED.md`).

## Shipping files

| file | role |
|---|---|
| `autobahn.exe` | Launcher (50 KB). Probes DirectDraw/DirectInput, then `WinExec("ar.bin")`; after each race, again as `ar.bin /nologo` (without the intro). |
| `ar.bin` | **The game.** PE32 GUI, MSVC 6 (linker 6.0), linked 2001-03-08, image base 0x400000, entry 0x46701D. |
| `d3d.vd` | Render driver DLL, Direct3D via COM. Exports `GetIDevices/GetIDriverName/GetIVersion/GetILogo`. |
| `voodoo.vd` | Render driver DLL, 3dfx Glide 2 (`glide2x.dll`). Same 4 exports. |
| `soft.vd` | Software renderer DLL, Petite-packed (an exe packer, not copy protection). |
| `ar.dat` | 25 MB asset container: text header + compressed payload (zlib inflate is linked into ar.bin). |
| disc `SFX/NPC.WFS` | 24 MB, dated 1997; it holds 231 WAV files. None of the unpacked programs names it, and the game loads its sounds from `ar.dat` (`sound/`). |

No registry use (ar.bin imports nothing from ADVAPI32). No copy protection found. The base64-looking
strings from 0x4820A0 on only build unique window class names (`alibiapp.cpp`, 0x42C500-0x42C7BA: prefix + GetTickCount).

## Language / toolchain
C++ (Visual C++ 6.0 SP4; zlib, libpng, libjpeg and the C files around them: C, Visual C++ 5.0 SP3; C++ EH with `Unwind@` funclets, MFC-style `CRect`), statically linked MSVC CRT.
Only USER32/GDI32/KERNEL32 are imported. DDRAW, DINPUT, DSOUND and the `.vd` drivers are loaded with
`LoadLibraryA` + `GetProcAddress`.

## Engine
**ALIBI v1.10** (© 1997 Jukka T. Liimatta and T. Mannfred Carlsson; a hidden second notice names Twilight 3D Finland Corp Oy, 1996-1998). It contains a "3DGE" scene layer,
pluggable render drivers (`.vd`), a 3DS loader ("Autodesk3DS"), a stream/archive layer ("lstream")
and image loaders (JPEG, PCX, TGA, BMP, GIF, PNG, PPM, KiSS CEL, IFF/LBM, Sun raster; XBM, XPM and XWD are there but not registered).

## Program flow
```
entry 0x46701D (MSVC CRT startup)
└─ WinMain 0x40BAE0
   ├─ 0x42C2A0  app/platform object: OS detection (Win32s/Win32/WinNT), loads DINPUT/DDRAW (0x42BFD0)
   ├─ 0x42BD90  command-line parse (/nologo)
   └─ 0x417AC0  GAME MAIN (36 KB, one function). Reads ar.dat/conf.txt and
                runs the whole lifecycle: init → logo → front-end → race loop → shutdown.
      ├─ 0x40BDC0 sound init (DSOUND 0x42D880; horn/select/menu wavs)
      ├─ 0x45C030 Texture::Texture: a texture from a file
      ├─ 0x408D20 ShadowMat::ShadowMat: the car's shadow
      ├─ 0x427FB0 GameConfig::GameConfig: reads conf.txt through the archive (0x432xxx)
      └─ ... menus (0x420000+), race, HUD
```
The main loop is inside 0x417AC0. One run of the program is one race (F1 repeats it); the launcher then starts it again for the menu.

## Address-space layout (≈ one MSVC .obj per contiguous range)

Functions and code bytes are those of `analysis/inventory.tsv`; K is 1,000 bytes in this table.

| range | system | functions | bytes | contents |
|---|---|---:|---:|---|
| 0x401000–0x407FFF | Game: cars | 78 | 28.4 K | lens flare, vectors, the car: parts, loading, physics, spoiler |
| 0x408000–0x409FFF | Game: cars | 42 | 7.7 K | model preparation, wheels, shadow, environment map |
| 0x40A000–0x40BFFF | Game: cars | 17 | 8.3 K | the intro, sound set-up, WinMain |
| 0x40C000–0x40DFFF | Game: cars | 28 | 8.4 K | timer, `TrackLimiter`, normals, `TrackSection` ("No Start joint!" is about a section's model) |
| 0x40E000–0x40FFFF | Game: world | 24 | 7.2 K | sections, bending, sky |
| 0x410000–0x415FFF | Game: world | 52 | 26.0 K | track, scenery, traffic, the player's controllers |
| 0x416000–0x41FFFF | Game main | 6 | 41.1 K | 0x417AC0 (36 KB) with the race and its display; the course map |
| 0x420000–0x425FFF | Front end | 99 | 21.8 K | menus, fonts, loading screens; from 0x424E50 the particle effects |
| 0x426000–0x427FFF | Front end | 35 | 8.3 K | particle effects to 0x427CC0 (`particles.cpp`; only the damage smoke is used), save data (`autobahn.inf`, 0x427CE0–0x427F90) |
| 0x428000–0x42BFFF | ALIBI platform | 79 | 16.0 K | configuration, 3D text, disc search, images, the application object |
| 0x42C000–0x431FFF | ALIBI platform | 173 | 21.6 K | window, pixel formats, DirectSound, keyboard, mouse, joystick, DirectDraw, errors, lists, the cipher |
| 0x432000–0x433FFF | ALIBI platform | 46 | 8.6 K | streams and the `ar.dat` archive |
| 0x434000–0x45B10F | Image codecs, zlib/libpng, libjpeg | 532 | 154.0 K | ALIBI's codecs and NeuQuant up to 0x439FFF; then zlib 1.0.4, libpng 0.96 and libjpeg 6a, interleaved |
| 0x45B110–0x46529F | 3DGE | 280 | 39.1 K | scene graph, driver interface, 3DS loader |
| 0x4652A0–0x47289F | Microsoft's runtime | 402 | 51.9 K | old iostream library, stdio, heap, maths, exceptions, import thunks |
| 0x4728A0–0x47312F | 3DGE | 13 | 2.1 K | quaternions and key tracks for the 3DS loader |
| 0x473130–0x4732FF | Microsoft's runtime | 4 | 0.5 K | `_itoa`, `_xtoa`, `_strnicmp`, `__strcmpi` |
| 0x473300–0x474FE3 | the compiler's exception code | 667 | 7.3 K | 553 `Unwind@` funclets, 114 `__ehhandler` stubs |

## Function inventory (2026-10-21)

Complete for the game's own code in ar.bin. The linker's map (2026-12-29) shows what it misses: 36 small functions of Microsoft's runtime in ar.bin and 8 in d3d.vd,
and three of the driver's own in `analysis/export_d3d/bodies.tsv`, which counts them as part of the function that jumps to them (0x10015470, 0x10015650, 0x10016050; `tools/status/build_status.py` gives them their own rows).

`analysis/inventory.tsv`: one row per function in ar.bin's .text: `addr size system kind source ported name`.
kind `code` = game/engine/library code to port (1,502 functions, 389 K); `crt` (406), `unwind` (553),
`eh-handler` (114) and the two SEH blocks of 0x42BF00 (`seh-filter`/`seh-handler`, part of that function)
are not ported. `ported` = live RE_PORT/JL_PORT/FE_GETTER in src/;
it was filled while the C port was written.

How it was built (the first Ghidra export missed 85 K of .text; 1,975 of today's rows have it as their source, two more were removed again, see 4):
1. Pointer scan of ar.bin: every aligned dword in .rdata/.data that points into .text (vtables, the C++
   static-init table `__xc_a..__xc_z` at .data 0x47B004–0x47B070, the 3DS chunk-handler tables at
   .data 0x486448+, SEH scope tables), every `push imm32` (atexit callbacks, EH handlers, callbacks) and
   `mov r/m, imm32` (method pointers stored into structs, e.g. libjpeg/zlib/libpng) with a .text value, and every
   direct `call` target. Targets that lie in .text not covered by any function became seeds.
2. A Ghidra script disassembled and created a
   function per seed, followed direct calls to a fixpoint, and dumped all bodies; headless auto-analysis then
   processed the new code.
3. Coverage pass: remaining non-padding .text bytes outside any body were classified as jump/byte tables
   (switch tables MSVC emits after the function: dwords pointing into the same function, `8D 49 00`/`8B FF`
   filler) or code; code gaps were split after `ret`/`jmp` + padding at 16-byte boundaries and created as
   functions (source "gap scan": no reference found, i.e. dead code linked in without /OPT:REF), repeated until
   only tables remain (plus 3 dead instruction tails after noreturn calls: 0x441159, 0x44490C, 0x45B2A5).
4. Body repairs: exit() 0x467269 marked noreturn, so 0x45B250 no longer swallows the static-init thunk
   0x45B2B0 → 0x45B2C0 → ctor 0x45B2D0; 0x42C633 (label inside 0x42C600) and 0x45C7A1 (case label inside
   0x45C720) are no longer functions; 0x455040's body is complete again.
5. Label check: no other function entry is reached only by a conditional jump from the preceding function or
   by fall-through (checked over the whole game range).
Result: 602 more functions, 2,577 in all (the new ones: vtable-only methods, static-init/atexit thunks, callbacks, dead code,
runtime and exception code). Remaining uncovered game .text is 3 K of switch tables.

CRT boundary: MSVC links user objects first and LIBC last. Game .obj functions are 16-byte aligned and called
from game code; from 0x4652A0 on the code is the unaligned LIBC object sequence (iostream `ostream::operator<<`
0x4652A0 used by the error printer 0x45B250, then stdio/heap/startup with `entry` 0x46701D, memcpy 0x467B10,
`__global_unwind2` 0x466914, RtlUnwind import thunk 0x472890). 0x4728A0–0x47312F is 16-byte aligned again and
called only from 3DGE (quaternion/key tracks); 0x473130 `_itoa`, 0x47315D `_xtoa`, 0x4731C0 `_strnicmp`,
0x473270 `__strcmpi` are CRT; 0x473300+ is compiler EH data/funclets.

## Size estimate

Code of ar.bin from `analysis/inventory.tsv` (kind `code`); K is 1,024 bytes here:

| system | functions | code |
|---|---:|---:|
| 3DGE (incl. quaternion block) | 293 | 40.2 K |
| cars | 165 | 51.5 K |
| world | 76 | 32.4 K |
| ALIBI platform | 296 | 45.1 K |
| front-end | 134 | 29.5 K |
| game main | 6 | 40.1 K |
| image codecs | 81 | 22.3 K |
| zlib/libpng | 201 | 74.2 K |
| libjpeg | 250 | 53.9 K |
| **total** | **1,502** | **389 K** |

Besides these: Microsoft's runtime library with 406 functions / 51 K, and the compiler's exception code with 667 / 7 K.

**d3d.vd** (image base 0x10000000):
- Driver code: 0x10001000-0x1000DE04 and 0x10015400-0x100160CF.
- Runtime library: 0x1000DE10-0x100153FF and 0x100160D0-0x100162B5: 247 functions, 8 of them the compiler's clean-up code and handler stubs, and `RtlUnwind`, a jump into
  KERNEL32. `analysis/vdcrt_pairs.tsv` pairs the 247 with ar.bin's: 182 are the same code at other addresses, and 6 exist only in the DLL (start-up and shutdown).
