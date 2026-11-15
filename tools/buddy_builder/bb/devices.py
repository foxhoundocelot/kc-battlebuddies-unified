"""Boards on USB: list ports, ask a running buddy who it is, back up / restore the whole flash
(esptool), and a serial monitor."""
import os, re, sys, time, threading
import serial, serial.tools.list_ports

from . import jobs, paths

ESPRESSIF_VID = 0x303A
BRIDGES = {(0x1A86, 0x7523): "CH340", (0x1A86, 0x55D3): "CH343", (0x1A86, 0x55D4): "CH9102",
           (0x10C4, 0xEA60): "CP210x", (0x0403, 0x6001): "FTDI"}


def list_ports():
    out = []
    for p in serial.tools.list_ports.comports():
        kind = "other"; chip = ""
        if p.vid == ESPRESSIF_VID:
            kind, chip = "native", "ESP32-S3 USB"
        elif (p.vid, p.pid) in BRIDGES:
            kind, chip = "uart", BRIDGES[(p.vid, p.pid)]
        if kind == "other" and not re.search(r"usb|serial|uart", (p.description or "") + (p.hwid or ""), re.I):
            continue                                          # skip Bluetooth / modem ports
        owner = jobs.port_owner(p.device)
        from . import bench
        lg = bench.get(p.device)
        out.append({"port": p.device, "desc": p.description or "", "kind": kind, "chip": chip,
                    "busy": owner.title if owner and owner.state == "running" else None,
                    "bench": lg.label if lg and lg.state != "stopped" else None,
                    "serial": p.serial_number or ""})
    out.sort(key=lambda d: (d["kind"] == "other", int(re.sub(r"\D", "", d["port"]) or 0)))
    return out


BUDDY_RE = re.compile(r"^\s*(?P<name>.+?) \((?P<element>[A-Z_]+)\) \| Owner (?P<owner>\S+) \| ID #(?P<id>\w+) \| Lvl (?P<level>\d+)")
HH_RE = re.compile(r"^\s*(?P<name>KC [A-Za-z ]+?) \((?:HANDHELD|WATCH|[A-Z]+)\) \| Owner (?P<owner>\S+)")
HP_RE = re.compile(r"HP (\d+)/(\d+)")
PROFILE_RE = re.compile(r"Profile: (.+?) on (.+?)(?: \||$)")


def _parse_identity(port, lines):
    info = {"port": port, "found": False}
    for ln in lines:
        m = BUDDY_RE.match(ln)
        if m and not info.get("name"):
            info.update(found=True, type="buddy", **{k: m.group(k) for k in ("name", "element", "owner", "id")},
                        level=int(m.group("level")))
        m = HH_RE.match(ln)
        if m and not info.get("name"):
            info.update(found=True, type="handheld", name=m.group("name"), owner=m.group("owner"))
        m = PROFILE_RE.search(ln)
        if m:
            info["board"] = m.group(2)
        if info.get("type") == "buddy" and "hp" not in info:
            m = HP_RE.search(ln)
            if m: info["hp"], info["max_hp"] = int(m.group(1)), int(m.group(2))
    return info


def identify(port, timeout=3.0):
    """Ask whatever is running on the port for 'status' WITHOUT resetting it."""
    from . import bench
    lg = bench.get(port)
    if lg and lg.state == "open":                       # the bench has the port: ask through it
        first = lg.count
        lg.send("status")
        end = time.time() + timeout; info = {"port": port, "found": False}
        while time.time() < end:
            time.sleep(0.25)
            info = _parse_identity(port, [re.sub(r"^\[[\d:.]+\] ", "", t[1]) for t in list(lg.tail) if t[0] > first])
            if info.get("found") and ("hp" in info or info["type"] == "handheld"):
                break
        return info
    s = serial.Serial()
    s.port = port; s.baudrate = 115200; s.timeout = 0.2; s.dtr = False; s.rts = False
    try:
        s.open()
    except Exception as e:
        return {"port": port, "found": False, "error": f"Can't open {port}: {e}"}
    try:
        s.reset_input_buffer()
        s.write(b"\nstatus\n")
        end = time.time() + timeout; buf = b""
        info = {"port": port, "found": False}
        while time.time() < end:
            buf += s.read(1024)
            info = _parse_identity(port, buf.decode("utf-8", "replace").splitlines())
            if info.get("found") and ("hp" in info or info["type"] == "handheld"):
                break
        if not info["found"]:
            info["hint"] = ("No answer. It may be a blank board, a board whose console is on its other USB-C port, "
                            "or another program has it open.")
        return info
    finally:
        s.close()


# ---------------------------------------------------------------------------- esptool
def esptool_cmd():
    if paths.FROZEN:
        return [sys.executable, "--esptool"]                   # buddy_builder.py dispatches to esptool
    return [sys.executable, "-m", "esptool"]


