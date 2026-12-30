# The linked programs against the original: layout notes (2026-11-03)

These are working notes, kept in the order they were written: later entries correct earlier ones, and both programs have been identical since. Paths under
`build/exp/`, `compare/` and "scratchpad" were experiments that weren't kept, and the tools named in `tools/variants/`, `tools/check_all.sh`, `linkrun` and `src/` aren't
part of the byte-matching release (`README.md`, "Names that aren't here").

First complete links (tools/matching/linkbuild.py, targets.tsv options, `/OPT:REF` default):

| | .text | .rdata | .data (virtual) | file |
|---|---|---|---|---|
| ar.bin original | 0x73FE4 | 0x57D8 | 0x15ABF8 | 565,248 |
| ar.exe linked | 0x6E3C4 | 0x4AD4 | 0x15A158 | 540,672 |
| d3d.vd original | 0x152B6 | 0x16C7 | 0x2B01C | 176,128 |
| d3d.vd linked | 0x132FA | 0xDF7 | 0x27D44 + the logo | 155,648 |

The data the sources define compares byte-identical with the original (tools/matching/cmpdata.py), d3d.vd's logo
included since the evening of 2026-11-03 (matching/vdlogo.h). Not yet defined: data no matching file names (the 1.0f
at 0x47B8B4, the rest of the gaps in analysis/link6_undefined.tsv).

## Running the linked programs (2026-11-03)

**Since 2026-12-09: `tools/check_all.sh -m`** (tools/cap.sh mb) runs the 66 checkpoints on the linked build with the
ordinary harness: ar_re.dll injected with every port off, as for the original. Every address it patches (vclock's
five timer entries, rdtsc's four sites, input's hook procedures, d3dtrace's and ddfake's d3d.vd sites, d3d.vd's
GetProcAddress import slot) now holds the original's bytes in the linked images, and the linked d3d.vd carries the
original's time stamp and image size, so the run is deterministic and compared pixel for pixel and trace for trace
with the original's references. The game folder is C:\Games\AutoLink (as long as Autobahn: the path sizes heap
blocks). The section below is the history; linkrun.sh still points at the expired CrossOver bottles.

tools/matching/linkrun.sh runs them (ar_re.dll can't: it patches the original's addresses; the harness is
tools/matching/linkrun/linkharness.c with capture.c, input.c, dsemu.c and ddfake.c). Headless, and in a
visible run (20:05-20:06), the linked game goes through the menus, loads the race (Time Trial, Autobahn 1)
and drives it to frame 2150, the linked d3d.vd rendering (compare/link/vis_race_*.png). The race clock runs far
too fast there: no virtual clock, and on NT the game takes QueryPerformanceFrequency as the rdtsc rate (see
src/hook/vclock.c); the original does the same without ar_re.dll. The HUD's "Car Condition" overlap and the track
map's white curve are the original's too (compare/visw_orig).
The headless check after each link (menus, Time Trial, the race to frame 2150; ~30 s):
`AR_RE_INPUT='140:mouse=300,335;150:lmb;400:mouse=300,420;410:lmb;500:mouse=320,270;510:lmb;600:mouse=420,235;610:lmb;700:mouse=540,430;710:lmb;1100:SPACE;1160:UP+' tools/matching/linkrun.sh <tag> 650,2150`
(the log must end with "capture: exit after frame 2150" and show no exception).
The first runs crashed; each crash was a fault the byte comparisons can't see:
- **Short vtables**: textures3dge.cpp declared Image::Resize non-virtual, so Texture's vtable had 1 slot of the
  original's 3, and load3ds.cpp's `op->Resize()` called ObjectNode::Prepare (the next vtable). Texture::Fit is
  Texture's Resize override (slot 2; its constructors call it directly, as constructors do). Likewise Node's
  Prepare and Render were missing in carmisc, sections, track and gamemain (Wheel, Car, TrackSection, Scenery,
  Light), and 7 of Display's 11 virtuals in alibiddraw. tools/matching/vtcheck.py now checks every vtable's length
  and slots (66, all equal).
- **A prefix alias of data**: no file defined the track array (0x49E298, 1.1 MB: the .bss shortfall), and
  objalias.py's unique-prefix fallback tied `?g_track@@3PAUTrackPoint@@A` to load3ds.cpp's own `g_track`. The
  array is now defined in height.cpp (after g_height_t, 5920 points), and the fallback no longer applies to a name
  whose address is known.
- **A table read one field off**: the limiter table is {id, points}[8] at 0x47F718, not {points, n}[7] at
  0x47F71C (the same bytes for the first seven entries, so the data check passed); the eighth entry's 49 points
  (0x47F4C8, "the 600 bytes after points 7") are now defined.
- **Buffers sized by their declaration**: g_time_text (strcpy/strcat of the race time) was char[1], now [64];
  d3d.vd's g_errtext ("DirectDraw: " + the error) [24], now [256] like the original.

## The original was compiled with /Ox, not /O2

Same code; `/O2` adds `/Gf` (string pooling) and `/Gy` (a COMDAT per function).
- The original repeats identical literals inside one file's data (0x4801F8: "Let's go!" three times in a row,
  "Rear View" three times): no pooling.
- Linked with `/OPT:REF` the program lacks 128 game functions the original has (23.8 KB: unreferenced in this
  build, e.g. 0x405E10, 2,381 bytes); with `/OPT:NOREF` it has too much (the runtime's unreferenced COMDATs:
  sbheap, adj_fdiv, ieeemisc ...). A non-COMDAT code section per object explains both: the linker keeps every
  function of a used object and still drops the unused runtime functions.
- `/OPT:REF` folds identical COMDATs by default (same size as `/OPT:REF,ICF`).
- VC6 has no `/Gy-` (D4002, ignored). `linkbuild.py '=/O2=/Ox'` tries it: 9 duplicate definitions remain, all
  inline helpers that one file defines out of line and another inline (GVertex's constructor and destructor,
  Vec3's operators, Matrix::operator=). They go away when the files are merged (below).

## The original objects were bigger than the matching files

(Superseded in part: see "What remains" at the end; most groups below were inline-tail artefacts.)

Code ranges that overlap (a file's functions lie between another's): most likely one object each, or one
file's functions are the other's inline helpers (to settle per group when merging).

| range | files |
|---|---|
| 0x401D30-0x409A70 | carobj controllers carmisc carphys carmodel vecmath |
| 0x40BA40-0x40C4A0 | game winmain |
| 0x40C670-0x40D180 | limiter limitpush |
| 0x40DA30-0x420BC0 | sections sky trackgeo height track traffic trackdist trafficupdate rain collide gamemain |
| 0x424E50-0x427CC0 | particles explupdate |
| 0x434330-0x4387E0 | codecs and the nine codec files |
| 0x45B110-0x45BE60 | debugdraw3dge string3dge fatal3dge nodes3dge lookat3dge matmul3dge |
| 0x10001000-0x1000C9A0 | vdimmed with vdexports ... vdrstate (13 files) |

The .bss agrees: the statics of gamemain, rain, limiter, height and track interleave (0x5B3B98-0x5B4AA0).
VC6 emits one object's .data and .bss in definition order (tested), and a function-local static at its
function's place, so the merged file's definitions in address order give the original's layout. [Corrected
2026-11-05: only .data is in definition order. .bss is sorted by a key of each name; the test's names were sequential.
See "d3d.vd's data: one object, and VC6's .bss order" at the end.]
The car object's "vector module" (0x409390-0x409A99: Vec3::Set, GVertex, Vec2, the Matrix helpers) is that
object's inline functions, emitted after its main code section: in the merged file they are inline.

## The objects, file by file (2026-11-03 evening)

tools/matching/objcheck.py compares an object's code with the original as one block: with /Ox the main code
section from its first function's address on, with /O2 (/Gy) the chain of its COMDAT sections in section-table order
(the linker keeps that order; each section 16-aligned; inline copies another object's earlier copy replaces are left
out). Two kinds of objects:
- **Game code: /Ox.** particles.cpp (with Explosion::Update, once explupdate.cpp) compiled /Ox is the original's
  0x424E50 block function for function (11,632 bytes, every function at its offset; only the near-misses differ),
  and its inline tail (the scalar deleting destructors, Vec3's operators) follows at 0x427BC0 as in the original.
- **The 3DGE: /O2 (/Gy), as its options always said.** A class whose destructor is out of line gets its scalar
  deleting destructor right after its first constructor (Node 0x45B440, Texture 0x45C0D0): VC6 emits it there,
  with the vtable, and only /Gy keeps that place (/Ox puts it after the code block). nodes3dge.cpp now holds the
  look-at and the 3x3 product (once lookat3dge.cpp, matmul3dge.cpp): its 16 sections are the original's order from
  0x45B2B0 to Render (0x45B970). string3dge, fatal3dge and debugdraw3dge were objects of their own already;
  SpriteQuad's two functions (0x45BE20) moved to spritequad3dge.cpp (functions of the node's file would precede
  Prepare and Render).
- Explosion::Update calls Vec3::Set through a stand-in declaration (SetMayThrow, the same address): the original
  stores an EH state before that call and DamageSmoke::Update before its own not, which one declaration of Set doesn't
  give (inline Set is expanded there: 78.3%; throw() everywhere: 91.9%; the stand-in keeps 95.9%).
- Functions sorted into address order changed nothing in particles, scene3dge, sceneloader3dge and screen
  (sceneloader3dge's chain is now the original's; scene3dge's and screen's breaks are near-misses of another size).
  alibiimage.cpp and load3ds.cpp need declarations moved up before their functions can be sorted. Files still out of
  address order: traffic, vddevice, load3ds, carphys, sections, carmisc, alibiimage, vdframe, gamemain, carmodel, carobj.
- limiter.cpp now holds the push (once limitpush.cpp; /Ox): with Vec3's operators inline (never expanded, so the
  file's first calls, the push's, count as possibly throwing and Car_Footprint's later ones not, as in the original)
  every limiter function stays as it was and the push rises from 90.4% to 92.7%; Set inside the push's inline
  normalise goes through the SetMayThrow stand-in. Its /Ox block has the original's function order (the offsets
  move only by the constructor's and the push's sizes, both near-misses).
- Still to merge: the car files with vecmath (one /Ox object: the vector "module" is its inline tail), game with
  winmain, the world files from
  sections to gamemain, the codecs, and d3d.vd's 13 files. The data's owners follow from the merged objects (each
  object's .data and .bss in definition order); judged from today's definitions the data seems to join nearly
  everything, because those were placed by an ownership guess.
- game.cpp split (2026-11-03): gamerun.cpp (PassThrough, Game_Run: 0x40BA40-0x40BADF), winmain.cpp (WinMain, no
  /GX: its new has no EH frame where Game_Run's has one), game.cpp (0x40BB30-0x40C4BF): three objects, each
  byte-identical under /Ox, in the original's order.
- **/Ox survey** (build/exp/oxsurvey.sh, every game-code file compiled /Ox): 27 objects are already byte-identical
  blocks (gamerun winmain game timer sky height trackdist trafficupdate rain fetimer fecross feblend font savedata
  config cdscan alibiobject alibiapp alibiwin alibipixel alibimouse alibijoy alibiddraw celcodec xbmcodec pngcodec
  jpegcodec); controllers intro carnormals envmap track collide particles iffcodec tgacodec neuquant have the
  original's order with near-misses inside; the rest need merges or sorting (the car files, sections, trackgeo,
  traffic, gamemain, screen, mainmenu, font3d, alibiimage, alibisound, alibikey, alibilstream, the codecs).
- targets.tsv: the game code is /Ox now (279 rows), except vec3.cpp and vecmath.cpp (/O2). The link: **ar.exe
  565,248 bytes, the original's size** (.text 0x73544 of 0x73FE4, .rdata 0x5208 of 0x57D8, .data 0x15A178 of
  0x15ABF8): /Ox keeps the unreferenced game functions as the original does.
