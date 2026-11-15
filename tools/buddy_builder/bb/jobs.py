"""Background jobs (install, build, flash, backup, serial monitor). The UI polls their output.
Only one job may use a given COM port at a time."""
import threading, time, uuid, subprocess, os, re, sys

_jobs = {}
_ports_busy = {}
_lock = threading.Lock()


class Job:
    def __init__(self, kind, title, port=None):
        self.id = uuid.uuid4().hex[:10]
        self.kind, self.title, self.port = kind, title, port
        self.lines = []; self.state = "running"; self.progress = None; self.result = None
        self.started = time.time(); self.ended = None; self.cancelled = False
        self.proc = None; self.on_cancel = None

    def log(self, text):
        for ln in str(text).replace("\r\n", "\n").split("\n"):
            # esptool/pio progress: "(42 %)" or "Writing at ... (42 %)"
            hits = re.findall(r"\((\d{1,3}) ?%\)", ln)
            if hits:
                self.progress = int(hits[-1])                  # the LAST one on the line is the newest
                if len(hits) > 3:                              # esptool's run-on progress line: keep it short
                    ln = "… " + ln[-120:]
            if ln.strip():
                self.lines.append(ln.rstrip())
        if len(self.lines) > 20000:
            del self.lines[:5000]

    def finish(self, ok, result=None):
        self.state = "done" if ok else ("cancelled" if self.cancelled else "failed")
        if result is not None:
            self.result = result
        self.ended = time.time()
        with _lock:
            if self.port and _ports_busy.get(self.port) == self.id:
                del _ports_busy[self.port]

    def cancel(self):
        self.cancelled = True
        if self.on_cancel:
            try: self.on_cancel()
            except Exception: pass
        if self.proc and self.proc.poll() is None:
            try:
                if os.name == "nt":
                    subprocess.run(["taskkill", "/F", "/T", "/PID", str(self.proc.pid)], capture_output=True)
                else:
                    self.proc.kill()
            except Exception:
                pass

    def view(self, since=0):
        return {"id": self.id, "kind": self.kind, "title": self.title, "state": self.state, "port": self.port,
                "progress": self.progress, "result": self.result, "lines": self.lines[since:], "next": len(self.lines),
                "elapsed": round((self.ended or time.time()) - self.started, 1)}


def port_owner(port):
    with _lock:
        jid = _ports_busy.get(port)
        return _jobs.get(jid) if jid else None


def start(kind, title, fn, port=None):
    """Run fn(job) in a thread. Refuses if the port is already in use by another job."""
    with _lock:
        if port and port in _ports_busy:
            other = _jobs.get(_ports_busy[port])
            if other and other.state == "running":
                raise RuntimeError(f"{port} is busy ({other.title}). Stop that first.")
        job = Job(kind, title, port)
        _jobs[job.id] = job
        if port:
            _ports_busy[port] = job.id

    if port:                                              # a board the BENCH is logging: pause it around this job
        from . import bench
        fn = bench.around_job(job, fn)

    def run():
        try:
            r = fn(job)
            if job.state == "running":
                job.finish(r is not False and not job.cancelled, r if r not in (True, False) else None)
        except Exception as e:  # report, never crash the app
            job.log(f"ERROR: {e}")
            job.finish(False)
    threading.Thread(target=run, daemon=True).start()
    return job


def get(jid):
    return _jobs.get(jid)


def active():
    return [j.view(len(j.lines)) for j in _jobs.values() if j.state == "running"]


def run_process(job, args, cwd=None, env=None):
    """Stream a subprocess into the job. Returns the exit code."""
    flags = 0x08000000 if os.name == "nt" else 0          # CREATE_NO_WINDOW
    job.log("> " + " ".join(f'"{a}"' if " " in a else a for a in args))
    p = subprocess.Popen(args, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         stdin=subprocess.DEVNULL, creationflags=flags, bufsize=0)
    job.proc = p
    buf = b""
    while True:
        chunk = p.stdout.read(512)
        if not chunk:
            break
        buf += chunk
        while b"\n" in buf or b"\r" in buf:
            i = min(x for x in (buf.find(b"\n"), buf.find(b"\r")) if x >= 0)
            job.log(buf[:i].decode("utf-8", "replace")); buf = buf[i + 1:]
        # progress that arrives without line breaks (esptool when piped): update the bar live,
        # and don't let the buffer grow forever
        tail = buf[-64:].decode("utf-8", "replace")
        hits = re.findall(r"\((\d{1,3}) ?%\)", tail)
        if hits:
            job.progress = int(hits[-1])
        if len(buf) > 8192:
            job.log(buf.decode("utf-8", "replace")); buf = b""
    if buf:
        job.log(buf.decode("utf-8", "replace"))
    return p.wait()
