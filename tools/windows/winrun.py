"""Runs another script of the repo with the same native replacements for cl6.sh and link6.sh.  winrun.py <repo> <script> [arguments]"""
import os, runpy, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import winbuild                       # takes <repo> from argv
subprocess.run = winbuild.run
sys.argv.pop(0); sys.path.insert(0, os.path.dirname(os.path.abspath(sys.argv[0])))
runpy.run_path(sys.argv[0], run_name='__main__')
