"""Check the same FFmpeg argument builder and media readers as the Windows plugin."""
from pathlib import Path
import sys, tempfile, subprocess as sp
root=Path(__file__).resolve().parents[1]
def run(*a):
    sp.run(a,check=True,cwd=root)
def ff(*a):
    run('ffmpeg','-v','error','-y','-nostdin',*a)

def build_clips(tmp,exe):
    def args(n):
        return sp.check_output([exe,'args',str(n)],text=True).splitlines()
    src=tmp/'Sample & test (1).mp4'
    ff('-f','lavfi','-i','testsrc2=size=320x180:rate=30:duration=2.4',
       '-f','lavfi','-i','sine=frequency=523:duration=2.4','-c:v','libx264','-c:a','aac',src)
    keys=['1920x1080-60.h264','1280x720-60.h264','2560x1440-60-hevc.hevc',
          '852x480-30.h264','854x480-30.h264','640x360-30.h264','284x160-30.h264']
    for i,file in enumerate(keys,1):
        ff('-protocol_whitelist','file','-i',src,*args(i),tmp/file)
        ff('-xerror','-i',tmp/file,'-f','null','-')
    ff('-protocol_whitelist','file','-i',src,*args(0),tmp/'audio.aac')
    ff('-xerror','-i',tmp/'audio.aac','-f','null','-')
    run(exe,'verify','102','1',tmp)
    run(sys.executable,'tests/enhanced.py',tmp)
    ff('-f','lavfi','-i','color=navy:size=320x180:rate=30:duration=61.4',*args(7),tmp/keys[6])
    run(exe,'verify','7','0',tmp)

with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    exe=tmp/'cache'
    run('g++','-O2','-std=c++17','tests/cache.cpp','-o',exe)
    if 'clocks' not in sys.argv:build_clips(tmp,exe)
    if 'clips' not in sys.argv:
        run(exe,'clocks',tmp)
        for f in tmp.glob('*.*'):
            if f.suffix in ('.h264','.hevc'):
                ff('-xerror','-i',f,'-f','null','-')
