# Building

How to build and check this project from nothing. Written and tested on 2026-12-29, on macOS 26 with an Apple silicon Mac: a copy in a new
folder, set up from the discs alone, gave both programs identical to the originals.

**On Linux** the same steps work: tested on 2 January 2027 on Ubuntu 26.04.1 in WSL2 (64-bit x86) with Wine 11.0, from a new clone and the disc images. Both programs came out identical.

**On Windows** the steps differ: see [tools/windows/README.md](tools/windows/README.md) (tested on Windows 11, 2 January 2027).

The build compiles `matching/` with the original compilers and links it with Microsoft's runtime libraries. The result is `ar.bin` and `d3d.vd`, identical to
the originals. What that covers, and what it doesn't, is in `matching/README.md`, "What this is".

**You need your own copies** of Microsoft's compilers and, for part of it, of the game. This project contains neither, and no script downloads anything.
`ar.bin` builds without any of the game's files. `d3d.vd` needs your own `d3d.vd` for the logo in it, and `wholefile.py` needs both originals to compare with.

## 1. Programs

- **Wine** 11 (WineHQ's "Wine Stable" app), in `~/Applications` or `/Applications`, or a `wine` on the PATH. Apple silicon also needs Rosetta 2.
  A Wine anywhere else: set `AR_WINE_HOME` to the folder that holds `bin/wine`.
- **zsh, bsdtar**: part of macOS. On Linux they are packages.
- **Python 3.9 or newer**: macOS has only a stand-in that needs Apple's Command Line Tools (`xcode-select --install`); any other Python 3 will do.
- **unshield** (`brew install unshield`): only to unpack the game from its disc.

**On Ubuntu**, add WineHQ's package source first ([WineHQ's instructions](https://gitlab.winehq.org/wine/wine/-/wikis/Debian-Ubuntu)). Then this installs everything but Python, which Ubuntu has already:

```bash
sudo apt install --install-recommends winehq-stable zsh libarchive-tools unshield
```

`bsdtar` is in `libarchive-tools`. The compilers are 32-bit programs, but WineHQ's 64-bit package was enough for them. Other distributions, a Linux outside WSL and other versions of Wine are untested.

## 2. The game and the compilers

Give the setup script disc images or folders. It finds the files by name and accepts only the exact ones, by SHA-256
(`tools/setup_files.tsv`), so it doesn't matter how a disc or folder is laid out.

```bash
python3 tools/setup.py --game /path/to/game-disc.iso
```

Raw images work too, for the game (often a `.bin` file) and for the compilers (the `.mdf` below).

This ends with "NOT READY" and exit code 1 as long as the compilers are missing; the game's part is done when it says "6 of 6 files correct".

```bash
python3 tools/setup.py --compilers /path/to/vc6-disc1.mdf /path/to/vs6-sp4.iso /path/to/vs97-disc3.iso /path/to/vs97-sp3.iso
```

| Medium | Used for | Files |
|---|---|---|
| Visual C++ 6.0 Professional, disc 1 | headers, import libraries, LIBCI.LIB, MSPDB60.DLL | 85 |
| Visual Studio 6.0 Service Pack 4 | the C++ compiler, the linker, LIBC.LIB | 8 |
| Visual Studio 97 Professional, disc 3 | Visual C++ 5.0's CL.EXE and headers | 7 |
| Visual Studio 97 Service Pack 3 | the C compiler of the libraries | 4 |
| the game's disc | `ar.bin`, `ar.dat`, `autobahn.exe`, `d3d.vd`, `soft.vd`, `voodoo.vd` | 6 |

- **Editions tested:** the German Visual C++ 6.0 disc; Service Pack 4 in German and in English/French/Spanish (both give identical programs); the
  English part of the Visual Studio 97 discs. Another edition's files are refused, though they may well work.
- **Where they go:** the compilers into a new Wine prefix, `~/.wine-autobahn-compile`; the game into `original_extracted/`. Both are only
  read by the build. A file that is already there is never replaced (only `matching/vdlogo.h` is made again when it is wrong).
- **The logo:** `--game` also writes `matching/vdlogo.h`, the DirectX logo that `d3d.vd` contains, from your own `d3d.vd`. It isn't part of the published source.
  If the game's files are already in place, `python3 tools/setup.py --game` alone makes it.
- **The one changed byte:** the script makes a copy of LINK.EXE that loads `MSVCRN.DLL`, which is Microsoft's own `msvcrt.dll` from Service Pack 4 under another
  name. Wine always substitutes its own `msvcrt.dll`, whose sorting orders equal entries differently and would change the program.

**For `ar.bin` alone** the compilers are enough: the script then still ends with "NOT READY", because the game's files and `vdlogo.h` are missing, but
"105 of 105 files correct" for the compilers is all that build needs.

Without arguments the script only checks, and says what is missing and which disc has it:

```bash
python3 tools/setup.py
```

## 3. The byte-matching build

```bash
python3 tools/matching/linkbuild.py ar.bin d3d.vd
```

```bash
python3 tools/matching/wholefile.py
```

The first takes about 20 seconds and writes `build/link6/ar.bin/ar.exe` and `build/link6/d3d.vd/d3d.vd`. Without the game's files, build only `ar.bin`
(`python3 tools/matching/linkbuild.py ar.bin`) and compare the file's SHA-256 (`shasum -a 256`) with the one below. The second must print:

```
ar.bin IDENTICAL 565248 bytes, SHA-256 ad12201a9d82f7af1467eb6bdf8e52764be053bb85bb6d8ac038c040a5e4b81a
d3d.vd IDENTICAL 176128 bytes, SHA-256 78e2cadc635b84a4908c2b545bf89a02eecf3112749dfc28078ddcdd4ddc8587
```

Optionally, `python3 tools/matching/unlinked.py` checks the compiled functions that aren't in the finished programs (about 6 seconds). It ends with
exit code 1 when it finds one that isn't the original's code and isn't a listed exception, when a listed exception no longer applies, or when there is no build of the current sources to look at. The few functions it prints as `UNVERIFIED` are listed exceptions as long as the exit code is 0.

Also optionally, `python3 tools/matching/uncalled.py -c` checks the list of the functions that `ar.bin` never uses (`analysis/uncalled.tsv`; under a second). It prints the two counts and nothing else when the list is right.

`python3 tools/status/build_status.py` compares function by function instead, and writes the tables in `status/`: `functions.csv`, which is part of the project, and two more that git ignores (`status/README.md` describes them). It also needs `analysis/`.

To see how one function differs, use `tools/matching/cmpfn.py` (the next section has an example); it needs `i686-w64-mingw32-objdump` (Homebrew: `mingw-w64`; Ubuntu: `binutils-mingw-w64-i686`, not tried). So does `build_status.py` when a function differs. The build and the other checks don't.

Some things no check looks at: addresses in the running text of comments, most of the numbers in the documents, and a placeholder function whose code changes but not its size. A changed `LIBC.LIB` that gives the same programs is noticed by `setup.py` only.

### Changing a function

An example, with `LensFlare::DrawElements` at 0x401580 of `ar.bin`:

1. **Find it.** `matching/targets.tsv` has a row per function: file, compiler options, name in the object file, original address, name.

   ```bash
   grep -i 401580 matching/targets.tsv
   ```

   It is in `vec3.cpp`. For an address inside a function, take the last function before it in the linker's map, `build/link6/ar.bin/ar.map`. In the source, `orig 0x401580` stands above the function. `matching/symbols.tsv` has the names and addresses of variables.
2. **Change it** in `matching/vec3.cpp`, and build with `linkbuild.py` as above.
3. **Compare the whole program:** `wholefile.py` prints `DIFFERS` and the first addresses that differ.
4. **Compare the function:** `-a` shows only the places that differ, original and rebuilt side by side.

   ```bash
   python3 tools/matching/cmpfn.py -a build/link6/ar.bin/vec3.obj '?DrawElements@LensFlare@@' 401580
   ```

   When the bytes are the same it prints `MATCH`.

## 4. Locations you can change

| Variable | Meaning | Default |
|---|---|---|
| `AR_WINE_HOME` | Wine's folder, with `bin/wine` in it | the Wine Stable app, then the PATH |
| `MSVC_PREFIX` | the compilers' Wine prefix | `~/.wine-autobahn-compile` |
| `MSVC_WINE=0` | use a CrossOver bottle named `msvc6` instead | not set |

`tools/wineenv.sh`, `tools/msvcenv.sh` and `tools/msvcenv.py` hold these rules; every other script asks them.

## When something fails

| Message | Meaning |
|---|---|
| `no compilers at ...` | step 2 hasn't been done, or `MSVC_PREFIX` points elsewhere |
| `WRONG, from ...` in `setup.py` | a file in place isn't the expected version; move it away and run the setup again |
| `NOT COMPARED` in `wholefile.py` | the original in `original_extracted/` is missing or isn't the known file; run `python3 tools/setup.py` to see which |
| `NOT BUILT` or `STALE` in `wholefile.py` | the last build failed, or a source, header or build script changed since; build again |
| `DIFFERS` in `wholefile.py` | the program was built, but isn't the original; the addresses listed show where |