- vec3.cpp, open: the original has LensFlare's scalar deleting destructor at 0x401C40, after Render, so the lens
  flare is /Ox code (0x401000-0x401C5F with its tail), and Vec3's operators, LenSq and GroundProbe (0x401C60-0x401D2F)
  look like a separate vector object with out-of-line operators. limiter.cpp and particles.cpp need the operators
  inline (their first calls throw, later ones don't), and an ordinary definition plus inline COMDAT copies don't
  link (LNK2005), so vec3.cpp stays /O2 until that is settled (vecmath.cpp too: the car object's inline tail).
- **The codecs** (2026-11-03): each codec is an object of its own (Load, Save, the constructor last; the Sun raster's
  helpers between its Load and Save, the GIF codec's Save and constructor before its helpers and Load). codecs.cpp is
  gone: its functions are in each codec's file at their address position, and xpmcodec.cpp, xwdcodec.cpp,
  gifcodec.cpp are new. All 52 functions unchanged (Ras_ReadRle keeps /Oa by `#pragma optimize("a", on)` in the /Ox
  raster file). cel, jpeg, png, xbm, xpm and xwd are byte-identical blocks; the others differ by their near-misses.
- **Sorted into address order** (2026-11-03, no function changed in any): alibiimage.cpp (the class declarations
  hoisted above the first function: Image::ErrorText, 0x4292C0, precedes the Rect functions), load3ds.cpp (a
  Chunk_ReadName prototype; chain 7 breaks -> 1), vddevice.cpp (two prototypes hoisted; 6 -> 1), vdrsqrt.cpp (the
  table's global before its constructor, so its start-up stubs come first, as in nodes3dge.cpp; 1 -> 0).
  vddevice's last break: the original emits the scalar deleting destructors of TexMgr, TexMgrBase and Device after
  ReleaseAll, right before ~Device; this build emits them after Device's constructor with the vtable (its inline
  stubs do sit there in the original). vdstartup's three breaks are near-misses' sizes (its destructor stubs, 42 of 54 bytes), not order. Open:
  vdimmed's and vdframe's inline copies, lights3dge, scene3dge (a near-miss's size).

## What remains (2026-11-03, 22:00)

Per object, two facts (build/link6, targets.tsv; compiler-generated and folded functions left out, they are other
objects' inline tails): 161 objects have their functions in the original's order with no other file's function
inside their range. **Only two merges remain**: the car files (carobj carmisc carmodel carphys controllers, with
vecmath as the object's inline tail) and traffic + trackdist + trafficupdate. The "world group" (sections to
gamemain) and d3d.vd's 13-file group of the table above were artefacts of inline-tail rows (the scalar deleting
destructors at 0x420A40.., vdimmed's iterators at 0x10001000 and the folded empty destructor at 0x10002000).
Order still differs (emission of inline copies or compiler-generated functions) in vec3, carmodel, lights3dge,
sceneloader3dge, load3ds, vddevice, vdframe. Most remaining offset differences inside objects are near-misses of
another size (alibisound, alibikey, font3d, trackgeo: checked function by function).

Traffic merged (2026-11-03, 22:12): traffic.cpp has all 21 functions of 0x411AF0-0x415A5F in the original's order
(trackdist.cpp and trafficupdate.cpp folded in, the old files in the scratchpad's premerge/traffic). One block of
16240 bytes at 0x411AF0, equal to the original but for Recycle's known near-miss; no function's result changed. The
two spellings of the projection (trackdist's out-pointer Track_ProjectXZ and traffic's by-value ProjectXZ) are one
declaration, by value with throw(). The pilot's throw() on LinePosAt, PointAt and SectionAt is not needed: compiled
above Update in the same file, VC6 already counts their calls as not throwing. **One merge remains: the car files.**

Car files merged (2026-11-03, 22:54): matching/car.cpp is carobj, controllers, carmisc, carphys and carmodel in
the original's order (build/exp/car/mkcar.py builds it from the five; the old files in the scratchpad's
premerge/car). All 77 functions compile as before (71 byte-identical, the 6 near-misses at their scores), and the
main code section has the original's function order: every function at its original offset from 0x401D30 up to
the first near-miss of another size (TakeVec2, 16 bytes against 48), the later ones shifted by those sizes only.
What the one file needed:
- Vec3's +, - and * inline and never expanded (they return a Vec3): throwing until their copy is compiled after
  their first user, so BlendByHeight's and ProjectOut's calls store EH states, the later functions' don't (with
  throw() declarations ProjectOut drops to 66.7%).
- One more stand-in pair: MulMayThrow, ScaledDir's last v * s as a throwing call (it keeps the state-1 stores after
  its Set calls), besides the existing SetMayThrow, Scale/Cross and SetSlip/Ignore pairs.
- carmodel's inline *= and its normalise through Scale are MulAssign and NormalizeScaled; its CarWheel/CarBody
  views are the real Wheel and Car; CarSpec has carmodel's typed pointers.
- The start-up stubs and the local statics' guards were renumbered by VC6 (`_$E15`..`_$E24`, `$S14`, `$S16`,
  `$S23`): targets.tsv and symbols.tsv follow, matched by position and checked with their relocations.
- **VC6 orders equal-weight frame slots by its running symbol numbers**: one build of the merge flipped
  CloneSkinned's `new` temporaries (98%), and padding carobj.cpp alone with n one-line structs reproduced it for
  n = 3, 400 and 1200 but not for 0-2, 4-395 or 405-800 (build/exp/car/padtest.py). The final file matches.
**The car object's inline tail is open.** The original's (0x409310-0x40948F) is ostream<<, flush, ??_GWheel,
WheelMark(), ~WheelMark(), Set, ??_GCar, ~GVertex, GVertex(), the folded empty constructor and destructor; the
link now has ostream<<, flush, WheelMark(), ~WheelMark(), ??_GWheel, ??_GCar, the folded pair, ~GVertex, GVertex()
and an out-of-line copy constructor (identical-code folding then keeps it in place of vecmath's Copy, 0x4094B0).
Set's copy belongs to this object, not to vecmath (vecmath's main code starts with Set(x, y, z) at 0x409490 and
holds SRand, which nothing calls, so vecmath is /Ox code). A definition of Set after ScaledDir in a code section
of its own (`#pragma code_seg(".text")`: VC6 opens a second .text section there, placed in section-table order)
would reproduce its place, its out-of-line calls and its throwing-then-not behaviour; no ordinary inline form
does (every inline Set is expanded). Applied 23:05: Set now links between ??_GWheel and ??_GCar, SetMayThrow is
gone from car.cpp, no function changed. Also open: vec3.obj before it is 0x290 bytes short, so car.obj starts at
0x401AA0 in the link. **No merges remain.**

## The program's start and the vector module (2026-11-03 23:26)

- vec3.cpp is /Ox: one object 0x401000-0x401D2F (the lens flare's code, ??_GLensFlare, Vec3's +, - and * as inline
  copies, LenSq and GroundProbe in a code section of their own after Render). Linked, every function up to the car
  object is at its original address and car.obj starts at 0x401D30.
- The engine (scene3dge's UpdateWorld, the nodes, the 3DS loader) calls vecmath's Matrix::operator= (0x409700) and
  unary minus (0x4094D0): scene3dge.cpp declares them (operator=(const MathMatrix &), Neg()) for its out-of-line
  uses and keeps its inline ones where it expands them (UpdateWorld 52.8% -> 68.9%).
- vecmath.cpp is /Ox /Ob2 (SRand kept); 0x409390-0x40948F are car.cpp's.
- ICF (build/exp/icf): a COMDAT is never folded into an ordinary function (an inline copy stays beside an identical
  non-inline one); the surviving copy of an identical group depends on position, not on the names.
- Open in the car tail: the folded empty constructor/destructor (after GVertex's pair in the original; ours after
  ??_GCar), ??_GWheel before the WheelMark pair, and PhysicsStep's three copy-constructor calls (to vecmath's Copy
  in the original, an inline copy's out-of-line copy here: VC6's inline allowance runs out there).
- tools/matching/layoutdelta.py: what remains is drift from near-misses of another size and the runtime libraries'
  member order (libci's iostream objects 0xC3B0 later than the original's); 5.6% of ar.exe's code equal at the
  same address, 2.5% of d3d.vd's (build/link6/layoutdelta_*.txt).

## The libraries (2026-11-04)

The original was not linked from one list of objects. The game's own objects (vec3 … cdscan) were on the command line;
ALIBI (alibiimage … inffast, and its Track file alibiquat) and the 3DGE came from static libraries after them, the
3DGE in two: its core (nodes … frustum, /O2 /G6) and its loaders (pick, sceneloader3dge, sprites3dge, load3ds,
params3dge: /O2 /G6 /Oa, the libraries' option sets differ). linkbuild.py now builds alibi.lib, 3dge.lib and 3dgex.lib
(LIBRARIES; LINK /LIB from the matching objects) and gives them after the objects.

The evidence, all from the linked order against the original's:
- The linker pulls library members in the order their names were first referenced: one list of undefined names,
  the command-line objects' in object and symbol-table order, then the entry point (_WinMainCRTStartup), then each
  pulled member's own at the end; each library's search walks the list from the start; passes repeat until nothing
  is pulled. tools/matching/pullsim.py models it (and stands in a+b+... for one object made of several files); its
  order equals the real link's for every member with code.
- In the original, wincrt0 (the entry point's member) is pulled right after config.obj's atof and before alibiapp's
  __except_handler3: the entry is appended where the command-line objects end and ALIBI's begin.
- xtoa, strnicmp and stricmp come after the rest of LIBC, in the second pass: the game called itoa, ultoa, strnicmp and
  strcmpi by their old names (OLDNAMES aliases them to the underscore names on the first pass, LIBC supplies those on
  the second). gamemain, mainmenu (itoa), alibiwin (ultoa) and alibilstream (strcmpi) now do too.
- libci's iostream members come before LIBC's: the first object names libci first in its directives (vec3.cpp
  includes iostream.h; the compiler writes header pragmas before -defaultlib:LIBC).
- ALIBI's Track (alibiquat) sits after LIBC's first pass and before its second: only load3ds references it, and
  load3ds is a member of a later library, so ALIBI's search in the first pass does not need it yet.
- With ALIBI as a library, 70 of its members in a row come out in the original's order (all of PNG, JPEG and zlib).
- The XBM, XPM and XWD codecs are referenced by nothing; as members of their own they are not linked at all, so in
  the original they share an object with a codec that is.

Objects the pull order says were one file (merged so far: four):
- **bounds3dge.cpp** = lod3dge + bbox3dge + bounds3dge (8 of 8 byte-identical). DrawBox calls GVertex's constructor
  out of line and DrawSphere expands its vertex's: one type cannot give both (with GVertex's constructor inline
  anywhere in the file, even after DrawBox, VC6 builds DrawBox's static array through the vector constructor
  iterator), so DrawSphere's vertex is SVertex, GVertex's layout with an inline constructor.
- **nodes3dge.cpp** = string3dge + fatal3dge + nodes3dge + debugdraw3dge (29 of 30, LookAt's 95.8% as before). The
  original object starts with VC6's vector destructor and constructor iterators (0x45B110, 0x45B150): GVertex's
  inline destructor brings the first at its declaration, an inline constructor over a GVertex array the second
  (GVertexPair, inferred, unused). Vec3's assignment is written out (the debug axes' copies need it).
- Open, **the mesh trio** (mesh3dge, meshops3dge, meshweld3dge): as one file Mesh(int,int) must expand MeshVertex's
  constructor but call MeshFace's (not auto-inlined), ~Mesh expand the vertex destructor, CopyFrom call the vertex
  constructor (its copy follows CopyFrom, 0x45D590) and the weld call the vertex destructor and LitColour's
  assignment. Eleven variants (build/exp/merge3/mkmesh.py m1-m11: /Ob1 or /Ob2, the constructor inline in the class,
  plain after CopyFrom or inline after it, auto_inline off for the mesh part, inline_depth(0) for CopyFrom) give all
  but CopyFrom and the weld; VC6 expands both there where the original calls (its inline allowance, as in PhysicsStep).
- **alibiapp.cpp** = alibiapp + alibiwin + alibipixel (61 of 61): windows.h for all three, alibiapp's calls with the
  SDK's types; its console-title method becomes SetConsoleTitleA through windows.h's macro and calls
  ::SetConsoleTitleA. The window names call itoa (0x473130), not ultoa: a wrong symbols row had hidden it.
- **codecs.cpp** = the BMP, PPM, IFF, TGA, PCX, Cel, XBM, XPM, XWD and Sun raster codecs (28 of 40, as the ten
  files; two near-misses a little better). One declaration set; the PPM part is a `#pragma optimize("w", on)` region
  without /Oa, with its globals and __forceinline token reader inside it (an expanded body keeps the options of the
  region it is defined in: defined in the shared header, Ppm_Parse fell from 90.3% to 42.8%); the raster part is
  without /Oa but its RLE reader. The XBM, XPM and XWD codecs are linked again (59 vtables equal). PNG, GIF and JPEG
  stay files of their own (the order allows either). The object's surviving scalar deleting destructor is
  RasCodec's, at its original 0x437B50 (identical-code folding keeps the last of identical destructors).

Compiler facts found on the way:
- VC6's symbol table lists each function's new external names in reverse order of first use, function by function in
  code order (build/exp/libs/symorder.py), so matched code gives the original's reference order.
- VC6 emits the vector constructor/destructor iterators (??_H, ??_I) where it compiles an inline constructor or
  destructor over a member array of a class with one, which can be at the class's declaration.

Left in the runtime's order: LIBCI's ofstream.obj and LIBC's asin.obj are in the original only, referenced by no
code there. Their references came from functions the linker dropped: asin's right after mesh3dge's ceil in the list
(an engine function, /O2, unreferenced), ofstream's between two of car.obj's iostream references. (0x47285C,
"mbsdup" in analysis/crt_libc_check.tsv, is strdup: the same 43 bytes; its place matches.)

**libjpeg is /Ox, not /O2** (2026-11-04, tools/matching/objsize.py: each object's size in the link against the
original's, with what its near-misses explain). As members of a library its objects are pulled whole, and the
original keeps their unreferenced functions (jpeg_abort_decompress, jpeg_has_multiple_scans, jpeg_read_raw_data …):
compiled /O2 (/Gy) they were dropped by /OPT:REF, 0x5A0 bytes. All 41 files are /Ox with Visual C++ 5.0 SP3 now
(265 of 268 as before, data unchanged). The code section is now 0x270 short of the original's (0x810 before).

**Two wrong link targets found by size** (2026-11-04, objsize.py): game main built its sun and its second scene's
light with Light's constructor (0x460310, a point light) where the original calls DirLight's (0x460380, directional):
gamemain.cpp's light type carried DirLight's address but Light's name. It now builds `DirLight : Light` (lights3dge's
DirLight constructor linked again; lights3dge's size matches). Left: the original destroys the local light with
Light's destructor directly (3 calls to 0x420B70); here the unwind path calls a copy of DirLight's implicit
destructor (+0x10 in gamemain's tail). And the scene loader's PtrList::Remove: as a Remove different from the 3DS
loader's (the clears not in every branch) its two copies are not folded with the loader's (+0x70); with the loader's
form all four fold, but into the scene loader's copy, where the original keeps the loader's (0x4651E0), and the
scene loader's destructor loses one inline expansion (68.5% -> 58.6%). Which list removals the original expands
there (two of four) decides which instantiations the scene loader emits: the inline-allowance question again.

**VC6's inline allowance, first tests** (2026-11-04, build/exp/inline: gen.py and run.sh, /Ox). One inline function
of B statements called K times in a row from one caller: all expanded while the growth stays small; past that the
first expansions in code order are made and the rest stay calls. The allowance is a size, not a count: about 64
statements for small callers (B=4: 15 expanded, B=8: 8, B=16: 4, B=32: 2, with K=40), growing with the caller (K=80:
about 88-96, K=160: about 176), i.e. roughly the caller's own size. Nested (n_*: four members whose inline
destructors each loop over an inline removal, as the scene loader's lists): the last removals in code order are
expanded and the first stay calls (B=25: the two first-destroyed lists call). The original scene loader calls the
first and last and expands the middle two, so its body has more in play than this; next: reproduce it, then the mesh
trio's CopyFrom and weld.
The original scene loader's destructor calls Remove for its first list (materials, +0x38) and its last (cameras),
and expands the two between, as ours does; so it emitted Remove<Material> and Remove<Camera> copies too, and the
identical-code folding kept the 3DS loader's (0x4651E0) over them. Ours, given the same template, keeps the scene
loader's: the survivor rule is still unknown (not name order; perhaps the order the /OPT:REF walk reaches them); solved
below ("The scene loader's removals, solved").

**The scene loader's removals, solved** (2026-11-04 14:24, build/exp/slvar, build/exp/icf2, build/exp/inl4). The
scene loader's file now has the original's size (0x290) and its removal copies fold into the 3DS loader's at
0x4651E0. Three things were needed, each found by a sweep of compiled variants (pat.py prints which lists' removals
the deleting destructor calls):
- **The inline decision is size-driven but not monotone.** An abstract test (inl4: four template lists, each
  destructor looping over an inline removal of B statements) gives, by B: nothing called up to 10, then the 3rd, the
  1st, the 1st and 4th (B=16: the original's pattern), the 1st and 2nd, ... all four; an empty base destructor shifts
  the whole sequence. The rest of the file has no effect (100 unrelated inline functions, used or not, change
  nothing); FindLink's form has none either. The statements count as written: dead locals and `do { } while (0)`
  wrappers count, `((void)0)` and empty blocks do not.
- **Source forms with the same code but another size.** The 3DS loader's removal (clears in every branch) compiles
  to 0x4651E0 written plainly, with chained clears, with comma clears, as a link method, with an early return, as
  nested ifs, with a dead local, or with its clears in `do { ... } while (0)`; each moves the scene loader's pattern.
  With LoaderBase's empty destructor none gives the original's (first and last called, the middle two expanded);
  without it, the macro form does (as do 7-11 dead locals, 4-5 empty inline calls, two `if (0)` statements). The
  3DS loader's destructor needs the empty base destructor (without it the camera list's removal is expanded), so
  the scene loader's file declares LoaderBase without it and the 3DS loader's with it.
- **Identical-code folding's survivor.** It is not simply the first or last copy. Two objects on the command line,
  a{Material} and b{ObjectNode}: b's survives either way round; in a static library a's can survive; callers that
  fold (ua, ub) fold the other way from their callees; in the full link even the 3DS loader's discarded duplicate of
  the scene loader's deleting destructor changes the outcome. With load3ds.cpp /O2, declaring Material a class in the
  scene loader's file (another name for its copy) made the 3DS loader's copy survive; since load3ds.cpp is /Ox (below)
  the deciding thing is the 3DS loader's own Remove: in the macro form as well (both files' list template alike) its
  copy survives with either class key, written plainly the scene loader's does (build/exp/l3ox). So both files now
  write the clears as the macro would, and Material is a struct everywhere.
- The register difference of the expanded removals (the original moves the found link into ecx) is in every form;
  ??_GSceneLoader stays 68.5%.

**The mesh trio, the weld's casualties** (2026-11-04 14:39, build/exp/merge3: mkd.py, keyd.sh, d_*, e_*, p_*). In the original
the 2-int constructor expands the vertex constructor, ~Mesh drops the empty vertex destructor, CopyFrom calls the
vertex constructor (0x45D590, a plain copy right after it), and the weld's delete[] loops over calls to the empty
vertex destructor (0x409480) and calls the lit colour's assignment (0x409390). m5 (the constructor a plain function
after CopyFrom, /Ob2; the destructor declared only; auto_inline off for the mesh part) is wrong only in ~Mesh and
CopyFrom (53.1%). Defining the empty destructor anywhere (before, after the constructor, inline, after the weld)
fixes ~Mesh but the weld then expands it (91%); with the assignment inline too the weld expands both (44.5%), and
padding the inline callees with do-while(0) (32 combinations) changes nothing: the weld's allowance is far from
used up, so the original's weld had much more inline code or much less of its own (the skill's tells). Open.

**Game main's copies of TrackSection's and Scenery's deleting destructors** (2026-11-04, build/exp/vtemit, vtemit2; corrected 2026-11-04 14:49). The original's ??_GTrackSection (0x420A40) and ??_GScenery (0x420AF0) are plain scalar deleting destructors in game main's code tail, reached only through the vtables; sections and track have no tails (UploadTextures 0x40F940 runs into Sky's constructor 0x40F970). The vtables themselves (three entries each) are sections.obj's and track.obj's: the .rdata reads as separate files, each file's float constants in first-use order (sections: TrackSection's vtable 0x475A08, then Init's 0.01 and 0.025 and Place's 31337; height's eight; track: 0.01, Scenery's vtable, 0.025, 0.05; then traffic's). The same values occur twice (0.01 at 0x475A14 and 0x475A40, 0.025, 0.05): VC6 names a float constant after the literal as written (a 4-byte constant written as a double literal keeps the double's digits in its name, e.g. __real@4@3ffcaaaaaaaaaaaaa800 for 1/6), so two spellings of one value are two constants; reproducing which spelling each file used is a data-layout task of its own. Still unexplained: a file that defines a polymorphic class's constructor emits its vtable and deleting destructor (vtemit), and with the same name the linker keeps the first object's (vtemit2), so sections.obj's and track.obj's own copies should have stayed (ours do: +0x20 each); game main's would only win under another name (identical-code folding keeps the later object's on the command line). Open.

