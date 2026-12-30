# Sourced by cl6.sh and link6.sh: where the original compilers run. Sets MSVC_C (their C: drive on this machine) and the
# array msvc_run (the words that start a Windows program there; msvc_run "<extra DLL overrides>" fills it).
#   MSVC_PREFIX=<folder>  the free Wine prefix that holds them (default ~/.wine-autobahn-compile; tools/setup.py makes it)
#   MSVC_WINE=0           the CrossOver bottle msvc6 instead (the project's first setup; the default until 2026-12-29)
# tools/msvcenv.py is the same rule for the Python tools.
# Wine itself: tools/wineenv.sh (AR_WINE_HOME).
source ${${(%):-%x}:A:h}/wineenv.sh
MSVC_PREFIX=${MSVC_PREFIX:-$HOME/.wine-autobahn-compile}
_cxapp=${CX_ROOT:-/Applications/CrossOver.app/Contents/SharedSupport/CrossOver}
_bottle="$HOME/Library/Application Support/CrossOver/Bottles/msvc6"
if [[ ${MSVC_WINE:-} == 0 ]]; then
  MSVC_C=$_bottle/drive_c
  msvc_run() { msvc_run=($_cxapp/bin/wine --bottle msvc6 --cx-app); }
else
  MSVC_C=$MSVC_PREFIX/drive_c
  msvc_run() { msvc_run=(WINEPREFIX=$MSVC_PREFIX "WINEDLLOVERRIDES=winemac.drv,winex11.drv,winewayland.drv=d;mscoree,mshtml=${1:+;$1}" "$AR_WINE"); }
fi
[[ -d $MSVC_C ]] || { print -u2 "no compilers at $MSVC_C (run: python3 tools/setup.py, see BUILDING.md)"; exit 2; }
