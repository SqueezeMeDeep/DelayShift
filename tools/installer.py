"""Build and verify the self-contained, fixed-destination Windows setup."""
from pathlib import Path
from hashlib import sha256
from tempfile import TemporaryDirectory
import os,subprocess as sp,shutil
def make_setup(root,keys,name):
    pairs=[('DelayShift.dll','bin/64bit/DelayShift.dll'),('data/dock.html','dock.html')]
    pairs+=[('data/media/'+k+'.clock','media/'+k+'.clock') for k in keys]
    members=[(dst,root/src, (root/src).stat().st_size,sha256((root/src).read_bytes()).hexdigest()) for dst,src in pairs]
    target=root/'dist'/(name+'-Setup-x64.exe')
    with TemporaryDirectory() as td:
        td=Path(td)
        (td/'payload.inc').write_text(''.join('{L"%s",%d,"%s"},\n'%(dst,size,h) for dst,src,size,h in members))
        sp.run([os.getenv('ZIG','zig'),'c++','-target','x86_64-windows-gnu','-std=c++17','-O2','-s','-municode','-Wl,--subsystem,windows','-I',td,root/'tools/setup.cpp',root/'tools/setup.rc','-o',td/'setup.exe','-luser32','-lshell32','-lbcrypt'],check=True)
        pe=sp.check_output(['objdump','-p',td/'setup.exe'],text=True)
        assert 'Windows GUI' in pe and 'pei-x86-64' in pe and b'asInvoker' in (td/'setup.exe').read_bytes()
        shutil.copyfile(td/'setup.exe',target)
        with target.open('ab') as out:
            for _,src,_,_ in members:
                with src.open('rb') as f:shutil.copyfileobj(f,out)
    with target.open('rb') as exe:
        assert exe.read(2)==b'MZ'
        exe.seek(-sum(x[2] for x in members),2)
        for dst,_,size,h in members:assert sha256(exe.read(size)).hexdigest()==h,dst
        assert not exe.read(1)
    digest=sha256(target.read_bytes()).hexdigest()
    target.with_suffix('.exe.sha256').write_text(digest+'  '+target.name+'\n')
    print(target.name,target.stat().st_size,digest,flush=True)