**load3ds.cpp is /Ox, not /O2** (2026-11-04 14:53, tools/matching/foldcheck.py). The original keeps the 3DS loader's five
identical Chunk_Walk wrappers (Container 0x462100, Keyframer 0x4632B0, ObjectTrack, LightTrack, CameraTrack) and
Chunk_Ignore (a bare ret, 0x463DB0) apart; built /O2 (/Gy) they were packaged functions and the linker folded them (the
five into one, Chunk_Ignore into the sprites' empty ~SpriteElem), 0x60 bytes. /Ox compiles the same code (77 of 84 as
before) without function-level COMDATs; the template copies stay COMDATs and still fold. foldcheck.py lists functions
the link folded that the original keeps apart: after this, none in ar.bin or d3d.vd. load3ds.obj's unexplained size
difference went from -0x5D to -0xD.
Game main's code tail (original 0x4207F0-0x420BDF, against ours): ..., SideTest, Vec2::operator= (ours: at the top of
the object), Dot, **??_GTrackSection**, operator/, Matrix::operator*=, **??_GScenery**, Lerp, ??_GLight (ours: last),
??1Light, SetRotation, ??_GSaveData (ours: plus ??1DirLight). The two foreign deleting destructors are interleaved with
game main's own inline copies in its order of first out-of-line use, so game main needed them at those points
(something it built or destroyed inline, with TrackSection's and Scenery's vtables); which identically coded copy
the linker then keeps is the open question above.

**d3d.vd's objects in the original's order** (2026-11-04 15:02, build/exp/vdit). The original's first bytes are the vector
destructor and constructor iterators (0x10001000, 0x10001040) and then vdexports' DllMain: d3d.vd's first object
emitted them at its top, as eight other vd files do (the header's vertex with Vec2 uv[2]); the linker keeps the first
object's copies. targets.tsv had those two rows, and the folded empty function at 0x10002000 (the end of vdclip's
range), under vdimmed.cpp, and linkbuild orders files by their lowest row: vdimmed was linked first and second.
vdexports.cpp now declares the vertex as the header would (an inline empty destructor declared before an inline empty
constructor: VC6 emits ??_I then ??_H at the declaration, the other order gives ??_H first), the iterator rows are
vdexports.cpp's (7 of 7) and the empty function's vdclip.cpp's. Every vd object now links in the original's order
(objorder.py d3d.vd; layoutdelta.known() no longer keys the file-local _$E stubs, which share names across files);
5.7% of d3d.vd's code is equal at its original address (2.5% before); what remains is near-miss sizes and LIBC's
member order.
Rule for targets.tsv: a row for a compiler-generated or folded copy belongs to the file whose copy the original
keeps (the first object that emits it, or the fold's survivor), or linkbuild's file order goes wrong.

**d3d.vd's engine library** (2026-11-04 15:09). In the original the driver's engine classes (vdplanes, vdstring, vdrsqrt,
vdbase, vdmatinv, vdlight, vdmaterial: 0x10015400-0x100160B0) come after LIBC's first-pass members (… tenpow
0x10015155-0x10015375), and LIBC's xtoa, ulldiv and ullrem come after them: a static library searched after LIBC, and
runtime functions only reached in the second pass. A library is searched after LIBC when a later object's directive
names it (the first object, vdexports, names LIBC and OLDNAMES; vdprim.cpp, the first to use the classes, now has
`#pragma comment(lib, "vd3dge")`, our name). linkbuild.py: LIBRARIES['d3d.vd'] = [('+vd3dge.lib', 'vdplanes.cpp')];
a leading + has link6.sh build the library without putting it on the command line (the linker finds it in the
current directory through the directive); data-only files stay out of libraries. pullsim.py: d3d.vd's entry
(__DllMainCRTStartup@12) and import libraries, and +name libraries searched after the default libraries.
Two more findings from the simulation: vdwindow.cpp called _itoa, which LIBC supplies in its first pass; called as
itoa (the old name, aliased by OLDNAMES) xtoa comes in the second pass with ulldiv and ullrem, as in the original
(the same tell as ar.bin's); and vdrsqrt would be pulled last (only vdlight refers to its table) where the original
has it right after the strings, adjacent to them: vdstring.cpp and vdrsqrt.cpp were one file (merged, 15 of 15; the
table's stubs are now _$E12/_$E11). The real link now gives every member from vdplanes to ullrem in the original's
order (objorder.py d3d.vd); 5.9% of d3d.vd's code at its original address.
Left before LIBC: the original has LIBCI's iostream members (ostream, ofstream, cout's initialisers, Iostream_init,
ios, filebuf, streambuf; 0x1000DE10-0x1000E6C1, 0x8B2 bytes) first, and no code refers to them: as ar.bin's ofstream
and asin, they came from a function the linker dropped, and the first object (vdexports) named libci (iostream.h's
directive) before LIBC. Ours links no LIBCI at all.

**The runtime's leftovers, the driver's link and the linker's folding** (2026-11-04 16:14).

- **Misreads in analysis/crt_libc_check.tsv** (identical bytes matched to another library member):
  - "??_Gofstream" (ar.bin 0x4654D7, d3d.vd 0x1000DEAF) is ostream_withassign's scalar deleting destructor: it calls
    ostream_withassign's destructor. Neither program links ofstream.obj.
  - ar.bin's "FrameUnwindFilter" (0x466D00) is ehvecdtr's own ArrayUnwindFilter.
  - ar.bin's "__fpclear" (0x4657B7) is iostrini's empty Iostream_init destructor.
  - d3d.vd's "__getdrives" (0x100160D0) is the RtlUnwind import stub.
  - d3d.vd 0x1001112B, not identified by the check, is closeall.obj's _fcloseall.

  The two empty functions are fold survivors: the original keeps ehvecdtr's and iostrini's copies, ours frame's and
  fpinit's (see the folding below).
- **ar.bin's runtime order is now the original's** (143 members). asin.obj had no caller: mesh3dge.cpp now has a stand-in
  for the dropped function that called it, right after WrapUV (ceil). asin is then pulled right after ceil, as at
  0x468200.
- **d3d.vd's runtime set is now the original's.**
  - **The stand-in:** vdexports.cpp includes iostream.h (its directive names libci before LIBC) and has a stand-in for
    a dropped function: cout, operator<<(const char *), then delete[] (build/exp/vdio).
  - **What it brings:** the old iostream members (ostream, iostrini, _ios, filebuf, streamb; 0x8B2 bytes), and with
    them the file and exception runtime the original has: 28 LIBC members, 21 imports. Every member the original has
    with code is linked.
  - **Size:** the code section is 86662 bytes against the original's 86710.
  - **Layout:** 7.0% of the code is at its original address (5.9% before).
- **d3d.vd's runtime order needs a library.**
  - **The original's order:** LIBC begins delete, fpinit, new, dllcrt0, onexit, exsup, exsup3, purevirt, ftol,
    crt0dat, then what the iostream members need. Only delete, the float marker and new come before the entry.
  - **Where the entry goes:** the real linker appends the implicit DLL entry after all command-line objects.
    - Our link: dllcrt0 follows ftol.
    - An explicit /ENTRY goes first, wherever it stands on the command line or in the response file.
    - An /entry directive in vdexports.obj still goes after all objects.
  - **So:** only vdexports.obj (and data) preceded the entry. The driver's other files came from a library searched
    before libci and LIBC.
  - **Simulation:** build/exp/vdio/sim2.py with h3.txt gives LIBCI and all of LIBC in the original's order (the
    misreads aside) with the library and two more dropped references:
    - SEH (__except_list, __except_handler3) between vdprim's _atexit and vddevice's __purecall;
    - a crt0dat name (errno, exit ...) between vddraw's __ftol and the iostream members' names.
  - **Grouping:** as library members, the files must be pulled in code order.
    - build/exp/vdio/parts.py finds 60 groupings into contiguous runs (vdimage, vdwindow and vdimgerr in a second
      library after it). [Corrected 2026-11-05: they have 1 to 4 members; one is a single member.]
    - Every grouping merges vdprim, vdfrustum, vdclip and vdstartup into one first member, pulled by DllMain's
      DeleteDevices.
    - Nothing in the binary chooses among them. /O2's string literals are COMDATs shared across files. A compiler
      copy of an inline function goes right after its first user, merged or not.
  - **Not done:** the grouping is a choice the binary doesn't make.
- **Fold survivors depend on every function section, unreferenced ones included.**
  - **Small test** (build/exp/icf3): two identical functions in a.obj and b.obj, k unreferenced functions in a third
    object. a's copy survived for k = 2, 5, 11-12, 18-20 and 26-27, b's otherwise. Renaming the copies or adding data
    symbols changes nothing.
  - **The sort:** LINK.EXE (6.00.8447) sorts the function sections with qsort, which is unstable, so the order of
    equal keys depends on all of them.
  - **Not Wine:** Wine's builtin qsort orders like the SP4 msvcrt.dll (build/exp/icf3/qt.c). A link with the SP4
    msvcrt.dll beside LINK.EXE gave the same map; the DLL is removed again.
    **Wrong (2026-11-06):** both runs used Wine's builtin msvcrt (Wine never loads the native one under that name).
    Microsoft's qsort orders equal keys differently; LINK.EXE now runs it (C:\LINKNAT, see "The import table").
  - **Full link:** the asin stand-in flipped two survivors elsewhere. The scene loader's Remove went back to the scene
    loader's copy (+0x70; the 14:29 form held only for that set of sections), and an empty function moved off
    alibiddraw.
  - **Consequence:** the survivors can only be matched once the sections are the original's, the dropped functions'
    stand-ins included. Do it last, by trying candidates in the real link (6 s each). The open "game main's copies
    of TrackSection's and Scenery's deleting destructors" is such a survivor.
  - **Check:** tools/matching/survivors.py lists fold groups whose shift differs from the function before them (10 in
    ar.bin; some are near-miss sizes inside an object).
- **Tracing the toolchain:** CrossOver's wine --cx-app drops WINEDEBUG. CX_DEBUGMSG=+relay with CX_LOG=<file> traces
  it.

**PhysicsStep's copies, narrowed** (2026-11-04 16:24, build/exp/vcopy).

- **The original's calls:** five calls to 0x4094B0 (vecmath's Copy, an ordinary function among ordinary ones), from
  two places:
  - PhysicsStep's by-value arguments: ScaledDir's vel, DebugDrawLine's fn and vn (0x4037C5, 0x403B40, 0x403B87);
  - game main, twice (0x41995B, 0x419976).

  Ours make the same three calls to car.obj's out-of-line copy of its inline copy constructor, a COMDAT in car's tail.
