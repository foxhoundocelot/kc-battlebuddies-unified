"""BENCH: keep every plugged-in board's console logged to a file while you test, mark moments,
send console commands, and scan the logs for the bugs a player would notice (bb/qa.py).

Logs: <home>/bench/logs/<board>.log, one line per console line: "[HH:MM:SS.mmm] text".
The same format as the project's tools/kc_bench.py, so tools/kc_qa.py reads either.

Flashing / backing up a board that is being logged just works: jobs.start() pauses its logger,
notes the flash in the log (the QA scan then knows a reboot was expected, or that the flash
FAILED and the board still runs the old firmware), saves the output as flash_<board>.log and
resumes logging afterwards."""
import os, re, time, threading, datetime, collections

import serial

from . import paths, qa

LOG_DIR = os.path.join(paths.HOME, "bench", "logs")
MAX_LOG = 5_000_000
_lock = threading.Lock()
_loggers = {}          # port -> Logger


def _ts():
    n = datetime.datetime.now()
    return n.strftime("%H:%M:%S.") + f"{n.microsecond // 1000:03d}"


def _slug(text):
    s = re.sub(r"[^a-z0-9]+", "_", (text or "").lower()).strip("_")
    return s[:32] or "board"


class Logger:
    def __init__(self, port, label):
        self.port, self.label = port, label
        self.path = os.path.join(LOG_DIR, f"{label}.log")
        self.state = "starting"             # open | paused | waiting (port gone) | stopped
        self.tail = collections.deque(maxlen=600)
        self.count = 0; self.recent = collections.deque()   # times of recent lines (lines/min)
        self.ser = None; self.stop = False; self.pause_req = False; self.paused_by = ""
        self.thread = threading.Thread(target=self._run, daemon=True)

    # ---- file
    def note(self, text):
        line = f"[{_ts()}] {text}"
        try:
            if os.path.exists(self.path) and os.path.getsize(self.path) > MAX_LOG:
                os.replace(self.path, self.path + ".old")
            with open(self.path, "a", encoding="utf-8", errors="replace") as f:
                f.write(line + "\n")
        except OSError:
            pass
        self.count += 1
        self.tail.append([self.count, line])
        now = time.time(); self.recent.append(now)
        while self.recent and now - self.recent[0] > 60:
            self.recent.popleft()

    # ---- serial (only this thread touches the port: closing it from another thread can
    #      crash pyserial on Windows)
    def _open(self):
        s = serial.Serial()
        s.port = self.port; s.baudrate = 115200; s.timeout = 0.2; s.write_timeout = 2.0
        s.dtr = False; s.rts = False                                   # don't reset the board
        s.open()
        self.ser = s

    def _close(self):
        if self.ser is not None:
            try: self.ser.close()
            except Exception: pass
        self.ser = None

    def _run(self):
        buf = b""; announced = False
        while not self.stop:
            if self.pause_req:
                if self.ser is not None:
                    self._close(); self.state = "paused"
                time.sleep(0.1); continue
            if self.ser is None:
                try:
                    self._open(); self.state = "open"; announced = False
                    self.note(f"=== BENCH: opened {self.port} ===")
                except Exception as e:
                    if not announced:
                        self.note(f"=== BENCH: can't open {self.port} ({e.__class__.__name__}) - retrying ===")
                        announced = True
                    self.state = "waiting"; time.sleep(2); continue
            try:
                chunk = self.ser.read(512)
            except Exception as e:
                self.note(f"=== BENCH: port error {e} ===")
                self._close(); self.state = "waiting"; time.sleep(1); continue
            if not chunk:
                continue
            buf += chunk
            while b"\n" in buf:
                ln, buf = buf.split(b"\n", 1)
                self.note(ln.decode("utf-8", "replace").rstrip("\r"))
            if len(buf) > 4096:
                self.note(buf.decode("utf-8", "replace")); buf = b""
        self._close(); self.state = "stopped"

    def send(self, text):
        if self.ser is None:
            raise RuntimeError(f"{self.port} isn't open right now ({self.state}).")
        self.note(f">>> {text}")
        self.ser.write((text.strip() + "\n").encode("utf-8"))

    def pause(self, why, timeout=5.0):
        self.paused_by = why; self.pause_req = True
        end = time.time() + timeout
        while self.ser is not None and time.time() < end:
            time.sleep(0.05)

    def resume(self):
        self.pause_req = False; self.paused_by = ""

    def view(self, since=0):
        return {"port": self.port, "label": self.label, "state": self.state, "paused_by": self.paused_by,
                "lines": self.count, "per_min": len(self.recent),
                "last": self.tail[-1][1] if self.tail else "",
                "tail": [t for t in self.tail if t[0] > since]}


