// Standalone Windows regression test. Leave the user's preset directory untouched.
#include "Plugin.cpp"
#define CHECK(x) do{if(!(x)){std::printf("Failed line %d\n",__LINE__); return 1;}}while(0)
int main(){
    wchar_t path[MAX_PATH],temp[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,temp)>0);
    CHECK(GetTempFileNameW(temp,L"SWA",0,path));
    CHECK(DeleteFileW(path) && CreateDirectoryW(path,nullptr));
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",path));
    constexpr int save=rack::CustomBank::saveCommand;
    rack::PresetList list;
    {
        Controller c;
        CHECK(!c.custom.available);
        HWND host=CreateWindowW(L"STATIC",L"Save test",WS_POPUP,0,0,708,490,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        auto view=c.createView(ViewType::kEditor);
        CHECK(view && view->attached(host,kPlatformTypeHWND)==kResultOk);
        HWND child=GetWindow(host,GW_CHILD);
        CHECK(child);
        for(int n=0;n<rack::ampCount;++n){
            CHECK(c.choosePreset(n) && c.presetSelection()==n);
            c.edit(rack::Input,.32);
            c.edit(rack::Level,.41);
            c.edit(rack::Mic,.71);
            c.edit(rack::Drive,.21+n*.01);
            c.edit(rack::Cab,rack::cabValue(rack::cabOff));
            c.edit(rack::Boost,1);
            c.edit(rack::Spring,.333);
            c.edit(rack::BrightVolume,.568);
            CHECK(c.presetSelection()==rack::CustomBank::unsaved);
            list.rebuild(c.custom.available);
            CHECK(list.commands[0]==(n==0?0:rack::ampCount));
            for(int i=0;i<list.count;++i) CHECK(list.commands[i]!=save);
            for(int i=0;i<rack::ampCount;++i) CHECK(list.commands[list.row(i)]==i);
            SendMessageW(child,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(498,188));
            SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(498,188));
            CHECK(c.presetSelection()==rack::ampCount+n);
            c.edit(rack::Drive,.999);
            CHECK(c.presetSelection()==rack::CustomBank::unsaved);
            c.selectModel(n,true);
            c.recall(n);
            CHECK(c.presetSelection()==n && c.getParamNormalized(rack::Drive)==rack::factory[n][rack::Drive]);
        }
        view->removed(); view->release(); DestroyWindow(host);
    }
    {
        Controller reopened;
        reopened.edit(rack::slot(1),1);
        reopened.edit(rack::FxBypass,1);
        for(int n=rack::ampCount-1;n>=0;--n){
            list.rebuild(reopened.custom.available);
            CHECK(list.count==2*rack::ampCount+1);
            for(int i=0;i<list.count;++i) CHECK(list.commands[i]!=save);
            const int cmd=rack::ampCount+n;
            CHECK(reopened.choosePreset(list.commands[list.row(cmd)]));
            CHECK(reopened.presetSelection()==cmd);
            CHECK(reopened.getParamNormalized(rack::Input)==.32 && reopened.getParamNormalized(rack::Level)==.41);
            CHECK(reopened.getParamNormalized(rack::Mic)==.71 && reopened.getParamNormalized(rack::Cab)==1);
            CHECK(reopened.getParamNormalized(rack::Drive)==.21+n*.01 && reopened.getParamNormalized(rack::Boost)==1);
            CHECK(reopened.getParamNormalized(rack::Spring)==.333 && reopened.getParamNormalized(rack::BrightVolume)==.568);
            CHECK(reopened.getParamNormalized(rack::slot(1))==1 && reopened.getParamNormalized(rack::FxBypass)==1);
        }
        reopened.edit(rack::Drive,.812);
        int prompts=0;
        auto cancel=[](int n,void* ctx){++*static_cast<int*>(ctx); return false;};
        auto accept=[](int n,void* ctx){++*static_cast<int*>(ctx); return n==0;};
        CHECK(!reopened.choosePreset(save));
        CHECK(reopened.choosePreset(save,cancel,&prompts) && prompts==1);
        CHECK(reopened.getParamNormalized(rack::Drive)==.812);
        CHECK(reopened.custom.slots[0][rack::Drive]==.21);
        Controller unchanged;
        CHECK(unchanged.custom.slots[0][rack::Drive]==.21);
        CHECK(reopened.choosePreset(save,accept,&prompts) && prompts==2);
        CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",nullptr));
        reopened.edit(rack::Drive,.115);
        CHECK(!reopened.choosePreset(save,accept,&prompts));
        CHECK(reopened.choosePreset(rack::ampCount) && reopened.getParamNormalized(rack::Drive)==.812);
        CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",path));
    }
    Controller updated;
    CHECK(updated.choosePreset(rack::ampCount) && updated.getParamNormalized(rack::Drive)==.812);
    wchar_t file[MAX_PATH+100];
    for(int n=0;n<rack::ampCount;++n){
        swprintf(file,MAX_PATH+100,L"%ls\\Stumpwizard Amp Rack\\amp-%02d.swpreset",path,n);
        CHECK(DeleteFileW(file));
    }
    swprintf(file,MAX_PATH+100,L"%ls\\Stumpwizard Amp Rack",path);
    CHECK(RemoveDirectoryW(file) && RemoveDirectoryW(path));
    std::puts("17 custom slots, restart, factory recall, cancel, overwrite, failed writes and FX isolation passed.");
}