def chip_info(job, port):
    rc = jobs.run_process(job, esptool_cmd() + ["--port", port, "--before", "default_reset", "--after", "hard_reset", "flash_id"])
    text = "\n".join(job.lines)
    mac = re.search(r"MAC: ([0-9a-f:]{17})", text)
    size = re.search(r"Detected flash size: (\w+)", text)
    chip = re.search(r"Chip is ([^\n]+)", text) or re.search(r"Chip type:\s+([^\n]+)", text)
    return {"ok": rc == 0, "mac": mac.group(1) if mac else None, "flash": size.group(1) if size else None,
            "chip": chip.group(1).strip() if chip else None}


def backup(job, port, label=""):
    info = chip_info(job, port)
    if not info["ok"] or not info["mac"]:
        job.log("Couldn't talk to the chip. Hold BOOT, tap RESET (or plug in while holding BOOT), then try again.")
        return False
    name = f"{info['mac'].replace(':', '')}_{time.strftime('%Y%m%d_%H%M%S')}"
    if label:
        name += "_" + re.sub(r"[^A-Za-z0-9_-]+", "-", label)[:24]
    dst = os.path.join(paths.BACKUPS, name + ".bin")
    job.log(f"Backing up the whole flash ({info['flash'] or '?'}) to {dst}")
    job.log("This takes 2-4 minutes for 16MB. Don't unplug the board.")
    size = _flash_bytes(info["flash"])
    rc = jobs.run_process(job, esptool_cmd() + ["--port", port, "--baud", "921600", "read_flash", "0", hex(size), dst])
    if rc != 0 or not os.path.exists(dst) or os.path.getsize(dst) != size:
        job.log("Backup failed - nothing was changed on the board.")
        try: os.remove(dst)
        except OSError: pass
        return False
    meta = dst[:-4] + ".json"
    with open(meta, "w") as f:
        import json; json.dump({"mac": info["mac"], "chip": info["chip"], "flash": info["flash"], "label": label,
                                "when": time.strftime("%Y-%m-%d %H:%M"), "bytes": os.path.getsize(dst)}, f, indent=2)
    paths.save_settings(**{f"backup_{info['mac']}": dst})
    job.log(f"Backup saved ({os.path.getsize(dst) // 1024} KB).")
    return {"file": dst, "mac": info["mac"]}


def _flash_bytes(text):
    """'16MB' -> bytes. Unknown -> 4MB (every ESP32 has at least that)."""
    m = re.match(r"(\d+)\s*([KM])B", text or "")
    if not m:
        return 4 * 1024 * 1024
    return int(m.group(1)) * (1024 * 1024 if m.group(2) == "M" else 1024)


def list_backups():
    import json
    out = []
    for f in sorted(os.listdir(paths.BACKUPS), reverse=True):
        if f.endswith(".bin"):
            p = os.path.join(paths.BACKUPS, f); meta = {}
            try: meta = json.load(open(p[:-4] + ".json"))
            except Exception: pass
            out.append({"file": f, "bytes": os.path.getsize(p), **meta})
    return out


def restore(job, port, file):
    p = paths.inside(paths.BACKUPS, file)
    if not p or not os.path.exists(p):
        job.log("That backup file doesn't exist."); return False
    info = chip_info(job, port)
    import json
    try:
        meta = json.load(open(p[:-4] + ".json"))
    except Exception:
        meta = {}
    if meta.get("mac") and info.get("mac") and meta["mac"] != info["mac"]:
        job.log(f"Note: this backup came from board {meta['mac']}, you're restoring it onto {info['mac']}.")
    rc = jobs.run_process(job, esptool_cmd() + ["--port", port, "--baud", "921600", "write_flash", "0", p])
    job.log("Restored - the board is back to how it was." if rc == 0 else "Restore failed.")
    return rc == 0


# ---------------------------------------------------------------------------- serial monitor
_monitors = {}


def monitor(job, port):
    s = serial.Serial()
    s.port = port; s.baudrate = 115200; s.timeout = 0.2; s.dtr = False; s.rts = False
    s.open()
    _monitors[job.id] = s
    job.on_cancel = lambda: setattr(job, "cancelled", True)
    buf = b""
    try:
        while not job.cancelled:
            try:
                d = s.read(1024)
            except Exception as e:
                job.log(f"[monitor] port lost: {e}"); break
            if d:
                buf += d
                while b"\n" in buf:
                    ln, buf = buf.split(b"\n", 1)
                    job.log(ln.decode("utf-8", "replace").rstrip("\r"))
    finally:
        _monitors.pop(job.id, None)
        s.close()
    return True


def monitor_send(jid, text):
    s = _monitors.get(jid)
    if not s:
        return False
    s.write((text.strip() + "\n").encode("utf-8"))
    return True
