#!/usr/bin/env python3
# =========================================================================================
#  KC BENCH — serial debug monitor + test bench for Khaos Battle Buddies
#
#  Watches every buddy on its COM port at once, logs everything with timestamps, and takes
#  commands from files so a remote helper (Claude) can test features without touching
#  your keyboard. You can also just type commands in this window.
#
#    bench/ports.json        which COM port each creature is on   {"gamma_game":"COM8",...}
#    bench/logs/<name>.log   everything the buddy prints (timestamped)
#    bench/logs/flash_<name>.log   build/upload output
#    bench/inbox/*.txt       command files: one command per line (see below)
#    bench/status.json       which ports are open, what's happening
#
#  Command lines (in inbox files, or typed here as "<name> <command>" / "all <command>"):
#    <name>: status               send a console command to one buddy  (e.g. lil_boom: attack 1)
#    all: status                  send to every buddy
#    !flash <name>                build + upload that buddy's env (port is released meanwhile)
#    !build <name>                build only
#    !reset <name>                hardware reset (EN via RTS)
#    !wait <seconds>              pause the script
#    !mark <text>                 write a marker line into every log
#    !ports                       list every COM port Windows sees
#    !rescan                      find buddies on new/changed COM ports (also runs automatically)
#    !qa [minutes | since MARK]   scan the logs for obvious problems -> bench/logs/qa_report.txt
#    !run tools/x.bat|.py|.exe [args]   run a tool from the project's tools folder -> bench/logs/run.log
#    !hold <name> / !resume <name>      let go of a buddy's port for another tool, then take it back
#    !restart                     restart the bench (picks up a new kc_bench.py)
#    !flashdir buddy | <project folder> | <env>   flash a different PlatformIO project to that buddy
#
#  Started by kc_bench.bat (uses PlatformIO's own Python, which already has pyserial).
# =========================================================================================
import os, re, sys, json, time, glob, threading, subprocess, datetime, shutil, queue, traceback

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    print("pyserial missing - run this with PlatformIO's python (kc_bench.bat does that).")
    sys.exit(1)

ROOT  = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # project folder
BENCH = os.path.join(ROOT, "bench")
LOGS  = os.path.join(BENCH, "logs")
INBOX = os.path.join(BENCH, "inbox")
DONE  = os.path.join(INBOX, "done")
for d in (BENCH, LOGS, INBOX, DONE):
    os.makedirs(d, exist_ok=True)

PORTS_FILE = os.path.join(BENCH, "ports.json")
DEFAULT_PORTS = {"gamma_game": "COM8", "lil_boom": "COM5", "handheld_waveshare": "COM10", "watch_amoled": "COM9", "ghost_walkman": "COM7"}
# Creature name as the firmware prints it  ->  PlatformIO env / bench name
KNOWN_NAMES = {"Gamma Game": "gamma_game", "Lil Boom": "lil_boom", "New Buddy": "my_buddy", "KC Handheld": "handheld_waveshare", "KC Watch": "watch_amoled", "KC Ghost": "ghost_walkman"}
if not os.path.exists(PORTS_FILE):
    with open(PORTS_FILE, "w") as f:
        json.dump(DEFAULT_PORTS, f, indent=2)

PIO = os.path.join(os.path.expanduser("~"), ".platformio", "penv", "Scripts", "platformio.exe")
if not os.path.exists(PIO):
    PIO = "platformio"

COLORS = {"gamma_game": "\033[96m", "lil_boom": "\033[95m", "handheld_waveshare": "\033[92m", "watch_amoled": "\033[93m", "ghost_walkman": "\033[97m"}
RESET = "\033[0m"
os.system("")   # enable ANSI colours in the Windows console