- **Ruled out:**
  - **vecmath defining the copy constructor out of line:** the link fails with LNK2005 (car.obj's COMDAT against
    vecmath.obj's ordinary definition).
  - **car.cpp declaring it non-inline:** six functions stop matching. They expand it: copies of locals (ScaledDir's
    Vec3 v(dir), DebugDraw's p0/p1, CarModel_Prepare's t, CarSpec_Build's off) and returns by value
    (BlendByHeight 98.1% -> 59.0%, CarLightPos). PhysicsStep itself still matches that way.
- **What the original shows:** car.cpp's copy constructor was inline, and the original resolved those three
  budget-limited calls to vecmath's function without keeping car's copy.
- **What vecmath is:** /Ox; SRand (0x409A60) has no caller and is kept.
- **Also ruled out, COMDAT selection:** vecmath.obj given its own out-of-line copy of the inline copy constructor
  (inline_depth(0) around a by-value call; build/exp/vcopy/v2.cpp). The link keeps car.obj's copy, the first seen.
- **Open:** how the original resolved the calls.

**The mesh trio merged** (2026-11-04 16:49, build/exp/merge3: mkw.py, mkwd.py, mkwp.py; the final variant fin1/merged.cpp).
mesh3dge.cpp now holds the three files (rows moved; the start-up stubs renumbered: meshops' _$E4/5/7/8 are
_$E6/7/9/10, the weld's _$E2-5 are _$E12-15, symbols.tsv's too). 23 of 24 rows byte-identical as before; CopyFrom
stays at its register near-miss (59.7%). The object links as one 3DGE member before matrix3dge, as in the original.

- **The original's calls are VC6's inline allowance.**
  - CopyFrom's `new MeshVertex[n]` expands the vector constructor iterator but calls the constructor (0x45D590,
    emitted right after CopyFrom).
  - The weld's `*d = *s` expands pos's and normal's Vec3 assignments but calls the lit colour's.
  - The weld's `delete[] verts` expands the iterator's loop but calls the empty destructor.
  - Mesh(int, int) and ~Mesh expand both. ~Mesh's dead `mov ecx,[eax-4]; dec ecx` is the emptied loop.
- **An empty inline function never loses its expansion.** With the destructor written `{}`, padding the weld only
  made the iterator a call (13-18 statements) or left everything expanded. The destructor loses only when written
  with statements that compile to nothing: four `do { } while (0)`.
- **Weight in an inline helper inside the caller spends the caller's allowance.**
  - The weld's snap loop as an inline helper with 6 such statements gives the original's calls. The window is 4-8
    with the constructor at 3-4, and 7-12 with it at 0.
  - In CopyFrom, a helper before the copy needs 59-67 of them with the constructor at 4 statements.
  - Lighter constructors lose only after the Extent/Box/Vec3 assignment chain at the copy's end. A constructor of
    20-32 statements is a call in CopyFrom on its own, but then the weld can't expand it at all.
  - Earlier tries failed:
    - padding the casualties by one statement each;
    - a padded explicit Extent assignment (after the copy in code order);
    - dead locals in the snap helper, which changed nothing at 80. That was while the destructor was empty and the
      colour's assignment out of line, so it shows nothing about dead locals.

**A lead for d3d.vd's library: voodoo.vd** (2026-11-04 16:50). The game folder has two more drivers. A coarse probe searched each
file's first function in them, 12 bytes without high address bytes.
- **soft.vd:** shares nothing.
- **voodoo.vd shares:** vdexports (the iterators), vdprim, vdfrustum, vdclip, vdstartup, vdframe, vddraw, vdrstate,
  vdsprite, the ALIBI image files (vdimage, vdwindow, vdimgerr) and every engine-library member.
- **D3D-only:** vdutil, vdenum, vddevice, vdstate, vdimmed.

So the driver's generic code was probably a library shared by both DLLs, which fits d3d.vd's runtime order (only
vdexports on the command line). voodoo.vd's own order of the shared files, with which of them it has, could fix the
member boundaries that d3d.vd alone leaves open (60 groupings). Checked per function below: it can't.

**voodoo.vd, checked per function** (2026-11-05 07:19). build/exp/voodoo/find.py searches every d3d.vd function in
voodoo.vd's code: relocated fields and rel32 call operands are wildcards; results in hits.tsv.
- **Whole and unchanged:** vdfrustum (9/9, one block at 0x10002A90), vdimage and vdwindow (0x100098D0-0x1000A1F3).
- **Partly:** vdframe (17 of 24, one moved behind the others), a few short functions of vddraw, vdimmed and vdsprite.
- **Different from the first bytes on** (build/exp/voodoo/fuzzy.py): the large functions of vdprim, vdclip,
  vdstartup, vddraw, vdrstate and vdsprite.
- **Order:** vdsprite's DrawFan sits at 0x10001740, vdprim's last function after vdfrustum.

So voodoo.vd was built from edited copies of the generic files, not from the same objects. It can't choose among
the 60 groupings. The probe's "shares" above was too coarse.

**d3d.vd's data: one object, and VC6's .bss order** (2026-11-05 07:19).

**The original's .bss**, labelled by the files whose code refers to each address (build/exp/voodoo/dataowners.py),
runs in these blocks:
1. vdexports' three globals (0x100274D8).
2. One interleaved block, 0x100274E8-0x1002C28F.
3. vdwindow's globals.
4. The first runtime part.
5. The engine library (vd3dge).
6. ClipLine's statics (0x10042C20).
7. LIBC's commons.

**The big block is one object.**
- **Pinned statics:** it holds guard flags of function-local statics (DrawLines 0x100274E8, DrawTriFan, DrawLineStrip,
  DrawPoints, DrawTriStrip; tested and set in the function) and the local statics of vddraw (FillRect, DrawLine,
  AddTriangle) and vdsprite (DrawSprite). These belong to their function's object for certain, and they interleave.
- **Globals in the same block:** used only by vdstartup (g_dev_list, g_window_mode), vddevice (g_open_count,
  g_texmgr), vdenum/vddevice (caps, the DLL handle), vdstate, vdframe and vdrstate.
- **Initialised data agrees:** one block of globals of vddevice, vddraw, vdrstate, vdframe and vdstate comes before
  vdutil's strings, then vdenum's, then vddevice's. That is one object's .data followed by its string literals in
  code order.
- **Conclusion:** the 13 body files, vdprim to vdsprite, were one translation unit: parts.py's single-member grouping.
  The alternative would be every global defined in the vddraw..vdsprite part and declared extern elsewhere.

**ClipLine's statics are commons.**
- VC6 emits the local statics of an inline function as common symbols (build/exp/bssorder/e.cpp: section 0, value
  = size, guard ??_B...@51). The linker allocates commons after every object's .bss.
- ClipLine itself is an ordinary function in vdclip's place. Its dist, in and guarded vertex belong to an inline
  helper expanded inside it.
- The engine library's ??_B guard (0x10042A80) is a common for the same reason. (Corrected 2026-11-16: it is
  vdmatinv's own .bss, a file-local helper's guard; see "The guard at 0x10042A80".)

**VC6's .bss order is a sort by a key of the name** (build/exp/bssorder; *.order.txt are the observed orders).
- **.bss:** globals, file statics and local statics come in an order that doesn't depend on definition order,
  function order or other symbols in the file. Permuted definitions (f/g) and 25 unrelated functions calling 25 externs (rg2) give the
  same order, and a subset keeps its relative order (rg3).
- **.data is in definition order** (rgd.cpp).
- **The earlier test was misleading:** sequential names (gA, gB ...) happen to sort in definition order.
- **Identified (2026-11-05 07:37): the key is a hash bucket.** The rule:
  - **The hash:** C1XX's identifier hash, `h = 4h + (h >> 4) + c` over the bytes, 32-bit (the loop at C1XX.DLL
    0x104084AF; found by searching the front end for byte loops with a shift).
  - **The bucket:** h folded to 16 bits, `(h >> 16) ^ (h & 0xFFFF)`, then `& 0x3FF`. The .bss is laid out bucket by
    bucket, ascending.
  - **What is hashed:** the identifier, for globals and file statics; the decorated name without its leading `_`,
    for function-local statics and their guards (`?x9@?1??f4@@YAHXZ@4HA`).
  - **Within a bucket:** the symbol declared later comes first, counting the first declaration (an `extern`
    counts: tie1/tie2.cpp).
  - **How it was found:** compiling the 2-character set in reversed definition order exposed same-bucket pairs (they
    swap). Those collisions (`nq`=`qd`, `Qq`=`Ua`=`a0`) ruled out every add-or-xor guess and pointed at a shift-in.
  - **Checks:** every test set (12 sets, about 1,500 names) has zero exceptions. tools/matching/bssorder.py check:
    366 of 374 neighbouring pairs in both builds' objects. The 8 others are VC5 C objects (zlib, the JPEG glue: another
    rule) and two objalias.py aliases.
- **Use:** tools/matching/bssorder.py orig <module> <obj> lists an object's .bss in the original's order with each
  name's bucket. Names whose bucket falls below the previous one must change; `fit` finds variants for a bucket
  range. Data ownership (merged objects) has to be settled first, since the order is per object.
- **Scale and method** (2026-11-05 07:40): about 157 of ar.bin's 276 and 61 of d3d.vd's 113 known .bss variables are outside
  their object's longest in-bucket-order run (load3ds 19/30, gamemain 36/51, mainmenu 16/21, vddevice 13/20).
  - `plan`'s generated variants (another prefix, joined or camel-case words, suffixes) can't order load3ds' 30 names.
  - The hash keeps only the last ~16 characters, the bucket mostly the last ~13, and a suffix moves it by tens of
    buckets at most.
  - So the large objects need rewordings chosen by hand, which plan should take as input.
- **Why it matters:** ar.bin's objects have the same problem (load3ds' globals shift by different amounts), so every
  object with several uninitialised variables needs it for bit-for-bit data. Names are this decompilation's own, so
  choosing them to give the original's buckets is fair, as with the statement forms.

**d3d.vd's body merged into one file, step by step** (from 2026-11-05 07:52). matching/vdbody.cpp collects the 13 body files in
the original's order (build/exp/vdmerge: mk1.py ... generate each step, cmpvd.py compiles and compares every row of
the merged files with the start-up stubs mapped by order, install.py moves the rows and renumbers the stubs and the
local statics' guards in targets.tsv and symbols_vd.tsv).
- **Step 1: vdprim, vdfrustum, vdclip, vdstartup.** 55 of 59 rows match, as before.
  - One declaration per type: Vec2's empty constructor and destructor inline (vdclip's; vdprim's out-of-line pair
    drops ClipLine to 82%), vdclip's vertex layout, vdprim's pool with vdclip's Grow and Alloc.
  - The object's sections from the first start-up stub on are in the original's order. Before them stand the
    vertex's vector deleting destructor (unreferenced: the original's pool destructor calls the iterator itself) and
    Vec2's destructor copy (one of the identical empty functions the linker folds; survivors last).
- **Shared declarations found so far:** the files' padded stand-ins are views of one header's classes. vddevice's
  DeviceBase has a member function named Vertex, which is why the drawing files write ::Vertex. vdstartup's
  DeleteAll (head tested first) serves vdenum and vddevice, which never call it.
- **Steps 2-4 (2026-11-05 07:59): vdutil and vdenum, vddevice, vdstate.** 107 of 113 rows match, as before; installed.
  - The Windows and DirectX headers go first.
  - The records are vdenum's DevRec and DrvRec; the other files only had padded views.
  - String gets every member any file declared.
  - The device is vdstate's DeviceBase and Device, a superset of vddevice's: the window, statistics and material
    fields and its helpers.
  - The device part names the surfaces through vdstate's g_surface array (it had g_primary and g_back, which objalias
    aliased).
  - The depth comparison is vdenum's DepthsMatch, through DevRec::FindMode. vddevice's own inline copy compiled the
    same.
  - **VC6 quirk:** a class-type global redeclared `extern` after its definition in the same file gets a second set of
    start-up stubs (a second construction). vddevice's `extern Mode g_window_mode;` did that; such redeclarations must
    go.
- **Step 5, vdframe: done** (2026-11-05 08:25; build/exp/vdmerge/mk5.py, s5a). 129 of 137 rows match, as before, at the
  first try with the shape below: Matrix plain (member functions only), MatrixV : Matrix with what vdframe's Matrix
  had (empty constructor and destructor, diagonal and array constructors, the copy through operator=), MathMatrix and
  RowMatrix derived from MatrixV, Product::Of returning MatrixV (SetPerspective's local a MatrixV); the corners a plain
  Point2 with a Point2C to construct one. The matrix and corner globals moved from vddata.cpp into vdbody. After the
  link the body from 0x100063A0 to 0x10007950 sits at a constant -0x50 (6.7% of the code in place, as before).
  The analysis before it:
  - **Type conflicts:**
    - The camera matrices and g_vp_min/g_vp_max have no start-up code in the original, so their types had no user
      constructor or destructor. VC6 emits stubs even for empty inline ones, like the "objects nothing refers to".
      vddata.cpp defines them with plain types in an object of its own, which the data says is wrong.
    - vdframe's Matrix has inline constructors, a destructor and an operator= its tuned functions depend on: Product's
      copy-out and Ortho's RowMatrix.
    - Its screen-point Vec2 (x, y, with a constructor) is another type than the texture coordinates' Vec2 (u, v), so
      one of them must be renamed.
  - **Mechanical parts:**
    - Its views of the pool and the alpha list become the real types, with Rewind, Clear and Draw added.
    - Its extern class-type globals (pool, alpha list, window mode, fog) must go.
    - Its Vec3 adds operator- (out of line) to vdfrustum's.
  - **Likely shape:** plain Matrix and point types, with the constructors in derived calculation types (as MathMatrix
    already is), then re-tune vdframe's functions.
- **Steps 6-8, vddraw, vdrstate, vdimmed** (2026-11-05 08:30-08:45; mk6.py, mk7.py, mk8.py). 175 of 187 rows match.
  - vddraw: the vertex's colour is a Vec3; the texture pair keeps a hand-written operator= (the implicit one drops
    DrawMesh to 84.5%, DrawFan to 97.8%).
  - vdimmed: Vec3::operator+ out of line after DrawTriangles (inline, DrawTriangles spends its budget otherwise: 82.6%);
    DrawMesh's sum written out (98.9%, was 98.6%).
  - **Vec2's constructor, again.** Its static single vertices (ClipLine, DrawPoints, DrawLineStrip's last point,
    DrawTriFan's centre) construct nothing in the original, while arrays (the pool, DrawLines) pass 0x1000B390 to the
    iterator and DrawLineStrip calls 0x1000B390 for each segment vertex. Inline in the class (s8f, installed) or
    declared and defined inline before DrawPoints (s8d) both give the code; out of line breaks the statics. Its copy
    then follows the pool's initialiser (0x10001410), which the original doesn't have: 5.1% in place.
  - **Folding never mixes kinds:** in our links' 80 fold groups (both modules) no group has an inline copy and a plain
    function together. The segment vertex's constructor must be a plain function (inline, DrawTriStrip falls to 59%),
    so the original's Vec2 constructor, folded with it at 0x1000B390, was a plain function too, and its static single
    vertices of a type that constructs nothing (as LineVertex was for ClipLine, 2026-11-05 08:08). To settle with the
    fold survivors at the end (build/exp/vdmerge s8d, s8f, s8g; the v9 notes below).
- **Step 9, vdsprite: the body is one file** (2026-11-05 08:55; mk9.py, s9l). 185 of 199 rows match, as before.
  - DrawSprite expands what the other parts call and calls what they expand. Inline for everyone, the pool's Grow and
    AlphaList::Add are expanded by ClipPolygon, DrawMesh, DrawTriangles, DrawTriStrip and DrawPolygon too, which the
    original calls (0x10001D10, 0x10009880). So the original's budget in those five ran out before them, or DrawSprite
    used other inline helpers. Here: twins (AllocS, GrowS, AddBlockS, AddS) for DrawSprite only.
  - The pool's Rewind is a call in DrawSprite and expanded in Frame: a plain function after DrawSprite (0x1000D540),
    Frame writes the statements out.
  - DrawSprite constructs each new vertex by a call (0x1000B390): `new SegVertex[...]` in GrowS. An explicit inline
    `Vertex() {}` changes nothing; plain vertices for DrawLineStrip's segment drop it to 88.8%.
  - **The link:** 8 objects; 5.3% of the code at the original address. The parts shift by -0x70 to +0x130: near-miss
    sizes, inline copies placed by first use, fold survivors (Vec2's constructor copy at 0x10001410).
  - **Still apart from the body:** the face colour and normal (vddata.cpp; Vec3 needs Matrix's plain/derived split).
- **The library link** (2026-11-05 08:50): linkbuild.py puts vdbody.obj in vdbody.lib and the image files in
  vdimage.lib, both on the command line, searched before libci and LIBC. The image files and libci's members up to
  dllcrt0 then form one run at -0x30 (74 symbols; six runs as objects). LIBC's later members are still pulled in
  another order (purevirt and ftol -0x200, exsup +0x4E0, crt0dat +0x1771): the simulation needed the original body to
  refer to SEH names and a crt0dat name, which ours doesn't.
- **The body's .bss order** (2026-11-05 08:55): bssorder.py planfixed (local statics, guards and file statics fixed
  at the bucket their decorated name's last characters give) finds 61 renames, 1 tie and 12 violations among 95
  symbols with known addresses (9 more without). A violation is a pair no global rename can order, e.g. DrawSprite's
  corner arrays `uv` (bucket 694) before `p` (649), both statics whose buckets come from the function's signature
  and their type. So some statics' types (or signatures) differ from the original's: settle those first.
- **Vec3 split, the body's data complete** (2026-11-05 10:05, mk12.py t12i): Vec3 plain, Vec3V : Vec3 with the
  constructors, destructor and both hand-written assignments; struct members plain but the clip plane's normal;
  DrawTriStrip writes its clip count out (the extra empty base construction of each Vec3V seems to cost inline
  budget: ProjectPolygon became a call). g_face_color and g_face_normal are vdbody's; vddata.cpp is gone.
- **The body's .bss: what a design must reproduce** (2026-11-05 10:15). 102 items (95 with known addresses, the seven
  1-byte empty-class globals unknown), one ascending sweep of buckets.
  - **A 4,096-byte block nobody refers to** at 0x1002A958-0x1002B957, right after DrawLine's static line[2] (no code
    or data relocation points into it): an unreferenced variable of the original (128 D3DTLVERTEX: perhaps a larger
    static buffer). The design needs a 4 KB item there.
  - **The seven 1-byte globals** must each sit in a padding gap (3-8 bytes after a guard or before an aligned item:
    0x100274E9, 0x10027568, 0x1002B97D, 0x1002B989, 0x1002BCE5, 0x1002BE79, 0x1002BED9, 0x1002BF64 ...) so nothing
    moves; their buckets must put them there.
  - **The guards can be steered without code changes:** the counter by where GrowS (a twin of ours, a `new T[n]`
    consumer) is defined, the scope by braces or blocks around existing statements. One design found: GrowS before
    FillRect (+1 for every guard) and +8 scopes (DrawTriFan +2, DrawLineStrip +2, DrawTriStrip +3, FillRect +1) gives
    39, 239, 453, 531, 836, 873 in the original's order (DrawLines first). The other ~96 names then need buckets in
    the gaps (e.g. 38 items between 39 and 239, 38 after 873): bssorder.py planfixed with a hand-written vocabulary of
    natural names per variable, not its generated suffixes.
