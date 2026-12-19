"""Run the source's scan, command and status code with two simulated OBS output lifetimes. """
import sys, pathlib, tempfile, subprocess
p=pathlib.Path(__file__).resolve().parents[1]
code=(p/'src/plugin.cpp').read_text()
# Compile scan and apply unchanged, with platform services (timers, UI, persistence and OBS discovery) stubbed.
segment=code[code.index('static std::map<void'):code.index('static void CALLBACK tick')]
pre=r'''
#include "bridge.hpp"
#include "media.hpp"
#include "commands.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cassert>
#include <cmath>
using UINT_PTR=uintptr_t;
using std::string;
namespace fs=std::filesystem;
static fs::path local=".";
static string state,message;
static bool loading=false,cancelled=false;
static bool preparing(){return false;}
static CustomSet selected;
static bool custom(){return selected.preset!=0;}
static std::map<string,DefaultSet> defaults;
static std::mutex accessLock;
static void choose(int,bool){}
static void resetMedia(){}
static void mediaStatus(std::ostringstream&){}
static std::shared_ptr<const Clip> getClip(string key){
 if(!defaults.count(key))return nullptr;
 return defaults.at(key).standby;
}
struct Endpoint{bool active=true, reconnect=false; Proc proc=nullptr;void* user=nullptr;};
static Endpoint A,B;
static void hookup(){
 defaults["1920x1080-60"].standby=std::make_shared<Clip>(Clip{Frame{{0xcc},-1,0,true}});
 obs_enum_outputs=[](Enum callback,void*d){callback(d,&A);callback(d,&B);};
 obs_output_get_flags=[](void*)->uint32_t{return 8;};
 obs_output_active=[](void*o){return ((Endpoint*)o)->active;};
 obs_output_reconnecting=[](void*o){return ((Endpoint*)o)->reconnect;};
 obs_output_get_ref=[](void*o){return o;};
 obs_output_release=[](void*){};
 obs_output_get_name=[](void*e){return e==&A?"OBS":"Aitum";};
 obs_output_get_id=[](void*){return "rtmp_output";};
 obs_output_get_delay=[](void*)->uint32_t{return 0;};
 obs_output_get_video_encoder2=obs_output_get_audio_encoder=[](void*o,size_t i)->void*{return i?nullptr:(o==&A?(void*)&A:(void*)&B);};
 // Use separate marker addresses to distinguish audio and video in the encoder stubs.
 obs_output_get_audio_encoder=[](void*,size_t i)->void*{return i?nullptr:static_cast<void*>(&A.proc);};
 obs_encoder_get_codec=[](void*e){return e==&A.proc?"aac":"h264";};
 obs_encoder_get_width=[](void*)->uint32_t{return 1920;};
 obs_encoder_get_height=[](void*)->uint32_t{return 1080;};
 obs_encoder_get_frame_rate_divisor=[](void*)->uint32_t{return 1;};
 obs_encoder_get_sample_rate=[](void*)->uint32_t{return 48000;};
 obs_encoder_get_extra_data=[](void*e,uint8_t**b,size_t*n){static uint8_t video[]={0,0,1,103,5,9},audio[]={17,144};*b=e==&A.proc?audio:video; *n=e==&A.proc?2:6;return true;};
 obs_get_video_info=[](VideoInfo* v){v->num=60;v->den=1;return true;};
 obs_output_add_packet_callback=[](void*o,Proc f,void*u){auto &e=*(Endpoint*)o;e.proc=f;e.user=u;};
 obs_output_remove_packet_callback=[](void*o,Proc,void*){((Endpoint*)o)->proc=nullptr;};
 bmalloc=std::malloc;
 obs_encoder_packet_release=[](Packet*p){free((long*)p->data-1);};
}
'''
post=r'''
bool step(Endpoint& e,int i,int phase){
 long* b=(long*)malloc(sizeof(long)+1);*b=1;
 Packet f{};f.data=(uint8_t*)(b+1);f.data[0]=0xee;f.size=1;f.type=1;f.us=i*second/60;f.key=((i-phase)%120==0);
 if(e.proc){
    e.proc(&e,&f,nullptr,e.user);
    auto *o=static_cast<Output*>(e.user);
    o->lastAudio=Output::millis();
 }
 bool unchanged=f.size==1&&f.data[0]==0xee;
 obs_encoder_packet_release(&f);return unchanged;
}
void log(const char* name){publish();std::cout<<name<<" "<<state<<"\n";}
// Run a standard one-encoder RTMP output with either a real countdown
// or a user clip. Video timing is simulated at the encoder's native rate.
static Format single{};
static void checkSingle(int id,const fs::path& clips,const fs::path& clocks){
 single=profile(id).at(0);
 auto key=single.key();
 defaults[key]=loadClock(clocks,single);
 obs_encoder_get_width=[](void*)->uint32_t{return single.width;};
 obs_encoder_get_height=[](void*)->uint32_t{return single.height;};
 obs_get_video_info=[](VideoInfo* v){v->num=single.fps;v->den=1;return true;};
 for(bool clip:{false,true}){
   A=Endpoint{};B.active=false;
   if(clip){
     saveInfo(clips,id,true,"Test.mp4");
     selected=loadSet(clips);
   }
   scan();
   assert(A.proc&&outputs.size()==1&&tracks().size()==1);
   auto& stream=*outputs.at(&A);
   assert(!stream.multitrack&&stream.mediaKey()==key&&stream.engine);
   assert(stream.engine->hasReel()==clip&&stream.engine->hasClock()!=clip);
   assert(step(A,0,0));
   apply(5);assert(wanted==5);
   const int tick=60/single.fps;
   for(int i=tick;i<420;i+=tick)assert(!step(A,i,0));
   for(int i=420;i<=600;i+=tick)step(A,i,0);
   assert(stream.engine->mode==Mode::Playing&&stream.engine->delay()==5*second);
   apply(-1);
   for(int i=600+tick;i<=1080;i+=tick){step(A,i,0);if(i%12==0)publish();}
   assert(stream.engine->mode==Mode::Live&&!wanted&&!finishing);
   outputs.clear();selected={};
   std::cout<<"PASS standard RTMP "<<key<<" "<<(clip?"custom clip":"countdown")<<" and live return"<<std::endl;
 }
 defaults.erase(key);
}
int main(int argc,char** argv){
 hookup();
 if(argc==3){
    for(int id:{16,17,18,19})checkSingle(id,argv[1],argv[2]);
    return 0;
 }
 B.active=false;scan();step(A,0,0);assert(outputs.size()==1);
 apply(5);assert(wanted==5);
 for(int i=1;i<=600;i++){step(A,i,0);if(i%15==0)publish();}
 assert(outputs.at(&A)->engine->mode==Mode::Playing&&outputs.at(&A)->engine->delay()==5*second);
 apply(-1);
 for(int i=601;i<1200;i++){step(A,i,0);if(i%15==0)publish();}
 assert(!wanted&&!finishing&&outputs.at(&A)->engine->mode==Mode::Live);
 std::cout<<"PASS one RTMP output with no Aitum, 5 s hold, delayed playback and end"<<std::endl;
 outputs.clear(); A=Endpoint{}; B=Endpoint{};
 scan();step(A,0,0);step(B,0,60);apply(30);
 for(int i=0;i<=1805;i++){step(A,i,0);step(B,i,60);}
 log("30.083s, before end");apply(-1);
 publish();assert(outputs[&A]->engine->mode==Mode::Returning&&outputs[&B]->engine->mode==Mode::Returning);
 for(int i=1806;i<=1921;++i){
   step(A,i,0);step(B,i,60);
   for(auto &v:outputs)assert(v.second->engine->mode==Mode::Returning||v.second->engine->mode==Mode::Live);
 }
 log("32.017s, after coordinated cancel");
 assert(!finishing&&!wanted);
 apply(5);
 for(int i=1922;i<2510;++i){step(A,i,0);step(B,i,60);}
 apply(-1);bool sawWait=false;
 for(int i=2510;i<3959;++i){
    step(A,i,0);step(B,i,60);
    auto a=outputs[&A]->engine->mode,b=outputs[&B]->engine->mode;
    sawWait|=a==Mode::Ready||b==Mode::Ready;
    if(a==Mode::Live||b==Mode::Live)assert(a!=Mode::Finishing&&b!=Mode::Finishing&&a!=Mode::Ready&&b!=Mode::Ready);
    if(i%4==0)publish();
 }
 assert(sawWait&&!finishing&&!wanted);
 log("Both feeds ended after draining");
 publish();apply(5);step(A,3960,0);step(B,3960,60);
 A.active=B.active=false;scan();log("both stopped");
 A.active=true;scan();step(A,0,0);log("new after both stopped");apply(5);
 for(int i=0;i<600;i++)step(A,i,0);
 B.active=true;
 int before=0,after=0;
 for(int i=0;i<15;i++)before+=step(B,i,0);
 scan();
 for(int i=15;i<120;i++)after+=step(B,i,0);
 assert(!after&&wanted==5);log("new B before second keyframe");
 std::cout<<"B original packets before next scan="<<before<<" after attachment before IDR="<<after<<"\n";
 for(int i=120;i<481;i++)step(B,i,0);
 A.reconnect=true;scan();A.reconnect=false;scan();step(A,0,0);log("A reset timestamps, B still active");
 outputs.clear(); A=Endpoint{}; B=Endpoint{}; wanted=0; finishing=false;
 scan();step(A,0,0);step(B,0,0);apply(30);
 for(int i=0;i<60*94;i++){
   step(A,i,0);
   if(i>=60*30||!(i%2))step(B,i,0);
 }
 assert(outputs[&B]->engine->delay()>=30*second);log("94s, after recovery");outputs.clear();
 A=Endpoint{}; B=Endpoint{}; wanted=0; finishing=false;scan();step(A,0,0);step(B,0,0);apply(5);
 for(int i=0;i<60*20;i++){
    if(i%15==0){scan();publish();}
    step(A,i,0);if(i<60*10)step(B,i,0);
 }
 outputs[&B]->lastVideo-=10000;
 log("Stale video, B still marked active");
 assert(state.find("Stale A/V")!=string::npos);
 apply(20);assert(wanted==5);
 outputs[&B]->lastVideo=Output::millis();
 outputs[&B]->lastAudio-=10000;
 apply(15);assert(wanted==5);
 outputs[&B]->lastAudio=Output::millis();
 outputs[&B]->bps=2000000;apply(600);assert(wanted==5);
 log("Over budget");
 // Simulate replacement allocation failure. The original belongs to OBS.
 obs_encoder_packet_release=[](Packet*p){if(!--*reinterpret_cast<long*>((long*)p->data-1))free((long*)p->data-1);};
 obs_encoder_packet_ref=[](Packet*dst,Packet*src){*dst=*src;++*((long*)src->data-1);};
 bmalloc=[](size_t)->void*{throw std::bad_alloc();};
 for(int type:{0,1}){
    long* mem=(long*)malloc(sizeof(long)+1);*mem=1;
    Packet f{};f.data=(uint8_t*)(mem+1);f.size=1;f.data[0]=0xee;f.type=type;f.us=20*second;
    A.proc(&A,&f,nullptr,A.user);assert(f.data&&f.size>0&&f.data[0]==(type?0xcc:0x21));obs_encoder_packet_release(&f);
 }
 assert(outputs[&A]->engine->mode==Mode::Fault);outputs.clear();
 std::cout<<"PASS group return, late arming, stale A/V, memory check and emergency media"<<std::endl;
}
'''
with tempfile.TemporaryDirectory() as td:
 src=pathlib.Path(td)/'test.cpp';src.write_text(pre+segment+post)
 subprocess.run(['g++','-std=c++17','-O2','-I',str(p/'src'),str(src),'-o','group'],cwd=td,check=True)
 subprocess.run(['./group',*sys.argv[1:]],cwd=td,check=True)
