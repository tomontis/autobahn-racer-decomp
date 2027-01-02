# Building on Windows

These scripts build the project on Windows without Wine, zsh or `unshield`. They were written for commit 72340f4 and tested on Windows 11 with MSYS2's Python 3.14,
on 2 January 2027: both programs came out identical to the originals. A second test the same day, from a new
clone of commit faff2c4 and the disc images alone, gave the same result. Two error checks were only tried on macOS: `winbuild.py` stops when the linker writes
no program, and `is5.py` ends with exit code 1, without writing the file, when an unpacked file has the wrong size.

| Script | Does the work of |
|---|---|
| `winbuild.py` | `cl6.sh` and `link6.sh`: runs the project's `linkbuild.py` with the compilers and the linker started directly |
| `winrun.py` | the same, for the other scripts that call `cl6.sh` (`unlinked.py`, `build_status.py`) |
| `is5.py` | `unshield`, for the game disc's `DATA1.CAB` |

## Steps

You need your own copies of the game's disc and of the four compiler discs in [BUILDING.md](../../BUILDING.md), section 2, and Python 3 and `bsdtar` on the PATH (MSYS2 has both).
Use short folder paths. Type these in an MSYS2 or Git Bash window, in the project's folder:

```bash
export MSVC_PREFIX=C:/ar/vc AR_WINE_HOME=C:/ar/nowine PYTHONUTF8=1
mkdir -p C:/ar/vc/drive_c C:/ar/nowine/bin C:/ar/game && touch C:/ar/nowine/bin/wine
python3 tools/setup.py --compilers /path/to/vc6-disc1.mdf /path/to/vs6-sp4.iso /path/to/vs97-disc3.iso /path/to/vs97-sp3.iso
python3 tools/windows/is5.py /path/to/DATA1.CAB C:/ar/game
python3 tools/setup.py --game C:/ar/game
python3 tools/windows/winbuild.py . ar.bin d3d.vd
python3 tools/matching/wholefile.py
```

- **The empty `wine` file** is only there because `setup.py` looks for one. Nothing runs it.
- **`setup.py` ends with "NOT READY"** when zsh is missing, which doesn't matter here. What counts is "105 of 105 files correct" for the compilers and "6 of 6" for the game.
- **`is5.py` needs `DATA1.CAB` as a file:** open the disc image in Windows, or unpack it, first. Windows can't open a raw image (often a `.bin` or `.mdf` file). This makes an ordinary one of it,
  `C:/ar/plain.iso`, and unpacks that; the file is then `C:/ar/disc/DATA1.CAB` (these three commands were tried on macOS only):

  ```bash
  mkdir -p C:/ar/disc
  python3 -c "import sys; sys.path.insert(0, 'tools'); import setup; print(setup.plain_iso(*sys.argv[1:]))" /path/to/game-disc.bin C:/ar
  bsdtar -C C:/ar/disc -xf C:/ar/plain.iso
  ```

  When it prints the name of your own image instead, that one is an ordinary image already: unpack it in place of `plain.iso`.
- **`wholefile.py` must print `IDENTICAL`** for both programs. It doesn't notice a change to `winbuild.py` itself: build again after one.

Optional checks:

```bash
python3 tools/windows/winrun.py . tools/matching/unlinked.py
python3 tools/windows/winrun.py . tools/status/build_status.py
```

## Running the game on Windows 11

The first test also started the game. These are results from one PC with a virtual display:

- **It crashed in the intro,** at `ar.bin`+0xB3CB, with the disc's own files too. The game needs a 640x480 display mode with 16-bit colour. When Windows doesn't offer one, it carries on
  without a picture to draw into (`FeScreen::Create` in `matching/mainmenu.cpp`).
- **With cnc-ddraw,** a free replacement for DirectDraw, the menus, the choice of car and a time trial worked with the rebuilt `ar.bin`. That took settings of its own and a stand-in for `d3d.vd`,
  which aren't included here, and the disc's software renderer `soft.vd`. The rebuilt `d3d.vd` hasn't been tried in play on Windows 11.
- **The race clock ran hundreds of times too fast.** That is a fault of the original game on Windows NT, 2000, XP and later (see `ElapsedMs` in `matching/game.cpp`).
- **Seen with cnc-ddraw, causes unknown:** a black window after a race, a crash when the mouse left the 640x480 area in the menu, and one launch that ended by itself.
