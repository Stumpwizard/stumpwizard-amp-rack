#!/bin/bash
set -euo pipefail
PATH=/usr/bin:/bin:/usr/sbin:/sbin
die(){ printf 'Guitar Toy Box build: %s\n' "$*" >&2; exit 1; }
[[ "$(/usr/bin/uname -s)" == Darwin ]] || die 'Run with Xcode Command Line Tools on a Mac.'
here="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
source_root="$(cd -- "${1:-$here/..}" && pwd -P)"
name='Stumpwizards Guitar Toy Box'
app="$name.app"
bundleID='com.stumpwizardstudios.amprack.app'
[[ -f "$source_root/Mac/Tuner.h" && -f "$source_root/TestTuner.cpp" ]] ||
  die 'Use the latest Mac Tuner checkout. Refusing to package the older 1.4 checkout.'
plist="$source_root/Mac/app.plist"
[[ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$plist")" == "$bundleID" ]] ||
  die 'Unexpected Mac bundle identifier.'
work="$(/usr/bin/mktemp -d "${TMPDIR:-/tmp}/amp-rack-package.XXXXXXXX")"
trap '/bin/rm -rf -- "$work"' EXIT
bundle="$work/$app"
release="$work/release"
/bin/mkdir -p "$bundle/Contents/MacOS" "$bundle/Contents/Resources" "$release"
/bin/cp "$plist" "$bundle/Contents/Info.plist"
/usr/libexec/PlistBuddy -c 'Set :LSMinimumSystemVersion 14.0' "$bundle/Contents/Info.plist"
/bin/cp "$source_root/Mac/Stumpwizard.icns" "$bundle/Contents/Resources/"
/bin/cp "$source_root/third_party/pluginterfaces/LICENSE.txt" "$bundle/Contents/Resources/Steinberg-VST3-License.txt"
cd "$source_root"
{
  /usr/bin/xcrun clang++ --version
  /usr/bin/xcrun --sdk macosx --show-sdk-version
  /usr/bin/find . -maxdepth 1 -type f -print | LC_ALL=C /usr/bin/sort | while IFS= read -r f; do /usr/bin/shasum -a 256 "$f"; done
  /usr/bin/find Mac third_party -type f -print | LC_ALL=C /usr/bin/sort | while IFS= read -r f; do /usr/bin/shasum -a 256 "$f"; done
} > "$bundle/Contents/Resources/BuildInputs.txt"
binary="$bundle/Contents/MacOS/$name"
/usr/bin/xcrun clang++ -std=c++17 -O2 -fvisibility=hidden -fno-objc-arc -fblocks \
  -arch arm64 -mmacosx-version-min=14.0 -I. -Ithird_party \
  -DSTUMPWIZARD_STANDALONE -DSTUMPWIZARD_MAC_PATCH_BAY \
  -framework AVFoundation -framework AudioToolbox -framework Cocoa \
  Plugin.cpp Mac/RackMac.mm -o "$binary"
[[ "$(/usr/bin/xcrun lipo -archs "$binary")" == arm64 ]] || die 'Wrong binary architecture.'
/usr/bin/xcrun vtool -show-build "$binary" | /usr/bin/awk '
  $1=="platform" && ($2=="MACOS" || $2=="1"){platform=1}
  $1=="minos" && ($2=="14.0" || $2=="14.0.0"){minos=1}
  END {exit !(platform&&minos)}
' || die 'Wrong Mach-O platform or deployment target.'
/usr/bin/xcrun otool -l "$binary" | /usr/bin/awk '$2=="LC_RPATH" {bad=1} END{exit bad}' ||
  die 'Unexpected runtime search path in the standalone.'
/usr/bin/xcrun otool -L "$binary" | /usr/bin/awk '
  NR==1 {next}
  /^[[:space:]]*$/ {next}
  $1 !~ /^\/System\/Library\/Frameworks\// && $1 !~ /^\/usr\/lib\// {bad=1}
  {print $1}
  END {exit bad || NR<2}
' > "$work/dependencies" || die 'Non-system runtime dependency; audit and explicitly bundle before release.'
printf '%s\n' architecture=arm64 minimum_macos=14.0 non_system_dependencies=none > "$bundle/Contents/Resources/RuntimeDependencies.txt"
/bin/cat "$work/dependencies" >> "$bundle/Contents/Resources/RuntimeDependencies.txt"
# No nested binaries in the current standalone. If any are added, audit and
# sign them explicitly before signing the app. Do not use --deep to sign.
/usr/bin/codesign --force --sign - --timestamp=none "$bundle"
/usr/bin/codesign --verify --strict --deep --all-architectures "$bundle"
/usr/bin/xcrun clang++ -std=c++17 -O2 TestTuner.cpp -o "$work/TestTuner"
"$work/TestTuner"
"$binary" --test-view-switch
/usr/bin/ditto -c -k --keepParent "$bundle" "$release/Payload.zip"
/bin/cp "$here/Install-Preview.command" "$release/"
/bin/cp "$here/README-Local-Preview.md" "$release/README.md"
/bin/chmod 755 "$release/Install-Preview.command"
(cd "$release" && /usr/bin/shasum -a 256 Payload.zip > Payload.sha256 && /bin/bash ./Install-Preview.command --verify-only)
output_dir="$(/usr/bin/mktemp -d "$PWD/amp-rack-preview-output.XXXXXXXX")"
output="$output_dir/Stumpwizards_Guitar_Toy_Box_macOS_arm64_Local_Preview.zip"
/usr/bin/ditto -c -k "$release" "$output"
/usr/bin/unzip -tq "$output"
printf 'Preview archive: %s\n' "$output"
/usr/bin/shasum -a 256 "$output"
