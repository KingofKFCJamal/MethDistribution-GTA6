#pragma once
#include <windows.h>
#include <string>
struct Settings {
 bool saturation=true,proximity=true,sounds=true,relocation=true,starScaling=true;
 void read(const std::wstring& path){
    auto enabled=[&](const wchar_t* key){
       return GetPrivateProfileIntW(L"MethDistribution",key,1,path.c_str())!=0;
    };
    saturation=enabled(L"MarketSaturation");
    proximity=enabled(L"PoliceProximity");
    relocation=enabled(L"Relocation");
    starScaling=enabled(L"PoliceStarScaling");
    sounds=enabled(L"PagerSounds");
 }
};
inline std::wstring modFile(const wchar_t* name){
 wchar_t file[2048]{};
 auto module=GetModuleHandleW(L"ViceHook.dll");
 if(!module||!GetModuleFileNameW(module,file,2048))return {};
 std::wstring dir(file);
 return dir.substr(0,dir.find_last_of(wchar_t(92))+1)+name;
}



