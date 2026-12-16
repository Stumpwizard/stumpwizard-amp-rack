# Stumpwizard Amp Rack local preview for Mac

This is the guitar Amp Rack standalone, not a radio receiver or a VST3 installer.
Apple silicon and macOS 14 or later only. Xcode or Command Line Tools are used
to build, never to install or play. The standalone links Apple's system audio,
UI and C++ libraries; no Homebrew, MacPorts, third-party runtime downloads,
or USB helper executables are used. The build fails if a non-system runtime
library or search path is found. Steinberg's header license is in the app's
Resources. The repository baseline pins the interface headers; the generated
BuildInputs inventory hashes the complete input files for that build.
Use a version-controlled known-good source revision as the release input.

## Install offline

1. Extract the preview ZIP together in one folder. Verify its separately
   communicated SHA-256 value if provided.
2. Quit any running Amp Rack, then open Terminal in the extracted folder and
   run `/bin/bash ./Install-Preview.command --verify-only`. This checks the
   payload checksum and the signed inventory and bundle, without installing
   or launching.
3. Run `/bin/bash ./Install-Preview.command` and type `INSTALL` only if you
   trust the preview's source. The installer stages and verifies the new app
   in the user Applications directory, checks the old bundle identity, and
   preserves the previous app in a separate backup folder. It never writes
   to preference, preset, or user-data directories. It does not add settings
   persistence to a session-only build.
4. Open the app from Finder. This preview is **ad-hoc signed, not notarized**.
   macOS may block the first launch. If you know and trust the source and
   want to proceed, follow [Apple’s per-app Open Anyway instructions](https://support.apple.com/en-us/102445). A managed Mac may not permit it.
   Do not disable security protections. The installer does not remove quarantine.
5. Select the intended input/output in macOS Sound before starting audio.
   Grant ordinary microphone access if macOS prompts; use an instrument
   input and low headphone level for the first guitar check.

## Build and verify

On an Apple silicon Mac with Xcode Command Line Tools, use
`/bin/bash Source/Mac/build-local-preview.sh /path/to/latest/Mac-Tuner/Source`.
It requires the current Mac Tuner source and tests, refuses the older
checkout, compiles for arm64 / macOS 14.0, rejects non-system runtime links,
seals the bundle ad hoc, checks its signature, runs the existing tuner and
AppKit tests, embeds the app, generates the payload checksum and verifies the
extracted payload. It never installs or auto-launches the final ZIP.

Before calling a package released, exercise the downloaded/quarantined ZIP
on a clean Apple silicon Mac with networking off: verify-only, install,
Finder launch after the ordinary trust decision, moving the app to a path
with spaces, microphone authorization, dry guitar tuner and processed output.
Check backup/rollback with a test copy and verify damage is reported without
suggesting extra tooling. Record exact macOS versions and do not mark an
untested operating system or live guitar loop as passed.
