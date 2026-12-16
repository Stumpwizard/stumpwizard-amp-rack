// Included inside namespace rack. Delay storage is allocated only during prepare.
struct Effects {
    struct Line {
        std::vector<float> data;
        int head{}, valid{};
        void prepare(int size) { data.resize(size); clear(); }
        void clear() { head = valid = 0; }
        void push(float x) {
            data[head] = x;
            if (++head == int(data.size())) head = 0;
            if (valid < int(data.size())) ++valid;
        }
        float tap(int age) const {
            if (age > valid) return 0;
            int i = head-age;
            return data[i < 0 ? i+int(data.size()) : i];
        }
        float read(float age) const {
            int i = int(age);
            float a = tap(i);
            return a + (age-i)*(tap(i+1)-a);
        }
    };
    struct Unit {
        Line line;
        int hold{};
        float phase{}, env{}, a{}, b{}, feedback{}, stages[6]{};
        bool running{};
        void clear() {
            line.clear();
            hold=0;
            phase = env = a = b = feedback = 0;
            for (float& f : stages) f = 0;
            running = false;
        }
    };
    Unit units[2][18];
    Line room[2][4];
    float damping[2][4]{}, rate{}, lowSide{}, peak{};
    void prepare(float sr) {
        rate = sr;
        for (int c=0;c<2;++c) {
            for (int i : {7,8,9,11,13,14})
                units[c][i].line.prepare(int(rate*(i>=13 ? 1.01f : .09f))+4);
            units[c][15].line.prepare(int(.201f*rate)+4);
            constexpr float sizes[] = {.0297f,.0371f,.0411f,.0437f};
            for (int j=0;j<4;++j) room[c][j].prepare(int(rate*(sizes[j]+c*.0013f)));
        }
        reset();
    }
    void clearRoom(int c) {
        for (int j=0;j<4;++j) { room[c][j].clear(); damping[c][j]=0; }
    }
    void reset() {
        for (int c=0;c<2;++c) {
            for (auto& u : units[c]) u.clear();
            clearRoom(c);
        }
        lowSide = peak = 0;
    }
    static float mix(float x,float y,float k) { return x+k*(y-x); }
    static float enabled(const Values& p,int n) { return p[slot(n)]*(1-p[FxBypass]); }
    float run(int c,int n,float x,const Values& p) {
        Unit& u=units[c][n];
        const float on=enabled(p,n);
        if (!on) {
            if (u.running) { u.clear(); if (n==15) clearRoom(c); }
            return x;
        }
        u.running=true;
        const int k=slot(n);
        const float a=p[k+1], b=p[k+2], m=p[k+3];
        auto hz=[](float ms){return 1000.f/(2*pi*ms);};
        auto detect=[&](float signal,float release,float attack=140.f) {
            float v=std::abs(signal);
            return lp(v,u.env,pole(v>u.env ? attack : release,rate));
        };
        float y=x;
        switch (n) {
        case 0: {
            float level=detect(x,12.f-11.5f*b,hz(.1+49.9*p[GateAttack]));
            float gain=std::clamp(level/db(-80+65*a)*2-1,0.f,1.f);
            if (gain>=1) u.hold=int(.3*rate*p[GateHold]);
            else if (u.hold>0) { --u.hold; gain=1; }
            y=x*mix(1,lp(gain,u.a,pole(100,rate)),m);
            break;
        }
        case 1: {
            float over=std::max(1.f,detect(x,hz(5+995*p[CompRelease]),hz(.1+99.9*p[CompAttack]))/db(-48+48*a));
            y=mix(x,x*std::pow(over,1/(1+19*b)-1)*db(18*m),p[CompMix]);
            break;
        }
        case 2: y=mix(x,lp(saturate(x*db(36*a)),u.a,pole(500+10500*b,rate))*.46f*db(36*p[DriveLevel]-18),m); break;
        case 3: {
            float hz=100+900*p[WahBase]+3000*std::min(1.f,detect(x,9-8.5f*b)*db(32*a));
            // Topology-preserving state variable band-pass.
            float g=std::tan(pi*std::min(.4f,hz/rate));
            float band=(u.a+g*(x-u.b))/(1+g*(g+1.1f-.96f*float(p[WahRes])));
            float low=u.b+g*band;
            u.a=2*band-u.a; u.b=2*low-u.b;
            y=mix(x,band,m);
            break;
        }
        case 4: {
            float lo=lp(x,u.a,pole(50+450*p[EqLow],rate)), mid=lp(x,u.b,pole(1000+8000*p[EqHigh],rate));
            y=lo*db(24*a-12)+(mid-lo)*db(24*b-12)+(x-mid)*db(24*m-12);
            break;
        }
        case 5: {
            float hi=x-lp(x,u.a,pole(2500+6500*b,rate));
            y=x-m*hi*std::min(1.f,detect(hi,hz(5+295*p[EssRelease]),hz(.1+19.9*p[EssAttack]))*db(54-48*a));
            break;
        }
        case 6: {
            float hi=x-lp(x,u.a,pole(800+6400*a,rate));
            y=x+m*.25f*saturate(hi*db(30*b));
            break;
        }
        case 7: {
            // Crossfade two moving taps a half-window apart.
            float ratio=std::exp2((24*a-12+(b-.5f))/12);
            float window=(.02+.06*p[PitchWindow])*rate;
            u.phase+=(1-ratio)/window;
            u.phase-=std::floor(u.phase);
            float q=u.phase<.5f ? u.phase+.5f : u.phase-.5f;
            auto voice=[&](float phase){return u.line.read(2+phase*window);};
            y=mix(x,mix(voice(q),voice(u.phase),.5f-.5f*std::cos(2*pi*u.phase)),m);
            u.line.push(x);
            break;
        }
        case 8: case 9: case 10: case 11: case 12: {
            u.phase+=(.05f+a*a*(n<=10 ? 5.f : 14.f))/rate;
            u.phase-=std::floor(u.phase);
            float offset=n==8 ? p[ChorusSpread] : n==12 ? p[TremSpread] : 0;
            float wave=std::sin(2*pi*(u.phase+c*.5f*offset));
            if (n==11) wave=mix(wave,2*std::asin(wave)/pi,p[VibShape]);
            if (n==12) y=x*(1-m*.5f*(1+mix(wave,saturate(wave*10),b)));
            else if (n==10) {
                float t=std::tan(pi*std::min(.4f,float((200+2800*p[PhaseCenter])*(1+(850./950)*p[PhaseDepth]*wave))/rate));
                float coeff=(1-t)/(1+t), v=x+.72f*b*u.feedback;
                for (auto& z:u.stages) {
                    float next=z-coeff*v;
                    z=v+coeff*next;
                    v=next;
                }
                u.feedback=saturate(v);
                y=mix(x,v,m);
            } else {
                float ms=6+5*b*wave;
                if (n==8) ms=9+26*p[ChorusDelay]+8*b*wave;
                if (n==9) ms=(.5+9.5*p[FlangeDelay])*(1+(2.8/3)*p[FlangeDepth]*wave);
                float v=u.line.read(rate*.001f*ms);
                u.line.push(x+(n==9 ? .84f*b*v : 0));
                y=mix(x,v,m);
            }
            break;
        }
        case 13: case 14: {
            float time=.02f+.98f*a;
            if (n==14) {
                u.phase+=.7f/rate;
                u.phase-=std::floor(u.phase);
                time+=.002f*p[TapeWow]*std::sin(2*pi*u.phase);
            }
            float echo=u.line.read(rate*time);
            if (n==14) {
                float drive=2*p[TapeSat];
                float tape=drive<=1 ? mix(echo,saturate(echo),drive) : saturate(echo*drive)/drive;
                echo=lp(tape,u.a,pole(600+7000*p[TapeTone],rate));
            } else {
                if (p[DelayLow]>0) echo-=lp(echo,u.a,pole(800*p[DelayLow],rate));
                else u.a=0;
                float filtered=lp(echo,u.b,pole(1000+19000*p[DelayHigh],rate));
                echo=mix(echo,filtered,std::min(1.f,float(20*(1-p[DelayHigh]))));
            }
            u.line.push(x+.8f*b*echo);
            y=mix(x,echo,m);
            break;
        }
        case 15: {
            // Four delay lines with orthogonal Householder feedback.
            float send=x;
            if (p[VerbLow]>0) send-=lp(x,u.a,pole(800*p[VerbLow],rate));
            else u.a=0;
            u.line.push(send);
            send=u.line.read(1+.2*rate*p[VerbPre]);
            float v[4], sum=0;
            for (int j=0;j<4;++j) {
                auto& line=room[c][j];
                sum+=v[j]=lp(line.tap(int(line.data.size())),damping[c][j],pole(14500-13700*b,rate));
            }
            for (int j=0;j<4;++j)
                room[c][j].push(.4f*send+(.45f+.49f*a)*(v[j]-.5f*sum));
            y=mix(x,.5f*sum,m);
            break;
        }
        }
        return mix(x,y,on);
    }
    float pre(int c,float x,const Values& p) {
        for (int n=0;n<4;++n) x=run(c,n,x,p);
        return x;
    }
    float post(int c,float x,const Values& p) {
        for (int n=4;n<16;++n) x=run(c,n,x,p);
        return x;
    }
    void finishOne(int id,float* x,int channels,const Values& p) {
        int k=slot(id);
        if(id==16) {
        if (channels==2 && enabled(p,16)) {
            float side=.5f*(x[0]-x[1]);
            float low=lp(side,lowSide,pole(20+380*p[k+2],rate));
            float diff=enabled(p,16)*p[k+3]*(2*p[k+1]*(side-low)-side);
            x[0]+=diff; x[1]-=diff;
        } else lowSide=0;
            return;
        }
        if (float on=enabled(p,17)) {
            float gain=db(18*p[k+3]), ceiling=db(-18+18*p[k+1]);
            peak=std::max(gain*std::max(std::abs(x[0]),std::abs(x[channels-1])),
                          peak*(1-pole(10-9.6f*p[k+2],rate)));
            gain*=ceiling/std::max(ceiling,peak);
            for(int c=0;c<channels;++c) x[c]*=mix(1,gain,on);
        } else peak=0;
    }
    void finish(float* x,int channels,const Values& p) {
        finishOne(16,x,channels,p);
        finishOne(17,x,channels,p);
    }
};