- **Correction (2026-11-05 09:40): local statics are renamable, and the guards can't fix the counter.**
  - A local static's own name (the decorated name's first part) moves its bucket widely; only the guards (`_?$S<n>`)
    are tied to the file: the $E/$S counter, the scope number and the function's signature.
  - Counter consumers measured (small tests): each guarded static and its destructor stub; each global with start-up
    code (5); a `new T[n]` of a class with constructor and destructor (1, where the function is defined). Scope
    numbers: 1 at the top, an `if ... return;` +2, braces +1 more, a loop or a bare block +1.
  - The five immediate-mode guards came out in the original's order once ClipLine's statics were in an inline helper
    and the GrowS twin moved (321, 477, 624, 900, 903). That was a coincidence: the original's first .bss item can't
    have bucket 321. With about 100 variables of natural names, the buckets spread evenly in address order, so item
    k sits near bucket 10k; P(no name below 321) is about 1e-15. Expected guard buckets by rank: DrawLines ~0-60,
    DrawTriFan ~380-480, DrawLineStrip ~410-510, DrawPoints ~540-640, DrawTriStrip ~580-680, FillRect ~600-700.
    No common counter offset with our scopes fits them.
  - **So:** the original's guard numbers and scopes can't be recovered from the order (two free parameters per guard,
    every other name free); any order can be built, the original's names can't be known. Do the body's .bss when its
    data is final (the face colour and normal, the nine 1-byte globals of unknown address), by choosing scopes and
    natural names that give an even spread, with bssorder.py planfixed (it renames local statics too).
  - The two changes stay for their own evidence: ClipLine's statics in an inline helper (the original's commons and
    its destructor registration folded with an inline copy; 7.1% of the code at the original address, 4.9%
    before) and GrowS defined before DrawSprite (no counter number taken early).
- **The body's .bss done: two runs, natural names** (2026-11-05 12:09).
  - **VC6 C++ lays .bss out in two runs** (build/exp/bssorder/tail_cpp.cpp, tail_mix.cpp): first the uninitialised
    variables in hash-bucket order, then the zero-initialised globals (`int g_x = 0;`, also `float = 0`, `char x[1] = ""`)
    in definition order. (In C, uninitialised globals are commons: tail_c.c.)
  - **The original's second run** starts at 0x1002BEDC, right after FillRect's guard: g_ddraw_dll, g_coop_hwnd, g_dd,
    the surfaces, z-buffer, clipper, Direct3D, the devices, the viewport ... g_fan: the device's objects in the order
    they are created, which no hash gives. Its four gaps are zero-initialised ints nothing refers to; g_empty
    (0x1002BF68) is one of the run (moved from vdwindow.cpp). One block of `= 0` definitions before the first part
    reproduces it (mk14.py).
  - **The first run** (0x100274E8-0x1002BED8, 68 items with the 4 KB block and the objects) needs names in bucket order.
    Alignment in an object's .bss: DD items 4, DQ 8, DB items by size (8 from 8 bytes, else 4, 2, 1); checked 102 of 102.
    Gaps the alignment doesn't explain hold the seven objects nothing refers to: 0x10027568 and 0x10027794 need one,
    0x1002BE7C needs a four-byte one (before AddTriangle's out); the other four sit in slack bytes.
  - **Names:** natural names alone looked impossible (each variable would need ~150 names of distinct buckets), but a
    per-variable vocabulary (tools/matching/bssvocab_vd.py: word slots and whole phrases, a few dozen to a few hundred
    names each) with a DP over the items in address order (tools/matching/bssnames.py) finds an order once the
    guards are flexible: GrowS's position (its new SegVertex[n] takes a counter number: before FillRect, +1 for every
    guard) and the early returns before the statics (scope = 1 + 2 per if + 1 per braced body).
  - **Two traps:** MSVC encodes numbers 1-10 as '0'-'9' and larger ones as hex letters A-P with '@' (scope 11 is
    `?L@`); a local static's decorated name carries its scope, so changing a guard's scope moves its statics' buckets
    too. tools/matching/bssscopes.py chooses each function's scope for its guard and statics together.
  - **Result:** analysis/bss_plan_vd.tsv, mk15.py (t15b): 61 renames, no meaningless suffix; tools/matching/bsscheck.py
    108 of 108 at the original's addresses; every row as before.
