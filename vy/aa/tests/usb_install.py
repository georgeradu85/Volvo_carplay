#!/usr/bin/env python3
"""Installs build/car/*.vbf from a make-believe USB stick with Homebrew's own service (its build for the PC), next to this project.
  python tests/usb_install.py [folder of SPAppstore]"""
import glob
import os
import shutil
import socket
import subprocess
import sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STORE = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(os.path.dirname(HERE), "SPAppstore")
if os.name != "nt" and os.path.exists("/proc/sys/fs/binfmt_misc/WSLInterop"):
    _py = next((p for p in glob.glob("/mnt/c/Users/*/AppData/Local/Python/bin/python.exe") if os.path.isfile(p)), None)
    if not _py:
        _w = shutil.which("python.exe")
        if _w and "WindowsApps" not in _w: _py = _w
    if _py:
        _win = lambda p: subprocess.check_output(["wslpath", "-w", p], text=True).strip()
        sys.exit(subprocess.call([_py, _win(os.path.abspath(__file__)), _win(STORE)], stdin=subprocess.DEVNULL))
if os.name == "nt" and not shutil.which("openssl"):
    for _d in (r"C:\Program Files\OpenSSL-Win64\bin", r"C:\Program Files (x86)\OpenSSL-Win32\bin"):
        if os.path.isfile(os.path.join(_d, "openssl.exe")):
            os.environ["PATH"] = _d + os.pathsep + os.environ["PATH"]
            break
sys.argv[1:] = ["usb"]
sys.path.insert(0, os.path.join(STORE, "tests"))
import harness as H  # noqa: E402
try:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as _s:
        _s.bind(("127.0.0.1", H.API_PORT))
except OSError:
    for _p in range(max(1024, H.API_PORT - 20000), 32768):
        try:
            with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as _s:
                _s.bind(("127.0.0.1", _p))
            H.API_PORT = _p
            break
        except OSError:
            pass
H.WORK = os.path.join(HERE, "build", "usb-install")
shutil.rmtree(H.WORK, ignore_errors=True); os.makedirs(H.WORK)
import part_usb as U  # noqa: E402
from part_arbiter import Arbiter  # noqa: E402

VERSION, = [int(x.split("=")[1].split(";")[0]) for x in open(os.path.join(HERE, "app.conf"), encoding="utf-8") if x.split("=")[0].strip() == "Version"]
mine, = glob.glob(os.path.join(HERE, "build", "car", "*.vbf"))
certs = os.path.join(H.WORK, "certs"); H.make_certs(certs)
for live in (False, True):
    tag = "while the unit runs: " if live else "at the next start: "
    root, _ = H.make_unit("unit-live" if live else "unit", certs)
    arb = Arbiter(root) if live else None
    svc = H.start_service(root)
    try:
        H.state()
        stick = os.path.join(root, "UH1"); os.makedirs(stick)
        shutil.copy(mine, stick); name = os.path.basename(mine)
        f = U.entry(U.look(), name)
        H.check(tag + "listed as Android Auto+, 0x000000DA, new", (f["name"], f["id"], f["state"], f["versionCode"]) == ("Android Auto+", "0x000000DA", "available", VERSION), f)
        s = U.install(name)
        app = os.path.join(root, "HDD3", "Qt", "0x000000DA", "app")
        H.check(tag + "installed without an error", s["job"]["error"] == "" and s["job"]["live"] == live, s["job"])
        H.check(tag + "every file as it was built", H.tree_hash(app) == H.tree_hash(os.path.join(HERE, "build", "pkg")))
        H.check(tag + "and listed among the installed apps", [i["name"] for i in s["installed"]] == ["Android Auto+"], s["installed"])
    finally:
        svc.terminate(); svc.wait()
sys.exit(0 if all(H.results) else "FAILED")
