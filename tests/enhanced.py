"""Inject four, five or six encoders and two audio tracks through one copy of the actual packet callback."""
from pathlib import Path
import os, subprocess as sp,sys,re,tempfile
root=Path(__file__).resolve().parents[1]
src=(root/'tests/group.py').read_text()
ns={'__file__':str(root/'tests/group.py')}
exec(src[:src.index("post=r'''")],ns)
pre=ns['pre']
post=r'''
struct Profile{uint32_t w,h,div;const char*codec;const char*file;};
#if TRACKS == 4 || TRACKS == 5
Profile ladder[]={{1920,1080,1,"h264","1920x1080-60"},{1280,720,1,"h264","1280x720-60"},{852,480,2,"h264","852x480-30"},{640,360,2,"h264","640x360-30"}
#if TRACKS == 5
,{284,160,2,"h264","284x160-30"}
#endif
};
#else
Profile ladder[]={{2560,1440,1,"hevc","2560x1440-60"},{1920,1080,1,"h264","1920x1080-60"},{1280,720,1,"h264","1280x720-60"},{854,480,2,"h264","854x480-30"},{640,360,2,"h264","640x360-30"},{284,160,2,"h264","284x160-30"}};
#endif
constexpr size_t nVideo=sizeof(ladder)/sizeof(ladder[0]);
int main(int argc,char**argv){
    assert(argc==4);fs::path root=argv[1],logs=argv[2];int total=atoi(argv[3]);
    fs::create_directories(logs);B.active=false;hookup();defaults.clear();
    selected=loadSet(root);
    std::vector<std::ofstream> out;
    std::vector<std::shared_ptr<const Reel>> media;
    for(size_t t=0;t<nVideo;t++){
        auto q=ladder[t];string name=q.file;
        bool hv=string(q.codec)=="hevc";
        string key=name+(hv?"-hevc":"");
        auto re=selected.reels.at(key);
        media.push_back(re);
        defaults[key].standby=std::make_shared<Clip>(Clip{re->video.front()});
        out.emplace_back(logs/(name+(hv?".hevc":".h264")),std::ios::binary);
    }
    obs_output_get_video_encoder2=[](void*,size_t i)->void*{return i<nVideo?&ladder[i]:nullptr;};
    obs_output_get_audio_encoder=[](void*,size_t i)->void*{return i<2?(void*)&A.proc:nullptr;};
    obs_encoder_get_codec=[](void*v){return v==&A.proc?"aac":((Profile*)v)->codec;};
    obs_encoder_get_width=[](void*v){return ((Profile*)v)->w;};
    obs_encoder_get_height=[](void*v){return ((Profile*)v)->h;};
    obs_encoder_get_frame_rate_divisor=[](void*v){return ((Profile*)v)->div;};
#if TRACKS == 4 || TRACKS == 5
    auto missing=selected.reels.extract("852x480-30");assert(!missing.empty());
    scan();assert(!A.proc);publish();std::cout<<"missing "<<state<<"\n";
    assert(state.find("Missing 852x480-30 AVC")!=string::npos);
    assert(state.find("Missing support on track 3")!=string::npos);
    apply(total);assert(!wanted);outputs.clear();selected.reels.insert(std::move(missing));
#endif
    auto sizeBefore=ladder[2].w;
    ladder[2].w=850;scan();apply(total);assert(!wanted&&!A.proc);outputs.clear();ladder[2].w=sizeBefore;
    ladder[3].codec="av1";scan();apply(total);assert(!wanted&&!A.proc);outputs.clear();ladder[3].codec="h264";
    scan();assert(A.proc&&tracks().size()==nVideo);
    auto lanes=outputs[&A]->renditions();
    for(auto &t:lanes){t->lastVideo=Output::millis();t->lastAudio=Output::millis();}
    lanes[2]->lastVideo-=4000;apply(total);assert(!wanted);lanes[2]->lastVideo=Output::millis();
    auto feed=[&](bool video,size_t track,Tick us,bool key)->Bytes{
        Packet pkt{};pkt.type=video;pkt.track=track;pkt.us=us;pkt.pts=pkt.dts=us;pkt.key=key;
        pkt.encoder=video?(void*)&ladder[track]:(void*)&A.proc;
        pkt.size=2;pkt.data=Output::allocate(2);pkt.data[0]=video?0xaa:0xbb;pkt.data[1]=uint8_t(track);
        A.proc(&A,&pkt,nullptr,A.user);
        assert(pkt.dts==us&&pkt.track==track&&pkt.size);
        Bytes result(pkt.data,pkt.data+pkt.size);obs_encoder_packet_release(&pkt);return result;
    };
    message.clear();saved=total;publish();std::cout<<"ready "<<state<<"\n";
    apply(total);assert(wanted==total);
    int j=0;
    for(int i=0;i<(total+3)*60;++i){
        for(int t=0;t<nVideo;++t){
            if(i%ladder[t].div)continue;
            auto result=feed(true,t,i*second/60,i%120==0);
            if(i<120){assert(result.size()>2);continue;}
            if(i<(total+2)*60){
                int pos=(i-120)/ladder[t].div;
                auto expect=media[t]->video[pos%media[t]->video.size()];
                assert(result==expect.bytes);
                out[t].write((char*)result.data(),result.size());
            }else{
                assert(lanes[t]->engine->mode==Mode::Playing&&lanes[t]->engine->delay()>=total*second);
                assert(result[result.size()-1]==t&&result[result.size()-2]==0xaa);
            }
        }
        while(j*1024*second/48000<(i+1)*second/60){
            Tick us=j*1024*second/48000;
            for(size_t t=0;t<2;t++){
                auto result=feed(false,t,us,false);
                if(us<2*second)assert(result.size()==6);
                else if(us<(total+2)*second)assert(result==*media[0]->soundAt(us-2*second));
                // The first full source AAC packet is j=94 (2.005333 seconds).
                // At a fractional packet boundary it can still be too young.
                else if(us < total*second + 94*1024*second/48000)
                    assert(result==Bytes({0x21,0x10,0x04,0x60,0x8c,0x1c}));
                else assert(result==Bytes({0xbb,uint8_t(t)}));
            }
            j++;
        }
    }
    for(auto &t:lanes)assert(t->engine->delay()==total*second);
    publish();std::cout<<"delayed "<<state<<"\n";
    apply(-1);assert(finishing);
    for(int i=(total+3)*60;i<(2*total+9)*60;++i){
        for(int t=0;t<nVideo;++t)if(i%ladder[t].div==0)feed(true,t,i*second/60,i%120==0);
        if(i%3==0)publish();
    }
    assert(!wanted&&!finishing);for(auto&t:lanes)assert(t->engine->mode==Mode::Live);
    outputs.clear();
    std::cout<<"PASS single output, "<<nVideo<<" video tracks + two audio tracks, "<<total<<" seconds, loop and return, refused unknown codec/size and stale track\n";
}
'''
with tempfile.TemporaryDirectory() as work:
    d=Path(work);source=d/'test.cpp';source.write_text(pre+ns['segment']+post)
    for count in (4,5,6):
        flags=['-DTRACKS='+str(count)]
        sp.run(['g++',*flags,'-std=c++17','-O2','-I',str(root/'src'),str(source),'-o',d/'test'],check=True)
        sp.run([d/'test',Path(sys.argv[1]).resolve(),d,'5'],check=True,cwd=d)
        for f in d.glob('*.h26*'):
            sp.run(['ffmpeg','-v','error','-xerror','-i',f,'-f','null','-'],check=True)
        for f in d.glob('*.hevc'):
            sp.run(['ffmpeg','-v','error','-xerror','-i',f,'-f','null','-'],check=True)
