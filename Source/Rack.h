#pragma once
#if defined(_WIN32) && defined(STUMPWIZARD_STANDALONE) && !defined(STUMPWIZARD_MAC_PATCH_BAY)
#define STUMPWIZARD_MAC_PATCH_BAY
#endif
#ifdef STUMPWIZARD_STANDALONE
#define SW_STANDALONE_AMPS
#endif
#include <algorithm>
#include <array>
#include <vector>
#include <cmath>

namespace rack {
enum Parameter { Amp, Cab, Input, Drive, Bass, Middle, Treble, Presence, Mic, Level, Bypass, FxBypass, FxStart, Spring = FxStart + 18 * 4,
    GateAttack, GateHold, CompAttack, CompRelease, CompMix, DriveLevel, WahBase, WahRes, EqLow, EqHigh, EssAttack, EssRelease, PitchWindow, ChorusDelay, ChorusSpread, FlangeDepth, FlangeDelay, PhaseDepth, PhaseCenter, VibShape, TremSpread, DelayLow, DelayHigh, TapeTone, TapeWow, TapeSat, VerbPre, VerbLow,
#ifdef SW_STANDALONE_AMPS
    Master, Depth, Speed, Intensity, Bright, MicVolume, Tone, Contour, Boost, Notch, PhaseFlip, Tight, BrightVolume,
#endif
    Count };
inline constexpr const char* amps[] = {"Glass Clean", "Tweed Breakup", "British Crunch", "Hot-Rod Lead", "Modern High Gain", "Acoustic Clean", "Surf Combo", "Silk Lead",
#ifdef SW_STANDALONE_AMPS
    "Tweed Four",
    "Chime 30", "Blues 45", "Copper 30", "Velvet Drive", "Clear 100", "Arena Lead", "Stack 80", "Redline Gain",
#endif
};
inline constexpr int ampCount = sizeof(amps)/sizeof(amps[0]);
inline constexpr int acoustic = 5, deluxe = 6, soldano = 7, bassman = 8;
inline constexpr int vox=9, jtm=10, ad30=11, ods=12, dr103=13, plexi=14, jcm=15, evh=16;
inline constexpr double modelValue(int n) { return double(n)/(ampCount-1); }
inline constexpr const char* cabs[] = {"Open 1x12", "Open 2x12", "Vintage 4x12", "Modern 4x12", "Compact 1x10",
#ifdef SW_STANDALONE_AMPS
    "Acoustic 6.5 + 1", "Tweed 4x10", "Alnico 2x12", "Closed 2x12", "Wide 1x12", "Classic 4x12",
#endif
    "Off"};
inline constexpr int cabOff=int(sizeof(cabs)/sizeof(cabs[0]))-1;
inline constexpr double cabValue(int index){ return double(index)/cabOff; }
#ifdef SW_STANDALONE_AMPS
// Model selection loads a speaker without changing the rest of the preset.
inline constexpr int pairedCab[]={1,0,2,2,3,5,0,2,6,7,2,8,9,10,2,2,3};
static_assert(sizeof(pairedCab)/sizeof(pairedCab[0])==ampCount);
#endif
inline constexpr const char* names[] = {"Amp", "Cabinet", "Input", "Drive", "Bass", "Middle", "Treble", "Presence", "Mic Position", "Output", "Bypass", "FX Bypass",
    "Gate On", "Gate Threshold", "Gate Release", "Gate Range",
    "Compressor On", "Compressor Threshold", "Compressor Ratio", "Compressor Makeup",
    "Overdrive On", "Overdrive Gain", "Overdrive Tone", "Overdrive Mix",
    "Auto-Wah On", "Auto-Wah Sensitivity", "Auto-Wah Decay", "Auto-Wah Mix",
    "Equalizer On", "Equalizer Low", "Equalizer Mid", "Equalizer High",
    "De-esser On", "De-esser Threshold", "De-esser Frequency", "De-esser Amount",
    "Exciter On", "Exciter Frequency", "Exciter Drive", "Exciter Mix",
    "Pitch On", "Pitch Shift", "Pitch Fine", "Pitch Mix",
    "Chorus On", "Chorus Rate", "Chorus Depth", "Chorus Mix",
    "Flanger On", "Flanger Rate", "Flanger Feedback", "Flanger Mix",
    "Phaser On", "Phaser Rate", "Phaser Feedback", "Phaser Mix",
    "Vibrato On", "Vibrato Rate", "Vibrato Depth", "Vibrato Mix",
    "Tremolo On", "Tremolo Rate", "Tremolo Shape", "Tremolo Depth",
    "Delay On", "Delay Time", "Delay Feedback", "Delay Mix",
    "Tape Echo On", "Tape Echo Time", "Tape Echo Feedback", "Tape Echo Mix",
    "Reverb On", "Reverb Decay", "Reverb Damping", "Reverb Mix",
    "Width On", "Stereo Width", "Width Bass", "Width Mix",
    "Limiter On", "Limiter Ceiling", "Limiter Release", "Limiter Drive", "Surf Spring",
    "Gate Attack",
    "Gate Hold",
    "Compressor Attack",
    "Compressor Release",
    "Compressor Mix",
    "Overdrive Level",
    "Auto-Wah Base",
    "Auto-Wah Resonance",
    "Equalizer Low Split",
    "Equalizer High Split",
    "De-esser Attack",
    "De-esser Release",
    "Pitch Window",
    "Chorus Delay",
    "Chorus Spread",
    "Flanger Depth",
    "Flanger Manual",
    "Phaser Depth",
    "Phaser Center",
    "Vibrato Shape",
    "Tremolo Spread",
    "Delay Low Cut",
    "Delay High Cut",
    "Tape Echo Tone",
    "Tape Echo Wow",
    "Tape Echo Saturation",
    "Reverb Pre Delay",
    "Reverb Low Cut",
#ifdef SW_STANDALONE_AMPS
    "Master","Depth","Speed","Intensity","Bright","Mic Vol","Tone","Contour","Boost","Notch","Phase","Tight","Bright Volume",
#endif
};
static_assert(sizeof(names)/sizeof(names[0]) == Count);
inline constexpr const char* modules[] = {"Gate","Compressor","Overdrive","Auto-Wah","Equalizer","De-esser","Exciter","Pitch","Chorus","Flanger","Phaser","Vibrato","Tremolo","Delay","Tape Echo","Reverb","Width","Limiter"};
inline constexpr int slot(int n) { return FxStart + 4*n; }
struct Knob { int id; const char* label; };
struct Panel { int count; Knob controls[6]; };
inline constexpr Panel panels[] = {
    {5, {{slot(0)+1, "Threshold"}, {GateAttack, "Attack"}, {GateHold, "Hold"}, {slot(0)+2, "Release"}, {slot(0)+3, "Range"}}},
    {6, {{slot(1)+1, "Threshold"}, {slot(1)+2, "Ratio"}, {CompAttack, "Attack"}, {CompRelease, "Release"}, {slot(1)+3, "Makeup"}, {CompMix, "Mix"}}},
    {4, {{slot(2)+1, "Gain"}, {slot(2)+2, "Tone"}, {DriveLevel, "Level"}, {slot(2)+3, "Mix"}}},
    {5, {{slot(3)+1, "Sensitivity"}, {WahBase, "Base"}, {WahRes, "Resonance"}, {slot(3)+2, "Decay"}, {slot(3)+3, "Mix"}}},
    {5, {{slot(4)+1, "Low"}, {EqLow, "Low Split"}, {slot(4)+2, "Mid"}, {EqHigh, "High Split"}, {slot(4)+3, "High"}}},
    {5, {{slot(5)+2, "Frequency"}, {slot(5)+1, "Threshold"}, {EssAttack, "Attack"}, {EssRelease, "Release"}, {slot(5)+3, "Amount"}}},
    {3, {{slot(6)+1, "Frequency"}, {slot(6)+2, "Drive"}, {slot(6)+3, "Amount"}}},
    {4, {{slot(7)+1, "Shift"}, {slot(7)+2, "Fine"}, {PitchWindow, "Window"}, {slot(7)+3, "Mix"}}},
    {5, {{slot(8)+1, "Rate"}, {slot(8)+2, "Depth"}, {ChorusDelay, "Delay"}, {ChorusSpread, "Spread"}, {slot(8)+3, "Mix"}}},
    {5, {{slot(9)+1, "Rate"}, {FlangeDepth, "Depth"}, {FlangeDelay, "Manual"}, {slot(9)+2, "Feedback"}, {slot(9)+3, "Mix"}}},
    {5, {{slot(10)+1, "Rate"}, {PhaseDepth, "Depth"}, {PhaseCenter, "Center"}, {slot(10)+2, "Feedback"}, {slot(10)+3, "Mix"}}},
    {4, {{slot(11)+1, "Rate"}, {slot(11)+2, "Depth"}, {VibShape, "Shape"}, {slot(11)+3, "Mix"}}},
    {4, {{slot(12)+1, "Rate"}, {slot(12)+2, "Shape"}, {slot(12)+3, "Depth"}, {TremSpread, "Spread"}}},
    {5, {{slot(13)+1, "Time"}, {slot(13)+2, "Feedback"}, {DelayLow, "Low Cut"}, {DelayHigh, "High Cut"}, {slot(13)+3, "Mix"}}},
    {6, {{slot(14)+1, "Time"}, {slot(14)+2, "Feedback"}, {TapeTone, "Tone"}, {TapeWow, "Wow"}, {TapeSat, "Saturation"}, {slot(14)+3, "Mix"}}},
    {5, {{VerbPre, "Pre Delay"}, {slot(15)+1, "Decay"}, {slot(15)+2, "Damping"}, {VerbLow, "Low Cut"}, {slot(15)+3, "Mix"}}},
    {3, {{slot(16)+1, "Width"}, {slot(16)+2, "Mono Bass"}, {slot(16)+3, "Mix"}}},
    {3, {{slot(17)+3, "Drive"}, {slot(17)+1, "Ceiling"}, {slot(17)+2, "Release"}}}
};
inline int effectX(int n,int i) { return 181+(2*i+1)*498/(2*panels[n].count); }
using Values = std::array<double, Count>;
inline constexpr Values defaults = {0, cabValue(1), .5, .32, .5, .5, .5, .45, .35, .5, 0, 0,
    0,.32,.4,1,
    0,.5,.4,.2,
    0,.38,.55,.65,
    0,.5,.4,.55,
    0,.5,.5,.5,
    0,.45,.5,.5,
    0,.5,.4,.25,
    0,0,.5,.3,
    0,.22,.5,.36,
    0,.15,.45,.4,
    0,.18,.35,.5,
    0,.52,.25,.65,
    0,.45,.25,.5,
    0,.32,.38,.28,
    0,.23,.43,.3,
    0,.55,.4,.25,
    0,.75,.35,1,
    0,.92,.42,0,.22,
    0.020777976394488314, // GateAttack
    0, // GateHold
    0.010378588809659327, // CompAttack
    0.07495223270949515, // CompRelease
    1, // CompMix
    0.5, // DriveLevel
    0.16666666666666666, // WahBase
    0.75, // WahRes
    0.3333333333333333, // EqLow
    0.25, // EqHigh
    0.05210155889874205, // EssAttack
    0.09095250379111548, // EssRelease
    0.6666666666666666, // PitchWindow
    0.3076923076923077, // ChorusDelay
    0.5, // ChorusSpread
    1, // FlangeDepth
    0.2631578947368421, // FlangeDelay
    1, // PhaseDepth
    0.26785714285714285, // PhaseCenter
    0, // VibShape
    0, // TremSpread
    0, // DelayLow
    1, // DelayHigh
    0.4, // TapeTone
    0.4, // TapeWow
    0.5, // TapeSat
    0, // VerbPre
    0, // VerbLow
#ifdef SW_STANDALONE_AMPS
    .5,.5,.4,0,0,.25,.5,.5,0,0,0,0,.28,
#endif
};
inline constexpr const char* presets[] = {"Clean Combo", "Tweed Edge", "Classic Crunch", "Singing Lead", "Tight High Gain", "Acoustic Direct", "Surf Spring", "Silk Sustain",
#ifdef SW_STANDALONE_AMPS
    "Tweed 4x10",
    "Bright Chime", "Warm Breakup", "Copper Crunch", "Smooth Lead", "Wide Clean", "Arena Roar", "Master Crunch", "Redline Lead",
#endif
};
#ifdef SW_STANDALONE_AMPS
#include "AmpPanels.inc"
#endif
inline constexpr Values baseFactory[] = {
    defaults,
    {modelValue(1), 0, .50, .45, .54, .57, .50, .42, .42, .49, 0},
    {modelValue(2), cabValue(2), .50, .58, .51, .60, .53, .54, .40, .47, 0},
    {modelValue(3), cabValue(2), .50, .66, .48, .66, .47, .48, .58, .44, 0},
    {modelValue(4), cabValue(3), .50, .61, .47, .43, .55, .59, .46, .43, 0},
    {modelValue(acoustic), 1, .50, .34, .49, .46, .52, .50, .35, .50, 0},
    {modelValue(deluxe), 0, .50, .48, .52, .47, .54, .52, .40, .47, 0},
    {modelValue(soldano), cabValue(2), .50, .62, .54, .57, .49, .53, .55, .45, 0},
#ifdef SW_STANDALONE_AMPS
    {modelValue(bassman), cabValue(6), .50, .44, .46, .57, .53, .48, .37, .47, 0},
    {modelValue(vox), cabValue(7), .5,.46,.46,.50,.56,.50,.38,.48,0},
    {modelValue(jtm), cabValue(2), .5,.52,.48,.56,.52,.48,.43,.47,0},
    {modelValue(ad30), cabValue(8), .5,.54,.49,.58,.48,.5,.46,.46,0},
    {modelValue(ods), cabValue(9), .5,.46,.52,.58,.53,.5,.41,.48,0},
    {modelValue(dr103), cabValue(10), .5,.46,.47,.54,.56,.52,.4,.49,0},
    {modelValue(plexi), cabValue(2), .5,.46,.42,.58,.51,.53,.45,.46,0},
    {modelValue(jcm), cabValue(2), .5,.55,.48,.59,.50,.49,.43,.46,0},
    {modelValue(evh), cabValue(3), .5,.54,.52,.44,.52,.52,.48,.43,0},
#endif
};
inline constexpr auto factory=[]{
    std::array<Values,ampCount> bank{};
    for(int n=0;n<ampCount;++n){
        bank[n]=defaults;
        for(int i=0;i<Bypass;++i) bank[n][i]=baseFactory[n][i];
#ifdef SW_STANDALONE_AMPS
        if(n!=deluxe) bank[n][Spring]=0.;
        if(n==vox){bank[n][Tone]=.34;bank[n][Spring]=.12;}
        if(n==jtm) bank[n][BrightVolume]=.36;
        if(n==plexi) bank[n][BrightVolume]=.62;
        if(n==ods){bank[n][Boost]=1;bank[n][Contour]=.57;bank[n][Depth]=.48;}
        if(n==evh) bank[n][Depth]=.56;
#endif
    }
    return bank;
}();
inline int steps(int id) {
#ifdef SW_STANDALONE_AMPS
    if(id==Bright || id==PhaseFlip || id==Boost || id==Tight) return 1;
#endif
    return id == Amp ? ampCount-1 : id == Cab ? cabOff : (id == Bypass || id == FxBypass || (id >= FxStart && id < Spring && (id-FxStart)%4 == 0)) ? 1 : 0; }
inline double clamp(double value) { return std::isfinite(value) ? std::clamp(value, 0., 1.) : 0.; }
inline int choice(double v, int last) { return static_cast<int>(clamp(v) * last + .5); }

constexpr float pi = 3.14159265358979f;
inline float db(float x) { return std::pow(10.f, x * .05f); }
inline float pole(float hz, float rate) { return 1.f - std::exp(-2.f * pi * hz / rate); }
inline float lp(float x, float& memory, float a) { return memory += a * (x - memory); }
inline float saturate(float x) {
    x = std::clamp(x, -3.f, 3.f);
    const float s = x * x;
    return x * (27.f + s) / (27.f + 9.f * s);
}

struct Filter {
    float b0{}, b1{}, b2{}, a1{}, a2{};
    static Filter band(float rate, float hz, float q) {
        const float w = 2.f * pi * std::min(hz, .45f * rate) / rate, a = std::sin(w) / (2.f * q), norm = 1.f / (1.f + a);
        return {a * norm, 0, -a * norm, -2.f * std::cos(w) * norm, (1.f - a) * norm};
    }
    static Filter low(float rate, float hz, float q) {
        const float w = 2.f * pi * std::min(hz, .45f * rate) / rate, c = std::cos(w), a = std::sin(w) / (2.f * q), norm = 1.f / (1.f + a);
        const float b = (1.f - c) * .5f * norm;
        return {b, 2.f * b, b, -2.f * c * norm, (1.f - a) * norm};
    }
};
struct DelayState {
    float s1{}, s2{};
    float tick(float x, const Filter& f) {
        const float y = f.b0 * x + s1;
        s1 = f.b1 * x - f.a1 * y + s2;
        s2 = f.b2 * x - f.a2 * y;
        return y;
    }
};

struct AmpModel {
    float gain, power, hp, preLow, emphasis, bias, sag, voicing, output;
    bool cascade;
};
inline constexpr AmpModel ampModels[] = {
    {1.15f, 1.10f, 42, 6500, .12f, .025f, .10f, .25f, 1.30f, false},
    {2.30f, 2.05f, 62, 5100, .05f, .115f, .34f, -.10f, .86f, false},
    {4.30f, 1.60f, 86, 4600, .32f, .10f, .22f, .10f, .72f, true},
    {6.10f, 1.46f, 118, 3800, .42f, .085f, .18f, -.03f, .65f, true},
    {9.80f, 1.40f, 154, 5500, .56f, .055f, .10f, .15f, .57f, true},
    {1.f, 1.f, 35, 18000, .025f, 0, 0, 0, 1.f, false},
    {1.92f, 1.52f, 52, 8100, .20f, .055f, .30f, .18f, 1.06f, false},
    {7.65f, 1.34f, 103, 4900, .40f, .075f, .14f, -.065f, .67f, true},
#ifdef SW_STANDALONE_AMPS
    {2.55f, 1.67f, 48, 6900, .08f, .085f, .27f, .08f, .91f, false},
    {2.18f,1.88f,66,8000,.27f,.095f,.25f,.24f,.89f,false}, // Chime 30
    {2.85f,1.79f,54,6100,.11f,.11f,.32f,.05f,.84f,false}, // Blues 45
    {3.46f,1.81f,63,4900,.07f,.13f,.36f,-.09f,.78f,true}, // Copper 30
    {2.1f,1.41f,55,6200,.16f,.04f,.16f,.02f,.96f,false}, // Velvet Drive
    {1.57f,1.27f,41,9100,.16f,.022f,.06f,.16f,1.14f,false}, // Clear 100
    {4.04f,2.15f,77,5900,.25f,.082f,.17f,.1f,.73f,false}, // Arena Lead
    {5.32f,1.60f,100,5250,.4f,.075f,.15f,.085f,.73f,true}, // Stack 80
    {9.44f,1.45f,128,5600,.44f,.061f,.11f,.11f,.61f,true}, // Redline Gain
#endif
};
static_assert(sizeof(ampModels)/sizeof(ampModels[0]) == ampCount);
static_assert(sizeof(factory)/sizeof(factory[0]) == ampCount);
static_assert(sizeof(presets)/sizeof(presets[0]) == ampCount);
struct CabModel { float hp, resonance, peak, q, lowGain, midGain, edge, cutoff, reflection; };
inline constexpr CabModel cabModels[] = {
    {74, 112, 2300, .93f, .31f, .38f, .27f, 6800, .06f},
    {62, 99, 2650, .98f, .34f, .48f, .33f, 7400, .09f},
    {68, 123, 1740, 1.07f, .62f, .50f, .16f, 5450, .13f},
    {70, 136, 2200, 1.19f, .57f, .63f, .31f, 6150, .10f},
    {105, 174, 3070, 1.22f, .30f, .57f, .43f, 6650, .05f},
#ifdef SW_STANDALONE_AMPS
    // Compact two-way acoustic combo, lighter cone coloration and extended top end.
    {58, 142, 3100, .83f, .14f, .07f, .16f, 16500, .025f},
    {64, 117, 2110, 1.06f, .47f, .43f, .25f, 6450, .085f},
    {69, 106, 2560, .86f, .29f, .49f, .37f, 7200, .075f},
    {78, 128, 1830, 1.14f, .54f, .62f, .18f, 5700, .095f},
    {54, 94, 1610, .81f, .28f, .39f, .13f, 6700, .055f},
    {60, 112, 2250, .97f, .46f, .38f, .23f, 7100, .085f},
#endif
};
static_assert(sizeof(cabModels)/sizeof(cabModels[0])==cabOff);

#include "Effects.inc"
#ifdef STUMPWIZARD_MAC_PATCH_BAY
inline constexpr int PatchAmp=18, PatchOutput=19;
using PatchOrder=std::array<int,20>;
inline constexpr PatchOrder defaultPatch={0,1,2,3,PatchAmp,4,5,6,7,8,9,10,11,12,13,14,15,PatchOutput,16,17};
inline bool validPatch(const PatchOrder& order) {
    unsigned seen=0;
    for(int node:order) {
        if(node<0 || node>=20 || (seen&(1u<<node))) return false;
        seen|=1u<<node;
    }
    return true;
}
#endif
// Two dispersive loops emulate a spring return. Only prepare allocates.
struct SpringTank {
    struct Coil {
        Effects::Line delay;
        float z[12]{}, damp{};
        void reset() {
            delay.clear();
            damp=0;
            for (float& v:z) v=0;
        }
        float tick(float send,float loss,float coeff) {
            float x=delay.tap(int(delay.data.size()));
            for (float& v:z) {
                float y=v-coeff*x;
                v=x+coeff*y;
                x=y;
            }
            delay.push(send+.81f*lp(x,damp,loss));
            return x;
        }
    } shortCoil,longCoil;
    float hp{},loss{},cut{};
    void prepare(float sr) {
        shortCoil.delay.prepare(int(.0317f*sr));
        longCoil.delay.prepare(int(.0443f*sr));
        loss=pole(4600,sr);
        cut=pole(210,sr);
    }
    void reset() { hp=0; shortCoil.reset(); longCoil.reset(); }
    float tick(float x,float amount) {
        float send=x-lp(x,hp,cut);
        return x+amount*.48f*(shortCoil.tick(send,loss,.69f)+longCoil.tick(send,loss,.82f));
    }
};

class Engine {
    SpringTank springs[2];
#ifdef SW_STANDALONE_AMPS
    float vibratoPhase{}, masterGain{}, modulation{}, notchG{}, depthPole{};
#endif
    Effects fx;
    static constexpr int taps = 65;
    static constexpr int history = 32;
    static constexpr int oversampling = 4;
    static constexpr int delay = (taps - 1) / oversampling;
    static constexpr int reflections = 1024;
    struct Speaker { Filter body, mid, edge, top; float hp, refl; };
    struct Channel {
        float hp{}, dark{}, emphasis{}, inter{}, dc{}, envelope{};
        float bass{}, middle{}, treble{}, presence{}, bassDc{}, speakerHp{};
        float last{}, correction{}, coldStage{}, scoop{};
#ifdef SW_STANDALONE_AMPS
        float depthLow{}, brightLow{}, notchA{}, notchB{};
#endif
        std::array<float, history> input{};
        std::array<double, history> dryInput{};
        std::array<float, 128> high{};
        std::array<float, reflections> room{};
        int inputPos{}, highPos{}, roomPos{};
        DelayState body, mid, edge, top;
    };
public:
    static constexpr int latency = delay;

