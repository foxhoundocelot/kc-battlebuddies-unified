"""The compiler. Uses an existing PlatformIO if there is one; otherwise installs a private copy
into Documents\\KC Buddy Builder\\toolchain (uv -> Python 3.11 -> platformio). PlatformIO then
downloads the ESP32 toolchain itself on the first build (~1 GB, once)."""
import os, re, sys, shutil, zipfile, tarfile, io, json, urllib.request, platform

from . import jobs, paths, firmware

WIN = os.name == "nt"
UV_URL = {
    ("Windows", "AMD64"): "https://github.com/astral-sh/uv/releases/download/0.5.11/uv-x86_64-pc-windows-msvc.zip",
    ("Windows", "ARM64"): "https://github.com/astral-sh/uv/releases/download/0.5.11/uv-aarch64-pc-windows-msvc.zip",
    ("Linux", "x86_64"): "https://github.com/astral-sh/uv/releases/download/0.5.11/uv-x86_64-unknown-linux-gnu.tar.gz",
    ("Darwin", "arm64"): "https://github.com/astral-sh/uv/releases/download/0.5.11/uv-aarch64-apple-darwin.tar.gz",
    ("Darwin", "x86_64"): "https://github.com/astral-sh/uv/releases/download/0.5.11/uv-x86_64-apple-darwin.tar.gz",
}
PIO_VERSION = "6.1.16"


def _bin(venv, name):
    return os.path.join(venv, "Scripts" if WIN else "bin", name + (".exe" if WIN else ""))


def find_pio():
    """Return (path, where) or (None, None)."""
    s = paths.settings().get("pio_path")
    if s and os.path.exists(s):
        return s, "settings"
    own = _bin(os.path.join(paths.TOOLCHAIN, "venv"), "pio")
    if os.path.exists(own):
        return own, "private"
    user = _bin(os.path.join(os.path.expanduser("~"), ".platformio", "penv"), "pio")
    if os.path.exists(user):
        return user, "platformio-ide"
    w = shutil.which("pio") or shutil.which("platformio")
    if w:
        return w, "path"
    return None, None


def status():
    p, where = find_pio()
    return {"installed": bool(p), "path": p, "where": where,
            "first_build_done": bool(paths.settings().get("first_build_done"))}


def _download(job, url, what):
    job.log(f"Downloading {what}...")
    req = urllib.request.Request(url, headers={"User-Agent": "KC-Buddy-Builder"})
    with urllib.request.urlopen(req, timeout=60) as r:
        total = int(r.headers.get("Content-Length") or 0); got = 0; chunks = []
        while True:
            c = r.read(1 << 16)
            if not c:
                break
            chunks.append(c); got += len(c)
            if total:
                job.progress = int(got * 100 / total)
        return b"".join(chunks)


