"""Check the same FFmpeg argument builder and media readers as the Windows plugin."""
from pathlib import Path
import json, sys, tempfile, subprocess as sp
root=Path(__file__).resolve().parents[1]
def run(*a):
    sp.run(a,check=True,cwd=root)
def ff(*a):
    run('ffmpeg','-v','error','-y','-nostdin',*a)

def check_format(path, width, height, fps, seconds):
    # Raw H.264 r_frame_rate can report field ticks. Check decoded frames
    # and their durations against the known length of each fixture.
    probe=sp.check_output(['ffprobe','-v','error','-select_streams','v:0',
        '-show_entries','stream=width,height,codec_name:frame=duration_time,pkt_duration_time',
        '-of','json',path])
    data=json.loads(probe)
    v=data['streams'][0]
    assert (v['width'],v['height'],v['codec_name'])==(width,height,'h264'),v
    frames=data['frames']
    assert len(frames)==round(seconds*fps),(path,len(frames))
    for frame in frames:
        duration=frame.get('duration_time',frame.get('pkt_duration_time'))
        assert duration and abs(float(duration)-1/fps)<1e-6,(path,frame)

singles={16:(1664,936,60),17:(1664,936,30),18:(1536,864,60),19:(1536,864,30)}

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
    for preset,(w,h,fps) in singles.items():
        file=tmp/f'{w}x{h}-{fps}.h264'
        ff('-protocol_whitelist','file','-i',src,*args(preset),file)
        check_format(file,w,h,fps,2.4)
        ff('-xerror','-i',file,'-f','null','-')
    run(sys.executable,'tests/group.py',tmp,root/'media')
    for preset in singles:
        run(exe,'verify',str(preset),'1',tmp)
        run(exe,'verify',str(preset),'0',tmp)
    ff('-f','lavfi','-i','color=navy:size=320x180:rate=30:duration=61.4',*args(7),tmp/keys[6])
    run(exe,'verify','7','0',tmp)

with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    exe=tmp/'cache'
    run('g++','-O2','-std=c++17','tests/cache.cpp','-o',exe)
    if 'clocks' not in sys.argv:build_clips(tmp,exe)
    if 'clips' not in sys.argv:
        run(exe,'clocks',tmp)
        for w,h,fps in singles.values():
            check_format(tmp/f'{w}x{h}-{fps}.h264',w,h,fps,3)
        for f in tmp.glob('*.*'):
            if f.suffix in ('.h264','.hevc'):
                ff('-xerror','-i',f,'-f','null','-')
