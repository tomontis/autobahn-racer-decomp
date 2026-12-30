#!/bin/zsh
# Link objects with the game's linker under Wine (tools/msvcenv.sh says where; BUILDING.md how it gets there).
# C:\LINKSP4 holds what the original was linked with, from the owner's SP4 disc:
# BIN\LINK.EXE 6.00.8447 and LIB\LIBC.LIB (md5 d46f8cb6..., all 645 runtime functions of both programs byte-identical to it plus the first release's LIBCI.LIB, PROGRESS
# 2026-11-02 15:38). The library path searches C:\LINKSP4\LIB first, then C:\VC98\LIB (the first release's LIBCI.LIB
# and the import libraries); C:\VC98\LIB's own (first-release) LIBC.LIB is therefore never used.
# Usage: tools/matching/link6.sh <dir with the objects> <output name> [link options...] -- <object files in order>
# A libs.txt in the directory ("name.lib member.obj ..." per line) has those libraries built first (LINK /LIB, members
# in that order) and given after the objects, in its order.
# Writes the output, its .map and link6.out (the linker's messages) into the directory.
# The linker runs as C:\LINKNAT\BIN\LINK.EXE: C:\LINKSP4\BIN's with one byte of its import table changed (the DLL
# name MSVCRT.dll -> MSVCRN.dll). Beside it are CVTRES.EXE, MSPDB60.DLL and MSVCRN.DLL, the owner's SP4 msvcrt.dll
# 6.00.8797 (stamp 38C58112). Wine always gives a program its builtin msvcrt, whose qsort orders equal keys differently
# from Microsoft's (the original was linked on Windows); LINK.EXE sorts the import thunks and the folded functions'
# sections with qsort, so only Microsoft's gives the original's import table (analysis/link6_layout.md, 2026-11-06).
# LINK6_TAIL (environment): libraries given after libs.txt's, e.g. ar.bin's gdi32.lib.
set -u
dir=${1:A}; out=$2; shift 2
opts=()
while (( $# )) && [[ $1 != -- ]]; do opts+=("$1"); shift; done
[[ ${1:-} == -- ]] && shift
objs=("$@")
source ${0:A:h:h}/msvcenv.sh   # MSVC_C, msvc_run: the free Wine prefix or the CrossOver bottle
msvc_run "msvcrt=n,b"; run=($msvc_run); W=$MSVC_C/work
job=$W/link.$$
mkdir -p $job
trap 'rm -rf $job' EXIT
for o in $objs; do cp $dir/$o $job/; done
for f in $dir/*.def(N); do cp $f $job/; done
print -l $objs > $job/objs.rsp
libs=()
: > $job/link6.out
if [[ -s $dir/libs.txt ]]; then
  while read -r lib members; do
    for o in ${=members}; do cp $dir/$o $job/; done
    (cd $job && env -i HOME="$HOME" USER="$USER" PATH=/usr/bin:/bin WINEDEBUG=-all \
      $run "C:\\LINKNAT\\BIN\\LINK.EXE" /LIB /nologo /OUT:${lib#+} ${=members} \
      >> $job/link6.out 2>&1 < /dev/null) && [[ -f $job/${lib#+} ]] || { tr -d '\r' < $job/link6.out; echo "link6: ${lib#+} not built"; exit 1; }
    # +name.lib: a library an object's directive names (found in the current directory), not on the command line
    [[ $lib == +* ]] || libs+=($lib)
  done < $dir/libs.txt
fi
(cd $job && env -i HOME="$HOME" USER="$USER" PATH=/usr/bin:/bin WINEDEBUG=-all \
  LIB="C:\\LINKSP4\\LIB;C:\\VC98\\LIB" \
  $run "C:\\LINKNAT\\BIN\\LINK.EXE" /nologo $opts /OUT:$out /MAP:${out:r}.map @objs.rsp $libs ${=LINK6_TAIL:-} \
  >> $job/link6.out 2>&1 < /dev/null)
rc=$?
tr -d '\r' < $job/link6.out | grep -v '^Using a 32-bit prefix' > $dir/link6.out
cat $dir/link6.out
(( rc )) && { echo "link6: LINK ended with exit code $rc"; exit 1; }
for f in $out ${out:r}.map; do [[ -f $job/$f ]] && cp $job/$f $dir/; done
[[ -f $job/$out ]] || { echo "link6: no output written"; exit 1; }
