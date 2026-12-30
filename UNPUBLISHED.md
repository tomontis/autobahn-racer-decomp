# Names that aren't here

Comments, tables and notes mention parts of the project that aren't in this release. They are kept because they explain how a result was found:

- **`src/`, "the C port", `RE_PORT`, `ar_re.dll`, self-tests, `FREEBUILD.md`, `tools/check_vars.py`, `tools/origpass/` and most `tools/*.sh`:** a second version of the game in plain C, with its test programs. `ports/` has its function lists, which `build_status.py` reads; `verified_by` there says how that version was tested: `selftest` (each function against the original's), `screenshot` (pictures compared), `both`, `checkpoints` (only in whole runs) or `none`.
- **`tools/ghidra/`, `tools/c2w/`, `tools/variants/` and scripts such as `whatif.py` or `groupscan.py`:** tools that disassembled the original, looked inside the compiler or tried many spellings of one function.
- **`build/exp/`, `compare/`, "scratchpad", `matching/wip/`, `notes/`, `scratch_archive`, `PROGRESS.md`:** experiments, screenshots, drafts, notes and the work log.
- **Scripts named as in `tools/matching/` that aren't there**, such as `bssorder.py`, `survivors.py`, `objcheck.py` or `layoutdelta.py`: one-time experiments of the matching work.
- **`AUDIT.md`:** the project's audits.
- **Source files such as `track.cpp`, `traffic.cpp`, `gamemain.cpp`, `carphys.cpp`, `envmap.cpp`, `hud.cpp`, `ppmcodec.cpp`, `vddevice.cpp`, `vdclip.cpp` or `meshops3dge.cpp`:** earlier, smaller files, now merged into `game.cpp`, `car.cpp`, `vdbody.cpp`, `mesh3dge.cpp` and others. `.c` files named there and not here are mostly the C port's.

Percentages in comments ("84.6% since ...") are from the time before the function matched.

Nothing in the build needs them.