- **ar.bin's .bss, first pass** (2026-11-05 12:23).
  - **The pattern holds in ar.bin:** an object's hash run (local statics, guards, class objects, some globals),
    then a zero-initialised run in definition order whose order reads as written (settings grouped, images listed).
    The intro (13 globals) and the main menu (20) are pure zero-initialised runs; the front-end timer's object holds
    g_fe_pointer and g_fe_timer (its start-up stubs are fetimer's, so the pointer frames were defined there too).
  - **The world files were one object.** tools/matching/bssowners.py ar.bin lists every known .bss symbol with its
    object: 0x49CDB0-0x5B4C35 interleaves the statics and guards of GameMain, Hud_DrawMap, Rain::Render,
    TrackLimiter::DebugDraw, DebugDrawNearest and DebugDrawLanes with globals of game, traffic, trackgeo, height
    and timer. An object's .bss is one contribution and statics belong to their function's object, so game, timer,
    limiter, the world files (sections ... collide) and gamemain were one translation unit. The code agrees:
    0x40BB30-0x420BC0 is contiguous, with sections' and track's functions in gamemain's tail (inline copies of one
    object). The earlier reading ("inline-tail artefacts", separate objects) was wrong for this group.
    Its zero-initialised run is 0x5B4B6C-0x5B4C35, holding globals our build defines in traffic, game and height.
  - **Next:** merge that group into one file (as d3d.vd's body), then its .bss with bssnames/bssscopes made
    module-independent (today their constants are the body's).
- **The libraries' .data: the game's .bss at the original addresses** (2026-11-06 07:12; build/exp/alibisplit/split.py,
  build/exp/lsdata, build/exp/wbss/datamap.py).
  - **ALIBI's object base and application file were split differently.** The original's .data from 0x481A98: the
    copyright banner (0x5C) and the seed, the object base's literals ("No errors have occured.", "I", "k"), then "L",
    "Alibi v1.10", the DirectX DLL names and "Win32S/Win32/WinNT", then the system palette (0x481BA0), an unreferenced
    512-byte table (0x481EA0), the three window class prefixes and the window functions' literals. An object's
    initialised globals precede its literals, so the palette starts the second object: alibiobject.cpp now holds
    0x42BC30-0x42C4FF (with Cmd_NextToken .. AppInfo::Exit and g_module_path/g_cmdline), alibiapp.cpp the windows and
    pixel converters. Their .bss agrees (0x5B4E24-0x5B4F2F, then 0x5B4F30-0x5B4F53).
  - **alibilstream:** the password before the stream header (a char array), the two "the lstream header" literals 24
    bytes each ("the lstream header\08\08").
  - **Now:** 0x47B0C0-0x5B4D18 one run at shift 0 (all .data and the game's .bss). Left in .bss: the ALIBI objects'
    own order (alibiimage, alibiobject, alibiapp, mouse, joy, key, ddraw) and six sound variables at 0x5D4840.
- **All of .data and .bss at the original addresses** (2026-11-06 08:06; build/exp/sndinl, build/exp/abss: table.py
  lists an object's .bss in the original's order with sizes, gaps and buckets, refs.py what refers to an address
  range, gen.py/nodes.py/l3dp.py/dp.py search names and scopes, apply*.py made each change). layoutdelta.py ar.bin 0003:
  0x47B0C0-0x5D4850 one run at shift 0, 345 symbols (to the end of the sound commons).
  - **The sound commons were an inline function's statics.** In the original LoadWav, CreateBuffer, FillBuffer, the
    stream's destructor and SoundRec::SetVolume sit at the end of the sound object in the order of their first
    unexpanded call: all five are out-of-line copies of inline members. FillBuffer's statics (the Lock outputs and
    the result) are commons, placed after every object's .bss (right after the JPEG glue's jmp_buf common, in the
    original's order). With Sound::Load calling Open (LoadWav expanded once) Sound::Load matches (was 96.4%), and the
    stream destructor 0x42E930 is emitted (the last game function without a source besides compress2); a local for
    DirectSoundCreate's result keeps Sound(name)'s budget (otherwise it expands its first LoadWav).
  - **Rules used** (build/exp/abss/t1, sc): VC6 C++ zero-initialised globals (int, pointer, float, `= {0}` arrays
    and PODs, file statics too) form the second run in definition order; structs with constructors can't, so they
    stay in the hashed run. Struct items are 8-aligned by size, char and int arrays 4. A function's statics share
    one guard per scope; the scope rises by 1 for a braced early return (`if (!dev) { return; }`) or a bare block,
    by 2 for an else block holding the body. The VC5-compiled glue (pngglue, jpegglue) also puts zero-initialised
    globals in definition order. /Gf puts "" in a .bss COMDAT (`??_C@_00A@?$AA@`), other literals in .data COMDATs.
  - **Per object** (renames and zero-initialisers only; no code changed, every row as before):
    alibiimage, alibiobject, alibiapp, alibimouse, alibikey, alibiddraw, alibilstream, codecs (PPM's state in
    definition order: zero-initialised), neuquant (12 renames), pngglue, jpegglue (all zero-initialised), nodes3dge
    (Material is 0x40: every `new Material` pushes 0x40; 13 items, two scopes raised), scene3dge, camera3dge,
    bounds3dge (DrawSphere's body in an else block), sprites3dge, load3ds (16 hashed with 13 renames, then 15 scalars
    zero-initialised).
  - **Unreferenced .bss** filled by placeholders (g_unused_<address>; nothing in the code or data refers to them):
    alibiobject 4 bytes (0x5B4F28), alibikey 0x104 + 4 + 4 (0x5B4F94, 0x5B5298, 0x5B52B0), alibilstream 4 (0x5B964C),
    codecs 12 (0x5B9754), nodes3dge 4 + 16 + 8 + 8, pick 24 (its two empty start-up objects aren't referenced
    either), load3ds 0x30 + 4. nodes3dge's start-up object is 4 bytes (an int member).
  - **The empty string at 0x5D4354 is load3ds's and LIBCI's.** load3ds's `g_log` was never written: the unnamed
    handlers' name and `cout << g_log` are "", and LIBCI's ostrchar pushes the same address. load3ds is compiled
    with /Gf: its "" is a .bss COMDAT, the copy the linker keeps (load3ds precedes ostrchar), so LIBCI's .rdata
    copy is discarded. Its .data literals (COMDATs now) still land at shift 0.
  - **Next in this section:** the read-only section (layoutdelta.py ar.bin 0002): the import address table's order
    differs first (gdi32, kernel32, user32 entries shifted), then .rdata's 0x530 shortfall.
- **.rdata at the original addresses but for the import table and one constant** (2026-11-06 08:31; build/exp/abss:
  guids.py, mkguids.py, rdiff.py, ralign.py, who.py, near.py; fc/ and fl/ hold the constant tests). layoutdelta.py ar.bin
  0002: 0x4751D0-0x475C0C and 0x476124-0x4773C0 at shift 0; only mainmenu's g_car_pics (+4) and the IAT differ.
  - **The 0x530 shortfall was DirectX's GUIDs.** The original's .rdata holds 95 GUIDs at 0x476268-0x476857, inside
    alibiobject's .rdata (after its vtable, before its __try scope table): DirectDraw's 16 then DirectInput's 79 in
    DirectX 7 header order, as `#define INITGUID` with ddraw.h and dinput.h gives them. We took the 12 used ones
    from dxguid.lib (0xC0 bytes at the end): 0x5F0 - 0xC0 = 0x530. alibiobject.cpp now defines all 95 (values
    from ar.bin; VC6 header names where they exist, g_guid_<address> for DirectX 7's own) and no dxguid member is
    linked. The Rich header agrees: 12 fewer unmarked objects (ours 77, the original 65).
  - **Float constants are COMDATs named by how they were computed, not only by value.** `x * 0.01f` uses
    `__real@4@3ff8a3d70a0000000000`; `x / 100.0f` becomes a multiplication by the reciprocal computed in extended
    precision, `__real@4@3ff8a3d70a3d70a3d800`, the same four bytes under another name. So a value the original's
    .rdata has twice is a literal and a division's reciprocal (the reciprocal only ever feeds `fmul`; the literal
    also `fadd`/`fsub`/`fdivr`/`fcomp`). Found that way: TrackSection::Init and Chunk_Transparency (`/ 100.0f`),
    Track_Build (`/ 20.0f`, `/ 40.0f`), Hud_CourseMap (`/ 40.0f` twice), ControlMouse (`/ 10.0f`), GameMain's verge
    slope (`/ 20.0f`) and damage (`/ 5.0f`), Sparks::Update (`/ 20.0f`), Dust::Init (`/ 1000.0f`).
  - **VC6 folds constant products unless parenthesised.** `x * 0.025f * 0.6f` and `x / 40.0f * 0.6f` become one
    product with a constant of their own; `(x / 40.0f) * 0.6f` keeps two (Hud_CourseMap). `-x * 0.99f + x` folds to
    `x * 0.0099983`; `(up.x - x) * 0.99f + x` keeps fchs/fmul/fadd (ProbeGround, 72.5 -> 72.8%). A constant that is
    no float's nearest value (5.1 as 0x40A33334) is a folded product of two literals landing on a rounding tie
    (`1.7f * 3.0f`). load3ds's second pi/180 is `x * 3.1415927f / 180.0f` (folded, its own name).
  - **Constant order within an object** follows the object's section order, which is the reverse of the listing's
    COMDAT order; an if/else's two constants come out in the order the source has the branches (Flame::Update:
    `if (alpha >= 0.9f) *= 0.96f; else *= 0.86f;`, 56.0 -> 56.7%).
  - **g_driver_names lost its padding row** (the four floats after it are game.obj's own constants).
  - **Done after this entry:** fecross.c merged into mainmenu.cpp (extern "C" at its start), feblend.c is
    feblend.cpp: .rdata 0x4751D0-0x4773C0 at shift 0 and the Rich header identical to the original's.
  - **Left in .rdata (as found):** (1) fecross belongs to the menu object: the 255.0f its cross-fade uses sits after
    mainmenu's g_car_pics in the original (in that object's .rdata), and its code (0x420D60-0x4210DF) directly
    precedes the screen code; the Rich header agrees (ours: two VC6 C objects, feblend.c and fecross.c, and 48 C++
    ones; the original no VC6 C object and 49 C++ ones, so fecross joins mainmenu.cpp and feblend becomes its own
    C++ file). (2) The import table (build/exp/abss/imports.py): same functions and IAT bases; descriptors USER32,
    GDI32, KERNEL32 in the original, USER32, KERNEL32, GDI32 here; our USER32 order is the original's reversed in
    32 of 36 places, KERNEL32 interleaved differently with the runtime's.
- **The order of the import address tables, and the imports the driver dropped** (2026-11-06 16:54).
  - The linker sorts each DLL's import entries with the runtime's unstable qsort, so the order of the entries of one DLL depends on
    all imports it pulled, the ones /OPT:REF drops later included. ar.bin's tables come out as the original's
    (112 entries). d3d.vd's didn't, though its kept imports and their order were the same: the original must have
    pulled imports that left no other trace.
  - Trying out combinations of extra imports finds thousands that fit, so a fit alone proves nothing.
  - **Resolved (17:16): the dropped imports are ALIBI's.** Two clues outside the import table settled it. (1) The Rich
    header's Import0 count is the number of import members the link pulled, dropped ones included (ar.bin 113 = 112 +
    SetConsoleCtrlHandler, ours the same; d3d.vd 90 against our 79). (2) The original's .data holds data nothing refers
    to: alibiapp.cpp's g_sys_palette, its unused table and class prefixes a/b/c, then alibiobject.cpp's banner and seed.
    d3d.vd's window object is ALIBI's alibiapp module (its kept functions are class name C, the list stubs, the app
    window procedure, show, register C and get window, in alibiapp's order; ar.bin's source gives three of them
    byte-identical with /O2 /G6), and the next object is alibiobject (Object::NoErrors = 0x1000DDF0, Object::ErrorText =
    0x1000DE00). Their dropped functions use exactly 11 imports nothing kept uses (GetTickCount, UnregisterClassA,
    PeekMessageA, GetMessageA, TranslateMessage, DispatchMessageA, Sleep, GetConsoleScreenBufferInfo, SetConsoleTitleA,
    GetSystemInfo, GlobalMemoryStatus): 79 + 11 = 90. With vdwindow.cpp the whole alibiapp module and vdimgerr.cpp the
    driver's older alibiobject (its 34 GUIDs, no DirectX probe: the driver holds neither IID_IDirectDraw2 nor
    IID_IDirectDrawSurface3), d3d.vd's address tables are the original's (KERNEL32 52/52, USER32 22/22, GDI32 3/3), the
    hint/name table stays 80/80, Import0 is 90, and .data from 0x10022200 to 0x1002C298 is at -0x18 (was -0x5B8 past
    0x10024238). Every kept function of both files is byte-identical; the list stubs are named _$E9-_$E12 now.
  - **Lesson:** a search over an underdetermined model (dropped imports fitted freely) finds fits that mean nothing;
    the Rich header's counts and data nothing refers to identify the dropped code directly.
  - **The Rich header's other gaps (17:32).** After the ALIBI modules: SP4 C runtime objects 60 against the original's
    67, first-release C++ objects (libci) 5 against 7, our compiler's C++ objects 11 against 15, Import0 90 = 90.
    - **output.obj was pulled:** the original holds its data with no code: the format lookup table and the "(null)"
      strings in .rdata (0x10017C90-0x10017D03) and the two pointers to them, the last initialised data before .bss
      (0x100274D0). So dropped code formatted text with the runtime's printf family.
    - **Fatal3DGE:** ar.bin's nodes3dge.cpp has, between the String functions and the inverse square root table,
      `Fatal3DGE(fmt, ...)`: vsprintf, `cout << buf << endl << flush`, exit(1). d3d.vd's vdstring.cpp is the same
      file in the driver (String, then the table). Added there (dropped): +6 runtime objects (vsprintf, _flsbuf,
      output, _getbuf, isatty, wctomb), +1 libci (ostrchar), no import, hint/name and the kept objects' code order
      unchanged, .rdata bytes at the original offsets 56.9 -> 58.4%. It renumbers vdstring's stubs (iostream.h):
      _$E4.._$E12 -> _$E12.._$E20 (+8; targets.tsv and symbols_vd.tsv's file-scoped names). One fold survivor flips
      (the empty destructors ~Vec2/~Vec3V now keep vdbody's early copy at 0x100016E0, so vdbody's code from there
      moves +0x10): code at the original address 7.3 -> 5.3%, survivors still 7 of 20 wrong. The survivors need the
      complete set of sections; this one goes with the rest.
    - **A dropped texture object:** the original's .rdata has, right before vdbase's Binding vtable, ar.bin's
      textures3dge.cpp g_mip_pixels[11] (1, 5, 21, ... 0x155555; 0x10017C60; voodoo.vd has it too): the driver's
      engine library had the texture file as a member between the strings and the base, all its code dropped
      (one of the 4 missing own objects). ar.bin's texture code calls Fatal3DGE. A member is pulled only by a
      reference: something loaded before vdbase referred to a texture symbol (dropped code, probably in vdbody), and
      the texture code there uses ALIBI's image loading differently from ar.bin's (the driver's Rich header has no
      Visual C++ 5.0 object, so no codec). A reduced stand-in (scratchpad alibi/vdtexture.cpp: g_mip_pixels and
      PowerOfTwo) is not pulled without that reference; not applied.
    - **Left:** 1 runtime object and 1 libci member (a number printed with cout would give exactly ostrint or ostrdbl
      plus sprintf.obj), the texture object and 3 more of the driver's own objects; .data -0x10 before .bss, .rdata
      -0x2C at vdbase (the mip table).
    - **vdbody's drawing-state globals (18:33):** the original's .data after g_errtext (0x100221C8-0x1002221B) is src_blend, dst_blend,
      shademode, four unreferenced values (2, 1, 2, 1.0f), zwrite, clear_color, fog_mode, fog_seen, fog_end, fog_density,
      fog_scale, alpha_ref, alpha_func, depth_func. VC6 lays out .data in definition order, so they are one block now (vdbody.cpp,
      vdstate section): .data at the original offsets 80.3 -> 99.9%; what differs are code pointers. The .data -0x10 is gone
      (it was these four values).
    - **New empty functions and the fold groups (19:30).** ClipPolygon's head type brought two empty functions (an out-of-line destructor, a coordinate constructor). Defined where first convenient (before ClipPolygon, or inline so emitted after it) each became its fold group's survivor at our address of that place (0x10001A40, 0x10001D20), moving the code after it (code at the original address 5.4 -> 4.9%). Defined next to the original survivors (the destructor after ClipLine, the constructor after SegVertex::SegVertex at 0x1000B390) the old survivors stay: 5.7%, with one other group (four symbols of 0x10005E70) now surviving at 0x100021D0. So place a new COMDAT that folds next to the survivor it should lose to.
- **The import table: Microsoft's qsort, and the import libraries' place in the search** (2026-11-06 12:12; tests in the
  scratchpad: impt*/ small links, fulllink/ the game's objects; build/exp/abss/imports.py).
  - **The hint/name table shows the pull order.** Its entries (.idata$6) are in the order the linker pulls each import,
    across all DLLs, and the DLL names fall where each descriptor is pulled. The address tables (IAT, ILT) are a
    permutation of that order per DLL. So the hint/name table tells the library search order, and the address
    tables tell the sort.
  - **ar.bin's search order:** user32.lib before the objects, gdi32.lib after the static libraries (ALIBI, 3dge,
    3dgex), kernel32.lib only through LIBC's directive, no dxguid.lib. With that the hint/name sequence is the
    original's, all 115 entries (descriptors USER32, GDI32, KERNEL32). Ours had kernel32's and gdi32's walks in the
    wrong passes: user32, gdi32, kernel32 and dxguid all came before the objects.
  - **The address tables come from qsort.** LINK.EXE imports qsort from MSVCRT.dll. Wine always gives a program its
    builtin msvcrt (even with WINEDLLOVERRIDES=msvcrt=n or a native copy beside the program: the loaded module's PE
    stamp is 67C9B4BE, the SP4 DLL's 38C58112). Wine's qsort keeps equal keys in place; Microsoft's moves them (the
    static LIBC qsort on 40 equal keys swaps elements 0 and 20). So the earlier finding "Wine's builtin qsort orders
    like the SP4 msvcrt.dll" never ran the native DLL; it is wrong.
  - **The linker copy:** C:\LINKNAT\BIN = C:\LINKSP4\BIN's files, with one byte of LINK.EXE changed (import name
    MSVCRT.dll -> MSVCRN.dll, file offset 0x68CAC), plus MSVCRN.DLL = SP4's msvcrt.dll 6.00.8797
    (work/qt/MSVCRT.DLL). Wine has no builtin msvcrn, so LINK.EXE runs Microsoft's runtime. tools/matching/link6.sh
    uses it for /LIB and the link. linkbuild.py: LIBS['ar.bin'] = ['user32.lib'], TAILLIBS (link6.sh's
    LINK6_TAIL, after libs.txt's libraries) = ['gdi32.lib'].
  - **Result:** ar.bin's import table is the original's: 3 descriptors, the IAT bases, all 112 functions in order,
    the hint/name table. layoutdelta.py ar.bin 0002: 0x475000-0x4773C0 is one run at shift 0 (235 symbols).
  - **The fold survivors change with the sort.** Under Microsoft's qsort, 10 of 35 folded groups keep another object's
    copy (7 under Wine's). Code at its original address drops from 12.4% to 9.7%. The earlier survivor fixes were
    tuned to Wine's sort, which the original never used. The asin stand-in and the scene loader's Remove need
    re-checking. The new mismatches: empty destructors in car.obj (now kept in mainmenu.obj), gifcodec's deleting
    destructors, and LIBC's fpinit/iostrini and frame/ehvecdtr pairs.
  - **Padding doesn't find them.** k unreferenced functions in an extra object after the command-line objects
    (scratchpad kscan.sh, k = 0-60): the mismatch count wanders between 7 and 13 (best 7 at k = 48), never near 0.
    Each group behaves like a coin flip as the array changes. Matching the survivors needs the original's set of
    function sections (its dropped functions).
  - **d3d.vd** (12:30): its import libraries come after its static libraries (TAILLIBS['d3d.vd'] =
    kernel32, user32, gdi32, dxguid; LIBS empty), and three stand-ins for dropped functions make the hint/name
    sequence the original's, all 80 entries.
    - **Dropped functions' imports:** a test link shows how they behave. An import that only a dropped function
      used is gone from the output. One the runtime also uses stays, at the place the dropped function pulled it.
    - **vdwindow.cpp's UnreferencedObjectBase:** calls GetModuleFileNameA, GetStdHandle, GetModuleHandleA and
      GetVersionExA, written in reverse (VC6 lists a function's new names last-referenced first). They then come
      right after GetCurrentProcessId, before kernel32's descriptor, as in the original. ALIBI's object base
      imports these in this order, but the original d3d.vd holds only 34 of ar.bin's 95 GUIDs (ar.bin
      0x476638-0x476848, d3d.vd file offset 0x17520).
    - **vdbody.cpp's UnreferencedSeh (a __try block, before ClipLinePlane) and UnreferencedExit (exit, at the
      end):** the SEH names between _atexit and __purecall and a crt0dat name after __ftol, which
      build/exp/vdio/sim2.py had predicted. The runtime's members are now all in the original's order (objorder.py
      d3d.vd: delete through ullrem in sequence at -0x40).
    - **Not yet:** the address tables (KERNEL32 3 of 52 in place, USER32 8 of 22, GDI32 3 of 3). The original's
      USER32 table is its first two entries in pull order, then the rest reversed. Ours is another permutation,
      so the sort's array still differs: maybe imports of other dropped functions, which leave no trace in the
      output. A stand-in with ALIBI's full object-base import list moved KERNEL32 to 6 of 52 and USER32 not at all.
      Confirmed that such imports count: a stand-in message loop in vdwindow.cpp (PeekMessageA, GetMessageA,
      TranslateMessage, DispatchMessageA, UnregisterClassA, all dropped from the output) changes the tables
      (USER32 2 of 22, KERNEL32 9 of 52) and leaves the hint/name table at 80 of 80. So the address tables encode
      the original's dropped imports, which leave no other trace: a search, not pursued (scratchpad vdmsg/).
- **The handler area and the section pages; GameMain's unwind map** (2026-11-05 20:46; tools/matching/textxsize.py,
  tools/matching/unwindmap.py).
  - **.text's size decides where .rdata and .data start.** Our code (0x401000 to the runtime's end) was 0xC0 shorter
    than the original's, but the handler area (`.text$x`: every EH function's destructor funclets and handler stub,
    after all code; the original's 0x473300-0x474FE4) was 0x120 longer, so .text ended 0xC bytes before the page.
    The empty EH method at 0x4048F0 at its original 38 bytes (car.cpp) pushed .text to 0x74044 and .rdata and .data a
    page late (0x476000, 0x47C000).
  - **GameMain had 22 EH states more than the original** (127 against 105; each a funclet of 11 bytes, an unwind-map
    entry and state stores): the four camera views each gave the temporaries of the swing statement
    (`dir.LerpOut(Normalized(-fwd) + GVec(...) * 0.1f, dir, f)`, five) and view 0's turn (`fwd += GVec(...) * rot`,
    two) states, because unary minus, LerpOut (defined after GameMain) and += may throw as declared. Non-throwing
    declarations of the same functions for those statements (NegNT, LerpOutNT, AddNT; aliased by objalias.py through
    symbols.tsv) give 105 states with the original's parents throughout. GameMain 36,228 -> 36,176 bytes (original
    36,076), 82.4 -> 82.7%.
  - **Now:** .text 0x73F14 (original 0x73FE4), .rdata at 0x475000 and .data at 0x47B000 as in the original; the
    handler area 0x1D14 (original 0x1CE4: 32 bytes are 0x4048F0's funclets, which the original lacks: its four
    states have no unwind actions). Every other EH function's unwind map (state count, parents, null actions) equals
    the original's (scratchpad allumaps.py over the link).
  - **Code shifts:** ProbeGround (0x404930) at the original address; the code after it from -0x10 (car) to -0x90
    after GameMain, the runtime at -0xC0 (was -0xE0).
- **Screen and mainmenu one object; the game's .data at the original addresses** (2026-11-05 16:41; build/exp/smmerge
  merge.py). Screen's literals lie inside mainmenu's .data block (after its globals, before its literals) and its
  code (0x4210E0-0x421ADF) directly precedes mainmenu's: merged into mainmenu.cpp (both /Ox /Oa /GX; one set of
  types: mainmenu's Rect and Image with Resize returning int, screen's Display; one PumpMessages). Its .data
  (0x4806F0-0x4819B8, 4,801 bytes) byte-identical: the globals in the original's order at the end of the file;
  g_towns 67 names of a struct (8-aligned; the original has 16 more towns and an empty name after our 50); two removed
  logo steps keep their file names ("ar.dat/total.jpg" in FeScreen::Stub, "ar.dat/valussof.jpg" in TouchTimer).
  53 rows unchanged, .bss 21 of 21. ar.bin links from 16 objects, and .data from car to feblend (0x47B0C0-0x4819D4,
  51 symbols) now sits at the original addresses (the merges shrank .text: .data starts on the original page again).
  The game's .bss is one run at -0x1B0 (the libraries' .data before it is 0x1B0 short).
- **Car's .data byte-identical; vecmath and intro one object** (2026-11-05 16:35; build/exp/cardata, build/exp/vimerge
  merge.py). Car: g_steer_flags defined before g_not_body, g_car_light_pos a struct array (LightPos: 8-aligned, the
  original's pad at 0x47B104); 1,034 bytes equal. Intro: vecmath's seed (0x47B4E8) lies inside intro's .data block and
  vecmath's code (0x409490-0x409A8F) directly precedes intro's (0x409AA0), so they were one object: merged into
  intro.cpp (intro's head and globals, the vector module, then g_intro_seed and intro's functions), built with
  /Ox /Oa /GX (intro's view of the Image constructors and Display::GetFormat non-throwing; SetScale through an inline
  Assign instead of /Ob2): 32 rows unchanged, its .data (220 bytes) byte-identical, .bss 14 of 14. ar.bin links
  from 17 objects; .data from car to the world's end is one run (+0x1000: our .data starts a page later because
  .text/.rdata are bigger), and the code from the intro to the world's start one run (-0x40).
