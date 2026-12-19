"""Build Windows and source archives from an explicit list of public files."""
from pathlib import Path
from hashlib import sha256
import re
from zipfile import ZipFile, ZIP_DEFLATED

root=Path(__file__).resolve().parents[1]
dist=root/'dist'
dist.mkdir(exist_ok=True)
name='DelayShift-0.6.0'
source=[
    'README.md','RELEASE.md','BUILDING.md','START-HERE.txt','LICENSE',
    '.gitignore','.gitattributes','.clang-format','.github/workflows/release.yml',
    'Install-OBS33.cmd','Portable-Only.cmd','dock.html',
    'src/bridge.hpp','src/commands.hpp','src/control.hpp','src/engine.hpp',
    'src/formats.inc','src/media.hpp','src/obs.hpp','src/plugin.cpp',
    'src/reel.hpp','src/video.hpp',
    'tests/cache.cpp','tests/countdown.cpp','tests/dock.py','tests/enhanced.py',
    'tests/group.py','tests/media.py','tests/reliability.cpp','tests/run.sh',
    'tests/startup.py','tests/suite.sh','tests/test.cpp',
    'tools/build.sh','tools/clocks.py','tools/package.py'
]
formats=[tuple(map(int,re.findall(r'\d+',s))) for s in
         (root/'src/formats.inc').read_text().splitlines() if s.startswith('{')]
keys=[f'{w}x{h}-{fps}'+('-hevc' if hv else '') for w,h,fps,hv,_ in formats]
assert len(set(keys))==15
installer=(root/'Install-OBS33.cmd').read_text()
assert all(k in installer for k in keys)

def package(windows):
    folder=name+('-Windows-x64' if windows else '-Source')
    target=dist/(folder+'.zip')
    paths=source.copy()
    if windows:
        paths+=['bin/64bit/DelayShift.dll']+['media/'+key+'.clock' for key in keys]
    entries=[]
    with ZipFile(target,'w',compression=ZIP_DEFLATED,compresslevel=6) as z:
        for rel in paths:
            path=root/rel
            assert path.is_file() and not path.is_symlink() and path.stat().st_size>0
            if path.suffix in ('.cmd','.txt'):
                data=path.read_text().replace('\n','\r\n').encode()
            else:data=path.read_bytes()
            if path.suffix=='.dll':assert data[:2]==b'MZ'
            entries.append(sha256(data).hexdigest()+'  '+rel)
            z.writestr(folder+'/'+rel,data)
        if windows:z.writestr(folder+'/SHA256SUMS.txt','\n'.join(entries)+'\n')
    with ZipFile(target) as z:
        assert z.testzip() is None
        assert len(z.namelist())==len(set(paths))+int(windows)
    digest=sha256(target.read_bytes()).hexdigest()
    target.with_suffix('.zip.sha256').write_text(digest+'  '+target.name+'\n')
    print(target.name,target.stat().st_size,digest,flush=True)

if __name__=='__main__':
    package(False)
    package(True)
