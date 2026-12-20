# Stumpwizards Guitar Toy Box

A standalone guitar amp simulator with 17 amps, matching cabinets, 18 effects, a movable patch bay and a silent chromatic tuner.

## Current downloads

| Use | Version | Download |
| --- | --- | --- |
| Windows 64-bit standalone, no DAW required | **1.17.1** (Windows audio/WASAPI) | [Windows standalone ZIP](./downloads/Stumpwizards_Guitar_Toy_Box_v1.17.1_Standalone_Windows_x64.zip) |
| Windows 64-bit plug-in for Sonar or another VST3 host | **1.5.0** (separate plug-in version) | [Windows VST3 ZIP](./downloads/Stumpwizard_Amp_Rack_v1.5_VST3_Windows_x64.zip) |
| macOS 14+ standalone, Intel or Apple silicon | **1.17.0 preview** | [Mac Universal ZIP](./downloads/Stumpwizards_Guitar_Toy_Box_v1.17_Standalone_macOS_Universal.zip) |

The Windows standalone version is **1.17.1**, not 1.7. It fixes a startup crash (0xC000001D) with a baseline x86-64 build that does not require AVX. Windows launch was confirmed on the affected PC; live guitar audio was not verified. Extract the ZIP and open **Stumpwizards Guitar Toy Box.exe**. Windows downloads are unsigned; stop if Windows Security blocks them.

For Sonar, extract the VST3 ZIP and copy the entire **Stumpwizard Amp Rack.vst3** bundle into `C:\Program Files\Common Files\VST3`. Scan in Sonar and add it to a guitar track’s **FX** rack. Before replacing an older build, back up the old plug-in outside scanned folders and save a separate copy of any project; a state saved by 1.5 cannot be loaded by earlier versions. Configure ASIO4ALL in the host, not in the plug-in. Cakewalk scanning, live guitar audio and its forwarding of the tuner meter have not been verified here.

For the Mac preview, follow **Start-Here.txt**. It is ad-hoc signed, not notarized, and that Universal build has not been run natively here.

### Standalone ASIO preview: source only

