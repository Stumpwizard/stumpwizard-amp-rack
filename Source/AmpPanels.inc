// Standalone faceplates. Input, mic and output are rack controls.
struct AmpStyle {
    unsigned background;
    bool light;
    const char* description;
};
inline constexpr AmpStyle ampStyles[]={
    {0x181d23,false,"Sparkling cleans with lots of headroom. Try Bright for extra pick attack."},
    {0xdbac58,true,"Soft, early breakup. Blend Mic Vol with Inst Vol for thicker chords."},
    {0xcfa858,true,"Punchy mids and a gritty edge. Push Preamp for classic rock rhythm."},
    {0x761f29,false,"Sustaining lead tones. Use Boost for more gain and Contour to shape the mids."},
    {0x343e49,false,"Tight, saturated distortion. Try Tight for sharper palm-muted riffs."},
    {0x663f2b,false,"Natural acoustic tone. Sweep Notch to tame a ringing frequency."},
    {0x202125,false,"Clear highs and soft breakup. Add reverb and tremolo for a surf sound."},
    {0xc4c8d1,true,"Smooth, singing gain. Raise Depth for a fuller low end."},
    {0xcfa04c,true,"Warm, open crunch. Blend Bright Vol into Normal Vol for more bite."},
    {0x632935,false,"Bell-like highs and lively breakup. Raise Tone Cut to soften the top end."},
    {0xd7b778,true,"Warm blues crunch. Blend High Treb with Normal for a brighter attack."},
    {0xff781c,true,"Thick, grainy mids. Switch to Channel 2 for a more aggressive crunch."},
    {0x292831,false,"Rounded cleans and fluid leads. Enable Overdrive to use OD Drive and OD Ratio."},
    {0x202b34,false,"Bold, clear chords. Blend Brilliant with Normal for a sharper edge."},
    {0xe2b857,true,"Bright, roaring crunch. Push both volumes for a full classic rock tone."},
    {0xc39a40,true,"Focused, cutting distortion. Raise Preamp and trim Master for tight rhythm."},
    {0x841f2c,false,"Fast, saturated lead tone. Adjust Resonance for low-end punch."},
};
static_assert(sizeof(ampStyles)/sizeof(ampStyles[0])==ampCount);

struct Faceplate {
    int count;
    Knob knobs[8];
    int toggle=-1;
    const char* switchLabel="";
};
inline constexpr Faceplate faces[]={
    {7,{{Drive,"Volume"},{Treble,"Treble"},{Middle,"Middle"},{Bass,"Bass"},{Spring,"Reverb"},{Speed,"Speed"},{Intensity,"Intensity"}},Bright,"Bright"},
    {3,{{MicVolume,"Mic Vol"},{Drive,"Inst Vol"},{Tone,"Tone"}}},
    {6,{{Presence,"Presence"},{Bass,"Bass"},{Middle,"Middle"},{Treble,"Treble"},{Master,"Master"},{Drive,"Preamp"}}},
    {7,{{Drive,"Gain"},{Bass,"Bass"},{Middle,"Middle"},{Treble,"Treble"},{Contour,"Contour"},{Presence,"Presence"},{Master,"Master"}},Boost,"Boost"},
    {7,{{Drive,"Pre Gain"},{Bass,"Low"},{Middle,"Mid"},{Treble,"High"},{Master,"Post Gain"},{Depth,"Resonance"},{Presence,"Presence"}},Tight,"Tight"},
    {6,{{Drive,"Gain"},{Bass,"Low"},{Middle,"Mid"},{Treble,"High"},{Notch,"Notch"},{Master,"Master"}},PhaseFlip,"Phase invert"},
    {6,{{Drive,"Volume"},{Treble,"Treble"},{Bass,"Bass"},{Spring,"Reverb"},{Speed,"Speed"},{Intensity,"Intensity"}}},
    {7,{{Drive,"Preamp"},{Bass,"Bass"},{Middle,"Middle"},{Treble,"Treble"},{Master,"Master"},{Presence,"Presence"},{Depth,"Depth"}}},
    {6,{{Presence,"Presence"},{Middle,"Middle"},{Bass,"Bass"},{Treble,"Treble"},{BrightVolume,"Bright Vol"},{Drive,"Normal Vol"}}},
    {6,{{Drive,"Bright Vol"},{Treble,"Treble"},{Bass,"Bass"},{Tone,"Tone Cut"},{Spring,"Reverb"},{Master,"Master"}}},
    {6,{{Presence,"Presence"},{Bass,"Bass"},{Middle,"Middle"},{Treble,"Treble"},{BrightVolume,"High Treb"},{Drive,"Normal"}}},
    {5,{{Master,"Master"},{Treble,"Treble"},{Middle,"Middle"},{Bass,"Bass"},{Drive,"Gain"}},Boost,"Channel 2"},
    {7,{{Drive,"Volume"},{Treble,"Treble"},{Middle,"Middle"},{Bass,"Bass"},{Contour,"OD Drive"},{Depth,"OD Ratio"},{Master,"Master"}},Boost,"Overdrive"},
    {7,{{Drive,"Normal"},{BrightVolume,"Brilliant"},{Bass,"Bass"},{Treble,"Treble"},{Middle,"Middle"},{Presence,"Presence"},{Master,"Master"}}},
    {6,{{Presence,"Presence"},{Bass,"Bass"},{Middle,"Middle"},{Treble,"Treble"},{BrightVolume,"High Treb"},{Drive,"Normal"}}},
    {6,{{Presence,"Presence"},{Bass,"Bass"},{Middle,"Middle"},{Treble,"Treble"},{Master,"Master"},{Drive,"Preamp"}}},
    {7,{{Drive,"Gain"},{Bass,"Low"},{Middle,"Mid"},{Treble,"High"},{Master,"Volume"},{Presence,"Presence"},{Depth,"Resonance"}}}
};
static_assert(sizeof(faces)/sizeof(faces[0])==ampCount);
inline int faceX(int n,int i){
    int spacing=std::min(138,636/faces[n].count);
    return 354+(2*i+1-faces[n].count)*spacing/2;
}
inline float masterCurve(float v){return v*(1.5f+v);}
inline bool ampControl(int id){return (id>=Drive && id<=Presence) || id==Spring || id>=Master;}