- **The world object's .data byte-identical** (2026-11-05 16:25; build/exp/wbss apply2.py; checks: datamap.py, datachk.py):
  0x47B5A8-0x4806EF, 20,767 plain bytes equal and all 10 pointer fields right; no code changed (134 rows).
  - File-scope initialised globals first, in definition order: one block at the end of game.cpp in the original's
    order (g_d3d_ok, g_section_count, g_chaos_seed, g_rand_seed, g_view, g_sky_names, g_sky_colours,
    g_scenery_kinds, g_section_desc, g_seq, g_limit_points1..8, g_limit_tables, g_sun_flares, the float 0.75 nothing
    refers to at 0x47F8D8, g_rank_tmp), extern where each was. g_scenery_templates is a view at g_scenery_kinds +
    0x210 (an alias), with no data of its own.
  - g_seq starts at 0x47E740: rows {index, seq[4], weight} (our "pad08" was the next row's index).
  - The limit point tables and the sky names are struct arrays (LimitPoint, SkyName): 8-aligned in .data, which
    explains the original's 4-byte zeros before each.
  - Then the functions' data in function order: the font character sets are GameMain's literals (not globals);
    GameMain's data starts with a local static pointer to "AUTO5819.DAT" nothing reads (0x47FC74) and holds an
    unused literal ("AijbinG ...", 0x47FE80); the sky's failure message comes first in the source (same code).
  - 0x420A00 is Vec2::AssignOut defined out of line in place (the pointer-to-member global that made VC6 emit the
    copy was 4 bytes of .data the original lacks).
  - In the link the block sits +0xFF8 (car's and intro's .data before it differ).
- **The world object's .bss in the original's order** (2026-11-05 16:09; build/exp/wbss apply.py, plan1.tsv; tools/matching/
  bssnames.py --cfg bssvocab_world): every one of the object's 78 named .bss items sits at its original offset in the
  block (0x49CDB0 + offset; build/exp/wbss/chk.py), the two fillers and GameMain's two "" literals too, and the
  block's size is the original's (0x117E85). No code changed (134 rows; GameMain 82.3 -> 82.4% from the literals).
  - The hashed run (0x49CDB0-0x5B4B6B): 33 items, six of them guards. The guards' counters and scopes stay; their
    functions' names order them: DebugDrawNearest -> Debug_Nearest, Rain::Render -> Rain::Show, Hud_DrawMap ->
    Hud_CourseMap, DebugDrawLanes -> Debug_DrawLaneLines (GameMain and TrackLimiter::DebugDraw keep theirs). The
    globals and statics took names from the vocabulary (bssvocab_world.py; e.g. g_track -> g_route, g_cars ->
    g_racers, g_sfx_slots -> g_wav_bank, g_section_templates -> g_course_defs). The counter could not be the
    lever: the file needs <iostream.h> from its first function (8 numbers at the top), so the original's counter can
    only equal or exceed ours and grow along the file, and every shift-only fit needed invented consumers.
  - 0x5B43C0-0x5B48BF: 1,280 bytes nothing refers to (g_aux_005B43C0; the two code addresses inside are finish_vs's
    loop end and g_course_defs[c - 1] as 0x5B4894 + 44c). The global with start-up code at 0x410170 is an empty
    class of one byte (g_empty_obj_9E294) in the alignment slack before g_route.
  - The zero-initialised run (0x5B4B6C-0x5B4C35): one block of `= 0` definitions at the top of game.cpp in the
    original's order, two unreferenced ints at 0x5B4B98 and 0x5B4C2C, then GameMain's unpooled "" literals at
    0x5B4C30 (strcpy's "" for the 320x240 driver) and 0x5B4C34 (`strcat(num, "")`: a byte copy from the literal).
  - g_engine_sound and g_brake_sound were aliases: they are g_wav_bank[1] and [0] in one object.
  - In the link the whole .bss still sits 0xBB0 later than the original (the objects before it differ): the next
    .bss task is the other objects.
- **The world merge, complete** (2026-11-05 15:36; build/exp/wmerge mk13.py with mk13h.py, fix13.py): gamemain joined,
  game.cpp is the whole world object (134 rows, 121 byte-identical, GameMain 80.8 -> 82.3, every other row as before),
  ar.bin links from 18 objects. GameMain's view: GVec (three-float and copy constructors out of line) for its
  constructions and lvalue copies, MatrixV for its matrix locals, aliases for the functions it sees as non-throwing
  (SetCrossNT, NegNT) and the out-of-line ones (LerpOut, operator*=(const Matrix &), now out of line for all:
  sections' Rotate expands MulInline). An `extern` redeclaration of an object defined earlier in the same file made
  VC6 emit its start-up code a second time (three stubs each): drop such externs when merging.
- **The world merge, 13 of 14 files** (2026-11-05 15:00; build/exp/wmerge mk1..mk12.py, fix9.py).
  - matching/game.cpp holds game, timer, limiter, carnormals, envmap, sections, sky, trackgeo, height, track, traffic,
    rain and collide in address order (111 rows, 100 byte-identical, every row as in the separate files: Place 77.1,
    Object_EnvMapUV 98.1, Cars_Collide 63.2). ar.bin links from 19 objects. Left: gamemain (Hud_DrawMap, GameMain and
    the object's tail of plain functions and inline copies, 0x416720-0x420BCF).
  - **The tail after GameMain** (0x420890-0x420BCF) is plain functions first (Normalize, SideTest), then out-of-line
    copies of inline functions in this object (Vec2's =, Dot, the deleting destructors, operator/, Matrix's *=, Lerp,
    ...). So Dot, Lerp and Vec2's assignment were inline here, called only where the original ran out of inline
    budget (envmap, collide, GameMain); our build calls them through stand-in declarations (Dot out of line, LerpOut).
  - **Stand-ins** (each the same function under a second name or a type of its own; symbols.tsv maps them): Vec3c
    (envmap's out-of-line three-float construction, 0x409490), EnvMatrix (envmap's matrices: ~MathMatrix possibly
    throwing) with Vec3 * EnvMatrix, MatrixV (envmap's translations and products), Plus (Rotate's comparison sum),
    LenSqT (Place's macro), AssignT (Place's frame matrix copy), MatrixFromEuler (traffic's plain result), HullMatrix,
    HullProduct, TranslationH, NegNT and LerpOut (collide), Vec3(const Vec3 *) (the member copies of height, track
    and traffic). The objects' own views that differed by layout only were unified (the traffic car, the node with
    its parent and world matrix, the camera, the mesh face, the scene loader, the section template).
  - **Not inline after all:** Vec3 * Matrix (0x4099D0) and Cross (0x409640): an inline copy here clashes with
    vecmath.obj's plain definitions (LNK2005), so the original declared them out of line in this object.
  - **Gamemain next:** its view differs most (the three-float and copy constructors out of line, every operator
    throw(), Length through Len3, Matrix with inline constructors and assignment, raw-offset macros for the cars),
    because GameMain (36 KB, 80.8%) runs out of inline budget early; each of those becomes a stand-in for GameMain or
    an inline function whose calls there must stay calls.
- **The link after step 4** (2026-11-05 08:01): d3d.vd links with vdbody.obj (11 objects). vdbody's first stub is at
  0x100011F0 as in the original, but 5.2% of the code is at its original address (7.0% with the separate files).
  - **Vec2's constructor:** its inline copy goes right after its first user, the pool's constructor (0x10001410,
    +0x10). The original has a stub there, and its Vec2 constructor at 0x1000B390, in vdimmed's range.
  - **So the original declared Vec2's constructor out of line** (vdprim's declaration) and defined it in vdimmed's
    part. The clip code can take that declaration only once ClipLine's static vertex is an inline helper's, whose type
    constructs nothing; the commons say the same ("ClipLine's statics are commons").
  - **The empty destructor's survivor** sits at 0x100016E0 here; that is folding, matched last.
  - **Smaller shifts** (-0x10 from vdstartup, -0x40 from vdenum) are to be read once the body is complete.
- **Vec2's constructor out of line, ClipLine's point its own type** (2026-11-05 08:08):
  - Vec2's constructor is now declared, not inline. vdimmed.cpp's copy (0x1000B390) serves until vdimmed joins.
  - ClipLine then fell to 82%: its static Vertex point now called the array constructor, which the original's never
    does (only the guard and the destructor's atexit).
  - **The fix:** a LineVertex whose coordinate pair (UVPair) has an empty inline constructor and destructor. All 107
    rows match (build/exp/vdmerge v1-v9).
  - **Why the pair matters:** with no pair, a padded one or an inline-helper form, one product in the distance loop
    swaps its operands (98.7%). The empty pair loops count against ClipLine's inline allowance, as in the mesh merge.
  - **The inline-helper form** (the statics as commons, as in the original) changes nothing in ClipLine's code. It
    is left for the .bss work: the helper's statics drop their start-up stub.
  - **Result:** 6.7% of d3d.vd's code at its original address (5.2% before). From GetDeviceList (0x100021E0) to
    0x10002A20 the code is in place; vdfrustum and vdclip are still +0x10, vdenum on -0x30.

## Inline copies under another file's name (2026-11-07 09:55)

- **What broke:** ar.bin's 3DGE members came out as mesh3dge, scene3dge, matrix3dge, camera3dge (the original:
  mesh3dge, matrix3dge, scene3dge), 0x12F0 bytes out of place. Since UpdateWorld matched (2026-11-06), scene3dge.obj
  emits an out-of-line copy of its inline TranslationMatrix(const Vec3 &) (a pick-any COMDAT; UpdateWorld's child
  branch calls it). Its decorated name is ?TranslationMatrix@@YA?AUMathMatrix@@ABUVec3@@@Z, and car.cpp's plain
  declaration of vecmath's 0x4098E0 has the same name (both files call the vector module's matrix MathMatrix). So
  car.obj's reference resolved to scene3dge's copy: scene3dge was pulled by it (pullsim: #44 from car.obj), before
  matrix3dge (#56, FromEuler), and car's calls went to the copy.
- **Not a model: one name for the copy and the regular function.** Renaming the copies' definitions to the regular
  function's name (vecmath's 0x4098E0 and 0x4094B0, car's 0x409390) makes LINK report LNK2005 in either order: a
  regular definition and a pick-any copy cannot share a name. Since car.obj, game.obj and vecmath keep unreferenced
  functions (no /Gy), identical-code folding cannot have removed such copies either. So the original's objects had
  no copies there: its calls were to plain external declarations. Here UpdateWorld needs the inline candidates: with
  the child branch's translations as plain calls (the root branch's expansion kept under another name) it falls to
  65.7% (another frame size and loop shape), and dead inline calls in their place change nothing (scratchpad
  tm1.py-tm3.py).
- **The fix, in tools/matching/objalias.py:** references choose a regular definition over inline copies at the same
  original address, and a reference whose name only another object's inline copy defines is renamed to the regular
  definition's name. car's call of 0x4098E0 and game's GVec copy (0x4094B0) now reach vecmath's functions, and the
  3DGE members link in the original's order.
- **Left:** the two copies themselves, which their own objects call: mesh3dge's LitColour assignment (+0x20; the
  original's weld calls car's 0x409390) and scene3dge's translation (+0x30). Fold survivors: ar.bin 9 of 35 groups
  keep another object's copy (10 before; the PtrList removals now right, the codecs' scalar deleting destructor now
  pngcodec's). That flip moves PNG/JPEG on by 0x20, so the code at the original address is 10.4% (11.5% before).
  d3d.vd: unchanged (5.9%, 9 of 21).

## The 3DS loader's two objects and car's inline tail (2026-11-07 10:16)

- **load3ds.cpp ends with the loader's constructor.** The original's scalar deleting destructor (0x464130) lies
  between the constructor (0x4640F0) and the destructor (0x464150), and the folded list removal (0x4651E0) after
  FloatKey::Interpolate. As one /Ox object the deleting destructor came after all of its code. /Gy placed it right
  but folded the identical chunk handlers (two new steps). So the original had two objects: load3ds.cpp (to the
  constructor; the deleting destructor is its inline tail) and load3dskeys.cpp (destructor, lookups, SetFrame, the
  keys; the removals are its tail). All rows unchanged; both are 3dgex.lib members, pulled in a row.
- **car.obj has no copy of Vec3's copy constructor in the original.** PhysicsStep's three out-of-line copies call
  vecmath's 0x4094B0 (two debug positions, with EH states around them, and the wheel's velocity for ScaledDir), and
  car's tail ends with GVertex's constructor and the empty pair. Declaring the copy constructor out of line breaks
  six other car functions (they expand it), and LINK cannot merge an inline copy with vecmath's regular function.
  So those copies were of another type whose constructor the original declared: matching/car.cpp has DVec (the
  debug positions; Vec3(const DVec &) declared) and SVec (ScaledDir's parameter; SVec(const Vec3 &) declared), both
  mapped to 0x4094B0 in symbols.tsv. The third debug position (force - vel) is built in its argument, as before.
- **??_GWheel before WheelMark's pair:** the marks' inline constructor and destructor defined after Wheel's
  constructor (declared in the class) make VC6 emit them after the wheel's vtable and deleting destructor, the
  original's order; defined in the class they come first. Rows unchanged.
- **car's tail is now the original's but for the folded empty pair** (its surviving copies sit before GVertex's
  destructor; the original's after GVertex's constructor): from GroundSlide on, car is at one shift (-0x20,
  GroundSlide's size). Code at the original address went from 10.4% to 6.3%: the stretches after car that lined up
  by chance (near-miss sizes cancelling) moved by -0x10. That measure follows the near-miss sizes until they are
  right; the step list (scratchpad steps.py) is the better guide.
- **game.obj's tail, read from the original (next):** Dot 0x420A20, ??_GTrackSection 0x420A40, Vec3 operator/
  0x420A60, Matrix operator*= 0x420A90, ??_GScenery 0x420AF0, LerpOut 0x420B10, ??_GLight 0x420B50, ~Light 0x420B70
  (the vptr store and a jump to Node's destructor), SetRotation 0x420B80, ??_GSaveData 0x420BC0, then fetimer at
  0x420BE0. The deleting destructors are emitted with their vtables (TrackSection's and Scenery's constructors,
  Light's destructor, GameMain for SaveData), so the six functions between them are inline copies emitted in
  between: Dot before TrackSection's constructor is compiled, operator/ and operator*= before Scenery's, LerpOut,
  ~Light (right after ??_GLight, as an inline virtual destructor's copy) and SetRotation during GameMain before
  SaveData's. matching/game.cpp defines all six as ordinary functions after GameMain, so its copies come first and
  the deleting destructors after (and ~DirLight's extra copy, +0x10). game.cpp is /GX: callers treat a function as
  throwing until its copy is compiled, so the change touches the EH states of their callers.
- **d3d.vd's deleting destructors (open):** the original's vdbody order is Device's constructor (0x10005530), its
  inline virtual stubs (0x100055B0-0x100055DF), TexMgr's methods FreeMemory ... ReleaseAll, then ??_GTexMgr
  (0x100061F0, TexMgr's inline destructor expanded in it), ??_GTexMgrBase, ??_GDevice, ~Device (0x10006340). VC6 here
  emits ??_GTexMgr and ??_GTexMgrBase right after Device's constructor (its `new TexMgr(this)` expands TexMgr's
  constructor and stores the vtables; the constructor is byte-identical) and ??_GDevice after the stubs. Defining
  TexMgr's and TexMgrBase's destructors inline after ReleaseAll (declared in the classes) changes nothing in the
  emission order (scratchpad td1spec.py).
  Tried 2026-11-07 (scratchpad gt1spec.py-gt3spec.py; all 134 rows unchanged in every variant, GameMain included):
  operator/, ~Light and SetRotation work as inline functions (their calls stay calls, the copies come where their
  definitions are); Dot, operator*= and LerpOut are expanded by their callers when inline (EnvMapUV 98.1 -> 76.5,
  Place 77.1 -> 51.5, Cars_Collide 63.2 -> 54.7), so they stay ordinary functions. **`#pragma code_seg(".text")`
  gives one section per object**, created at its first use: every function defined in it lands at that place, so
  it can put one ordinary function among the inline copies (car's Set) but not several at different places (the
  listing shows them in place, the link does not). Not installed: the tail's order moves only its own 0x1C0 bytes;
  what shifts the code after it is its size (DirLight's extra destructor copy, +0x10).
- **mesh3dge's LitColour copy removed (2026-11-07 10:33):** LitColour's assignment declared (not inline) in mesh3dge.cpp; the
  weld's call goes to car's 0x409390 through symbols.tsv, all 24 rows unchanged, and the object's 0x20 extra bytes
  are gone (fold survivors 7 of 35 wrong). The same form for scene3dge's translation (plain calls in UpdateWorld's
  child branch) does change UpdateWorld (65.7%: a 4-byte smaller frame and another loop shape), so its +0x30 copy
  stays. game.obj's extra copy of DirLight's implicit destructor (a jump to Light's) is gone too: game.cpp declares
  ~DirLight() and symbols.tsv maps it to Light's destructor (0x420B70), which the original's GameMain calls for its
  local light, unwind path included; all 134 game rows unchanged (scratchpad dl1spec.py).
  Device's six inline stubs defined after the constructor (ordinary or inline, declared in the class) do not move
  the deleting destructors either: VC6 still emits ??_GTexMgr, ??_GTexMgrBase and ??_GDevice right after the
  constructor (scratchpad td2spec.py). Open: what made the original's compile emit them after ReleaseAll.
- **png_do_gray_to_rgb (99.0%), more forms tried:** the 16-bit grey+alpha loop's last two reads as *sp and
  *(sp - 1) with the pointer stepped by 2 (a statement, the for-increment before or after i++, sp = sp - 2,
  sp += -2, two decrements, sp[0]/sp[-1], the step first with sp[2]/sp[1]): VC5 hoists the step after the second
  statement every time (96.2%); the original keeps it last (add ecx,-2 before inc edi).

## ar.bin's sections back on the original's pages; .data identical (2026-11-15 13:29)

- **Where we stood:** every code run at shift 0 (tools/variants/steps.py: only libjpeg's same-named statics and the
  runtime's a_map/a_cmp stretch step), but .text 0x74014 against the original's 0x73FE4, so .rdata and .data began a
  page late (0x476000/0x47C000): bytes at the original addresses .text 86.4%, .rdata 24.6%, .data 40.8%.
- **The extra 0x30 bytes were the handler area** (.text$x after the runtime, 0x473300 on). Compared group by group
  (scratchpad ehtail.py: a group is one function's funclets ending in its handler stub; the owner is whoever pushes
  the stub's address): 0x4048F0 +32 (four destructor funclets where the original's states have null actions),
  ProbeGround +11 (a twelfth state), GameMain +3 (one funclet's frame offset past disp8), the rest alignment.
- **Fixes:** (1) 0x4048F0's three locals inside the dead block: VC6 gives objects of a removed block states with null
  actions; only the by-value parameter's funclet stays (+8). (2) ProbeGround's stand-in local cm in its own block (no
  state; the original's 11). .text 0x73FF4: .rdata 0x475000, .data 0x47B000 as in the original.
- **.data:** two runs left, both codecs.obj's strings: the original has the ten extension lists first, then the
  functions' strings. Named char arrays at the top of codecs.cpp (initialised data precedes all literals; not const,
  which would move them to .rdata) give that order; IffCodec::Load's counter stand-ins 31 -> 23, every row the same.
  **.data now equals the original's bytes (61,440 of 61,440).**
- **.rdata:** a missing 1/255f in alibiimage.obj's constants (0x47625C): Image_BlendRow wrote a *= 1.0f / 255.0f,
  whose folded constant has game.obj's name, so the link kept game's copy; a /= 255.0f makes VC6 create a reciprocal
  under another name (same code). Left in .rdata: the unwind maps' funclet addresses (+8 from 0x4048F0's parameter
  funclet, +3 more from GameMain's) and the runtime's pointers at 0x477AAC (a_map/a_cmp). 97.9% equal.
- **Now:** .text 87.8%, .rdata 97.9%, .data 100% at the original addresses. Open: state 0's null action in 0x4048F0
  (VC6 keeps the frame only while a funclet or a try block survives), GameMain's frame offsets.
- **Later the same day (2026-11-15 13:57):** 0x4048F0 matched (all four states null: the vanishing call is MathMatrix's inline
  destructor, declined by PhysicsStep; car.cpp), which flipped the runtime's unwind-filter fold survivor (three
  unreferenced FoldPad template instances restore it). gamerun.cpp and winmain.cpp merged into game.cpp (the
  original's funclets show one object: no alignment padding between Game_Run's and Music_Menu's). **.text 0x73FE4 as
  the original; bytes at the original addresses .text 88.7%, .rdata 99.7%, .data 100%.** Left in .rdata: GameMain's
  unwind map after state 47 (its object pointer at [ebp-0x164], the original's [ebp-0x14]: one funclet 3 bytes
  longer) and LIBC a_map's pointers; fold survivors: only LIBC a_map's _strncnt.
- **d3d.vd's .rdata (2026-11-15 14:04):** the mip table (data-only stand-in in vdbase.cpp before Binding) gives .rdata the
  original's size (0x16C7) and 99.9% of its bytes; the IAT's hint/name pointers are the original's again. Left:
  .bss 0x5BF short (0x24 before vdstring's .bss, ~0x5B0 among the commons), so .reloc starts a page early.

## d3d.vd's short .bss located (2026-11-15 16:40)
- Section tables: .text and .rdata at the original's sizes; .data vsize 0x2AA5D against 0x2B01C (0x5BF short, all
  uninitialised); .reloc vsize 0x222C against 0x2446, but the relocation blocks themselves are equal (27 blocks,
  0x1D00 against 0x1CFC bytes of entries, 3589 against 3588 entries, the differing ones all in near-miss code), so
  the vsize difference is LINK's reserve, probably counted before /OPT:REF dropped code: another sign of dropped objects.
- Data addresses referenced from the same code location in both images (scratchpad bssmap.py): shift 0 up to the
  runtime's nlsdata, +0x18 from vdbase's g_imm_count (0x10034648) to 0x10034678, then +0x5C8 for ClipLinePlane's
  dist/in/guard in the common block (0x10042658-0x10042668) and +0x5C0 from its nv (0x10042680) through all of LIBC's
  .bss to the end. So about 0x5B0 bytes of .bss sit in the original between vdbase's g_imm_buffer (0x10034650,
  0xE000 bytes) and the common block: most likely the .bss of an engine-library member whose code /OPT:REF dropped
  (the texture file's g_mip_pixels is already such a stand-in in .rdata). The small +0x18 before it and the 8-byte
  difference between the guard and nv are separate.
- Not fixed yet: a stand-in needs the member's place in vd3dge.lib's pull order and its .bss size.
- **Fixed 2026-11-15 16:50** : names in the original's bucket order (vdstring: g_unused_10015530,
  g_unused_100154F0, the table, g_make_rsqrt; vdbase: count, buffer, then mode and next as `= 0` globals) and two
  data-only stand-ins (vdplanes 0x24 bytes, vdmatinv 0x5AC bytes). Every data reference now matches but the
  ~Guard10015A70 static's guard (0x10042A80 in the original, inside the stand-in's range; ours a communal at the end,
  so .data's vsize is one byte over). Open: a form that keeps that guard out of the commons with the same stubs, and
  .reloc's vsize (0x2236 against 0x2446).

## Headers and the Rich header (2026-11-15 16:55)
- d3d.vd was linked without /RELEASE (original CheckSum 0); linkbuild.py changed. ar.bin's checksum is set (/RELEASE).
- Same nine Rich entries in both programs, but higher counts in the originals: ar.bin SP4 C++ 49 (ours 48); d3d.vd SP4
  C++ 15 (11), LIBC C 8797 67 (66), libci 8168 7 (6). These are objects the original linked and /OPT:REF emptied:
  d3d.vd's four engine members (their .bss and relocations are now stand-ins in vdplanes.cpp/vdmatinv.cpp, their
  .rdata table in vdbase.cpp) and the two runtime members their code pulled.
- The PE header sits 8 bytes later in both originals. The zero padding after the Rich footer is not the entry count:
  d3d.vd probes gave 8 zero bytes with 11 C++ objects, 24 with 12, 16 with 13 (same nine entries), 16 with a tenth
  entry; an unpulled library member changes nothing. Expect it to follow once the original's objects are linked.
- 2026-11-15 17:14, the guard (scratchpad cm/): LINK lays communals out in first-seen order, after all regular .bss. A command-line
  object (before the driver's libraries) whose unreferenced function destroys a Guard10015A70 emits the same communal
  first, and with vdmatinv's stand-in cut to 0x40C bytes the guard lands at the original's 0x10042A80 (tested). But
  an unreferenced communal is discarded with the code that referred to it (a 0x19C-byte static in that object's inline
  function vanished), so the original's 0x19F bytes between the guard and ClipLinePlane's statics (nothing in the kept
  code refers to them) cannot be communals of dropped code; regular .bss would sit before every communal. Not installed;
  the guard stays last (one byte over). Open. (Closed 2026-11-16: "The guard at 0x10042A80".)
- 2026-11-15 23:05: **d3d.vd's runtime counts fixed.** Our link pulled 6 libci members (ostream, iostrini, _ios, filebuf, streamb,
  ostrchar; LINK /VERBOSE via linkbuild.py d3d.vd /VERBOSE) and no sprintf. A dropped `cout << n` (vdstring.cpp
  UnusedNumberOut) pulls libci ostrint.obj and LIBC sprintf.obj: Rich counts LIBC 67 = 67, libci 7 = 7 (the unsigned,
  short, unsigned long and pointer inserters pull the same pair; which one and where are unknown). Their dropped code
  adds 3 relocations to LINK's .reloc reserve; UnusedRelocs_10042674 is cut to 261 stores, .reloc vsize exact again.
  Sections and their bytes unchanged; whole file 97.12%. Left in the header: own C++ objects 11 against 15, and the PE
  header offset (now 0xF8 against 0xF0; it was 0xE8: the padding follows LINK's tables). tools/matching/rich.py compares
  two Rich headers.

## d3d.vd's dropped engine members (2026-11-16 08:48)
- **The four objects are now members of vd3dge.lib** (linkbuild.py DATA takes a library; tools/matching/pullsim.py
  confirms the order), each with dropped code only plus the data the original kept of it:
  - vddropped1.cpp: the 0x24 bytes of .bss before vdstring's (g_unused_1002C634, from vdplanes.cpp), pulled between
    vdplanes and vdstring by vdbody.cpp's dropped UnusedRef_1002C634 (before vdstartup's first reference);
  - vdtexture.cpp: g_mip_pixels (from vdbase.cpp) and a dropped MipChainPixels, pulled between vdstring and vdbase by
    vdbody.cpp's dropped UnusedRef_MipChainPixels (after TexPixelFormat, before vdutil's window code);
  - vddropped2.cpp: the ~0x5AC bytes after vdmatinv's .bss (g_unused_10042674) and UnusedRelocs_10042674 (both from
    vdmatinv.cpp), pulled after vdmaterial through vddropped1's dropped code;
  - vddropped3.cpp: nothing left of it; pulled through vddropped2's dropped code.
- VC6 lists a function's undefined names in its symbol table where that function is compiled, so a dropped function's
  place in vdbody.cpp decides where its reference sits in the linker's undefined list, and so the member's place in
  the pull order (vddropped1 #15, vdtexture #17 between String #16 and MaxVertices #43).
- **Calls add nothing to .reloc's reserve**, only absolute addresses (DIR32): with 4 new call relocations the vsize was
  0x243E; UnusedRelocs has 259 stores now, vsize 0x2446 again.
- **Fold survivor:** the new function sections flipped LIBC's empty-function group (__fpclear survived instead of
  libci's ~Iostream_init at 0x1000E045; libci's code one byte off). k more unreferenced functions in vddropped3.cpp,
  0-30 tried: k = 5, 6, 7, 10, 12-17, 19-23, 28, 29 keep the original's survivor; installed k = 5.
- **Result:** Rich header identical to the original's counts (own C++ 15 = 15), **PE header at 0xF0 as the original**; every
  section byte as before (.text 96.925%, .rdata/.data 100% at the original addresses); whole file 97.12% -> 97.27%.
  The headers differ from the original in 3 bytes: the base relocation directory's size (0x1D00 against 0x1CFC, one
  relocation in near-miss code) and .data's virtual size (0x2B01D against 0x2B01C, the ~Guard10015A70 guard communal).

## The guard at 0x10042A80 (2026-11-16 11:04)
- **The original's guard is vdmatinv's own .bss, not a common.** VC6 makes the static local of an inline member function
  a common symbol (`??_B?1???1Guard10015A70@@QAE@XZ@51`), and LINK lays commons out after every object's .bss in
  first-seen order: ours sat last, after LIBC's commons, one byte past the original's .data. ClipLine's commons come
  from vdbody (on the command line), so no common could precede them at 0x10042C20; the guard at 0x10042A80 sits
  before them, so it is regular .bss of the object whose code tests it.
- **Form:** the static moves into a file-local inline helper inlined by the destructor
  (`static inline void InitStatic() { static int e = e; }`, `~Guard10015A70() { InitStatic(); }`). The four stubs keep
  their bytes; the guard becomes `_?$S1@?1??InitStatic@@YAXXZ@4EA` in the object's .bss (hash of the decorated name)
  and takes a $E/$S counter number, so the stubs are renamed _$E5/_$E2/_$E4/_$E3 (targets.tsv, symbols_vd.tsv).
- **The static keeps its storage:** the file-local function's `e` gets 4 bytes of .bss with no symbol (bucket of
  `?e@?1??InitStatic@@YAXXZ@4HA`, 536); the inline member's common was simply dropped with nothing referring to it.
- **Layout now:** g_guard_10015A70 (bucket 452) 0x10042670, e (536) 0x10042674, g_unused_10042678 (842, 0x102 ints, nothing
  refers to them) 0x10042678, the guard (1010) 0x10042A80; vddropped2's .bss is the 0x19C bytes after it
  (g_unused_10042A84), up to ClipLinePlane's commons at 0x10042C20. UnusedRelocs_10042674 stores into vdmatinv's ints
  (258) and its own (1): still 259 DIR32, .reloc vsize 0x2446; no fold survivor moved.
- **Trap:** `bssorder.py key` reads a name starting with `?` as a C++ global (identifier up to `@`); give a local static or
  guard as the object names it, with the leading `_` (`_?$S1@...` 1010; without the `_` it printed 979). The helper's
  name moves both buckets: GuardTouch gave the guard 621 (before the ints), e 946.
- **Result:** .data vsize 0x2B01C as the original; the guard stubs (0x10015A70-0x10015AB5) byte-identical; .text 96.925% ->
  96.929%, whole file 97.265% -> 97.268%. The headers differ from the original only in the base relocation directory's
  size (0x1D00 against 0x1CFC: one relocation in near-miss code). d3d.vd's layout items are all closed.

## d3d.vd's headers identical (2026-11-16 14:21)
- DrawTriStrip's new form (96.9%, 1829 bytes; matching/vdbody.cpp, targets.tsv row) reads every address as often as the
  original (tools/matching/refdiff.py: 104 references each), so the base relocation directory is the original's 0x1CFC.
- LINK sizes .reloc's virtual size by every relocation it read, dropped code included: one fewer in DrawTriStrip made it
  0x2444 against 0x2446, so vddropped2.cpp's UnusedRelocs_10042674 has one more store (260 DIR32: vdmatinv's 0x102 ints
  and two of its own).
- **Result:** no header byte differs from the original's (the first 0x400 bytes compared); .rdata and .data identical,
  .text 97.373%, .reloc 99.154% (its entries differ only where near-miss code is shifted), whole file 98.597% (from
  97.268%). Free build image regenerated (src/free/vd_image.c).