    void prepare(double sampleRate) {
        rate = static_cast<float>(sampleRate);
        fx.prepare(rate);
        for (auto& tank:springs) tank.prepare(rate);
        const float os = rate * oversampling;
        smooth = pole(23.f, rate);
#ifdef SW_STANDALONE_AMPS
        depthPole=pole(135.f,os);
#endif
        sagAttack = pole(11.f, os);
        sagRelease = pole(3.f, os);
        dcPole = pole(29.f, os);
        bassPole = pole(240.f, os);
        middlePole = pole(1100.f, os);
        treblePole = pole(2900.f, os);
        presencePole = pole(5100.f, os);
        emphasisPole = pole(790.f, os);
        bassDcPole = pole(35.f, os);
        transition = 1.f - pole(90.f, rate);
        reflectionDelay = std::clamp(int(rate * .00044f + .5f), 1, reflections - 1);
        float sum = 0;
        for (int i = 0; i < taps; ++i) {
            const float x = static_cast<float>(i - (taps - 1) / 2);
            constexpr float cutoff = .108f;
            const float sinc = x == 0 ? 2.f * cutoff : std::sin(2.f * pi * cutoff * x) / (pi * x);
            const float phase = 2.f * pi * static_cast<float>(i) / (taps - 1);
            fir[i] = sinc * (.42f - .5f * std::cos(phase) + .08f * std::cos(phase * 2.f));
            sum += fir[i];
        }
        for (auto& tap : fir) tap /= sum;
        reset();
    }