# ---------------------------------------------------------------------------- public
def get(port):
    return _loggers.get(port)


def is_logging(port):
    lg = _loggers.get(port)
    return lg is not None and lg.state != "stopped"


def start(port, label=""):
    """Start logging a port. The label (log file name) comes from the board's name if known."""
    os.makedirs(LOG_DIR, exist_ok=True)
    with _lock:
        lg = _loggers.get(port)
        if lg and lg.state != "stopped":
            return lg.view(lg.count)
        label = _slug(label or port)
        used = {l.label for p, l in _loggers.items() if p != port and l.state != "stopped"}
        base, n = label, 2
        while label in used:
            label = f"{base}_{n}"; n += 1
        lg = Logger(port, label)
        _loggers[port] = lg
    lg.thread.start()
    return lg.view(lg.count)


def stop(port):
    lg = _loggers.get(port)
    if lg:
        lg.stop = True
        lg.note("=== BENCH: logging stopped ===")
    return {"ok": True}


def status(since=None):
    since = since or {}
    return {"dir": LOG_DIR,
            "boards": [lg.view(int(since.get(p, 1e12))) for p, lg in sorted(_loggers.items()) if lg.state != "stopped"]}


def send(port, text):
    lg = _loggers.get(port)
    if not lg:
        raise ValueError(f"{port} isn't being logged.")
    lg.send(text)
    return {"ok": True}


def mark(name):
    name = (name or "").strip() or datetime.datetime.now().strftime("MARK %H:%M:%S")
    n = 0
    for lg in list(_loggers.values()):
        if lg.state != "stopped":
            lg.note(f"########## {name} ##########"); n += 1
    if not n:
        raise ValueError("Start logging at least one board first.")
    return {"mark": name, "boards": n}


def run_qa(minutes=15, since=""):
    if not os.path.isdir(LOG_DIR):
        raise ValueError("Nothing logged yet - start logging your boards first.")
    r = qa.report(LOG_DIR, float(minutes or 15), since or "")
    try:
        with open(os.path.join(LOG_DIR, "qa_report.txt"), "w", encoding="utf-8") as f:
            f.write(r["text"] + "\n")
    except OSError:
        pass
    return r


# ---- used by jobs.start(): a flash / backup / monitor on a port we're logging
def around_job(job, fn):
    """Wrap a job's work: pause the logger on its port, note what happens, resume after."""
    lg = _loggers.get(job.port) if job.port else None
    if not lg or lg.state == "stopped":
        return fn
    flashing = job.kind in ("build", "restore")

    def wrapped(j):
        lg.pause(j.title)
        lg.note(f"=== BENCH: {'build + upload' if flashing else j.kind} started ({j.title}) ===")
        ok = False
        try:
            r = fn(j)
            ok = r is not False and not j.cancelled
            return r
        finally:
            if flashing:
                lg.note(f"=== BENCH: flash finished, exit {0 if ok else 1} (see flash_{lg.label}.log) ===")
                try:
                    with open(os.path.join(LOG_DIR, f"flash_{lg.label}.log"), "w", encoding="utf-8") as f:
                        f.write("\n".join(j.lines) + "\n")
                except OSError:
                    pass
            else:
                lg.note(f"=== BENCH: {j.kind} finished ===")
            lg.resume()
    return wrapped
