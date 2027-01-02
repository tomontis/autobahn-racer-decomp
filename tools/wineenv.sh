# Sourced by msvcenv.sh: which Wine runs the compilers. Sets AR_WINE_HOME, AR_WINE (the program) and AR_WINESERVER.
# Wine's folder (bin/wine in it): AR_WINE_HOME from the environment, WineHQ's app in ~/Applications or /Applications, or the PATH's
if [[ -z ${AR_WINE_HOME:-} ]]; then
  AR_WINE_HOME="$HOME/Applications/Wine Stable.app/Contents/Resources/wine"
  [[ -x $AR_WINE_HOME/bin/wine ]] || AR_WINE_HOME="/Applications/Wine Stable.app/Contents/Resources/wine"
  [[ -x $AR_WINE_HOME/bin/wine ]] || { AR_WINE_HOME=$(whence -p wine); AR_WINE_HOME=${AR_WINE_HOME:h:h}; }
fi
AR_WINE="$AR_WINE_HOME/bin/wine"
AR_WINESERVER="$AR_WINE_HOME/bin/wineserver"
