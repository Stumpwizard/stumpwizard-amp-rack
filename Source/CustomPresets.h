#pragma once
#include "Rack.h"
#include <cstdio>
#include <cwchar>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace rack {
// Keep the disk field order independent of the automation parameter numbers.
inline constexpr int savedKeys[]={Cab,Input,Drive,Bass,Middle,Treble,Presence,Mic,Level,
    Spring,Master,Depth,Speed,Intensity,Bright,MicVolume,Tone,Contour,Boost,Notch,PhaseFlip,Tight,BrightVolume};
struct CustomBank {
    static constexpr int saveCommand=2*ampCount, unsaved=saveCommand+1;
    unsigned available=0;
    std::array<Values,ampCount> slots{};
    bool has(int n) const {return (available & (1u<<n))!=0;}
    struct Record {
        uint32_t version=0x53574101, model=0;
        double data[sizeof(savedKeys)/sizeof(int)]{};
        uint32_t hash() const {
            uint32_t h=2166136261u;
            auto bytes=reinterpret_cast<const unsigned char*>(this);
            for(size_t i=0;i<sizeof(*this);++i) h=(h^bytes[i])*16777619u;
            return h;
        }
    };
    // One file per amp. Commit only after a complete write and successful close.
    static bool transfer(int n,Record& r,bool writing,bool replace=false){
#ifdef _WIN32
        wchar_t base[1024],dir[1100],path[1200],temp[1250];
        DWORD size=GetEnvironmentVariableW(L"LOCALAPPDATA",base,1024);
        if(!size || size>=1024) return false;
        swprintf(dir,1100,L"%ls\\Stumpwizard Amp Rack",base);
        if(writing && !CreateDirectoryW(dir,nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
        swprintf(path,1200,L"%ls\\amp-%02d.swpreset",dir,n);
        swprintf(temp,1250,L"%ls.%lu.tmp",path,GetCurrentProcessId());
        FILE* file=_wfopen(writing?temp:path,writing?L"wb":L"rb");
#else
        const char* base=std::getenv("HOME");
        if(!base || !*base || std::strlen(base)>900) return false;
        char dir[1024],path[1100],temp[1150];
        std::snprintf(dir,sizeof(dir),"%s/Library/Application Support/Stumpwizard Amp Rack",base);
        if(writing) mkdir(dir,0700);
        std::snprintf(path,sizeof(path),"%s/amp-%02d.swpreset",dir,n);
        std::snprintf(temp,sizeof(temp),"%s.%d.tmp",path,int(getpid()));
        FILE* file=std::fopen(writing?temp:path,writing?"wb":"rb");
#endif
        if(!file) return false;
        uint32_t hash=0;
        if(!writing){
            bool ok=std::fread(&r,sizeof(r),1,file)==1 && std::fread(&hash,sizeof(hash),1,file)==1 &&
                std::fgetc(file)==EOF && !std::ferror(file) && hash==r.hash();
            std::fclose(file);
            return ok;
        }
        hash=r.hash();
        bool ok=std::fwrite(&r,sizeof(r),1,file)==1 && std::fwrite(&hash,sizeof(hash),1,file)==1;
        ok=std::fclose(file)==0 && ok;
#ifdef _WIN32
        if(ok && MoveFileExW(temp,path,MOVEFILE_WRITE_THROUGH|(replace?MOVEFILE_REPLACE_EXISTING:0))) return true;
        DeleteFileW(temp);
#else
        if(ok && replace && std::rename(temp,path)==0) return true;
        if(ok && !replace && ::link(temp,path)==0){std::remove(temp);return true;}
        std::remove(temp);
#endif
        return false;
    }
    CustomBank(){
        for(int n=0;n<ampCount;++n){
            Record r{};
            if(!transfer(n,r,false) || r.version!=Record{}.version || r.model!=unsigned(n)) continue;
            auto p=factory[n];
            bool valid=true;
            int i=0;
            for(int key:savedKeys){
                double v=r.data[i++];
                if(key==Cab){
                    if(!std::isfinite(v) || v<0 || v>cabOff || std::floor(v)!=v){valid=false;break;}
                    v=cabValue(int(v));
                }
                if(!std::isfinite(v) || v<0 || v>1 || (steps(key)==1 && v!=0 && v!=1)){valid=false;break;}
                p[key]=v;
            }
            if(valid){slots[n]=p; available|=1u<<n;}
        }
    }
    using Confirm=bool (*)(int,void*);
    bool save(int n,const Values& p,bool replace){
        Record r{};
        r.model=n;
        int i=0;
        for(int key:savedKeys) r.data[i++]=key==Cab?choice(p[key],cabOff):p[key];
        if(!transfer(n,r,true,replace)) return false;
        slots[n]=p;
        available|=1u<<n;
        return true;
    }
    static bool matches(const Values& a,const Values& b){
        for(int key:savedKeys) if(std::abs(a[key]-b[key])>1e-8) return false;
        return true;
    }
};

struct PresetList {
    int count=0;
    int commands[2*ampCount+1]{};
    char titles[2*ampCount+1][64]{};
    unsigned mask=~0u;
    bool rebuild(unsigned available){
        if(available==mask) return false;
        mask=available; count=0;
        auto add=[&](int command,const char* prefix,const char* title){
            commands[count]=command;
            std::snprintf(titles[count++],64,"%s%s",prefix,title);
        };
        for(int i=0;i<ampCount;++i) if(mask&(1u<<i)) add(ampCount+i,"Custom - ",amps[i]);
        for(int i=0;i<ampCount;++i) add(i,"",presets[i]);
        add(CustomBank::unsaved,"Custom (unsaved)","");
        return true;
    }
    int row(int command) const {
        for(int i=0;i<count;++i) if(commands[i]==command) return i;
        return count-1;
    }
};
}



