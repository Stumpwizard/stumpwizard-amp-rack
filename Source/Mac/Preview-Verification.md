# Mac guitar Amp Rack local preview verification

**Test system:** Apple silicon MacBook Pro; the Mac reported macOS 27.2.1 (26B131). Built with the system's macOS 27.2 SDK. The packaged app retains bundle ID `com.stumpwizardstudios.amprack.app`. Mach-O inspected as arm64 with minimum macOS 14.0.

- Built the current Mac Tuner sources with the standalone Patch Bay enabled. Native AppKit self-test and 24 pitch fixtures passed, including silence and noise rejection.
- Mach-O audit found system frameworks and system libraries only. No third-party runtime, embedded helper, or loader search path was required. The signed app passed code integrity verification. Gatekeeper assessment rejected this unnotarized preview, as expected; it is not an Apple-trusted distribution.
- Extracted the exact release ZIP into a folder with spaces. Verify-only did not install. Install and reinstall to a disposable test home succeeded; the previous bundle was backed up. Deliberately corrupting a copy of the payload caused the expected checksum rejection.
- The relocated app passed the AppKit self-test with network access denied for that process. The same relocated bundle launched through Launch Services from its exact path. The existing everyday Amp Rack copies were not replaced.
- Not tested: a clean macOS 14 machine, a newly downloaded/quarantined copy through the interactive approval flow, live guitar/interface input and output, or a Mac VST3 host. The installer does not add session recall and does not modify saved-data directories.

Archive SHA-256: `149e080a28498605a2dc36d8e57b26239b4867366bf483e312ab10725b47c198`.
