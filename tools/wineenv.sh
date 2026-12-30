# Sourced by the harness scripts (cap.sh, build.sh, selftest.sh, selftest_imgb.sh, play.sh): where the game runs.
# Since 2026-11-15 the harness uses the free Wine (WineHQ's Wine Stable.app, Wine 11) in its own prefix; the CrossOver
# bottles used before were evaluation copies and expired on 2026-11-04.
#   AR_WINE        the wine binary          AR_PREFIX  the headless prefix (null display, no audio)
#   G              its C:\Games             ar_wine    runs wine in the prefix: ar_wine [env...] -- <args>
# The prefix is made by tools/wineprefix.sh. Every start disables the Mac display driver and the audio drivers
# (WINEDLLOVERRIDES), on top of the prefix's Graphics=null / Audio="" settings, so nothing can open a window on the
# screen or play sound, and Mono/Gecko are never offered (nothing is downloaded).
# Wine's folder (bin/wine in it): AR_WINE_HOME from the environment, WineHQ's app in ~/Applications or /Applications, or the PATH's
if [[ -z ${AR_WINE_HOME:-} ]]; then
  AR_WINE_HOME="$HOME/Applications/Wine Stable.app/Contents/Resources/wine"
  [[ -x $AR_WINE_HOME/bin/wine ]] || AR_WINE_HOME="/Applications/Wine Stable.app/Contents/Resources/wine"
  [[ -x $AR_WINE_HOME/bin/wine ]] || { AR_WINE_HOME=$(whence -p wine); AR_WINE_HOME=${AR_WINE_HOME:h:h}; }
fi
AR_WINE="$AR_WINE_HOME/bin/wine"
AR_WINESERVER="$AR_WINE_HOME/bin/wineserver"
AR_PREFIX="$HOME/.wine-autobahn-headless"
# AR_LANE=<one digit> (tools/check_lanes.sh, 2026-12-28): a clone of the prefix, its path as long as the original's so the
# environment keeps its size (cap.sh).
[[ ${AR_LANE:-} == [1-9] ]] && AR_PREFIX="$HOME/.wine-autobahn-headles$AR_LANE"
AR_WINE_OVERRIDES="winemac.drv,winex11.drv,winewayland.drv,winecoreaudio.drv,winepulse.drv,winealsa.drv=d;mscoree,mshtml="
G="$AR_PREFIX/drive_c/Games"
# ar_wine [VAR=value ...] -- <wine arguments>: wine in the prefix with the fixed settings above.
ar_wine() {
  local -a vars
  while (( $# )) && [[ $1 != -- ]]; do vars+=("$1"); shift; done
  [[ ${1:-} == -- ]] && shift
  env "${vars[@]}" WINEPREFIX="$AR_PREFIX" WINEDLLOVERRIDES="$AR_WINE_OVERRIDES" "$AR_WINE" "$@"
}
