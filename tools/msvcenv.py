"""msvcenv.py: where the original compilers are, for the Python tools (the same rule as tools/msvcenv.sh). ROOT is the
project's folder, DRIVE_C the C: drive the compilers are on, RUN the command words and ENV the variables that start a Windows
program there. From a script in tools/<folder>/:
  sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); import msvcenv"""
import os, shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOME = os.path.expanduser('~')
PREFIX = os.environ.get('MSVC_PREFIX') or os.path.join(HOME, '.wine-autobahn-compile')
BOTTLE = os.path.join(HOME, 'Library/Application Support/CrossOver/Bottles/msvc6')
OVERRIDES = 'winemac.drv,winex11.drv,winewayland.drv=d;mscoree,mshtml='


def wine_home():
    """Wine's folder (bin/wine in it), or None: AR_WINE_HOME when it is set, else WineHQ's app in ~/Applications or /Applications, the PATH"""
    if os.environ.get('AR_WINE_HOME'): return os.environ['AR_WINE_HOME']        # as it is, even when there is no wine in it
    app = 'Applications/Wine Stable.app/Contents/Resources/wine'
    for d in (os.path.join(HOME, app), '/' + app):
        if d and os.access(os.path.join(d, 'bin', 'wine'), os.X_OK): return d
    w = shutil.which('wine')
    return os.path.dirname(os.path.dirname(w)) if w else None


if os.environ.get('MSVC_WINE') == '0':
    DRIVE_C = BOTTLE + '/drive_c'
    RUN = [(os.environ.get('CX_ROOT') or '/Applications/CrossOver.app/Contents/SharedSupport/CrossOver') + '/bin/wine', '--bottle',
           'msvc6', '--cx-app']
    ENV = {}
else:
    DRIVE_C = PREFIX + '/drive_c'
    RUN = [os.path.join(wine_home() or '', 'bin', 'wine')]
    ENV = {'WINEPREFIX': PREFIX, 'WINEDLLOVERRIDES': OVERRIDES}
