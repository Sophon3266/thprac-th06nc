#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include "sections.h"

constexpr uint32_t Magic = 0x4e435031, Protocol = 10, ReplayProtocol = 7;
constexpr wchar_t ExpectedHash[]=L"581f6c679100eebe2baf33cc786ad8c2d6306b86e0ee1b3cb945692320067ed6";
enum class GameBuild { Unsupported, Original, Steam25306795, Steam27253772 };
enum Flags : uint32_t { Invincible=1, InfiniteLives=2, InfiniteBombs=4, InfinitePower=8,
    TimeLock=16, AutoBomb=32, CustomRank=64, KeepBgm=128 };
struct Settings {
    int enabled=1, stage=1, difficulty=1, shot=0, spell=-1, frame=0;
    int lives=8, bombs=8, power=128, graze=0, point=0, rank=32;
    uint64_t score=0;
    uint32_t flags=0, restart=0;
    int fakeShot=-1, section=0, phase=0, dialogue=0;
    int fps=60;
    uint32_t reserved=0;
};
struct Status {
    int ready=0, error=0, stage=0, difficulty=0, frame=0, lives=0, bombs=0, power=0, rank=0;
    uint32_t starts=0;
    uint64_t score=0;
    uint32_t flags=0, exports=0;
    int misses=0, bombsUsed=0;
    wchar_t message[160]{};
};
// UI language follows thprac's locale order: Chinese, English, Japanese.
// Keep it outside Settings so it cannot affect practice or replay parameters.
struct Shared {
    uint32_t magic=Magic, version=Protocol;
    Settings settings{}; Status status{};
    int language=1, practiceEnabled=1, lowLatencyState=0;
    uint32_t lowLatencyError=0;
};
// Supplied by the bridge before injection; immutable for this game process.
struct LaunchOptions { uint32_t magic=Magic, version=Protocol; int practice=1, lowLatency=0, language=1; };
inline std::wstring mapName(DWORD pid) { return L"Local\\Th06ClassicPractice_"+std::to_wstring(pid); }
inline std::wstring mutexName(DWORD pid) { return mapName(pid)+L"_lock"; }
inline std::wstring launchName(DWORD pid) { return mapName(pid)+L"_launch"; }
inline std::wstring executablePath(HMODULE module=nullptr) {
    std::wstring s(32768,L'\0'); auto n=GetModuleFileNameW(module,s.data(),DWORD(s.size())); s.resize(n); return s;
}
inline std::wstring directory(const std::wstring& p) { return p.substr(0,p.find_last_of(L"\\/")); }
inline GameBuild identifyBuild(const std::wstring& path) {
    HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if(file==INVALID_HANDLE_VALUE) return GameBuild::Unsupported;
    BCRYPT_ALG_HANDLE algorithm{}; BCRYPT_HASH_HANDLE hash{}; GameBuild build=GameBuild::Unsupported;
    if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0 &&
       BCryptCreateHash(algorithm,&hash,nullptr,0,nullptr,0,0)>=0) {
        std::vector<unsigned char> buffer(65536); DWORD n=0; bool readOk=true;
        while(true) { if(!ReadFile(file,buffer.data(),DWORD(buffer.size()),&n,nullptr)) {readOk=false;break;}
          if(!n) break; if(BCryptHashData(hash,buffer.data(),n,0)<0){readOk=false;break;} }
        unsigned char digest[32]{}; if(readOk && BCryptFinishHash(hash,digest,32,0)>=0) {
          std::wstring value; const wchar_t* hex=L"0123456789abcdef";
          for(auto c:digest){value+=hex[c>>4];value+=hex[c&15];}
          if(value==ExpectedHash)build=GameBuild::Original;
        }
    }
    if(hash)BCryptDestroyHash(hash); if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0); CloseHandle(file);return build;
}
inline bool supportedFile(const std::wstring& path) { return identifyBuild(path)!=GameBuild::Unsupported; }
