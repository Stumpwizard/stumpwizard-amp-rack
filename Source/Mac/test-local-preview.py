#!/usr/bin/env python3
"""Portable installer logic test. Replaces Darwin-only commands; not a Mac test."""
import hashlib
import os
from pathlib import Path
import re
import subprocess
import tempfile
import zipfile

APP = "Stumpwizards Guitar Toy Box.app"
BINARY = "Stumpwizards Guitar Toy Box"
BUNDLE = "com.stumpwizardstudios.amprack.app"

def main():
    with tempfile.TemporaryDirectory(prefix="Guitar Toy Box installer test ") as d:
        root=Path(d)
        mocks=root/"stubs"
        mocks.mkdir()
        mapping={
            "/usr/bin/uname":"echo Darwin",
            "/usr/sbin/sysctl":"echo 1",
            "/usr/bin/sw_vers":"echo 14.0",
            "/usr/libexec/PlistBuddy":'''case "$2" in
                *CFBundleIdentifier) printf '%s\\n' "com.stumpwizardstudios.amprack.app";;
                *LSMinimumSystemVersion) echo 14.0;;
                *CFBundleExecutable) echo 'Stumpwizards Guitar Toy Box';;
            esac''',
            "/usr/bin/file":"echo 'Mach-O 64-bit executable arm64'",
            "/usr/bin/codesign":'test -f "${!#}/Contents/Resources/mock-seal"',
            "/usr/bin/xattr":"exit 1",
            "/usr/bin/ditto":'''if [[ "$1" == -x ]]; then
                /usr/bin/unzip -q "$3" -d "$4" || exit $?
                /bin/chmod +x "$4/Stumpwizards Guitar Toy Box.app/Contents/MacOS/Stumpwizards Guitar Toy Box"
            else
                /bin/cp -a "$1" "$2"
            fi''',
        }
        script=Path(__file__).with_name("Install-Preview.command").read_text()
        for i,(path,body) in enumerate(mapping.items()):
            mock=mocks/str(i)
            mock.write_text("#!/bin/bash\n"+body+"\n")
            mock.chmod(0o755)
            script=script.replace(path,subprocess.list2cmdline([str(mock)]))
        preview=root/"Preview path"
        home=root/"Fake Home"
        temp=root/"Temporary Files"
        for p in (preview,home,temp):
            p.mkdir()
        installer=preview/"Install-Preview.command"
        installer.write_text(script)
        zip_path=preview/"Payload.zip"
        digest=preview/"Payload.sha256"
        def pack(seal=True):
            with zipfile.ZipFile(zip_path,"w") as z:
                z.writestr(f"{APP}/Contents/Info.plist","mock plist")
                z.writestr(f"{APP}/Contents/MacOS/{BINARY}","not executable; this fixture never launches")
                z.writestr(f"{APP}/Contents/Resources/RuntimeDependencies.txt",
                           "architecture=arm64\nminimum_macos=14.0\nnon_system_dependencies=none\n")
                if seal:
                    z.writestr(f"{APP}/Contents/Resources/mock-seal","mock")
            digest.write_text(hashlib.sha256(zip_path.read_bytes()).hexdigest()+"  Payload.zip\n")
        def run(*args,answer=""):
            return subprocess.run(["/bin/bash",str(installer),*args],
                env={**os.environ,"HOME":str(home),"TMPDIR":str(temp)},input=answer,text=True,capture_output=True)
        pack()
        r=run("--verify-only")
        assert r.returncode==0,(r.stdout,r.stderr)
        assert not (home/"Applications").exists()
        assert not list(temp.iterdir())
        r=run(answer="NO\n")
        assert r.returncode!=0 and not (home/"Applications").exists()
        prefs=home/"settings"
        prefs.write_text("preserve")
        dest=home/"Applications"/APP
        r=run(answer="INSTALL\n")
        assert r.returncode==0 and dest.is_dir(),(r.stdout,r.stderr)
        (dest/"previous").write_text("old")
        r=run(answer="INSTALL\n")
        assert r.returncode==0 and not (dest/"previous").exists(),(r.stdout,r.stderr)
        assert list((home/"Applications").glob("Guitar Toy Box Backup.*/"+APP+"/previous"))
        assert prefs.read_text()=="preserve"
        digest.write_text("0"*64+"  Payload.zip\n")
        r=run("--verify-only")
        assert r.returncode!=0 and "checksum mismatch" in r.stderr
        pack(seal=False)
        r=run("--verify-only")
        assert r.returncode!=0 and "damaged" in r.stderr
        assert not list(temp.iterdir())
    print("Dry test passed: paths with spaces, verify-only, consent, install, backup, corrupt hash and damaged signed-bundle fixture.")
if __name__=="__main__":
    main()