    void reset() {
        fx.reset();
#ifdef SW_STANDALONE_AMPS
        vibratoPhase=0;
#endif
        for (auto& tank:springs) tank.reset();
        channel = {};
        ampIndex = cabIndex = previousAmp = previousCab = -1;
        first = true;
    }

#ifdef STUMPWIZARD_MAC_PATCH_BAY
    bool setPatch(const PatchOrder& order) {
        if(!validPatch(order)) return false;
        desiredPatch=order;
        if(first) { livePatch=order; patchGain=1.f; }
        return true;
    }
#endif
    void controls(const Values& values) {
        target = values;
        if (first) {
            current = values;
            first = false;
        }
        ampIndex = choice(values[Amp], ampCount-1);
        cabIndex = choice(values[Cab], cabOff);
        if (ampIndex != previousAmp) {
            for (auto& tank:springs) tank.reset();
            for (auto& s:channel) s.coldStage=s.scoop=0;
#ifdef SW_STANDALONE_AMPS
            for(auto& s:channel) s.depthLow=s.brightLow=s.notchA=s.notchB=0;
#endif
            const auto& a = ampModels[ampIndex];
            const float os = rate * oversampling;
            hpPole = pole(a.hp, os);
            darkPole = pole(a.preLow, os);
            interPole = pole(a.cascade ? 1200.f : 450.f, os);
        }
        if (cabIndex != previousCab && cabIndex < cabOff) {
            const auto& c = cabModels[cabIndex];
            speaker = {Filter::band(rate, c.resonance, .96f), Filter::band(rate, c.peak, c.q),
                       Filter::band(rate, c.peak + 2200.f, 1.1f), Filter::low(rate, c.cutoff, .69f),
                       pole(c.hp, rate), c.reflection};
            for (auto& s : channel) {
                s.body = s.mid = s.edge = s.top = {};
                s.room = {};
            }
        }
    }