def disable_quickedit():
    """Clicking in a Windows console normally enters 'Select' mode, which FREEZES the
    program until a key is pressed. Turn that off so the bench never stalls."""
    if os.name != "nt":
        return
    try:
        import ctypes
        k32 = ctypes.windll.kernel32
        h = k32.GetStdHandle(-10)                       # STD_INPUT_HANDLE
        mode = ctypes.c_uint32()
        if k32.GetConsoleMode(h, ctypes.byref(mode)):
            ENABLE_QUICK_EDIT, ENABLE_EXTENDED_FLAGS = 0x0040, 0x0080
            k32.SetConsoleMode(h, (mode.value & ~ENABLE_QUICK_EDIT) | ENABLE_EXTENDED_FLAGS)
    except Exception:
        pass


disable_quickedit()
try:
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")   # emoji from the buddies can't crash printing
except Exception:
    pass

lock = threading.Lock()
devices = {}     # name -> {"port":..., "ser":..., "state":..., "last":...}
typed = queue.Queue()


def ts():
    return datetime.datetime.now().strftime("%H:%M:%S.%f")[:-3]


def log_line(name, text, echo=True):
    path = os.path.join(LOGS, f"{name}.log")
    try:
        if os.path.exists(path) and os.path.getsize(path) > 5_000_000:
            shutil.move(path, path + ".old")
        with open(path, "a", encoding="utf-8", errors="replace") as f:
            f.write(f"[{ts()}] {text}\n")
    except OSError:
        pass
    if echo:
        c = COLORS.get(name, "\033[93m")
        try:
            print(f"{c}{name:>10}{RESET} | {text}", flush=True)
        except Exception:
            pass


def log_error(where):
    tb = traceback.format_exc()
    try:
        with open(os.path.join(LOGS, "bench_errors.log"), "a", encoding="utf-8") as f:
            f.write(f"[{ts()}] {where}\n{tb}\n")
    except OSError:
        pass
    try:
        print(f"\033[91m[bench error in {where}] see bench/logs/bench_errors.log\033[0m\n{tb}", flush=True)
    except Exception:
        pass


def write_status():
    st = {n: {"port": d["port"], "state": d["state"], "last_line": d.get("last", "")} for n, d in devices.items()}
    st["_updated"] = ts()
    try:
        with open(os.path.join(BENCH, "status.json"), "w") as f:
            json.dump(st, f, indent=2)
    except OSError:
        pass


def open_port(name):
    with lock:
        d = devices[name]
        if d.get("ser") is not None:
            return
        try:
            s = serial.Serial()
            s.port = d["port"]; s.baudrate = 115200; s.timeout = 0.2
            s.write_timeout = 2.0               # a rebooting/crashing board must never freeze the bench
            s.dtr = False; s.rts = False        # don't reset the ESP32 when opening
            s.open()
            d["ser"] = s; d["state"] = "open"
            log_line(name, f"=== BENCH: opened {d['port']} ===")
        except Exception as e:
            was = d["state"]
            d["ser"] = None; d["state"] = f"busy/unavailable ({e.__class__.__name__})"
            if not was.startswith("busy"):
                log_line(name, f"=== BENCH: can't open {d['port']} (is a VS Code serial monitor using it?) {e} ===")
    write_status()


def close_port(name):
    d = devices[name]
    if d.get("ser"):
        try: d["ser"].close()
        except Exception: pass
    d["ser"] = None


def reader(name):
    while True:
        try:
            _reader(name)
        except Exception:
            log_error(f"reader {name}")
            time.sleep(2)


def release_port(name, timeout=5.0):
    """Ask the reader thread to close the port (closing it from another thread can crash
    pyserial on Windows) and wait until it has."""
    d = devices[name]
    if d.get("ser") is None:
        return
    d["release"] = True
    end = time.time() + timeout
    while d.get("ser") is not None and time.time() < end:
        time.sleep(0.05)


