"""Test scripts: run a list of bench steps unattended (log boards, flash, send commands, wait,
mark, scan for bugs). Type one in the BENCH tab, or drop a .txt file in
<home>/bench/inbox/ - the app runs it and moves it to inbox/done/. Results:
<home>/bench/logs/bench_script.log (plus the usual board logs and qa_report.txt).

    # comment
    !log all                    start logging every board (or: !log COM6 / !log lil_boom)
    !unlog all                  stop logging (or one board)
    !mark WILD TEST             mark every log
    !wait 300                   wait (seconds)
    !flash lil_boom lil_boom    flash firmware env <env> onto a board (label or COMx); add "backup"
    !flashbuddy COM6 Stapler    build + flash one of your buddies onto a board
    !build watch_amoled         build only
    !qa since WILD TEST         scan the logs for bugs (or: !qa 30 = last 30 min)
    !project C:\\path\\to\\repo   build from this firmware folder (!project bundled = the app's copy)
    !say hello                  a note in bench_script.log
    lil_boom: status            a console command to one board (all: status = every board)
"""
import os, re, time, glob, shutil, threading, datetime, collections

from . import paths, bench, jobs, devices, firmware, buddies

INBOX = os.path.join(paths.HOME, "bench", "inbox")
_q = collections.deque()
_lock = threading.Lock()
_state = {"running": None, "line": 0, "total": 0, "stop": False, "count": 0}
_out = collections.deque(maxlen=800)          # [n, text]
_started = False


def _ts():
    return datetime.datetime.now().strftime("%H:%M:%S")


def say(text):
    line = f"[{_ts()}] {text}"
    _state["count"] += 1
    _out.append([_state["count"], line])
    try:
        os.makedirs(bench.LOG_DIR, exist_ok=True)
        with open(os.path.join(bench.LOG_DIR, "bench_script.log"), "a", encoding="utf-8", errors="replace") as f:
            f.write(line + "\n")
    except OSError:
        pass


def _board(name):
    """A board by its bench label, port or label prefix -> port (or None)."""
    n = name.strip().lower()
    boards = bench.status()["boards"]
    for b in boards:
        if b["label"].lower() == n or b["port"].lower() == n:
            return b["port"]
    for b in boards:
        if b["label"].lower().startswith(n):
            return b["port"]
    if re.match(r"^(com\d+|/dev/\S+)$", n):
        return name.strip().upper() if n.startswith("com") else name.strip()
    return None


def _wait_job(view, what):
    job = jobs.get(view["id"])
    while job.state == "running":
        if _state["stop"]:
            job.cancel(); say(f"   {what}: stopped"); return False
        time.sleep(0.5)
    ok = job.state == "done"
    hints = (job.result or {}).get("hints", []) if isinstance(job.result, dict) else []
    say(f"   {what}: {'OK' if ok else 'FAILED'} in {round(job.ended - job.started)}s" + (f" - {hints[0]}" if hints and not ok else ""))
    if not ok:
        for ln in job.lines[-8:]:
            say("   | " + ln)
    return ok