    template<class Sample>
    void frame(Sample* const* inputs, Sample* const* outputs, int channels, int index) {
        for (int i = Input; i < Count; ++i) {
            const double difference = target[i] - current[i];
            current[i] = std::abs(difference) < 1.e-6 ? target[i] : current[i] + smooth * difference;
        }
        const float in = db(36.f * static_cast<float>(current[Input] - .5));
        const float out = db(48.f * static_cast<float>(current[Level] - .5));
        const float drive = static_cast<float>(current[Drive]);
        const float bass = db(20.f * static_cast<float>(current[Bass] - .5));
        const float mid = db(20.f * static_cast<float>(current[Middle] - .5));
        const float treble = db(20.f * static_cast<float>(current[Treble] - .5));
        const float pres = .72f * static_cast<float>(current[Presence] - .5);
#ifdef SW_STANDALONE_AMPS
        // Master drives the power stage. Rack output remains independent.
        masterGain=masterCurve(float(current[Master]));
        if(ampIndex==0 || ampIndex==deluxe || ampIndex==vox){
            vibratoPhase+=float(2+8*current[Speed])/rate;
            vibratoPhase-=std::floor(vibratoPhase);
            modulation=1.f-float(current[Intensity])*.48f*(1.f+std::sin(2*pi*vibratoPhase));
        }
        if(ampIndex==acoustic)
            notchG=std::tan(pi*float(60+740*current[Notch])/(rate*oversampling));
#endif
        const float mic = static_cast<float>(current[Mic]);
        const float mix = static_cast<float>(current[Bypass]);
        float processed[2]{};
        double original[2]{};
        const bool changed = ampIndex != previousAmp || cabIndex != previousCab;
#ifdef STUMPWIZARD_MAC_PATCH_BAY
        const float step=1.f/std::max(1.f,.006f*rate);
        if(livePatch!=desiredPatch) {
            patchGain=std::max(0.f,patchGain-step);
            if(patchGain==0.f){ livePatch=desiredPatch; fx.reset(); }
        } else patchGain=std::min(1.f,patchGain+step);
        float before[2]{};
        for(int c=0;c<channels;++c) {
            const double sample=inputs[c][index];
            before[c]=std::isfinite(sample) ? static_cast<float>(std::clamp(sample,-16.,16.)) : 0.f;
        }
        auto node=[&](int id,float* signal) {
            if(id==PatchOutput) { for(int c=0;c<channels;++c) signal[c]*=out; }
            else if(id>=16) fx.finishOne(id,signal,channels,current);
            else for(int c=0;c<channels;++c) signal[c]=fx.run(c,id,signal[c],current);
        };
        unsigned split=0;
        for(;livePatch[split]!=PatchAmp;++split) node(livePatch[split],before);
#endif
        for (int c = 0; c < channels; ++c) {
            auto& s = channel[c];
            const double input = inputs[c][index];
            s.dryInput[s.inputPos] = std::isfinite(input) ? input : 0.;
            s.input[s.inputPos] = static_cast<float>(std::clamp(s.dryInput[s.inputPos], -16., 16.));
#ifdef STUMPWIZARD_MAC_PATCH_BAY
            s.input[s.inputPos]=before[c];
#else
            s.input[s.inputPos] = fx.pre(c, s.input[s.inputPos], current);
#endif
            const double dry = s.dryInput[(s.inputPos + history - delay) % history];
            // Zero-stuffing FIR interpolation, evaluated one polyphase branch at a time.
            for (int phase = 0; phase < oversampling; ++phase) {
                float up = 0;
                int j = s.inputPos;
                for (int i = phase; i < taps; i += oversampling) {
                    up += fir[i] * s.input[j];
                    j = (j + history - 1) % history;
                }
                const float shaped = amplify(up * (oversampling * in), s, drive, bass, mid, treble, pres);
                s.high[s.highPos] = shaped;
                if (phase != 0) s.highPos = (s.highPos + 1) & 127;
                else {
                    float down = 0;
                    for (int i = 0; i < taps; ++i) down += fir[i] * s.high[(s.highPos + 128 - i) & 127];
                    s.highPos = (s.highPos + 1) & 127;
#ifdef SW_STANDALONE_AMPS
                    if(ampIndex==deluxe || ampIndex==0 || ampIndex==vox)
                        down=springs[c].tick(down,float(current[Spring]))*modulation;
#else
                    if (ampIndex==deluxe) down=springs[c].tick(down,float(current[Spring]));
#endif
                    float wet = cabIndex < cabOff ? cabinet(down, s, mic) : down;
                    if (changed) s.correction = s.last - wet;
                    wet += s.correction;
                    s.correction *= transition;
                    s.last = wet;
#ifdef STUMPWIZARD_MAC_PATCH_BAY
                    processed[c]=wet;
#else
                    processed[c] = fx.post(c, wet, current) * out;
#endif
                    original[c] = dry;
                }
            }
            s.inputPos = (s.inputPos + 1) % history;
        }
#ifdef STUMPWIZARD_MAC_PATCH_BAY
        for(unsigned j=split+1;j<livePatch.size();++j) node(livePatch[j],processed);
        const float wetGain=(1.f-mix)*patchGain;
#else
        fx.finish(processed, channels, current);
        const float wetGain=1.f-mix;
#endif
        for (int c=0; c<channels; ++c)
            outputs[c][index] = static_cast<Sample>(processed[c]*wetGain + original[c]*mix);
        previousAmp = ampIndex;
        previousCab = cabIndex;
    }

private:
    float amplify(float x, Channel& s, float drive, float bass, float mid, float treble, float pres) const {
        const auto& a = ampModels[ampIndex];
        x -= lp(x, s.hp, hpPole);
        x = lp(x, s.dark, darkPole);
        x += a.emphasis * (x - lp(x, s.emphasis, emphasisPole));
#ifdef SW_STANDALONE_AMPS
        if(ampIndex==vox){
            // Interacting Top Boost shelves and a separate post-drive cut.
            float low=lp(x,s.brightLow,bassPole);
            x+=.29f*(x-low)*(1-drive);
            bass*=1.32f-.64f*float(current[Treble]);
            treble*=1.20f-.40f*float(current[Bass]);
            mid=.83f;
        } else if(ampIndex==jtm || ampIndex==plexi || ampIndex==dr103){
            const float bright=float(current[BrightVolume]);
            float lo=lp(x,s.brightLow,ampIndex==plexi?middlePole:emphasisPole);
            float bite=ampIndex==plexi?1.32f:ampIndex==jtm?.65f:.94f;
            x=drive*(.85f*x+.15f*lo)+bright*(x+bite*(x-lo));
            drive=std::min(1.f,(ampIndex==dr103?.55f:.77f)*(drive+bright));
        } else if(ampIndex==ad30){
            float second=float(current[Boost]);
            float lo=lp(x,s.brightLow,middlePole);
            x+=second*(.65f*x+.38f*(x-lo));
            x*=.64f+.12f*(bass+mid+treble);
        } else if(ampIndex==jcm){
            x-=.44f*lp(x,s.brightLow,bassPole);
            x+=.49f*(1-drive)*(x-lp(x,s.scoop,middlePole));
        } else if(ampIndex==evh){
            x-=.52f*lp(x,s.brightLow,emphasisPole);
        } else if(ampIndex==bassman){
            // Parallel normal and treble-emphasized inputs share one power stage.
            float bright=float(current[BrightVolume]);
            float body=lp(x,s.brightLow,emphasisPole);
            x=drive*x+bright*(x+.86f*(x-body));
            drive=std::min(1.f,.72f*(drive+bright));
        } else if(ampIndex==0){
            x+=float(current[Bright])*.85f*(1-drive)*(x-lp(x,s.brightLow,middlePole));
        } else if(ampIndex==1){
            // Approximate the loading of the unused microphone channel.
            float load=float(current[MicVolume]);
            x*=(1.12f-.48f*load);
            x+=(float(current[Tone])-.5f)*1.6f*(x-lp(x,s.brightLow,middlePole));
            bass=mid=treble=1; pres=0;
        } else if(ampIndex==3){
            x*=1.f+1.8f*float(current[Boost]);
            mid*=1.5f-float(current[Contour]);
        } else if(ampIndex==4){
            x-=.68f*float(current[Tight])*lp(x,s.brightLow,bassPole);
        }
        if(ampIndex==deluxe || ampIndex==0) pres=0;
        if(ampIndex==deluxe) mid=1;
        if(ampIndex==acoustic){
            // Tunable state-variable notch, Q=6. Fade to off at minimum.
            float band=(s.notchA+notchG*(x-s.notchB))/(1+notchG*(notchG+1.f/6));
            float low=s.notchB+notchG*band;
            s.notchA=2*band-s.notchA; s.notchB=2*low-s.notchB;
            x-=std::min(1.f,float(current[Notch])*100)*band/6;
            x*=1-2*float(current[PhaseFlip]);
            pres=0;
        }
#endif
        if (ampIndex==acoustic) {
            // Wide-band, linear preamp with drive acting as clean trim.
            const float lo=lp(x,s.bass,bassPole), body=lp(x,s.middle,middlePole);
            float direct=bass*lo+mid*(body-lo)+treble*(x-body);
            direct+=pres*(direct-lp(direct,s.presence,presencePole));
#ifdef SW_STANDALONE_AMPS
            return direct*(.56f+1.5f*drive)*masterGain;
#else
            return direct*(.56f+1.5f*drive);
#endif
        }
        if (ampIndex==deluxe) {
            // Mid scoop ahead of clipping, bright bypass fades as drive rises.
            float low=lp(x,s.scoop,bassPole);
            float upper=lp(x,s.inter,middlePole);
            x+=.19f*(1-drive)*(x-upper)-.48f*(upper-low);
        }
        const float gain = a.gain * (.37f + 2.25f * drive * drive);
        float y = saturate(gain * x + a.bias) - saturate(a.bias);
        if (a.cascade) {
            y -= .38f * lp(y, s.inter, interPole);
            y = saturate(y * (1.1f + 1.9f * drive) - .055f) + saturate(.055f);
        }
#ifdef SW_STANDALONE_AMPS
        if(ampIndex==ods){
            // The clean preamp feeds a separate overdrive path and ratio trim.
            float lead=y-.34f*lp(y,s.coldStage,middlePole);
            float od=saturate(lead*(1.2f+7.f*float(current[Contour]))+.09f)-saturate(.09f);
            y+=float(current[Boost])*(od*1.45f*float(current[Depth])-y);
        } else if(ampIndex==evh || ampIndex==jcm){
            float hp=y-.48f*lp(y,s.coldStage,middlePole);
            if(ampIndex==evh) y=saturate(hp*(1.55f+2.1f*drive)+.13f)-saturate(.13f);
            else y=.35f*y+.65f*(saturate(hp*1.61f-.32f)+saturate(.32f));
        }
#endif
        if (ampIndex==soldano) {
            // Bass cut and asymmetric clipping before the power stage.
            y-=.59f*lp(y,s.coldStage,middlePole);
            y=saturate((1.65f+2.5f*drive)*y+.34f)-saturate(.34f);
        }
        y -= lp(y, s.dc, dcPole);
        const float low = lp(y, s.bass, bassPole);
        const float mids = lp(y, s.middle, middlePole);
        const float high = lp(y, s.treble, treblePole);
        y = bass * low + mid * (mids - low) + treble * (y - mids)
            + a.voicing * (y - high);
#ifdef SW_STANDALONE_AMPS
        if(ampIndex==0 || ampIndex==deluxe || ampIndex==1) y*=std::min(1.f,drive*5);
        else y*=masterGain;
#endif
        const float magnitude = std::abs(y);
        lp(magnitude, s.envelope, magnitude > s.envelope ? sagAttack : sagRelease);
        y = saturate(y * a.power / (1.f + a.sag * s.envelope));
        y += pres * (y - lp(y, s.presence, presencePole));
#ifdef SW_STANDALONE_AMPS
        if(ampIndex==vox) y-=.94f*float(current[Tone])*(y-lp(y,s.scoop,middlePole));
        if(ampIndex==soldano || ampIndex==4 || ampIndex==evh)
            y+=float(current[Depth]-.5)*1.5f*lp(y,s.depthLow,depthPole);
#endif
        return a.output * (y - lp(y, s.bassDc, bassDcPole));
    }