def _reader(name):
    buf = b""
    while True:
        d = devices[name]
        s = d.get("ser")
        if s is not None and d.get("release"):
            try: s.close()
            except Exception: pass
            d["ser"] = None; d["release"] = False
            continue
        if s is None:
            time.sleep(0.5)
            if d["state"].startswith("busy") or d["state"] == "closed":
                open_port(name)   # keep retrying the known port
                if devices[name].get("ser") is None: time.sleep(10)
            continue
        try:
            chunk = s.read(512)
        except Exception as e:
            log_line(name, f"=== BENCH: port error {e} ===")
            close_port(name); d["state"] = "closed"; continue
        if not chunk:
            continue
        buf += chunk
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            text = line.decode("utf-8", errors="replace").rstrip("\r")
            if text:
                d["last"] = text[:160]
                log_line(name, text)


def send(name, cmd):
    d = devices.get(name)
    if not d:
        print(f"unknown buddy '{name}'"); return
    if not d.get("ser"):
        log_line(name, f"=== BENCH: not connected, dropped '{cmd}' ==="); return
    log_line(name, f">>> {cmd}")
    try:
        d["ser"].write((cmd + "\n").encode())
    except Exception as e:
        log_line(name, f"=== BENCH: write failed {e} ===")


def pio(name, upload, proj=None, env=None):
    d = devices[name]
    args = [PIO, "run", "-d", proj or ROOT, "-e", env or name]
    if upload:
        if d.get("ser") is None:
            rescan(verbose=False)
        args += ["-t", "upload", "--upload-port", d["port"]]
        d["state"] = "flashing"; release_port(name); write_status(); time.sleep(0.5)
    else:
        d["state"] = d["state"] + " (building)"; write_status()
    flog = os.path.join(LOGS, f"flash_{name}.log")
    log_line(name, f"=== BENCH: {'build + upload' if upload else 'build'} started ===")
    with open(flog, "w", encoding="utf-8", errors="replace") as f:
        f.write(f"{ts()} {' '.join(args)}\n")
        f.flush()
        rc = subprocess.call(args, stdout=f, stderr=subprocess.STDOUT)
        f.write(f"\n{ts()} EXIT {rc}\n")
    log_line(name, f"=== BENCH: {'flash' if upload else 'build'} finished, exit {rc} (see flash_{name}.log) ===")
    if upload:
        time.sleep(1.0)
        open_port(name)
    else:
        d["state"] = "open" if d.get("ser") else "closed"
    write_status()


def hw_reset(name):
    s = devices[name].get("ser")
    if not s: return
    log_line(name, "=== BENCH: reset ===")
    s.dtr = False; s.rts = True; time.sleep(0.15); s.rts = False


