"""Deploy runtime DLLs from a vcpkg x64-windows tree into an Ardour install.

CI variant of the local deploy_dlls.py: uses dumpbin (available after
msvc-dev-cmd) instead of llvm-objdump, and copies missing DLLs into both
<install>/bin and <install>/lib/ardour9 (the main exe lives there).

Usage:
    python deploy_dlls.py --install-dir <dir> --vcpkg-bin <dir>
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

SYSTEM_DLLS = set(d.lower() for d in [
    "kernel32.dll", "user32.dll", "gdi32.dll", "shell32.dll", "advapi32.dll",
    "ole32.dll", "oleaut32.dll", "ws2_32.dll", "ws2help.dll", "comdlg32.dll",
    "winspool.drv", "imm32.dll", "msimg32.dll", "ntdll.dll", "shlwapi.dll",
    "version.dll", "winmm.dll", "userenv.dll", "uxtheme.dll", "dwmapi.dll",
    "comctl32.dll", "gdiplus.dll", "msvcrt.dll", "rpcrt4.dll", "secur32.dll",
    "crypt32.dll", "iphlpapi.dll", "psapi.dll", "setupapi.dll", "cfgmgr32.dll",
    "powrprof.dll", "opengl32.dll", "glu32.dll", "ddraw.dll", "dsound.dll",
    "dinput8.dll", "xinput9_1_0.dll", "avrt.dll", "wintrust.dll", "mscoree.dll",
    "oleacc.dll", "netapi32.dll", "dbghelp.dll", "bcrypt.dll",
    "vcruntime140.dll", "vcruntime140_1.dll", "msvcp140.dll",
    "concrt140.dll",
])


def imports(path):
    try:
        out = subprocess.run(["dumpbin", "/DEPENDENTS", path],
                             capture_output=True, timeout=120)
        text = out.stdout.decode("utf-8", errors="replace") + \
            out.stderr.decode("utf-8", errors="replace")
    except Exception as e:
        print("SKIP %s: %s" % (path, e), file=sys.stderr)
        return []
    if out.returncode != 0:
        print("dumpbin failed for %s" % path, file=sys.stderr)
        return []
    return re.findall(r"^\s+([A-Za-z0-9_.\-]+\.dll)\s*$", text, re.M)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--install-dir", required=True)
    ap.add_argument("--vcpkg-bin", required=True)
    args = ap.parse_args()

    install = os.path.abspath(args.install_dir)
    vcpkg = os.path.abspath(args.vcpkg_bin)
    dests = [os.path.join(install, "bin"),
             os.path.join(install, "lib", "ardour9")]

    visited = set()
    missing = []
    copied = set()
    queue = []
    for root, dirs, files in os.walk(install):
        for f in files:
            if f.lower().endswith((".exe", ".dll")):
                queue.append(os.path.join(root, f))

    while queue:
        path = queue.pop(0)
        if path in visited or not os.path.exists(path):
            continue
        visited.add(path)
        for name in imports(path):
            low = name.lower()
            if low in SYSTEM_DLLS or low.startswith(("api-ms-", "ext-ms-")):
                continue
            src = os.path.join(vcpkg, name)
            if not os.path.exists(src):
                missing.append("%s <- %s" % (os.path.basename(path), name))
                continue
            for dest_dir in dests:
                dest = os.path.join(dest_dir, name)
                if not os.path.exists(dest):
                    os.makedirs(dest_dir, exist_ok=True)
                    shutil.copy2(src, dest)
                    copied.add(name)
                    queue.append(dest)

    print("Copied %d unique DLLs into %d destinations" % (len(copied), len(dests)))
    if missing:
        print("Unresolved imports (%d):" % len(missing))
        for m in sorted(set(missing)):
            print("  " + m)


if __name__ == "__main__":
    main()
