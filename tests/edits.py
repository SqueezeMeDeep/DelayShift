"""Decode a looped timer, its audio gain and the user's offline preview."""
from pathlib import Path
import subprocess as sp,tempfile,math,json,array
root=Path(__file__).resolve().parents[1]
c=r'''
#include "commands.hpp"
#include <iostream>
#include <cassert>
using namespace ds;
int main(int argc,char **argv){
 for(auto v: {Import{16,30,4,3,600},Import{102,100,0,0,0}}){
    auto d=unpackImport(packImport(v));
    assert(v.preset==d.preset&&v.duration==d.duration&&v.color==d.color&&v.volume==d.volume&&v.corner==d.corner);
 }
 for(auto bad:{"/test/0","/test/601","/prepare/1/101/4/3/1","/emergency","/prepare/1/5/0/0/5","/prepare/1/5/1/4/1","/prepare/999/5/1/3/1","/prepare/1/5/1/3/5000","/prepare/1/5/1/3/1/7"})
   assert(!actionFor(bad));
 assert(actionFor("/test/180")==-2180 && actionFor("/emergency/confirm")==-2 && actionFor("/preview")==-8);
 auto e=unpackImport(-actionFor("/prepare/6/40/4/2/5"));
 auto f=profile(6).front();
 auto op=std::string(argv[1]);
 Args args;
 if(op=="movie")args=conversion(f,e,"/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
 if(op=="audio")args=soundtrack(e.volume,e.duration);
 if(op=="full")args=soundtrack(100,e.duration);
 if(op=="preview")args=previewOptions(f,true);
 if(op=="check"){
   saveInfo(".",6,true,"sample.mp4",5,40);
   auto set=loadSet(".");
   assert(set.volume==40&&set.overlay==5&&set.milliseconds==5000);
   Engine eng(std::make_shared<Clip>(Clip{Frame{{1},0,0,true}}));
   eng.useReel(set.reels.begin()->second,5);
   eng.set(5);assert(eng.usingOverlay());
   eng.picture(Frame{{1},0,0,true});eng.set(6);assert(!eng.usingOverlay());
   return 0;
 }
 for(auto&a:args)std::cout<<a<<"\n";
}
'''
with tempfile.TemporaryDirectory() as td:
 d=Path(td)
 (d/'test.cpp').write_text(c)
 sp.run(['g++','-std=c++17','-I',root/'src','test.cpp','-o','test'],check=True,cwd=d)
 def args(op):return sp.check_output(['./test',op],cwd=d,text=True).splitlines()
 def ff(*a):return sp.check_output(['ffmpeg','-v','error','-nostdin','-y',*a],cwd=d,timeout=40)
 ff('-f','lavfi','-i','color=black:size=320x180:rate=30:duration=1','-f','lavfi','-i','sine=frequency=600:duration=1','-c:v','libx264','-c:a','aac','sample.mp4')
 for op,name in [('movie','640x360-30.h264'),('audio','audio.aac'),('full','full.aac')]:
    ff('-protocol_whitelist','file','-stream_loop','-1','-i','sample.mp4',*args(op),name)
 args('check')
 ff('-protocol_whitelist','file',*args('preview'))
 def rms(file):
    a=array.array('h',ff('-i',file,'-vn','-f','s16le','-'))
    return math.sqrt(sum(v*v for v in a)/len(a))
 ratio=rms('audio.aac')/rms('full.aac')
 assert .37<ratio<.43,ratio
 data=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json','preview.mp4'],cwd=d))
 assert {s['codec_name'] for s in data['streams']}=={'aac','h264'}
 assert all(4.9<float(s['duration'])<5.15 for s in data['streams'])
 raw=ff('-i','preview.mp4','-vf','fps=1','-f','rawvideo','-pix_fmt','gray','-')
 size=640*360
 assert len(raw)==size*5
 frames=[raw[i:i+size] for i in range(0,len(raw),size)]
 assert all(max(f[300*640:])>140 and max(f[:300*640])<25 for f in frames)
 assert all(sum(abs(x-y) for x,y in zip(a,b))>1000 for a,b in zip(frames,frames[1:]))
 print('PASS 5-second countdown on looped video, lower-right text, audio ratio',round(ratio,3),'and MP4 preview')
