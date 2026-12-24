# SPDX-License-Identifier: GPL-2.0-or-later
"""Test profile recognition and the go-live handoff with a real cached video and FFmpeg."""
import pathlib
import subprocess
import tempfile
from group import pre, segment, p

stub = pre[:pre.index('static bool adapting()')] + pre[pre.index('static CustomSet selected;'):]
worker = r'''
#include <future>
#include <atomic>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
static bool fail=false,stall=false;
static int slot=1;
static fs::path slotPath(int){return ".";}
static fs::path findFFmpeg(){return "ffmpeg";}
static bool convert(fs::path,fs::path in,fs::path out,const Args& args,bool,int fps,const std::atomic<bool>* stop){
 if(fail){std::ofstream(out)<<"interrupted";return false;}
 if(stall){while(!*stop)usleep(1000);return false;}
 Args cmd={"ffmpeg","-nostdin","-v","error","-y","-protocol_whitelist","file",
           "-threads","2","-filter_threads","1","-r",std::to_string(fps),"-i",in.string()};
 cmd.insert(cmd.end(),args.begin(),args.end());cmd.push_back(out.string());
 std::vector<char*> argv; for(auto& s:cmd)argv.push_back(s.data());
 argv.push_back(nullptr);
 pid_t pid;
 if(posix_spawnp(&pid,"ffmpeg",nullptr,nullptr,argv.data(),environ))return false;
 int status=0;
 return waitpid(pid,&status,0)==pid && WIFEXITED(status) && WEXITSTATUS(status)==0;
}
#include "background.hpp"
'''
test = r'''
static VideoInfo info{};
static std::map<string,string> settings;
static void testProfile(){
 obs_get_video_info=[](VideoInfo* v){*v=info;return true;};
 obs_frontend_get_profile_config=[]()->void*{return &A;};
 config_get_string=[](void*,const char* section,const char* name){return settings[string(section)+"."+name].c_str();};
 config_get_int=[](void*,const char* section,const char* name)->int64_t{return settings[string(section)+"."+name]=="on"?2:0;};
 config_get_bool=[](void*,const char* section,const char* name){return settings[string(section)+"."+name]=="on";};
 obs_get_encoder_codec=[](const char* id){return string(id)=="hardware"?"hevc":"";};
 assert(!configuredFormat().preset);
 int index=0;
 for(auto f:formats){
   info.outputWidth=f.width;info.outputHeight=f.height;info.num=f.fps*1000;info.den=1001;
   settings["SimpleOutput.StreamEncoder"]=f.hevc?"nvenc_hevc":"nvenc";
   assert(configuredFormat().preset==++index);
 }
 settings["Output.Mode"]="Advanced";settings["AdvOut.Encoder"]="hardware";
 info.outputWidth=2560;info.outputHeight=1440;info.num=60000;
 assert(configuredFormat().preset==3);
 settings["AdvOut.Encoder"]="obs_nvenc_av1_tex";assert(!configuredFormat().preset);
 settings["AdvOut.Encoder"]="obs_x264";settings["AdvOut.RescaleFilter"]="on";
 settings["AdvOut.RescaleRes"]="1664x936";assert(configuredFormat().preset==16);
 settings["AdvOut.RescaleRes"]="1536x864";assert(configuredFormat().preset==18);
 settings["AdvOut.RescaleRes"]="1280x800";assert(!configuredFormat().preset);
 settings["AdvOut.RescaleFilter"]="off";assert(configuredFormat().preset==10);
 settings["Stream1.EnableMultitrackVideo"]="on";assert(configuredFormat().preset==102);
 assert(requestedFormats()==FormatSet({1,2,3,4,5,6,7}));
 info.outputWidth=1920;info.outputHeight=1080;
 assert(configuredFormat().preset==101 && requestedFormats()==FormatSet({1,2,4,5,6,7}));
 auto command=actionFor("/prepare/0/40/4/2/60");
 assert(command<=-10000&&unpackImport(-command).preset==0&&unpackImport(-command).duration==60);
 assert(actionFor("/prepare/0/0/0/0/0")==-10000);
 std::cout<<"PASS 19 standard formats, fractional fps, Advanced rescale, HEVC, Enhanced profiles, unsupported output and automatic import"<<std::endl;
}
static void beginResize(){
 auto target=requestedFormats();
 assert(!refreshQualities(target,true)&&!adapting());
 stableSince-=1000;
 assert(!refreshQualities(target,false)&&!adapting());
 assert(!refreshQualities(target,true)&&adapting());
}
int main(){
 hookup();testProfile();
 saveInfo(".",6,true,"clip.mp4",0,40);
 selected=loadSet(".");
 const auto source=selected.reels.at(formats[5].key());
 assert(source->video.size()==36);
 B.active=false;
 obs_output_get_video_encoder2=[](void*,size_t i)->void*{return i==0?&A:i==1?&B:nullptr;};
 obs_encoder_get_width=[](void*e)->uint32_t{return e==&A?1920:640;};
 obs_encoder_get_height=[](void*e)->uint32_t{return e==&A?1080:360;};
 obs_encoder_get_frame_rate_divisor=[](void*e)->uint32_t{return e==&A?1:2;};
 defaults["640x360-30"].standby=defaults["1920x1080-60"].standby;
 scan();assert(A.proc&&tracks().size()==2&&requestedFormats()==FormatSet({1,6}));
 auto original=A.user;
 auto check=[&](bool attached){for(auto [p,lane]:tracks()){
  assert(lane->fallback!=attached&&lane->engine&&lane->engine->hasReel()==attached);
 }};
 check(false);attachPrepared();check(false);
 for(int i:{0,1}){
   fail=i==0;stall=i==1;beginResize();if(stall)apply(actionFor("/cancel"));
   resizeJob.wait();assert(!refreshQualities(requestedFormats(),true));
   assert(!adaptationIssue(requestedFormats()).empty()&&!adapting()&&!fs::exists("1920x1080-60.h264.partial"));
   assert(!refreshQualities(requestedFormats(),true)&&!adapting());
   assert(selected.reels.size()==1&&selected.reels.begin()->second==source);
   apply(actionFor("/retry-video"));check(false);
 }
 stall=fail=false;beginResize();resizeJob.wait();assert(refreshQualities(requestedFormats(),true));
 assert(selected.reels.size()==2&&selected.reels.at(formats[0].key())->video.size()==72);
 assert(selected.reels.at(formats[0].key())->audio==source->audio);
 wanted=10;attachPrepared();check(false);
 finishing=true;wanted=0;attachPrepared();check(false);
 finishing=false;attachPrepared();check(true);assert(original==A.user);
 assert(!refreshQualities(requestedFormats(),true)&&!adapting());
 std::cout<<"PASS live track detection overrides profile, failure and cancel preserve selection, retry, group switches together between delays"<<std::endl;
 // Switch profiles, drop the unused extra, then reload it without invoking FFmpeg.
 assert(!refreshQualities({6},true)); stableSince-=1000;
 assert(!refreshQualities({6},true)&&selected.reels.size()==1);
 fail=true; beginResize(); resizeJob.wait(); assert(refreshQualities(requestedFormats(),true));
 assert(selected.reels.size()==2); check(true);
 outputs.clear();stopAdaptation();
 // Convert the same custom clip across codecs, then use the HEVC copy
 // as the original import in an independent profile at 480p30.
 fail=false;
 auto transcode=[](const fs::path &in,const fs::path &out,const Args &args,int fps){
  return convert("ffmpeg",in,out,args,false,fps,&stopResize);
 };
 auto larger=addVariants(".",selected,{3},transcode,[]{return false;});
 assert(larger.reels.at(formats[2].key())->video.size()==72);
 fs::create_directory("other");
 fs::copy_file(formats[2].filename(),fs::path("other")/formats[2].filename());
 saveInfo("other",3,false,"other.mp4");
 auto smaller=addVariants("other",loadSet("other"),{4,5},transcode,[]{return false;});
 assert(smaller.reels.at(formats[3].key())->video.size()==36);
 assert(smaller.reels.at(formats[4].key())->video.size()==36);
 std::cout<<"PASS automatic H.264 to HEVC at 1440p60 and HEVC to both 480p30 H.264 widths"<<std::endl;
 auto reload=loadSet(".");assert(loadVariant(".",reload,formats[0]));
 assert(reload.reels.size()==2&&reload.volume==40);
 {std::ofstream bad(marker(".",formats[0]));bad<<1;}
 auto recovered=loadSet(".");assert(!loadVariant(".",recovered,formats[0]));assert(recovered.reels.size()==1);
 clearVariants(".");assert(!fs::exists(marker(".",formats[0]))&&loadSet(".").reels.size()==1);
 std::cout<<"PASS existing clip migration, shared audio, cached restart, invalid variant isolation and reset"<<std::endl;
}
'''
with tempfile.TemporaryDirectory() as td:
    src = pathlib.Path(td) / 'automatic.cpp'
    src.write_text(stub + worker + segment + test)
    def run(*args):
        subprocess.run(args, cwd=td, check=True)
    run('g++', '-std=c++17', '-O2', '-pthread', '-I', str(p/'src'), str(src), '-o', 'automatic')
    run('ffmpeg','-v','error','-f','lavfi','-i','testsrc2=size=640x360:rate=30','-frames:v','36',
        '-c:v','libx264','-threads','2','-bf','0','-g','30','-x264-params',
        'aud=1:repeat-headers=1:scenecut=0:open-gop=0','640x360-30.h264')
    run('ffmpeg','-v','error','-f','lavfi','-i','anullsrc=r=48000:cl=stereo','-t','1.2','-c:a','aac','audio.aac')
    run('./automatic')
    for file in ('1920x1080-60.h264','2560x1440-60-hevc.hevc','other/852x480-30.h264','other/854x480-30.h264'):
        run('ffmpeg','-v','error','-xerror','-i',file,'-f','null','-')
