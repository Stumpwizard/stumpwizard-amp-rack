#!/bin/bash
set -euo pipefail
PATH=/usr/bin:/bin:/usr/sbin:/sbin
umask 077
die(){ printf 'Guitar Toy Box installer: %s\n' "$*" >&2; exit 1; }
app='Stumpwizards Guitar Toy Box.app'
exe='Stumpwizards Guitar Toy Box'
id='com.stumpwizardstudios.amprack.app'
base="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
[[ $# -le 1 ]] || die 'Use --verify-only, or no arguments to install.'
verify=0
case "${1:-}" in '' ) ;; --verify-only) verify=1 ;; *) die 'Unknown argument.' ;; esac
[[ "$(/usr/bin/uname -s)" == Darwin ]] || die 'This installer is for macOS.'
[[ "$(/usr/sbin/sysctl -n hw.optional.arm64 2>/dev/null || true)" == 1 ]] || die 'Apple silicon is required.'
version="$(/usr/bin/sw_vers -productVersion)"
major="${version%%.*}"
[[ "$major" =~ ^[0-9]+$ ]] && ((major>=14)) || die 'macOS 14.0 or later is required.'
cd "$base"
[[ -f Payload.zip && ! -L Payload.zip && -f Payload.sha256 && ! -L Payload.sha256 ]] ||
    die 'The preview package is incomplete. Re-extract the original download.'
expected="$(/usr/bin/awk 'NR==1 && NF==2 && $2=="Payload.zip" && length($1)==64 && $1 ~ /^[0-9a-f]+$/ {print $1} END{if(NR!=1)exit 1}' Payload.sha256)" ||
    die 'Invalid payload checksum file.'
[[ -n "$expected" ]] || die 'Invalid payload checksum file.'
actual="$(/usr/bin/shasum -a 256 Payload.zip)"
[[ "${actual%% *}" == "$expected" ]] || die 'Payload checksum mismatch. Obtain a fresh copy.'
if ((!verify)); then
    printf '%s\n' 'Local preview: ad-hoc signed, not notarized by Apple.' \
      'An integrity check does not identify the publisher or make Gatekeeper trust this app.' \
      'Install only if you trust the source. Quit any running copy of Guitar Toy Box first.'
    printf 'Install in ~/Applications? Type INSTALL to continue: '
    read -r choice || die 'No confirmation received.'
    [[ "$choice" == INSTALL ]] || die 'Cancelled; no changes made.'
fi
# Package contains no links, embedded executable helpers, or frameworks.
/usr/bin/zipinfo -1 Payload.zip | /usr/bin/awk -v app="$app" '
  index($0,app "/")!=1 || $0~/(^|\/)\.\.(\/|$)/ || $0~/[[:cntrl:]]/ {bad=1}
  END {exit bad || !NR}
' || die 'Unexpected payload paths.'
/usr/bin/zipinfo -l Payload.zip | /usr/bin/awk '/^l/ {bad=1} END{exit bad}' ||
  die 'Unexpected symbolic link in payload.' 
tmp="$(/usr/bin/mktemp -d "${TMPDIR:-/tmp}/amp-rack-preview.XXXXXXXX")"
stage=''; backup=''; dest=''; switched=0
cleanup() {
  rc=$?
  trap - EXIT
  if ((rc!=0 && switched==0)) && [[ -n "$backup" && -d "$backup/$app" && ! -e "$dest" && ! -L "$dest" ]]; then
    /bin/mv "$backup/$app" "$dest" || printf 'Restore the backup from %s\n' "$backup" >&2
  fi
  [[ -z "$stage" ]] || /bin/rm -rf -- "$stage"
  /bin/rm -rf -- "$tmp"
  exit "$rc"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
/usr/bin/ditto -x -k Payload.zip "$tmp" || die 'Unable to extract the payload.'
check_bundle() {
  local bundle="$1" plist="$1/Contents/Info.plist" binary="$1/Contents/MacOS/$exe" audit="$1/Contents/Resources/RuntimeDependencies.txt"
  [[ -x "$binary" && -f "$audit" && ! -L "$binary" ]] || die 'The bundled guitar app or dependency inventory is missing.'
  [[ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$plist")" == "$id" ]] || die 'Unexpected bundle identifier.'
  [[ "$(/usr/libexec/PlistBuddy -c 'Print :LSMinimumSystemVersion' "$plist")" == 14.0 ]] || die 'Unexpected deployment version.'
  [[ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$plist")" == "$exe" ]] || die 'Unexpected executable name.'
  /usr/bin/file -b "$binary" | /usr/bin/grep -q 'arm64' || die 'The app is not an Apple silicon binary.'
  /usr/bin/codesign --verify --strict --deep --all-architectures "$bundle" || die 'The app signature or sealed files are damaged.'
  /usr/bin/grep -qx 'architecture=arm64' "$audit" &&
    /usr/bin/grep -qx 'minimum_macos=14.0' "$audit" &&
    /usr/bin/grep -qx 'non_system_dependencies=none' "$audit" ||
    die 'The build did not pass the bundled dependency audit.'
}
check_bundle "$tmp/$app"
if ((verify)); then
  printf '%s\n' 'Verified payload checksum, arm64, macOS 14 manifest, and code signature.' \
    'No install or launch performed. This is not Gatekeeper approval.'
  exit 0
fi
apps="$HOME/Applications"
[[ ! -L "$apps" ]] || die '~/Applications is a symbolic link; install manually.'
/bin/mkdir -p "$apps"
dest="$apps/$app"
[[ ! -L "$dest" ]] || die 'Existing app is a symbolic link; no changes made.'
if [[ -e "$dest" ]]; then
  [[ -d "$dest" && "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$dest/Contents/Info.plist" 2>/dev/null || true)" == "$id" ]] ||
     die 'An unrelated item occupies the destination.'
fi
stage="$(/usr/bin/mktemp -d "$apps/.amp-rack-stage.XXXXXXXX")"
/usr/bin/ditto "$tmp/$app" "$stage/$app"
check_bundle "$stage/$app"
# Preserve provenance; never remove quarantine. If quarantined, use Apple's per-app flow.
for source in "$base/Install-Preview.command" "$base/Payload.zip"; do
  if q="$(/usr/bin/xattr -p com.apple.quarantine "$source" 2>/dev/null)" && [[ -n "$q" ]]; then
    /usr/bin/xattr -w com.apple.quarantine "$q" "$stage/$app"
    break
  fi
done
if [[ -e "$dest" ]]; then
  backup="$(/usr/bin/mktemp -d "$apps/Guitar Toy Box Backup.XXXXXXXX")"
  /bin/mv "$dest" "$backup/$app"
fi
[[ ! -e "$dest" && ! -L "$dest" ]] || die 'The destination changed during installation.'
/bin/mv -n "$stage/$app" "$dest"
[[ ! -e "$stage/$app" ]] || die 'The destination changed during installation.'
switched=1
printf 'Installed: %s\n' "$dest"
[[ -z "$backup" ]] || printf 'Previous app saved at: %s\n' "$backup/$app"
printf '%s\n' 'Open from Finder. For trust prompts, see the README; installer did not launch the app.'
