// Standalone-only controls. Coordinates are in logical pixels.
    int hint=-1;
    HMENU ampMenu{};
    bool overAmp(int x,int y) const {
        if(held>=0 || drag>=0) return false;
        if(board){
            const int tile=tileAt(x,y);
            return tile>=0 && route[tile]==rack::PatchAmp;
        }
        return !effectsPage && ((x>=250 && x<=462 && y>=103 && y<=145) ||
            (x>=45 && x<=245 && y>=168 && y<=208) || (x>=85 && x<=248 && y>=52 && y<=74));
    }
    void setHint(int n){
        if(n!=hint){hint=n; InvalidateRect(hwnd,nullptr,FALSE);}
    }
    void drawHint(HDC dc) const {
        if(hint<0) return;
        const auto& style=rack::ampStyles[hint];
        int y=ampMenu?7:board?379:216;
        box(dc,28,y,680,y+67,RGB(19,20,22),tint(models[hint]),10);
        text(dc,rack::amps[hint],45,y+4,662,y+30,15,tint(models[hint]),true);
        text(dc,style.description,45,y+29,664,y+59,13,ink);
    }
    bool board=false, listening=false;
    rack::PatchOrder route=rack::defaultPatch;
    int row=0,held=-1,hover=-1;
    tuner::Reading pitch{};
    tuner::Tracker tracker;
    struct Badge { const char* mark; unsigned color; };
    static constexpr Badge pedals[]={
        {"GT",0x54d3ad},{"CP",0xe9b84f},{"OD",0xff755e},{"WA",0xe6d65c},
        {"EQ",0x5cc9fa},{"DS",0xf482b7},{"EX",0xfa9c50},{"PT",0xb18afa},
        {"CH",0x6b9fff},{"FL",0x25cab9},{"PH",0x95d95d},{"VI",0xdc87f8},
        {"TR",0xff846e},{"DL",0x91a4ff},{"TE",0xe9a86f},{"RV",0xc2a3e4},
        {"WD",0x58cde0},{"LM",0xf49d9c}};
    static constexpr Badge models[]={
        {"GL",0xb9d9fb},{"TW",0xf3c66e},{"BR",0xf17c56},{"HR",0xff617c},
        {"HG",0xcfa0ff},{"AC",0x75debb},{"SC",0x84a6ff},{"SL",0xf197a4},{"TF",0xf1c46b},
        {"CH",0x65ddcb},{"BL",0xf1c478},{"CO",0xff873b},{"VD",0xb6cdf8},{"CL",0x90dcff},{"AL",0xefbe60},{"ST",0xedaf57},{"RG",0xff6567}};
    static COLORREF tint(Badge b){return RGB(b.color>>16,b.color>>8,b.color);}
    int ampNow() const {return rack::choice(control.getParamNormalized(rack::Amp),rack::ampCount-1);}
    void refreshTuner(){
        bool active=winlive::meter.live.load();
        if(!active && !listening) return;
        auto next=tracker.poll(winlive::meter.feed,active,50);
        if(active==listening && next.midi==pitch.midi && next.step==pitch.step && next.tuned==pitch.tuned) return;
        listening=active;
        pitch=next;
        RECT area{0,scaled(410),scaled(width),scaled(height)};
        InvalidateRect(hwnd,&area,FALSE);
    }
    void paintTuner(HDC dc) const {
        fill(dc,0,410,width,490,RGB(16,18,20));
        stroke(dc,28,410,680,410,rim);
        const bool valid=pitch.midi>=0;
        COLORREF color=!valid?muted:pitch.tuned?RGB(104,220,167):orange;
        text(dc,"TUNER",28,421,114,479,12,muted,true,true);
        text(dc,valid?tuner::noteName(pitch.midi):"--",119,413,222,484,36,color,true,true);
        for(int i=-3;i<=3;++i){
            bool lit=valid && i==pitch.step;
            COLORREF dot=lit?color:i==0?RGB(68,109,91):rim;
            circle(dc,351+i*31,450,lit?9:i==0?6:4,dot,dot);
        }
        text(dc,pitch.guidance(listening),474,419,684,481,valid?22:17,color,true,true);
    }
    int position(int id) const {return int(std::find(route.begin(),route.end(),id)-route.begin());}
    const char* stageName() const {
        int p=position(selected),a=position(rack::PatchAmp),o=position(rack::PatchOutput);
        if(p>o && p<a) return "GAIN > FX > AMP";
        return p<a?"BEFORE AMP":p>o?"AFTER GAIN":"AFTER AMP";
    }
    void button(HDC dc,int x,int y,int w,const char* title,bool hot=false,bool enabled=true) const {
        box(dc,x,y,x+w,y+33,hot?RGB(61,43,30):panel,hot?orange:rim);
        text(dc,title,x,y,x+w,y+33,13,enabled?(hot?orange:ink):muted,true,true);
    }
    static constexpr int utilityIds[]={rack::Input,rack::Mic,rack::Level};
    static bool confirmAmpOverwrite(int n,void* owner){
        char message[256];
        std::snprintf(message,sizeof(message),
            "Overwrite Custom - %s?\n\nYes replaces the saved settings for this amp. No keeps your current edits without saving.",
            rack::amps[n]);
        return MessageBoxA(static_cast<HWND>(owner),message,"Stumpwizards Guitar Toy Box",
                           MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES;
    }
    void applyPreset(int command){
        if(!control.choosePreset(command,confirmAmpOverwrite,hwnd))
            MessageBoxW(hwnd,L"Could not save the custom amp. Check storage space and permissions.",
                        L"Stumpwizards Guitar Toy Box",MB_OK|MB_ICONERROR);
    }
    void paintAmp(HDC dc) const {
        int n=ampNow();
        const auto& face=rack::faces[n];
        COLORREF color=tint(models[n]);
        text(dc,rack::amps[n],45,168,292,208,18,color,true);
        if(face.toggle>=0){
            bool active=lastPaint[face.toggle]>=.5;
            switchAt(dc,301,181,active,color);
            text(dc,face.switchLabel,336,168,447,208,13,active?ink:muted,true);
        }
        button(dc,456,172,84,"Save",true);
        button(dc,549,172,119,"Reset amp");
        const unsigned rgb=rack::ampStyles[n].background;
        const COLORREF finish=RGB(rgb>>16,rgb>>8,rgb);
        box(dc,32,212,676,356,finish,finish,9);
        for(int i=0;i<face.count;++i) knob(dc,i);
        for(int i=0;i<3;++i){
            int x=28+i*218, id=utilityIds[i];
            bool on=id!=rack::Mic || rack::choice(lastPaint[rack::Cab],rack::cabOff)!=rack::cabOff;
            box(dc,x,366,x+212,403,panel,focused==id?color:rim);
            text(dc,i==0?"Input":i==1?"Mic":"Output",x+9,366,x+57,403,12,on?ink:muted,true);
            stroke(dc,x+60,384,x+135,384,rim,3);
            if(on){
                int end=x+60+int(75*lastPaint[id]);
                stroke(dc,x+60,384,end,384,color,3);
                circle(dc,end,384,5,color,color);
            }
            char amount[32]="Cab off";
            if(on) control.format(id,lastPaint[id],amount,sizeof(amount));
            text(dc,amount,x+138,366,x+210,403,12,on?ink:muted,false,true);
        }
    }
    void paintTabs(HDC dc) const {
        text(dc,"Stumpwizards",84,8,249,29,16,orange,true);
        text(dc,"Guitar Toy Box",84,27,249,53,21,ink,true);
        Badge b=effectsPage?pedals[selected]:models[ampNow()];
        char tag[64];
        std::snprintf(tag,sizeof(tag),"%s   /   %s",b.mark,effectsPage?rack::modules[selected]:rack::amps[ampNow()]);
        text(dc,board?"SIGNAL ROUTING":tag,85,52,250,74,12,board?orange:tint(b),true);
        button(dc,252,27,96,"Amp / Cab",!board&&!effectsPage);
        button(dc,354,27,96,"FX Rack",!board&&effectsPage);
        button(dc,456,27,103,"Patch Bay",board);
    }
    static int tileAt(int x,int y){
        if(x<26||x>=681||y<101||y>=321) return -1;
        return (y-101)/55*5+(x-26)/131;
    }
    void switchAt(HDC dc,int x,int y,bool on,COLORREF color) const {
        box(dc,x,y,x+25,y+14,on?color:dark,on?color:rim,13);
        circle(dc,x+(on?18:7),y+7,5,on?dark:muted,on?dark:muted);
    }
    void paintBoard(HDC dc) const {
        text(dc,"INPUT   >   Drag stages into order. Double-click to edit.",28,70,550,98,12,muted,true);
        text(dc,"OUTPUT   >",588,70,680,98,12,muted,true);
        for(int i=0;i<20;++i){
            int x=26+i%5*131,y=101+i/5*55,id=route[i];
            bool fx=id<18, amp=id==rack::PatchAmp;
            auto b=fx?pedals[id]:amp?models[ampNow()]:Badge{"OUT",0xf59e58};
            auto color=tint(b);
            bool on=!fx||lastPaint[rack::slot(id)]>=.5;
            const char* title=fx?rack::modules[id]:amp?rack::amps[ampNow()]:"Output Gain";
            bool target=i==hover && held>=0;
            box(dc,x,y,x+126,y+49,target?RGB(73,54,34):i==row?RGB(52,50,47):panel,target?orange:i==row?ink:rim,9);
            stroke(dc,x+4,y+7,x+4,y+42,on?color:rim,3);
            char label[32]; std::snprintf(label,sizeof(label),"%02d   %s",i+1,b.mark);
            text(dc,label,x+11,y+2,x+87,y+22,11,color,true);
            if(fx) switchAt(dc,x+91,y+6,on,color);
            else text(dc,amp?"AMP":"GAIN",x+84,y+1,x+124,y+23,10,muted,true);
            text(dc,title,x+11,y+21,x+124,y+46,12,on?ink:muted,true);
        }
        int id=route[row];
        bool enabled=id<18 && lastPaint[rack::slot(id)]>=.5;
        button(dc,26,327,99,"Move up",false,row>0);
        button(dc,131,327,99,"Move down",false,row<19);
        button(dc,236,327,115,enabled?"Disable":"Enable",enabled,id<18);
        button(dc,357,327,119,id<18?"Edit effect":"Edit amp");
        button(dc,482,327,194,"Restore default order");
        text(dc,"Switches follow each effect. Amp / Cab and Output Gain move independently.",28,365,680,400,12,muted);
    }
    void showPage(int page){
        finishDrag(); focused=-1;
        board=page==2; effectsPage=page==1;
        InvalidateRect(hwnd,nullptr,FALSE);
    }
    void openTile(int i){
        if(i<0) return;
        row=i;
        if(route[i]<18){selected=route[i];showPage(1);}
        else {showPage(0); if(route[i]==rack::PatchOutput) focused=rack::Level;}
    }
    void toggleTile(){
        if(route[row]>=18) return;
        int key=rack::slot(route[row]);
        control.edit(key,control.getParamNormalized(key)<.5);
    }
    void moveTile(int from,int to){
        if(to<0 || to>=20 || from==to) return;
        winlive::move(route,from,to);row=to;
        winlive::routing.publish(route);
    }
    void boardClick(int x,int y){
        int i=tileAt(x,y);
        if(i>=0){
            row=i;
            if(route[i]<18 && (x-26)%131>=84 && (y-101)%55<=26) toggleTile();
            else {held=hover=i;SetCapture(hwnd);}
        } else if(y>=327 && y<=360){
            if(x>=26 && x<=125) moveTile(row,row-1);
            if(x>=131 && x<=230) moveTile(row,row+1);
            if(x>=236 && x<=351) toggleTile();
            if(x>=357 && x<=476) openTile(row);
            if(x>=482 && x<=676){route=rack::defaultPatch;row=0;winlive::routing.publish(route);}
        }
        InvalidateRect(hwnd,nullptr,FALSE);
    }
