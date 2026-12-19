"""Build original muted standby screens and ten-minute countdowns with FFmpeg.

Only the Windows distribution needs the generated files. Every second starts
on a closed GOP, allowing the engine to change the time during a hold.
"""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import os, subprocess, sys, time, re

root = Path(__file__).resolve().parents[1]
out = root / "media"
out.mkdir(exist_ok=True)
font = os.getenv('DELAYSHIFT_FONT', '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')
assert Path(font).is_file(), 'Install DejaVu Sans Bold or set DELAYSHIFT_FONT'
formats = [tuple(map(int, re.findall(r'\d+', line))) for line in
           (root/'src/formats.inc').read_text().splitlines() if line.startswith('{')]

def build(fmt):
    w,h,fps,hevc,_ = fmt
    key = f'{w}x{h}-{fps}' + ('-hevc' if hevc else '')
    if sys.argv[1:] and key not in sys.argv[1:]:
        return
    ext = 'hevc' if hevc else 'h264'
    dest = out / (key + '.clock')
    if dest.exists():
        return
    s = min(w,h)
    # Run drawtext once per second. Duplicate each picture *before* encoding
    # to get correctly numbered predictive frames at the target cadence.
    def text(value, size, y, color, when):
        return (f"drawtext=fontfile='{font}':fontsize={round(size*s)}:text='{value}':"
                f"fontcolor={color}:x=(w-text_w)/2:y=h/2+{round(s*y)}-text_h/2:enable='{when}'")
    digits = r'%{eif\:floor((602-n)/60)\:d\:2}\:%{eif\:mod(602-n,60)\:d\:2}'
    barw = round(s*.067)*2
    vf = ','.join([text('PLEASE STAND BY', .045, 0, '0xe8eff6', 'lt(n,2)'),
                   text('ADDING DELAY', .037, -.118, '0x70e3ca', 'gte(n,2)'),
                   text(digits, .163, .025, '0xf3f7fa', 'gte(n,2)'),
                   f'drawbox=x=(iw-{barw})/2:y=ih/2+{round(s*.166)}:w={barw}:h={max(2,round(s*.005))}:c=0x70e3ca:t=fill',
                   f'fps={fps}'])
    params = 'aud=1:repeat-headers=1:scenecut=0:open-gop=0:bframes=0'
    codec = ['-c:v','libx264','-x264-params',params] if not hevc else [
        '-c:v','libx265','-x265-params',params+':log-level=error:pools=3:frame-threads=2:info=0']
    start = time.monotonic()
    tmp=dest.with_suffix('.partial')
    subprocess.run(['ffmpeg','-y','-nostdin','-v','error','-f','lavfi','-i',
        f'color=c=0x10161f:s={w}x{h}:r=1:d=602', '-vf',vf,'-threads','3', *codec,
        '-pix_fmt','yuv420p','-preset','ultrafast','-crf','20','-g',str(fps),'-bf','0',
        '-f',ext,tmp],check=True)
    tmp.replace(dest)
    print(key, dest.stat().st_size, round(time.monotonic()-start, 1), 's', flush=True)

with ThreadPoolExecutor(max_workers=int(os.getenv("JOBS","2"))) as pool:
    list(pool.map(build, sorted(formats, key=lambda t: t[3], reverse=True)))
