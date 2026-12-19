"""Run the actual initialization routine against simulated platform services.
Pass the extracted Windows OBS bin/64bit directory to check exported functions.
"""
from pathlib import Path
import os,sys,subprocess as sp, tempfile, re, hashlib
root=Path(__file__).resolve().parents[1]
src=root/'src'
if len(sys.argv)>1:
    host=Path(sys.argv[1])
    lib={k:sp.check_output(['objdump','-p',str(host/(k+'.dll'))],text=True) for k in ['obs','obs-frontend-api']}
    symbols=[]
    for header in ['obs.hpp']:
        symbols+=re.findall(r'X\([^,]+,\s*(\w+),',(src/header).read_text())
    for name in symbols+['blog']:
        dll='obs-frontend-api' if name.startswith('obs_frontend_') else 'obs'
        assert re.search(r'\b'+name+r'\b',lib[dll]),name
    print('PASS Windows OBS 33.0.3 release libraries export all',len(symbols),'requested OBS APIs and blog')
dll=root/'bin/64bit/DelayShift.dll'
if dll.exists():
    exports=sp.check_output(['objdump','-p',str(dll)],text=True)
    assert 'pei-x86-64' in exports
    for name in ['ver','set_pointer','load','unload','name','author','description']:
        assert 'obs_module_'+name in exports
    print('PASS x64 module exports, SHA256',hashlib.sha256(dll.read_bytes()).hexdigest())
code=(src/'plugin.cpp').read_text()
code=code[code.index('API void obs_module_set_pointer'):]
pre=r'''
#include "obs.hpp"
#include <cstdint>
#include <iostream>
#include <string>
#include <cassert>
#include <vector>
#include <atomic>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <cwchar>
#include <cstdio>
#include <cstdarg>
#define API
#define GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS 1
#define GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT 2
using HMODULE=void*;
using LPCWSTR=const wchar_t*;
namespace fs=std::filesystem;
static std::vector<std::string> menus,logs;
static fs::path home,local;
static size_t keys[2];
static bool webOK=true;
static int saved=60,timer=0;
static std::atomic<bool> running=false;
static std::vector<std::string> registered;
static uint32_t host=(33u<<24)|3;
static std::string missing="";
static void hot(void*,size_t,void*,bool){}
static void event(int,void*){}
static void openPanel(void*){}
static void tick(){}
static void stop(){timer=0;running=false;}
static void loadSelection(){}
static std::string readfile(const fs::path&,int){return "";}
static bool startWeb(){running=webOK;return running;}

static int SetTimer(void*,int,int,void(*)()){return 1;}
static bool GetModuleHandleExW(int,LPCWSTR,HMODULE*p){*p=(void*)1;return true;}
static int GetModuleFileNameW(HMODULE,wchar_t*b,int){wcscpy(b,L"plugins/DelayShift/DelayShift.dll");return 33;}
static unsigned GetEnvironmentVariableW(LPCWSTR,wchar_t*b,int){wcscpy(b,L"local");return 5;}
static HMODULE GetModuleHandleW(LPCWSTR){return (void*)1;}
static void logLine(int,const char *format,...){
 char b[500];va_list ap;va_start(ap,format);vsnprintf(b,sizeof b,format,ap);va_end(ap);logs.emplace_back(b);
}
static size_t regKey(const char* n,const char*,Hot,void*){registered.push_back(n);return 11;}
static void menu(const char*name,Menu cb,void*){assert(cb==openPanel);menus.emplace_back(name);}
static uint32_t getVersion(){return host;}
static void noop(){}
static void* GetProcAddress(HMODULE,const char*n){
 if(missing==n)return nullptr;
 if(!strcmp(n,"blog"))return (void*)logLine;
 if(!strcmp(n,"obs_get_version"))return (void*)getVersion;
 if(!strcmp(n,"obs_hotkey_register_frontend"))return (void*)regKey;
 if(!strcmp(n,"obs_frontend_add_tools_menu_item"))return (void*)menu;
 if(!strcmp(n,"obs_frontend_add_event_callback")||!strcmp(n,"obs_frontend_remove_event_callback"))return (void*)+[](Event,void*){};
 return (void*)noop;
}
'''
post=r'''
int main(){
 fs::create_directories("plugins/DelayShift/data");
 std::ofstream("plugins/DelayShift/data/dock.html")<<"ok";
 assert(obs_module_ver()==host);
 assert(obs_module_load());
 assert(home=="plugins/DelayShift/data"&&timer&&running.load());
 assert(menus.size()==2&&menus[0]=="DelayShift - Open controls"&&menus[1]=="DelayShift - Copy dock URL");
 assert(registered.size()==2&&registered[0]=="DelayShift.Enable"&&registered[1]=="DelayShift.Finish");
 assert(logs.size()==2&&logs.back().find("registration complete")!=std::string::npos);
 obs_module_unload();assert(!timer);
 std::cout<<"PASS simulated OBS 33.0.3 startup, data path, both Tools entries and shutdown\n";
 menus.clear();webOK=false;assert(obs_module_load()&&menus.size()==2);obs_module_unload();
 assert(logs.back().find("unavailable")!=std::string::npos);
 menus.clear();missing="obs_encoder_packet_ref";assert(!obs_module_load()&&menus.empty());
 assert(logs.back().find(missing)!=std::string::npos);
 missing="";host=32u<<24;assert(!obs_module_load()&&menus.empty());
 std::cout<<"PASS blocked port warning, missing API diagnostic, unsupported version check\n";
}
'''
with tempfile.TemporaryDirectory() as tmp:
    test=Path(tmp)/'load.cpp';test.write_text(pre+code+post)
    sp.run(['g++','-std=c++17','-O2','-I',src,test,'-o',Path(tmp)/'load'],check=True)
    sp.run([Path(tmp)/'load'],check=True,cwd=tmp)
