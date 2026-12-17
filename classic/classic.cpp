#include "classic_common.h"
#include <MinHook.h>
#include <cstdio>
#include <new>
namespace {
using u8=uint8_t;
using Tick=int(*)(void*);
Tick origMenu{},origPlayer{};
uintptr_t base;
template<typename T>T& at(uintptr_t r){return *reinterpret_cast<T*>(base+r);}
template<typename T>T& field(void* p,size_t o){return *reinterpret_cast<T*>(static_cast<char*>(p)+o);}
constexpr auto lives=0x3ee804,bombs=0x3ee805,power=0x3ed034,practice=0x3ed7d0,replay=0x3ed7b8,demo=0x3ed7d1;
constexpr auto input=0x955390,previous=0x955394;
bool visible=false,editing=false,pending=false;
int row=0,values[]={2,3,128},limit[]={8,8,128},locked[3]{};
unsigned flags=0;
bool foreground(){
#ifdef CLASSIC_TEST
    return false;
#endif
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);return pid==GetCurrentProcessId();
}
bool edge(int k){
    static bool old[256]{};
    bool now=GetAsyncKeyState(k)<0,hit=now&&!old[k];old[k]=now;return hit;
}
// The Classic ASCII queue copies at most 63 visible characters per entry.
void line(int y,const char* text,uint32_t color=0xffffffff){
    if(!text||strlen(text)>58||at<unsigned>(0x3e64a0)>=250)return;
    auto& tint=at<uint32_t>(0x3e559c);auto saved=tint;tint=color;
    float position[]={38.f,float(y),0.f};
    using Print=void(*)(void*,float*,const char*,...);
    reinterpret_cast<Print>(base+0x8480)((void*)(base+0x3e02f0),position,"%s",text);
    tint=saved;
}
int value(int i){return i==0?at<u8>(lives):i==1?at<u8>(bombs):at<uint16_t>(power);}
void set(int i,int v){
    if(i==0)at<u8>(lives)=u8(v);
    else if(i==1)at<u8>(bombs)=u8(v);
    else at<uint16_t>(power)=uint16_t(v);
}
#include "panel.h"
int menu(void* p){
    hidePanel();expanded=false;
    flags=0;visible=false;
    const bool stage=field<int>(p,0x11608)==19&&field<int>(p,0x9450)>=30&&at<u8>(practice)==1;
    if(!stage){editing=false;pending=false;return origMenu(p);}
    unsigned keys=at<unsigned>(input)&~at<unsigned>(previous);
    if(!editing){
        if(!(keys&0x100)||(keys&0x200))return origMenu(p);
        editing=true;row=0;keys=0;
    }
    if(keys&0x200){editing=false;pending=false;return 1;}
    if(keys&0x100){editing=false;pending=true;return origMenu(p);}
    if(keys&0x10)row=(row+2)%3;
    if(keys&0x20)row=(row+1)%3;
    int delta=((keys&0x80)?1:0)-((keys&0x40)?1:0);
    if(delta){
        int step=(row==2 && !(at<unsigned>(input)&4))?8:1;
        values[row]=std::clamp(values[row]+delta*step,0,limit[row]);
    }
    const char* names[]={"LIVES","BOMBS","POWER"};
    line(132,"THPRAC   STAGE PRACTICE",0xff80ffff);
    for(int i=0;i<3;++i){
        char text[56];sprintf_s(text,"%c %-6s   < %3d >",row==i?'>':' ',names[i],values[i]);
        line(164+i*20,text,row==i?0xffffff60:0xffffffff);
    }
    line(238,"Z START    X BACK");line(258,"SHIFT: POWER STEP 1");
    return 1;
}
void lockResources(){
    for(int i=0;i<3;i++)if(flags&(2u<<i))set(i,locked[i]);
}
int player(void* p){
    if(p!=(void*)(base+0xbb89f0)||at<u8>(replay)||at<u8>(demo)){
        hidePanel();expanded=false;visible=false;pending=false;flags=0;return origPlayer(p);
    }
    if(pending){
        if(at<u8>(practice)==1)for(int i=0;i<3;i++)set(i,values[i]);
        pending=false;
    }
    bool focus=foreground();
    if(edge(VK_BACK)&&focus)visible=!visible;
    if(edge(VK_F10)&&focus){expanded=!visible||!expanded;visible=true;}
    for(int i=0;i<4;++i)if(edge(VK_F1+i)&&focus){
        flags^=1u<<i;if(i)locked[i-1]=std::clamp(value(i-1),0,limit[i-1]);
        visible=true;
    }
    if(edge(VK_F6)&&focus){flags^=32;visible=true;}
    if(edge(VK_F8)&&focus)flags=0;
    auto& state=field<u8>(p,0x73b8);
    auto& timer=field<int>(p,0x7378);
    if((flags&1)&&(state==0||state==3)){state=3;timer=std::max(timer,2);}
    lockResources();
    if((flags&2)&&locked[0]==0)at<u8>(lives)=1;
    auto cur=at<unsigned>(input),prev=at<unsigned>(previous);
    bool bomb=(flags&32)&&state==2&&value(1)>0&&field<int>(p,0x7254)>0;
    if(bomb){at<unsigned>(input)|=2;at<unsigned>(previous)&=~2u;}
    int result=origPlayer(p);
    if(bomb){at<unsigned>(input)=cur;at<unsigned>(previous)=prev;}
    lockResources();
    drawPanel();
    return result;
}
DWORD WINAPI start(void*){
    base=(uintptr_t)GetModuleHandleW(nullptr);
    if(!supportedFile(executablePath()))return 1;
    auto pid=GetCurrentProcessId();
    auto m=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Shared),mapName(pid).c_str());
    if(!m||GetLastError()==ERROR_ALREADY_EXISTS)return 2;
    auto data=(Shared*)MapViewOfFile(m,FILE_MAP_ALL_ACCESS,0,0,sizeof(Shared));
    auto mutex=CreateMutexW(nullptr,FALSE,mutexName(pid).c_str());
    if(!data||!mutex)return 3;
    new(data)Shared();
    if(MH_Initialize()!=MH_OK||
       MH_CreateHook((void*)(base+0x2ccf0),(void*)menu,(void**)&origMenu)!=MH_OK||
       MH_CreateHook((void*)(base+0x4a4b0),(void*)player,(void**)&origPlayer)!=MH_OK||
       MH_EnableHook(MH_ALL_HOOKS)!=MH_OK){
        wcscpy_s(data->status.message,L"TH06 Classic: game callbacks unavailable.");
        data->status.error=1;return 4;
    }
    data->status.ready=1;return 0;
}
}
#ifndef CLASSIC_TEST
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);auto t=CreateThread(nullptr,0,start,nullptr,0,nullptr);if(t)CloseHandle(t);}
    return TRUE;
}
#endif
