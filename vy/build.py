#!/usr/bin/env python3
"""VY: VY-CarPlay and VY-AA in one VBF for a USB stick. Nothing of Homebrew is needed, on the car or here.

  python build.py <XX>        builds both programs, then build/VY_v<version>.vbf
  python build.py <XX> pack   only packs what cp/build/pkg and aa/build/pkg hold already

XX: two capital letters, higher than those of any VBF that was installed on part 31667039 before (DG and DH are taken here).
Needs Python 3.9 or later and `pip install ziglang==0.17.1 pillow`."""
import hashlib
import importlib.util
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
VERSION, PART = "0.2.0", "31667039"
PACKAGES = [os.path.join(HERE, d, "build", "pkg") for d in ("cp", "aa")]


def tool(name, *path):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, *path))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def programs():
    """side by side: they share nothing but shared/handover.h"""
    jobs = [subprocess.Popen([sys.executable, "build.py", *more], cwd=os.path.join(HERE, d), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            for d, more in (("cp", []), ("aa", ["package"]))]
    for said, job in [(j.communicate()[0], j) for j in jobs]:
        print("\n".join(line for line in said.splitlines() if "nostdinc++" not in line))
        if job.returncode: sys.exit("FAILED")


def pack(letters):
    vbf, toolchain = tool("deploy_vbf", "aa", "tools", "deploy-vbf.py"), tool("toolchain", "aa", "ihu", "toolchain.py")
    out = os.path.join(HERE, "build")
    os.makedirs(out, exist_ok=True)
    lzss = os.path.join(out, "lzss.exe" if os.name == "nt" else "lzss")
    subprocess.check_call(toolchain.zig("cc") + ["-O2", "-w", "-o", lzss, os.path.join(HERE, "aa", "tools", "lzss.c")])
    apps, icons, ids = [], [], set()
    for pkg in PACKAGES:
        icons_of = os.path.join(HERE, "icons", os.path.relpath(pkg, HERE).split(os.sep)[0])      # VY's own, as in 0.1.0
        for f in sorted(os.listdir(icons_of)): shutil.copy(os.path.join(icons_of, f), pkg)
        pid, name, icon, icon_ota = vbf.read_manifest(pkg)
        if pid in ids: sys.exit("two apps have the package ID 0x%08X" % pid)
        ids.add(pid)
        files = sorted(os.path.relpath(os.path.join(root, f), pkg) for root, _, fs in os.walk(pkg) for f in fs if f != ".DS_Store")
        apps += [("..\\Qt\\0x%08X\\app\\%s" % (pid, f.replace(os.sep, "\\")), open(os.path.join(pkg, f), "rb").read()) for f in files]
        apps.append(("..\\Qt\\0x%08X\\data\\placeholder.txt" % pid, ("Keeps \\HDD3\\Qt\\0x%08X\\data in place." % pid).encode()))
        icons += [("..\\Qt\\%s\\0x%08X001.png" % (kind, pid), open(os.path.join(pkg, f), "rb").read()) for kind, f in (("APPICON", icon), ("OTAICON", icon_ota))]
        print("%s: 0x%08X, %d files" % (name, pid, len(files)))
    modules = [("HDD3\\deploytemp\\", apps), ("SD\\deploytemp\\", icons)]
    data = vbf.build(modules, PART, letters, compress=vbf.native(lzss))
    _, _, got, payload = vbf.check(data)                   # read back as the unit would have to, before it is written
    if [(m["P"], [f[0] for f in m["files"]]) for m in got] != [(base, [f[0] for f in fs]) for base, fs in modules] or payload != [d for _, fs in modules for _, d in fs]:
        sys.exit("FAILED: the VBF does not hold what was put in")
    path = os.path.join(out, "VY_v%s.vbf" % VERSION)
    open(path, "wb").write(data)
    print("%s: part %s%s, %d files, %d bytes\nSHA-256 %s" % (path, PART, letters, len(payload), len(data), hashlib.sha256(data).hexdigest()))


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3) or not re.fullmatch("[A-Z]{2}", sys.argv[1]) or sys.argv[2:] not in ([], ["pack"]): sys.exit(__doc__)
    if not sys.argv[2:]: programs()
    pack(sys.argv[1])
