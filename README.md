# Autobahn Racer decompilation

A byte-matching decompilation of the PC game *Autobahn Racer*: C and C++ source for the game's main program and its Direct3D driver. Compiled with the original compilers,
Visual C++ 6.0 and 5.0, and linked with Microsoft's runtime library, it gives files identical to the originals in every byte.

> [!NOTE]
> **Made with AI.** Nearly all of the source, the tools and the documents were written by Claude, Anthropic's AI model, under the direction of one person, who owns a copy of the game.
> The code isn't taken on the AI's word: the rebuilt programs are compared with the originals byte by byte. That shows that the source compiles to the original
> programs. It doesn't show that names and comments are right.

**No game files are included.** To play you need your own copy of the game, and to build you need your own copies of Microsoft's compilers.

This project is:

- the game's code as it shipped, with its bugs, as source that can be read, built and checked;
- a record of how the game, its engine (ALIBI with the scene layer 3DGE) and its file formats work.

It is not:

- the game, a remake or a port: there is nothing here to download and play;
- the original source code: names and comments are ours, and some of the code is shaped only to steer the compiler;
- connected to the game's authors or publisher.

## The game

*Autobahn Racer* is a racing game for Windows: duels and time trials in traffic on German motorways, by day and night, in sun and rain. The disc used here is marked
"Copyright (c) 2003 Phoenix Games Ltd."; its main program was linked on 8 March 2001. Other editions may have other files. These are the ones reproduced here:

| Program | What it is | Size | SHA-256 |
|---|---|---|---|
| `ar.bin` | the game itself | 565,248 bytes | `ad12201a9d82f7af1467eb6bdf8e52764be053bb85bb6d8ac038c040a5e4b81a` |
| `d3d.vd` | its Direct3D driver | 176,128 bytes | `78e2cadc635b84a4908c2b545bf89a02eecf3112749dfc28078ddcdd4ddc8587` |

## Status

**Both files are rebuilt identically, from the first byte to the last.** Their code comes from:

| | `ar.bin` | `d3d.vd` |
|---|---|---|
| functions with source here, all byte-identical | 1,502 | 269 |
| share of the code compiled from that source | 86.8% | 64.6% |
| exception code the compiler adds by itself | 1.6% | under 0.1%, included in the line above |
| Microsoft's runtime library, linked and not reconstructed | 11.6% | 35.4% |

About 450 of `ar.bin`'s functions belong to the free libraries zlib, libpng and libjpeg. The game's other three programs, `autobahn.exe` (the launcher), `voodoo.vd` and
`soft.vd` (the other two graphics drivers), have no source here.

[`status/functions.csv`](status/functions.csv) lists every function with its address, size and state; `python3 tools/status/build_status.py` compares each one by itself and writes the table again
([status/README.md](status/README.md)).

## Building

You need:

| To | You need |
|---|---|
| build `ar.bin` | Visual C++ 6.0 with Service Pack 4 and Visual C++ 5.0 with Service Pack 3. None of the game's files |
| build `d3d.vd` | the same, and your own `d3d.vd`: it contains the DirectX logo, which isn't published here |
| compare with the originals | your own `ar.bin` and `d3d.vd`, or the SHA-256 values above |

**The set-up accepts only the exact compiler files that were tested:** those of the German Visual C++ 6.0 Professional disc, of Service Pack 4 (German or English/French/Spanish), and of the English
part of the Visual Studio 97 discs. Other editions are refused, though they may well work.

It was built and tested on macOS with an Apple silicon Mac, on Ubuntu 26.04 (in WSL2, 64-bit x86), and on Windows 11, where it needs no Wine but a few other steps: see **[tools/windows/README.md](tools/windows/README.md)**.

On a Mac or Linux you also need Wine 11, Rosetta 2 on an Apple silicon Mac, Python 3.9 or newer, zsh and `bsdtar` (both are part of macOS), and `unshield` to unpack the game's disc.
With your discs or disc images at hand:

```bash
python3 tools/setup.py --game /path/to/game-disc.iso
python3 tools/setup.py --compilers /path/to/vc6-disc1.mdf /path/to/vs6-sp4.iso /path/to/vs97-disc3.iso /path/to/vs97-sp3.iso
python3 tools/matching/linkbuild.py ar.bin d3d.vd
python3 tools/matching/wholefile.py
```

The first command ends with "NOT READY" until the second has run. The last one prints `IDENTICAL` for both programs. No script downloads anything.
**[BUILDING.md](BUILDING.md)** explains each step, and shows how to find a function, change it and compare it.

## Limits

- **Names and comments are ours.** The last check, also made by Claude, read 240 functions outside the free libraries, drawn at random (there are 1,320): no name or type was wrong, and 9 comments were
  imprecise (corrected since). Expect a few dozen more like them. Earlier checks did find wrong names.
- **Much of the code steers the compiler.** There are 2,954 empty loops, 3,292 dummy declarations and several stand-in types that only make the old compilers choose the same instructions.
- **The build does more than compile and link.** The object files are adjusted before the link (symbols renamed, references redirected, no code inserted), the linker runs with one byte
  changed, and the original link time and checksum are written into the programs afterwards.
- **Some original data is here as source,** because it was compiled into the programs: the texts, the tables of missions, towns and track sections, a palette, and the constants needed
  to read the game's data file `ar.dat`.

[matching/README.md](matching/README.md) has the full list.

## What is where

| Path | Contents |
|---|---|
| [`matching/`](matching) | the source, and the tables that name its functions and data |
| [`BUILDING.md`](BUILDING.md) | setting up, building, comparing, changing a function |
| [`MAP.md`](MAP.md) | the game's files, the engine's parts, and which address belongs to what |
| [`tools/`](tools) | set-up, build and comparison scripts |
| [`status/`](status) | the results of the comparison, function by function |
| [`analysis/`](analysis) | how the original's layout was found, and tables the tools read |
| [`UNPUBLISHED.md`](UNPUBLISHED.md) | names in comments and notes that refer to files not published here |

To read the game's code, start with `GameMain` in [`matching/game.cpp`](matching/game.cpp), the race itself; [`mainmenu.cpp`](matching/mainmenu.cpp) has the menus,
[`car.cpp`](matching/car.cpp) the cars and [`vdbody.cpp`](matching/vdbody.cpp) the Direct3D driver.

## Contributing

Better names, corrected comments and build reports are welcome, as long as both programs stay identical: see [CONTRIBUTING.md](CONTRIBUTING.md).

## Credits

- **The game's engine:** its two notices name Jukka T. Liimatta and T. Mannfred Carlsson, and Twilight 3D Finland Corp Oy.
- **The libraries in the game:** zlib, libpng, libjpeg and the NeuQuant colour quantiser; [NOTICES.md](NOTICES.md) names their authors and terms.
- **Tools used:** Ghidra, Wine and Python.

## Rights

The game, its engine and its name belong to their owners. The engine's notices read: "ALIBI Copyright 1997 by Jukka T. Liimatta and T. Mannfred Carlsson. All Rights Reserved." and, hidden
in both programs, "ALIBI Copyright 1996-1998 by Twilight 3D Finland Corp Oy (Rn:o 610.892). All Rights Reserved. 3D Graphics Engine 3DGE Copyright 1996-1998 by Twilight 3D Finland Corp Oy
(Rn:o 610.892). All Rights Reserved." This project isn't connected to them, to the game's publisher or to Microsoft, and none of them has approved it. Windows, DirectX, Direct3D and
Visual C++ are names of Microsoft's products, used here only to say what is meant.

This project's own work is under the MIT licence ([LICENSE](LICENSE)). That can't and doesn't cover the game's code, which the files in `matching/` reconstruct. The free libraries have
their own terms ([NOTICES.md](NOTICES.md)).
