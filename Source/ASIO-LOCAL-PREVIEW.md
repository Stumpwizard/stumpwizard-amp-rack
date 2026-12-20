# Windows standalone ASIO local preview

Base commit: b93fb892daac3ab72c72b419b461c2349071adec (v1.17.1).

This patch adds an optional Windows x64 ASIO mode. Mac, VST3 and the
standard Windows audio path remain available. It does not include or install
Steinberg SDK files, an ASIO driver, or a compiled release. Use a separately
obtained SDK under its applicable license. Do not distribute an ASIO-enabled
binary until the applicable SDK license and distribution terms are settled.

## Build on Windows

With Visual Studio 2022 Desktop C++ tools and CMake, from the repo root:

    cmake -S Source -B out-asio -G "Visual Studio 17 2022" -A x64 -DSTUMPWIZARD_ASIO_SDK="C:/path/to/asio-sdk"
    cmake --build out-asio --config Release --target StumpwizardsGuitarToyBoxStandalone

Open the EXE in the build folder. The existing v1.17.1 download is unaffected.
The SDK directory must contain common/iasiodrv.h. Leave STUMPWIZARD_ASIO_SDK
unset for the original Windows audio mode only.

With Zig 0.13.0 and GNU objdump on Linux, an absolute SDK path is required:

    STUMPWIZARD_ASIO_SDK=/path/to/asio-sdk bash Source/build-windows-standalone.sh /tmp/GuitarToyBox-ASIO.exe

## Try the device

1. Close other programs that are using your interface. Start with low
   monitoring volume, then select ASIO and your installed x64 driver.
2. For ASIO4ALL, open ASIO Control Panel. In its Advanced view enable the
   input and output devices you want. Close the panel and click Refresh.
3. Pick one named input and a mono output or adjacent stereo pair. ASIO
   input/output come from the same driver; ASIO4ALL can aggregate devices
   if that combination is available to it. Not all installed hardware is
   necessarily enabled or usable. Unsupported formats are shown as such.
4. Click Start and check sound, the dry-input meter, and the tuner.
5. Stop before changing devices. Switch back to Windows audio for WASAPI.

## Verification limits

The preview is cross-built. Offline checks exercise sample conversions,
the rack and tuner, and confirm baseline x86-64 without AVX. Startup,
driver detection, the control panel, sound, disconnect/reconnect and
latency with a real Windows ASIO4ALL installation still need a native
test before this can be treated as a release.
