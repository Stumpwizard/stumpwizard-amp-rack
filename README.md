# Stumpwizard Amp Rack

Stumpwizard Studios guitar amp and cabinet simulator for Windows x64.

## macOS Apple silicon standalone local preview

[Download the Mac local preview ZIP](./downloads/Stumpwizard_Amp_Rack_macOS_arm64_Local_Preview.zip) · [Installation and build instructions](./Source/Mac/README-Local-Preview.md) · [Verification report](./Source/Mac/Preview-Verification.md)

Apple silicon and macOS 14.0 or later. This standalone includes the separate tuner, visual Patch Bay, drag-to-reorder effects, and compact synchronized pedal switches. It needs no Homebrew, MacPorts, or developer tools to install or play. The preview is ad-hoc signed, not notarized; a download may require Apple's per-app trust decision. The installer does not change Gatekeeper or remove quarantine.

SHA-256: `149e080a28498605a2dc36d8e57b26239b4867366bf483e312ab10725b47c198`

## Previous macOS 1.4 Universal test build

[Download the universal Mac app and VST3](./downloads/Stumpwizard_Amp_Rack_v1.4_macOS_Universal.zip) for Intel and Apple silicon. Targets macOS 12 or later. This cross-build is ad-hoc signed and has not been notarized or run on macOS. The Mac app uses the default system input and output. Its two-panel editor has sliders for amp and effect settings. Select an effect and check **Effect on** to hear it. To reproduce the earlier universal build, use its original source revision, `492410c75b36901db676aa25f1fd6481065db9e8`.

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
| Deluxe Spring | Deluxe Reverb | Open 1x12 | Fender Deluxe Reverb–inspired clean tone with scooped mids and a soft breakup. Drag the Spring control vertically to adjust the return. Double-click to restore 22%. |
| Soldano Lead | Soldano Style | Vintage 4x12 | Soldano-inspired cascaded high gain with a bass cut and asymmetric clipping. Lower Drive for more pick definition. |

These original models are independent of the referenced manufacturers. Spring belongs to the Deluxe amp and stays active when you bypass the FX rack. Set Spring to zero for a dry amp.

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





