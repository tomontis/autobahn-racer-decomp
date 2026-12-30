# Results by function

`python3 tools/status/build_status.py` compiles every file of `matching/targets.tsv` with the game's compiler (about 30 seconds; `--no-compile` reuses the last
output), compares each function with the original, and writes these tables here:

- `functions.csv`: every function of `ar.bin` and `d3d.vd` with its address, size, state and name (the source's; where the source has none, the C port's or Ghidra's, such as `FUN_0042bf58`). `kind` says "game code" for everything that isn't Microsoft's or made by the compiler, so for zlib, libpng and libjpeg too; `system` tells them apart;
- `matching.csv`: the comparison of each function in detail;
- `checks.csv`: the check suites' last results;
- `plan.csv`: the project's work plan, only where `plan.tsv` exists (it isn't in the release).

It ends with exit code 1 and writes nothing when a file doesn't compile. It ends with exit code 1 too when an original isn't the known file, and, after writing the tables, when a whole file differs, or when a function differs (this needs `i686-w64-mingw32-objdump`) or refers to a wrong address. When the programs weren't linked from the current sources, it writes "not run" for the whole files and still ends with 0: `tools/matching/wholefile.py` is the check for that. Its inputs are `matching/targets.tsv`, `analysis/inventory.tsv`,
`analysis/export_d3d/bodies.tsv`, `analysis/vdcrt_pairs.tsv`, `ports/*.tsv` and `checks.tsv`.

`checks.tsv` is kept by hand, except the results of `whole_files`, which the script measures. All of its checks can be repeated with the files here.

States, as the script assigns them:
- **byte-identical / matching**: a row in `matching/targets.tsv`; cmpfn.py says MATCH, or not yet.
- What "byte-identical" leaves out: the runtime (linked from Microsoft's LIBC), and voodoo.vd, soft.vd and autobahn.exe, which
  are not in the tables.
- **rebuilt**: in the C port, which is not part of this release; listed in `ports/*.tsv`.
- **kept original**: runtime functions left out of the C port on purpose (exception handling, floating-point
  exceptions and maths), in ar.bin and d3d.vd. Four of d3d.vd's EH handler stubs are counted here too, though they are the compiler's.
- **compiler-generated**: unwind funclets, EH handler stubs and the two SEH blocks of 0x42BF00. The compiler emits them with their function.
