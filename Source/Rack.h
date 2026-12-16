#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include <cmath>

namespace rack {
enum Parameter { Amp, Cab, Input, Drive, Bass, Middle, Treble, Presence, Mic, Level, Bypass, FxBypass, FxStart, Spring = FxStart + 18 * 4,
    GateAttack, GateHold, CompAttack, CompRelease, CompMix, DriveLevel, WahBase, WahRes, EqLow, EqHigh, EssAttack, EssRelease, PitchWindow, ChorusDelay, ChorusSpread, FlangeDepth, FlangeDelay, PhaseDepth, PhaseCenter, VibShape, TremSpread, DelayLow, DelayHigh, TapeTone, TapeWow, TapeSat, VerbPre, VerbLow, Count };
inline constexpr const char* amps[] = {"Glass Twin", "Tweed Breakup", "British Crunch", "Hot-Rod Lead", "Modern High Gain", "Acoustic Clean", "Deluxe Reverb", "Soldano Style"};
inline constexpr int ampCount = sizeof(amps)/sizeof(amps[0]);
inline constexpr int acoustic = 5, deluxe = 6, soldano = 7;
inline constexpr double modelValue(int n) { return double(n)/(ampCount-1); }
inline constexpr const char* cabs[] = {"Open 1x12", "Open 2x12", "Vintage 4x12", "Modern 4x12", "Compact 1x10", "Off"};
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
    "Limiter On", "Limiter Ceiling", "Limiter Release", "Limiter Drive", "Deluxe Spring",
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
    "Reverb Low Cut"};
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
inline constexpr Values defaults = {0, .2, .5, .32, .5, .5, .5, .45, .35, .5, 0, 0,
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
};
inline constexpr const char* presets[] = {"Clean Combo", "Tweed Edge", "Classic Crunch", "Singing Lead", "Tight High Gain", "Acoustic Direct", "Deluxe Spring", "Soldano Lead"};
inline constexpr Values factory[] = {
    defaults,
    {modelValue(1), 0, .50, .45, .54, .57, .50, .42, .42, .49, 0},
    {modelValue(2), .40, .50, .58, .51, .60, .53, .54, .40, .47, 0},
    {modelValue(3), .40, .50, .66, .48, .66, .47, .48, .58, .44, 0},
    {modelValue(4), .60, .50, .61, .47, .43, .55, .59, .46, .43, 0},
    {modelValue(acoustic), 1, .50, .34, .49, .46, .52, .50, .35, .50, 0},
    {modelValue(deluxe), 0, .50, .48, .52, .47, .54, .52, .40, .47, 0},
    {modelValue(soldano), .40, .50, .62, .54, .57, .49, .53, .55, .45, 0}
};
inline int steps(int id) { return id == Amp ? ampCount-1 : id == Cab ? 5 : (id == Bypass || id == FxBypass || (id >= FxStart && id < Spring && (id-FxStart)%4 == 0)) ? 1 : 0; }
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
    {7.65f, 1.34f, 103, 4900, .40f, .075f, .14f, -.065f, .67f, true}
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
    {105, 174, 3070, 1.22f, .30f, .57f, .43f, 6650, .05f}
};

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
        cabIndex = choice(values[Cab], 5);
        if (ampIndex != previousAmp) {
            for (auto& tank:springs) tank.reset();
            for (auto& s:channel) s.coldStage=s.scoop=0;
            const auto& a = ampModels[ampIndex];
            const float os = rate * oversampling;
            hpPole = pole(a.hp, os);
            darkPole = pole(a.preLow, os);
            interPole = pole(a.cascade ? 1200.f : 450.f, os);
        }
        if (cabIndex != previousCab && cabIndex < 5) {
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
                    if (ampIndex==deluxe) down=springs[c].tick(down,float(current[Spring]));
                    float wet = cabIndex < 5 ? cabinet(down, s, mic) : down;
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
        if (ampIndex==acoustic) {
            // Wide-band, linear preamp with drive acting as clean trim.
            const float lo=lp(x,s.bass,bassPole), body=lp(x,s.middle,middlePole);
            float direct=bass*lo+mid*(body-lo)+treble*(x-body);
            direct+=pres*(direct-lp(direct,s.presence,presencePole));
            return direct*(.56f+1.5f*drive);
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
        const float magnitude = std::abs(y);
        lp(magnitude, s.envelope, magnitude > s.envelope ? sagAttack : sagRelease);
        y = saturate(y * a.power / (1.f + a.sag * s.envelope));
        y += pres * (y - lp(y, s.presence, presencePole));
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