def install(job):
    """uv -> python -> platformio, all inside the app's toolchain folder."""
    if find_pio()[0]:
        job.log(f"PlatformIO is already installed: {find_pio()[0]}"); return True
    os.makedirs(paths.TOOLCHAIN, exist_ok=True)
    key = (platform.system(), platform.machine())
    url = UV_URL.get(key)
    if not url:
        job.log(f"No installer for {key}. Install PlatformIO yourself (https://platformio.org) and restart."); return False
    uv = os.path.join(paths.TOOLCHAIN, "uv" + (".exe" if WIN else ""))
    if not os.path.exists(uv):
        data = _download(job, url, "the installer (uv, ~15 MB)")
        if url.endswith(".zip"):
            with zipfile.ZipFile(io.BytesIO(data)) as z:
                member = next(n for n in z.namelist() if n.endswith("uv.exe") or n.endswith("/uv") or n == "uv")
                open(uv, "wb").write(z.read(member))
        else:
            with tarfile.open(fileobj=io.BytesIO(data)) as t:
                member = next(m for m in t.getmembers() if m.name.endswith("/uv"))
                open(uv, "wb").write(t.extractfile(member).read())
        os.chmod(uv, 0o755)
    env = dict(os.environ, UV_PYTHON_INSTALL_DIR=os.path.join(paths.TOOLCHAIN, "python"),
               UV_CACHE_DIR=os.path.join(paths.TOOLCHAIN, "cache"))
    venv = os.path.join(paths.TOOLCHAIN, "venv")
    job.progress = None
    job.log("Installing Python 3.11 (private copy, ~30 MB)...")
    if jobs.run_process(job, [uv, "venv", "--python", "3.11", "--seed", venv], env=env) != 0:
        job.log("Couldn't set up Python. Check your internet connection and try again."); return False
    job.log(f"Installing PlatformIO {PIO_VERSION}...")
    if jobs.run_process(job, [uv, "pip", "install", "--python", _bin(venv, "python"), f"platformio=={PIO_VERSION}"], env=env) != 0:
        job.log("Couldn't install PlatformIO. Check your internet connection and try again."); return False
    ok = os.path.exists(_bin(venv, "pio"))
    job.log("Compiler ready. The first build also downloads the ESP32 tools (~1 GB, one time)." if ok else "Install failed.")
    return ok


# ---------------------------------------------------------------------------- build / flash
ERROR_HINTS = [
    (r"Stats are over the fair-play budget", "Stats are over budget (the firmware double-checks this)."),
    (r"PROFILE_NAME is too long", "Name is too long."),
    (r"Could not open (\S+), the port doesn't exist|could not open port", "The board isn't on that port any more - replug it and pick the port again."),
    (r"Failed to connect to ESP32|Wrong boot mode|No serial data received", "The board didn't enter download mode. Hold BOOT, tap RESET (or plug in while holding BOOT), then Flash again."),
    (r"Access is denied|PermissionError|port is busy", "Another program has the port open (Serial Monitor, Arduino IDE, Cura...). Close it and retry."),
    (r"HTTPClientError|Could not install|ConnectionError|getaddrinfo", "Downloading tools failed - check your internet connection."),
    (r"No space left on device|There is not enough space", "Your disk is full."),
    (r"error: '(\w+)' was not declared", r"Code error: '\1' isn't defined (did an edit in Advanced mode break something?)."),
]


def explain(lines):
    text = "\n".join(lines[-400:])
    hints = []
    for pat, msg in ERROR_HINTS:
        m = re.search(pat, text)
        if m:
            hints.append(m.expand(msg) if "\\" in msg else msg)
    errs = [ln for ln in lines if re.search(r"(error|Error):", ln) and "Error 1" not in ln][:6]
    return {"hints": hints, "errors": errs}


def run_pio(job, env, upload=False, port=None):
    pio, _ = find_pio()
    if not pio:
        job.log("The compiler isn't installed yet (Setup tab).")
        return False
    proj = firmware.project_dir()
    args = [pio, "run", "-d", proj, "-e", env]
    if upload:
        args += ["-t", "upload"]
        if port:
            args += ["--upload-port", port]
    pioenv = dict(os.environ, PLATFORMIO_DISABLE_PROGRESSBAR="false", PYTHONIOENCODING="utf-8")
    if not paths.settings().get("first_build_done"):
        job.log("First build: PlatformIO downloads the ESP32 tools now (~1 GB). Later builds take ~1 minute.")
    rc = jobs.run_process(job, args, cwd=proj, env=pioenv)
    if rc == 0:
        paths.save_settings(first_build_done=True)
        job.log("✔ Done." if upload else "✔ Build OK.")
        return True
    ex = explain(job.lines)
    for h in ex["hints"]:
        job.log("✖ " + h)
    job.result = ex
    return False


def envs():
    ini = os.path.join(firmware.project_dir(), "platformio.ini")
    if not os.path.exists(ini):
        return []
    return re.findall(r"^\[env:([\w-]+)\]", open(ini, encoding="utf-8").read(), re.M)