def run_line(line):
    line = line.strip()
    if not line or line.startswith("#"):
        return
    if line.startswith("!"):
        parts = line[1:].split(None, 1)
        op = parts[0].lower(); arg = parts[1].strip() if len(parts) > 1 else ""
        targets = list(devices) if arg in ("", "all") else [arg]
        if op == "flashdir": targets = ["_"]
        if op == "wait":
            time.sleep(float(arg or 1)); return
        if op == "mark":
            for n in devices: log_line(n, f"########## {arg} ##########")
            return
        if op == "ports":
            for n in devices: log_line(n, "=== BENCH ports: " + " | ".join(f"{p} {d}" for p, d, h in list_ports()) + " ===", echo=(n == list(devices)[0]))
            return
        if op == "rescan":
            rescan(); return
        if op in ("hold", "resume"):
            # !hold lil_boom   let go of its port (another tool needs it) until !resume lil_boom
            for n in targets:
                if n not in devices: print(f"unknown buddy '{n}'"); continue
                if op == "hold":
                    devices[n]["state"] = "held"; release_port(n); log_line(n, "=== BENCH: port released (hold) ===")
                else:
                    devices[n]["state"] = "closed"; log_line(n, "=== BENCH: resuming ===")
            write_status(); return
        if op == "run":
            # !run tools/<script>.bat|.py|.exe [args]   (only inside the project's tools folder)
            # output -> bench/logs/run.log
            import shlex
            parts = shlex.split(arg.replace("\\", "/"))
            if not parts: print("usage: !run tools/script.bat [args]"); return
            root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
            full = os.path.realpath(os.path.join(root, parts[0]))
            tools = os.path.realpath(os.path.join(root, "tools")) + os.sep
            if not full.startswith(tools) or not full.lower().endswith((".bat", ".py", ".exe")) or not os.path.isfile(full):
                print(f"!run: only .bat/.py/.exe files inside tools/ ({parts[0]})"); return
            cmd = ([sys.executable, full] if full.endswith(".py") else ["cmd", "/c", full] if full.lower().endswith(".bat") else [full]) + parts[1:]
            out = os.path.join(BENCH, "logs", "run.log")
            with open(out, "a", encoding="utf-8") as lf:
                lf.write(f"\n===== {datetime.datetime.now():%H:%M:%S} RUN {' '.join(parts)} =====\n"); lf.flush()
                try:
                    r = subprocess.run(cmd, cwd=os.path.dirname(full), stdout=lf, stderr=subprocess.STDOUT, timeout=2400)
                    rc = r.returncode
                except subprocess.TimeoutExpired:
                    rc = "TIMEOUT"
                lf.write(f"===== EXIT {rc} =====\n")
            print(f"[run] {parts[0]} -> exit {rc} (bench/logs/run.log)")
            return
        if op == "qa":
            # !qa                 scan the last 15 min of every log
            # !qa 30              the last 30 min
            # !qa since MY MARK   from the last "!mark MY MARK" on
            # writes bench/logs/qa_report.txt (+ a copy per run in bench/logs/qa/)
            qa_args = ["--since", arg[6:].strip()] if arg.lower().startswith("since ") else (["--minutes", arg] if arg else [])
            out = os.path.join(BENCH, "logs", "qa_report.txt")
            r = subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "kc_qa.py"),
                                "--logs", os.path.join(BENCH, "logs"), "--out", out] + qa_args,
                               capture_output=True, text=True, encoding="utf-8", errors="replace")
            print(r.stdout)
            os.makedirs(os.path.join(BENCH, "logs", "qa"), exist_ok=True)
            try: shutil.copy(out, os.path.join(BENCH, "logs", "qa", datetime.datetime.now().strftime("qa_%m%d_%H%M%S.txt")))
            except OSError: pass
            verdict = (r.stdout.strip().splitlines() or ["?"])[-1]
            for n in devices: log_line(n, f"=== BENCH QA: {verdict} (bench/logs/qa_report.txt) ===", echo=False)
            return
        if op == "restart":
            for n in devices: log_line(n, "=== BENCH: restarting ==="); release_port(n, 2.0)
            write_status()
            os._exit(3)
        for n in targets:
            if n not in devices and op != "flashdir": print(f"unknown buddy '{n}'"); continue
            if op == "flash": pio(n, True)
            elif op == "flashdir":
                # !flashdir <buddy> | <project folder> | <env>   (flash some OTHER PlatformIO project to that buddy's port)
                bits = [b.strip() for b in arg.split("|")]
                if len(bits) == 3 and bits[0] in devices: pio(bits[0], True, proj=bits[1], env=bits[2])
                else: print("usage: !flashdir buddy | C:\\path\\to\\project | env")
                break
            elif op == "build": pio(n, False)
            elif op == "reset": hw_reset(n)
            else: print(f"unknown bench op '{op}'")
        return
    if ":" in line.split(" ")[0]:
        who, cmd = line.split(":", 1)
    else:
        who, _, cmd = line.partition(" ")
    who = who.strip(); cmd = cmd.strip()
    if who == "all":
        for n in devices: send(n, cmd)
    else:
        send(who, cmd)


