"""Runs the repo's linkbuild.py on Windows: replaces only the two zsh/Wine wrappers (cl6.sh, link6.sh) with native runs
of the same commands.  winbuild.py <repo> [linkbuild arguments]"""
import glob, os, shutil, subprocess, sys, tempfile
from types import SimpleNamespace
repo = os.path.abspath(sys.argv.pop(1)); sys.path[:0] = [os.path.join(repo, 'tools', 'matching'), os.path.join(repo, 'tools')]
import linkbuild, msvcenv
C = os.path.abspath(msvcenv.DRIVE_C); real = subprocess.run

def env(tmp, **kw):      # a clean environment, as env -i in the originals
    return dict(SystemRoot=os.environ['SystemRoot'], PATH=os.environ['SystemRoot'] + r'\System32', TMP=tmp, TEMP=tmp, **kw)

def go(job, e, *cmd):
    r = real(list(cmd), cwd=job, env=e, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return r.returncode, r.stdout.decode('latin-1').replace('\r', '')

def cl6(src, *opts):
    cv = ([o[1:] for o in opts if o[0] == '@'] or ['VC98SP4'])[-1]
    opts = [o for o in opts if o[0] != '@'] or ['/O2']
    d, name = os.path.split(os.path.abspath(src)); st = os.path.splitext(name)[0]
    with tempfile.TemporaryDirectory(dir=os.path.join(C, 'work'), prefix='job.') as j:
        for f in [src] + glob.glob(glob.escape(d) + '/*.h'): shutil.copy(f, j)
        rc, o = go(j, env(j, INCLUDE=rf'{C}\{cv}\INCLUDE', LIB=rf'{C}\{cv}\LIB'), rf'{C}\{cv}\BIN\CL.EXE', '/nologo', '/c', *opts, '/FAsc', f'/Fa{st}.cod', name)
        if not os.path.exists(f'{j}/{st}.obj'): return SimpleNamespace(returncode=1, stdout=f'rc={rc}\n{o}', stderr='cl6: no object written')
        for x in ('.obj', '.cod'): shutil.copy(f'{j}/{st}{x}', f'{d}/{st}{x}')
    return SimpleNamespace(returncode=0, stdout=o, stderr='')

def link6(d, out, *a, tail=''):
    k = a.index('--'); opts, objs = a[:k], a[k + 1:]; log = ''; link = rf'{C}\LINKNAT\BIN\LINK.EXE'
    with tempfile.TemporaryDirectory(dir=os.path.join(C, 'work'), prefix='link.') as j:
        for f in objs: shutil.copy(f'{d}/{f}', j)
        for f in glob.glob(glob.escape(d) + '/*.def'): shutil.copy(f, j)
        open(j + '/objs.rsp', 'w').write('\n'.join(objs) + '\n'); libs = []
        for l in open(d + '/libs.txt'):
            lib, *m = l.split(); n = lib.lstrip('+')
            for f in m: shutil.copy(f'{d}/{f}', j)
            rc, o = go(j, env(j), link, '/LIB', '/nologo', '/OUT:' + n, *m); log += o
            if rc or not os.path.exists(f'{j}/{n}'): print(log, f'link6: {n} not built, rc={rc}'); return SimpleNamespace(returncode=1)
            if lib[0] != '+': libs.append(lib)
        mp = os.path.splitext(out)[0] + '.map'
        rc, o = go(j, env(j, LIB=rf'{C}\LINKSP4\LIB;{C}\VC98\LIB'), link, '/nologo', *opts, '/OUT:' + out, '/MAP:' + mp, '@objs.rsp', *libs, *tail.split())
        log += o; open(d + '/link6.out', 'w').write(log); print(log, end='')
        if rc: print('link6: LINK ended with exit code', rc); return SimpleNamespace(returncode=1)
        for f in (out, mp):
            if os.path.exists(f'{j}/{f}'): shutil.copy(f'{j}/{f}', d)
        if not os.path.exists(f'{j}/{out}'): print('link6: no output written'); return SimpleNamespace(returncode=1)
    return SimpleNamespace(returncode=0)

def run(cmd, **kw):
    s = os.path.basename(cmd[0])
    if s == 'cl6.sh': return cl6(*cmd[1:])
    if s == 'link6.sh': return link6(*cmd[1:], tail=kw['env'].get('LINK6_TAIL', ''))
    return real([sys.executable] + cmd[1:] if cmd[0] == 'python3' else cmd, **kw)
if __name__ == "__main__": linkbuild.subprocess = SimpleNamespace(run=run)
if __name__ == "__main__": linkbuild.main()