def run_line(ln):
    from .server import API                       # late: server imports us
    ln = ln.strip()
    if not ln or ln.startswith("#"):
        return True
    say("> " + ln)
    if ln.startswith("!"):
        op, _, arg = ln[1:].partition(" "); op = op.lower(); arg = arg.strip()
        if op == "wait":
            end = time.time() + float(arg or 1)
            while time.time() < end and not _state["stop"]:
                time.sleep(0.25)
            return True
        if op == "mark":
            r = bench.mark(arg); say(f"   marked {r['boards']} board(s)"); return True
        if op == "say":
            return True
        if op == "log":
            if arg in ("", "all"):
                r = API.bench_start_all({}); say("   logging: " + (", ".join(r["started"]) or "(already)"))
            else:
                v = API.bench_start({"port": _board(arg) or arg}); say(f"   logging {v['label']} on {v['port']}")
            return True
        if op == "unlog":
            if arg in ("", "all"): API.bench_stop({})
            else: bench.stop(_board(arg) or arg)
            return True
        if op == "project":
            if arg.lower() in ("bundled", "default", ""):
                paths.save_settings(project_dir=""); say("   building from the app's own firmware copy")
            else:
                if not os.path.exists(os.path.join(arg, "platformio.ini")):
                    say(f"   no platformio.ini in {arg}"); return False
                paths.save_settings(project_dir=arg); say(f"   building from {arg}")
            return True
        if op in ("flash", "build"):
            bits = arg.split()
            if op == "build":
                return _wait_job(API.advanced_build({"env": bits[0]}), "build " + bits[0])
            if len(bits) < 2:
                say("   usage: !flash <board> <env> [backup]"); return False
            port = _board(bits[0])
            if not port:
                say(f"   no board '{bits[0]}' (use its bench name or COM port)"); return False
            return _wait_job(API.flash_official({"env": bits[1], "port": port, "backup": "backup" in bits[2:]}),
                             f"flash {bits[1]} -> {bits[0]} ({port})")
        if op == "flashbuddy":
            board, _, who = arg.partition(" ")
            port = _board(board)
            match = [b for b in buddies.list_all() if b["id"] == who.strip() or b["name"].lower() == who.strip().lower()]
            if not port or not match:
                say("   usage: !flashbuddy <board> <buddy name>"); return False
            return _wait_job(API.build({"id": match[0]["id"], "port": port, "upload": True}), f"flash buddy {match[0]['name']} -> {port}")
        if op == "qa":
            r = bench.run_qa(since=arg[6:].strip()) if arg.lower().startswith("since ") else bench.run_qa(float(arg or 15))
            for t in r["text"].splitlines():
                say("   " + t)
            return True
        say(f"   unknown step '!{op}'"); return False
    # "<board>: command" / "all: command"
    if ":" in ln.split(" ")[0]:
        who, _, cmd = ln.partition(":")
    else:
        who, _, cmd = ln.partition(" ")
    who, cmd = who.strip(), cmd.strip()
    if who.lower() == "all":
        n = API.bench_send({"port": "*", "text": cmd})["sent"]; say(f"   sent to {n} board(s)"); return True
    port = _board(who)
    if not port:
        say(f"   no board '{who}'"); return False
    bench.send(port, cmd)
    return True


def _worker():
    while True:
        with _lock:
            item = _q.popleft() if _q else None
        if not item:
            time.sleep(0.5); continue
        name, lines = item
        _state.update(running=name, line=0, total=len(lines), stop=False)
        say(f"===== SCRIPT {name} ({len(lines)} lines) =====")
        fails = 0
        for i, ln in enumerate(lines):
            if _state["stop"]:
                say("===== stopped ====="); break
            _state["line"] = i + 1
            try:
                if not run_line(ln):
                    fails += 1
            except Exception as e:                  # one bad step never kills the runner
                fails += 1; say(f"   ERROR: {e}")
        say(f"===== SCRIPT {name} finished - {fails} step(s) failed =====")
        _state.update(running=None, line=0, total=0)


def _inbox_watch():
    os.makedirs(os.path.join(INBOX, "done"), exist_ok=True)
    while True:
        for path in sorted(glob.glob(os.path.join(INBOX, "*.txt"))):
            try:
                with open(path, encoding="utf-8-sig") as f:
                    lines = f.read().splitlines()
                shutil.move(path, os.path.join(INBOX, "done", time.strftime("%H%M%S_") + os.path.basename(path)))
            except OSError:
                continue
            submit(os.path.basename(path), lines)
        time.sleep(2)


def start():
    global _started
    if _started:
        return
    _started = True
    threading.Thread(target=_worker, daemon=True).start()
    threading.Thread(target=_inbox_watch, daemon=True).start()


def submit(name, lines):
    with _lock:
        _q.append((name, list(lines)))
    return status()


def stop():
    _state["stop"] = True
    with _lock:
        _q.clear()
    return status()


def status(since=0):
    return {"running": _state["running"], "line": _state["line"], "total": _state["total"],
            "queued": [n for n, _ in list(_q)], "inbox": INBOX,
            "out": [o for o in list(_out) if o[0] > since]}