    float cabinet(float x, Channel& s, float mic) const {
        const auto& c = cabModels[cabIndex];
        x -= lp(x, s.speakerHp, speaker.hp);
        const float body = s.body.tick(x, speaker.body);
        const float mid = s.mid.tick(x, speaker.mid);
        const float edge = s.edge.tick(x, speaker.edge);
        const float direct = .77f * x + c.lowGain * body + c.midGain * mid
                           + (c.edge * (1.25f - mic) - .45f * mic) * edge;
        const int index = (s.roomPos + reflections - reflectionDelay) % reflections;
        const float early = s.room[index];
        s.room[s.roomPos] = direct;
        s.roomPos = (s.roomPos + 1) % reflections;
        return .82f * s.top.tick(direct - speaker.refl * early, speaker.top);
    }

    float rate{}, smooth{}, sagAttack{}, sagRelease{}, dcPole{}, bassPole{}, middlePole{};
    float treblePole{}, presencePole{}, emphasisPole{}, bassDcPole{}, transition{};
    float hpPole{}, darkPole{}, interPole{};
    int reflectionDelay{}, ampIndex{}, cabIndex{}, previousAmp{}, previousCab{};
    bool first{true};
    Values current{}, target{};
#ifdef STUMPWIZARD_MAC_PATCH_BAY
    PatchOrder livePatch=defaultPatch, desiredPatch=defaultPatch;
    float patchGain=1.f;
#endif
    std::array<float, taps> fir{};
    std::array<Channel, 2> channel{};
    Speaker speaker{};
};
} // namespace rack