The optional [1.18.0 ASIO preview](./Source/ASIO-LOCAL-PREVIEW.md) adds an ASIO driver and channel selector, including an ASIO4ALL control panel button. It requires a separately supplied Steinberg ASIO SDK for local builds. No SDK, driver, or ASIO-enabled binary is included. The standard Windows standalone and VST3 downloads above do not require that SDK. Native ASIO4ALL testing and the applicable [SDK licensing choice](https://forums.steinberg.net/t/asio-sdk-proprietary-licensing-faq/1044024) are still pending for a public ASIO binary.

## Earlier releases

The following notes and downloads use the names and features of each earlier release.

## Standalone 1.16 for Windows and Mac

Play one string at a time. The tuner uses three consistent readings
to confirm the pitch. The green center dot and In tune appear together.
The last pitch stays lit between plucks.
Stop audio to clear the display. The tuner uses the dry input at A4 = 440 Hz.

Brief dropouts no longer restart the confirmation process. The tuner checks that three recent estimates span at most 12 cents and average within four cents of the target.

## Standalone 1.15 for Windows and Mac

Play one string at a time. The last pitch stays lit between plucks.
Pluck again after adjusting the string. Hold steady until the center
dot turns green. Stopping audio
clears the display. The tuner uses the dry input and A4 at 440 Hz.

The tuner waits for three consistent readings. It confirms a stable pitch within four cents for about 350 ms.

## Standalone 1.14 for Windows and Mac

Play one string at a time. Follow Tune up or Tune down until the
center dot turns green and the tuner shows In tune. The dots show
how far the pitch is from the nearest note. The tuner listens to
the dry input and uses A4 at 440 Hz.

The display waits for two consistent readings and holds briefly through dropouts. It turns green within three cents and stays green until the smoothed pitch moves more than five cents away.

## Standalone 1.13 for Windows and Mac

Use the preset dropdown to recall custom or factory settings. The **Save** button beside **Reset amp** is the only way to create or update a custom preset. It asks before overwriting your saved copy.

## Standalone 1.12 for Windows and Mac

Click **Save** beside **Reset amp** to store the current settings as **Custom - [amp name]**. The app asks before overwriting an existing save. Declining keeps the previous save and leaves your edits on screen.

## Standalone 1.11 for Windows and Mac

### Saving a custom amp

1. Choose a factory preset or amp, then adjust the controls.
2. In the current release, click **Save** beside **Reset amp**.
3. Choose Custom - followed by the amp name to recall it, even after
   restarting the app. Saving replaces only that amp's saved copy.

Each amp has one custom slot. It includes the amp knobs and switches,
cabinet, mic position, input level and output level. Effects, routing and
bypass stay as they are. Custom (unsaved) means the edits have not been
saved. Reset amp and factory presets leave your saved copy intact.

Windows stores these files under `%LOCALAPPDATA%\Stumpwizard Amp Rack`. On macOS they are under `~/Library/Application Support/Stumpwizard Amp Rack`.

## Standalone 1.10 for Windows and Mac

Hover over the amp name in Amp / Cab to see a short description and a
control tip. You can also browse descriptions in the open amp menu.
The knob panel follows your amp selection. Try Copper 30 for orange,
Tweed Four for gold or Chime 30 for burgundy.

## Standalone 1.9 for Windows and Mac

Drag any edge or corner to resize the rack. The controls scale together and the rack stays centered. The new amp and preset names below retain their original order, sounds and cabinet pairings.

## Standalone 1.8 for Windows and Mac

The rack includes 17 amps. Select a preset
to hear its matched cabinet, then choose another Cabinet or Off to override it.
The models approximate the original amps using custom digital processing.

Blend the two volumes on the Blues 45, Arena Lead and Clear 100. Try Channel 2 on
the Copper 30 with the same EQ. On the Velvet Drive, enable Overdrive to hear the
Drive and Ratio controls. 

| New amp | Preset | Automatic cabinet |
| --- | --- | --- |
| Chime 30 | Bright Chime | Alnico 2x12 |
| Blues 45 | Warm Breakup | Vintage 4x12 |
| Copper 30 | Copper Crunch | Closed 2x12 |
| Velvet Drive | Smooth Lead | Wide 1x12 |
| Clear 100 | Wide Clean | Classic 4x12 |
| Arena Lead | Arena Roar | Vintage 4x12 |
| Stack 80 | Master Crunch | Vintage 4x12 |
| Redline Gain | Redline Lead | Modern 4x12 |

The Intel and Apple silicon Mac preview is ad-hoc signed and has not been notarized or tested on macOS. See Start-Here.txt in each package for installation and verification.

## Standalone 1.7 for Windows and Mac

Selecting **Amp Model** now loads its matching speaker cabinet. Select another **Cabinet** or **Off** to override it. The override stays in place when resetting the amp or adjusting controls. Selecting an amp again restores its pairing. Presets load their own cabinet, including **Acoustic Direct** with the speaker simulation off.

| Amp | Automatic cabinet |
| --- | --- |
| Glass Clean | Open 2x12 |
| Tweed Breakup | Open 1x12 |
| British Crunch | Vintage 4x12 |
| Hot-Rod Lead | Vintage 4x12 |
| Modern High Gain | Modern 4x12 |
| Acoustic Clean | Acoustic 6.5-inch woofer and 1-inch tweeter |
| Surf Combo | Open 1x12 |
| Silk Lead | Vintage 4x12 |
| Tweed Four | Tweed 4x10 |

Tweed Four blends Normal and Bright volumes from the same input. Presence, Middle, Bass and Treble shape the result.

Both editions include the tuner, movable Patch Bay, per-amp controls and 18 effects. This release covers standalone apps only. The Mac universal preview was cross-compiled and ad-hoc signed. It has not been notarized or run on macOS. The test report for the previous Apple silicon build below applies only to that older download.

## macOS Apple silicon standalone local preview

[Download the Mac local preview ZIP](./downloads/Stumpwizard_Amp_Rack_macOS_arm64_Local_Preview.zip) · [Installation and build instructions](./Source/Mac/README-Local-Preview.md) · [Verification report](./Source/Mac/Preview-Verification.md)

Apple silicon and macOS 14.0 or later. This standalone includes the separate tuner, visual Patch Bay, drag-to-reorder effects, and compact synchronized pedal switches. It needs no Homebrew, MacPorts, or developer tools to install or play. The preview is ad-hoc signed, not notarized; a download may require Apple's per-app trust decision. The installer does not change Gatekeeper or remove quarantine.

SHA-256: `149e080a28498605a2dc36d8e57b26239b4867366bf483e312ab10725b47c198`

## Previous macOS 1.4 Universal test build

[Download the universal Mac app and VST3](./downloads/Stumpwizard_Amp_Rack_v1.4_macOS_Universal.zip) for Intel and Apple silicon. Targets macOS 12 or later. This cross-build is ad-hoc signed and has not been notarized or run on macOS. The Mac app uses the default system input and output. Its two-panel editor has sliders for amp and effect settings. Select an effect and check **Effect on** to hear it. To reproduce the earlier universal build, use its original source revision, `492410c75b36901db676aa25f1fd6481065db9e8`.

## Windows standalone 1.6

Choose **Amp Model** to switch panels. Each amp remembers its settings during the current run. **Reset amp** resets only that model. The **Input**, **Mic** and **Output** strips below the knobs stay separate from the amp. Drag vertically or use the wheel to adjust them.

| Model | Panel controls |
| --- | --- |
| Glass Clean | Bright, Volume, Treble, Middle, Bass, Reverb, Speed, Intensity |
| Tweed Breakup | Mic Vol, Inst Vol, Tone |
| British Crunch | Presence, Bass, Middle, Treble, Master, Preamp |
| Hot-Rod Lead | Boost, Gain, Bass, Middle, Treble, Contour, Presence, Master |
| Modern High Gain | Tight, Pre Gain, Low, Mid, High, Post Gain, Resonance, Presence |
| Acoustic Clean | Phase invert, Gain, Low, Mid, High, Notch, Master |
| Surf Combo | Volume, Treble, Bass, Reverb, Speed, Intensity |
| Silk Lead | Preamp, Bass, Middle, Treble, Master, Presence, Depth |

These original models approximate the controls and response of familiar amp styles. Raise Intensity to hear the tremolo speed. Tweed Mic Vol models channel loading from one input. Acoustic Notch sweeps from about 60 to 800 Hz with an off position at minimum. Spring and tremolo are part of the amp and stay active during FX bypass.

## Windows standalone 1.5

Extract the ZIP and open **Stumpwizard Amp Rack.exe**. The optional PowerShell installer supports checksum verification and backup. See Start-Here.txt.

The chromatic tuner reads the selected dry input. In **Patch Bay**, drag any of the 20 stages, including Amp / Cab and Output Gain. Double-click a tile to edit it. Pedal switches stay synchronized with FX Rack. Restoring the order preserves settings. Moving a stage resets effect tails. Settings last for the current session.

## Windows 1.4

[Standalone download](./downloads/Stumpwizard_Amp_Rack_v1.4_Standalone_Windows_x64.zip) · [VST3 download](./downloads/Stumpwizard_Amp_Rack_v1.4_VST3_Windows_x64.zip)

Open **FX Rack** and click a module name to show its controls. The light switches processing on or off. Drag vertically or scroll, hold Shift for small changes and double-click to reset. **Bypass FX** is in the lower right. Each module keeps its settings as you switch between panels.

| Effect | Controls from left to right |
| --- | --- |
| Gate | Threshold, Attack, Hold, Release, Range |
| Compressor | Threshold, Ratio, Attack, Release, Makeup, Mix |
| Overdrive | Gain, Tone, Level, Mix |
| Auto-Wah | Sensitivity, Base, Resonance, Decay, Mix |
| Equalizer | Low, Low Split, Mid, High Split, High |
| De-esser | Frequency, Threshold, Attack, Release, Amount |
| Exciter | Frequency, Drive, Amount |
| Pitch | Shift, Fine, Window, Mix |
| Chorus | Rate, Depth, Delay, Spread, Mix |
| Flanger | Rate, Depth, Manual, Feedback, Mix |
| Phaser | Rate, Depth, Center, Feedback, Mix |
| Vibrato | Rate, Depth, Shape, Mix |
| Tremolo | Rate, Shape, Depth, Spread |
| Delay | Time, Feedback, Low Cut, High Cut, Mix |
| Tape Echo | Time, Feedback, Tone, Wow, Saturation, Mix |
| Reverb | Pre Delay, Decay, Damping, Low Cut, Mix |
| Width | Width, Mono Bass, Mix |
| Limiter | Drive, Ceiling, Release |

On the compressor, lower Mix to blend the dry input with the compressed signal. The EQ split frequencies set the boundaries of its three bands. Chorus and tremolo Spread offset the modulation between channels. Vibrato Shape blends sine toward triangle, while tremolo Shape approaches a square wave. Width's Mono Bass sets the crossover below which stereo differences are reduced. Reverb Decay displays the estimated time for the low-frequency tail to fall by 60 dB.

The VST3 reads v1.1 through v1.3 states. Save a separate project copy when upgrading. The standalone starts with default settings each time.

## Windows standalone 1.3

[Download the standalone app](./downloads/Stumpwizard_Amp_Rack_v1.3_Standalone_Windows_x64.zip). Extract the archive, open **Stumpwizard Amp Rack.exe**, select the input device, instrument channel and output device, then click **Start**. The app uses WASAPI shared mode, with one guitar input and stereo effects on the first two output channels. Changes last until you close the app.

## Windows VST3 1.3

[Download the eight-amp rack](./downloads/Stumpwizard_Amp_Rack_v1.3_VST3_Windows_x64.zip) or [browse the source](./Source). Choose a preset to load its cabinet and starting settings. Choosing an amp directly keeps your current controls and cabinet.

| Preset | Amp model | Cabinet | Playing notes |
| --- | --- | --- | --- |
| Acoustic Direct | Acoustic Clean | Off | Wide-band pickup preamp. Drive controls clean gain. |
| Surf Spring | Surf Combo | Open 1x12 | American-style clean tone with scooped mids and a soft breakup. Drag the Spring control vertically to adjust the return. Double-click to restore 22%. |
| Silk Sustain | Silk Lead | Vintage 4x12 | Cascaded high gain with a bass cut and asymmetric clipping. Lower Drive for more pick definition. |

These original models are independent of the referenced manufacturers. Spring belongs to the Surf Combo and stays active when you bypass the FX rack. Set Spring to zero for a dry amp.

Version 1.3 reads 1.1 and 1.2 plug-in settings. Back up older sessions before saving in 1.3. Check any DAW automation on Amp, since a host that stores normalized values may select a different model. The first five models retain their order. Their automation points now use 0, 1/7, 2/7, 3/7 and 4/7.

## Effects rack (introduced in 1.2)

[Previous VST3 build (1.2)](./downloads/Stumpwizard_Amp_Rack_v1.2_VST3_Windows_x64.zip).

Open **FX Rack** to select a module. Click its light or the **Effect on/off** button to toggle processing. Drag vertically or use the wheel, hold Shift for fine changes, and double-click a knob to restore its default. **Amp / Cab** returns to the amplifier. Amp presets preserve the rack.

The signal follows the rows from left to right.

| Stage | Processing order |
| --- | --- |
| Before amp | Gate, compressor, overdrive, auto-wah |
| After cabinet | Three-band EQ, de-esser, exciter, pitch shift, chorus, flanger, phaser, vibrato, tremolo, digital delay, tape echo, reverb |
| After output gain | Stereo width, linked peak limiter |

The width control only affects stereo tracks. Pitch uses overlapping delay taps. Delays run in milliseconds. Turning effects off clears their tails after a short fade. **Bypass FX** keeps the amp and cab active. Global bypass returns the latency-aligned input.

Version 1.2 loads 1.1 settings with all effects off. Save a separate copy of your DAW session before upgrading because older builds cannot read 1.2 settings.

## Windows 1.1 downloads

- [Standalone app](./downloads/Stumpwizard_Amp_Rack_v1.1_Standalone_Windows_x64.zip) — extract the ZIP and open `Stumpwizard Amp Rack.exe`.
- [VST3 plug-in for Cakewalk Sonar](./downloads/Stumpwizard_Amp_Rack_v1.1_VST3_Windows_x64.zip) — extract the ZIP and follow the included installation instructions.

Open either ZIP in GitHub and select **Download raw file**. Each ZIP includes its Windows build, instructions, and source files.







