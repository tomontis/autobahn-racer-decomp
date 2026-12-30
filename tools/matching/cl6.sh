#!/bin/zsh
# Compile one source file with the game's compilers under Wine (tools/msvcenv.sh says where; BUILDING.md how they get there).
# Headless: the Mac display driver is off.
# Usage: tools/matching/cl6.sh <file.c|file.cpp> [cl options...]   (default options: /O2)
# CL6=VC98SP4 (default: the game's compiler, the owner's SP4 over the first release, c2 12.00.8799), VC98
# (the disc's first release 12.00.8168) or VC98SP5 (c2 12.00.8966) picks the compiler. CL6_C2=<Windows path>
# runs another code generator (cl's /B2), e.g. CL6_C2='C:\VBC2\C2.EXE' = Visual Basic 6's (12.00.8783).
# An option @NAME picks the compiler per file instead (targets.tsv rows use it): @VC50P = Visual C++ 5.0
# Professional (Visual Studio 97 disc 3, cl/c2 11.00, the owner's).
# @VC50SP3 = the same with the owner's Visual Studio 97 Service Pack 3 (c1xx/c2 11.00.7303, c1 11.00.7113;
# cl unchanged): the libraries' compiler. It differs from the first release only in its alignment filler (npad 3
# before a jump table is lea ecx,[ecx+0], not nop + mov edi,edi: libjpeg's jpeg_default_colorspace), so every VC5
# row uses it.
# Writes <file>.obj and the listing <file>.cod (/FAsc) next to the source; prints the compiler's messages.
# The C2W_* variables passed on below belong to an experiment of this project that isn't published; the build sets none.
set -u
cv=${CL6:-VC98SP4}
src=${1:A}; shift
opts=("$@")
for o in $opts; do [[ $o == @* ]] && cv=${o#@}; done
opts=(${opts:#@*}); (( $#opts )) || opts=(/O2)
[[ -n ${CL6_C2:-} ]] && opts+=("/B2$CL6_C2")
source ${0:A:h:h}/msvcenv.sh   # MSVC_C, msvc_run: the free Wine prefix or the CrossOver bottle
msvc_run; run=($msvc_run); W=$MSVC_C/work
job=$W/job.$$
mkdir -p $job
trap 'rm -rf $job' EXIT
cp $src $job/
# headers next to the source (matching/*.h) are copied too, so #include "x.h" works
for h in ${src:h}/*.h(N); do cp $h $job/; done
name=${src:t}
# wine's output goes to a file, not a pipe: a wineserver started by this compile inherits the descriptor and lives on
# while other compiles use it, so a pipe would not reach end-of-file until the server exits (parallel scans stalled)
(cd $job && env -i HOME="$HOME" USER="$USER" PATH=/usr/bin:/bin WINEDEBUG=-all C2W_LOG="${C2W_LOG:-}" C2W_PRIO="${C2W_PRIO:-}" C2W_RLOG="${C2W_RLOG:-}" C2W_SLOG="${C2W_SLOG:-}" C2W_FW="${C2W_FW:-}" C2W_WLOG="${C2W_WLOG:-}" C2W_PLOG="${C2W_PLOG:-}" C2W_WATCH="${C2W_WATCH:-}" C2W_PRIO_FIRST="${C2W_PRIO_FIRST:-}" \
  INCLUDE="C:\\$cv\\INCLUDE" LIB="C:\\$cv\\LIB" \
  $run "C:\\$cv\\BIN\\CL.EXE" /nologo /c $opts /FAsc /Fa${name:r}.cod $name \
  > $job/cl6.out 2>&1 < /dev/null)
tr -d '\r' < $job/cl6.out | grep -v '^Using a 32-bit prefix\|^'$name'$'
[[ -f $job/${name:r}.obj ]] || { echo "cl6: no object written"; exit 1; }
cp $job/${name:r}.obj ${src:r}.obj
cp $job/${name:r}.cod ${src:r}.cod