def inbox_loop():
    while True:
        for path in sorted(glob.glob(os.path.join(INBOX, "*.txt")) + glob.glob(os.path.join(INBOX, "*.job"))):
            try:
                with open(path, encoding="utf-8") as f:
                    lines = f.read().splitlines()
                shutil.move(path, os.path.join(DONE, datetime.datetime.now().strftime("%H%M%S_") + os.path.basename(path)))
            except OSError:
                continue
            print(f"\033[93m[inbox]\033[0m {os.path.basename(path)} ({len(lines)} lines)")
            for ln in lines:
                try:
                    run_line(ln)
                except Exception:
                    log_error(f"inbox line '{ln}'")
        while not typed.empty():
            ln = typed.get()
            try:
                run_line(ln)
            except Exception:
                log_error(f"typed line '{ln}'")
        write_status()
        time.sleep(0.3)


def keyboard_loop():
    while True:
        try:
            typed.put(input())
        except EOFError:
            return


def save_ports():
    try:
        with open(PORTS_FILE, "w") as f:
            json.dump({n: d["port"] for n, d in devices.items()}, f, indent=2)
    except OSError:
        pass


def list_ports():
    out = []
    for p in serial.tools.list_ports.comports():
        out.append((p.device, p.description or "", p.hwid or ""))
    return out


def identify(port):
    """Open a port without resetting the board, ask 'status', return the bench name or None."""
    try:
        s = serial.Serial()
        s.port = port; s.baudrate = 115200; s.timeout = 0.2; s.dtr = False; s.rts = False
        s.open()
    except Exception:
        return None
    found = None
    try:
        s.reset_input_buffer()
        s.write(b"\nstatus\n")
        end = time.time() + 3.0; buf = b""
        while time.time() < end and found is None:
            buf += s.read(512)
            text = buf.decode("utf-8", errors="replace")
            # Only trust the buddy's OWN identity line from 'status':
            #   " Lil Boom (MACHINE) | Owner CHARON | ID #2FFC | Lvl 5"
            # (other lines mention rivals, e.g. "Target found: 'Gamma Game'")
            for m in re.finditer(r"^\s*(.+?) \([A-Z/]+\) \| Owner ", text, re.M):
                key = KNOWN_NAMES.get(m.group(1).strip())
                if key:
                    found = key; break
    finally:
        try: s.close()
        except Exception: pass
    return found


def rescan(verbose=True):
    """Find buddies whose port is missing/busy on any other free USB serial port."""
    # a HELD device is on loan to another program (!hold): never take its port back here
    missing = [n for n, d in devices.items() if d.get("ser") is None and d["state"] not in ("flashing", "held")]
    if not missing:
        return
    # ports in use, including one being flashed right now (its serial is closed, not free) or held
    taken = {d["port"] for d in devices.values() if d.get("ser") is not None or d["state"] in ("flashing", "held")}
    for port, desc, hwid in list_ports():
        if port in taken or "USB" not in (desc + hwid).upper():
            continue
        who = identify(port)
        if who and who in devices and devices[who].get("ser") is None and devices[who]["state"] != "held":
            old = devices[who]["port"]
            devices[who]["port"] = port
            log_line(who, f"=== BENCH: found {who} on {port} (was {old}) ===")
            save_ports()
            open_port(who)
        elif verbose and who is None:
            print(f"[rescan] {port} ({desc}) - no buddy answered")


def rescan_loop():
    while True:
        time.sleep(15)
        try:
            rescan(verbose=False)
        except Exception as e:
            print(f"[rescan] error {e}")


def main():
    with open(PORTS_FILE) as f:
        ports = json.load(f)
    print("=" * 70)
    print(" KC BENCH - Khaos Battle Buddies serial monitor / test bench")
    print(" Type:  lil_boom status   |   all help   |   !flash gamma_game")
    print("=" * 70)
    for name, port in ports.items():
        devices[name] = {"port": port, "ser": None, "state": "closed"}
        open_port(name)
        threading.Thread(target=reader, args=(name,), daemon=True).start()
    threading.Thread(target=keyboard_loop, daemon=True).start()
    print("Ports: " + " | ".join(f"{p} {d}" for p, d, h in list_ports()))
    rescan()
    threading.Thread(target=rescan_loop, daemon=True).start()
    inbox_loop()


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        raise
    except Exception:
        log_error("main")
        sys.exit(1)
