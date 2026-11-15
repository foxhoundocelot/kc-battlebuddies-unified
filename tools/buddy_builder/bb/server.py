"""Local web server for the UI (127.0.0.1 only, per-launch token on every API call)."""
import os, json, secrets, mimetypes, threading, re, time, traceback
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs

from . import paths, firmware, buddies, sprites, devices, toolchain, jobs, bench, script

TOKEN = secrets.token_hex(16)
UI = paths.resource("ui")
VERSION = "0.9.1-beta"
EDITABLE = (".h", ".hpp", ".c", ".cpp", ".ini", ".txt", ".md", ".py", ".csv", ".json")


class Api:
    """Every method: (args dict) -> JSON-able. Raise ValueError for a friendly error."""

    def state(self, a):
        ws = firmware.ensure_workspace()
        return {"version": VERSION, "home": paths.HOME, "workspace": ws, "toolchain": toolchain.status(),
                "settings": {k: v for k, v in paths.settings().items() if not k.startswith("backup_")},
                "jobs": jobs.active()}

    def catalog(self, a):
        return firmware.catalog()

    # ---- buddies
    def buddies(self, a):
        return buddies.list_all()

    def buddy_new(self, a):
        return {"id": buddies.create(a.get("name") or "New Buddy", a.get("copy_from"))}

    def buddy_get(self, a):
        b = buddies.load(a["id"])
        return {"buddy": b, "check": firmware.validate(b)}

    def buddy_save(self, a):
        old = buddies.load(a["id"])
        b = a["buddy"]
        buddies.save(a["id"], b)
        if old.get("facing") != b.get("facing") or old.get("accent") != b.get("accent"):
            buddies.reanimate(a["id"])
        return {"check": firmware.validate(b)}

    def buddy_delete(self, a):
        return {"moved_to": buddies.delete(a["id"])}

    def sprite_upload(self, a):
        return buddies.upload(a["data"])

    def sprite_preview(self, a):
        return {"png": buddies.preview_base(a["key"], a.get("crop"), a.get("bg", "auto"))}

    def sprite_import(self, a):
        return buddies.import_sprite(a["id"], a["key"], a.get("mode", "single"), a.get("crop"), a.get("bg", "auto"))

    def profile_preview(self, a):
        """The C header the app will write (shown in Advanced, read-only)."""
        b = buddies.load(a["id"])
        return {"text": firmware.render(b), "check": firmware.validate(b)}

    # ---- devices
    def ports(self, a):
        return devices.list_ports()

    def identify(self, a):
        port = a["port"]
        owner = jobs.port_owner(port)
        if owner and owner.state == "running":
            raise ValueError(f"{port} is busy: {owner.title}")
        return devices.identify(port)

    def backups(self, a):
        return devices.list_backups()

    # ---- jobs
    def job(self, a):
        j = jobs.get(a["id"])
        if not j:
            raise ValueError("No such job.")
        return j.view(int(a.get("since", 0)))

    def job_cancel(self, a):
        j = jobs.get(a["id"])
        if j: j.cancel()
        return {"ok": True}

    def install_toolchain(self, a):
        return jobs.start("install", "Installing the compiler", toolchain.install).view()

    def build(self, a):
        """Build (and optionally flash) one of YOUR buddies."""
        bid = a["id"]; port = a.get("port"); upload = bool(a.get("upload")); do_backup = bool(a.get("backup"))
        b = buddies.load(bid)
        v = firmware.validate(b)
        if not v["ok"]:
            raise ValueError("Fix these first: " + "; ".join(e["msg"] for e in v["errors"]))
        if upload and not port:
            raise ValueError("Pick the board's port first.")
        env = firmware.ENVS.get(b.get("usb", "ttl"), "my_buddy")

        def work(job):
            if upload and do_backup:
                job.log("── Step 1: back up the board (so it can always be put back) ──")
                if not devices.backup(job, port, label="before " + b["name"]):
                    job.log("Stopped: no backup, so nothing was flashed. Untick 'Back up first' to skip it.")
                    return False
                job.progress = None
            job.log("── Writing your buddy into the firmware ──")
            r = buddies.write_firmware_files(bid)
            if not r.get("ok"):
                job.log("Can't build: " + "; ".join(e["msg"] for e in r["errors"])); return False
            job.log(f"profiles/my_buddy.h written, sprite pack {r['pack_bytes']} bytes")
            job.log("── " + ("Building + flashing" if upload else "Building") + f" (env {env}) ──")
            return toolchain.run_pio(job, env, upload, port)
        title = f"{'Flashing' if upload else 'Building'} {b['name']}" + (f" to {port}" if upload else "")
        return jobs.start("build", title, work, port if upload else None).view()

    def flash_official(self, a):
        env = a["env"]; port = a["port"]
        if env not in toolchain.envs():
            raise ValueError("Unknown firmware.")
        def work(job):
            if a.get("backup"):
                if not devices.backup(job, port, label="before " + env): return False
            return toolchain.run_pio(job, env, True, port)
        return jobs.start("build", f"Flashing {env} to {port}", work, port).view()

    def envs(self, a):
        return toolchain.envs()

    def backup(self, a):
        return jobs.start("backup", f"Backing up {a['port']}", lambda j: devices.backup(j, a["port"], a.get("label", "")), a["port"]).view()

    def restore(self, a):
        return jobs.start("restore", f"Restoring {a['port']}", lambda j: devices.restore(j, a["port"], a["file"]), a["port"]).view()

    def monitor_start(self, a):
        return jobs.start("monitor", f"Serial monitor {a['port']}", lambda j: devices.monitor(j, a["port"]), a["port"]).view()

    def monitor_send(self, a):
        return {"ok": devices.monitor_send(a["id"], a["text"])}

    # ---- advanced: files in the firmware workspace
    def files(self, a):
        root = firmware.project_dir(); out = []
        for base in ("platformio.ini", "src"):
            p = os.path.join(root, base)
            if os.path.isfile(p):
                out.append(base)
            for dp, dn, fn in os.walk(p):
                dn[:] = sorted(d for d in dn if not d.startswith("."))
                for f in sorted(fn):
                    if f.endswith(EDITABLE):
                        out.append(os.path.relpath(os.path.join(dp, f), root).replace("\\", "/"))
        return out

    def file_get(self, a):
        p = paths.inside(firmware.project_dir(), a["path"])
        if not p or not os.path.isfile(p):
            raise ValueError("Not found.")
        if os.path.getsize(p) > 2_000_000:
            raise ValueError("Too big to edit here.")
        return {"path": a["path"], "text": open(p, encoding="utf-8", errors="replace").read(),
                "has_original": os.path.exists(p + ".kcbb-orig"), "generated": a["path"].endswith(("my_buddy.h", "my_buddy_pack.h"))}

    def file_put(self, a):
        p = paths.inside(firmware.project_dir(), a["path"])
        if not p or not p.endswith(EDITABLE):
            raise ValueError("Can't write there.")
        if os.path.exists(p) and not os.path.exists(p + ".kcbb-orig"):
            import shutil; shutil.copy2(p, p + ".kcbb-orig")             # first edit: keep the original
        tmp = p + ".tmp"
        with open(tmp, "w", encoding="utf-8", newline="\n") as f:
            f.write(a["text"])
        os.replace(tmp, p)
        return {"ok": True}

    def file_revert(self, a):
        p = paths.inside(firmware.project_dir(), a["path"])
        if not p or not os.path.exists(p + ".kcbb-orig"):
            raise ValueError("No original saved for this file.")
        os.replace(p + ".kcbb-orig", p)
        return {"ok": True}

    def advanced_build(self, a):
        env = a["env"]; port = a.get("port"); upload = bool(a.get("upload"))
        if env not in toolchain.envs():
            raise ValueError("Unknown environment.")
        return jobs.start("build", f"{'Flashing' if upload else 'Building'} env:{env}",
                          lambda j: toolchain.run_pio(j, env, upload, port), port if upload else None).view()

    # ---- BENCH: log every board, mark moments, send commands, scan for bugs (bb/bench.py)
    def _bench_label(self, port):
        info = devices.identify(port, timeout=2.5)
        return info.get("name") or port, info

    def bench_start(self, a):
        port = a["port"]
        owner = jobs.port_owner(port)
        if owner and owner.state == "running":
            raise ValueError(f"{port} is busy: {owner.title}")
        if bench.is_logging(port):
            return bench.get(port).view(1e12)
        label, info = self._bench_label(port) if not a.get("label") else (a["label"], {})
        v = bench.start(port, label)
        v["identity"] = info
        return v

    def bench_start_all(self, a):
        started = []
        for p in devices.list_ports():
            if p["kind"] == "other" or p["busy"] or p.get("bench"):
                continue
            try:
                started.append(self.bench_start({"port": p["port"]}))
            except (ValueError, RuntimeError, OSError):
                pass
        if not started and not bench.status()["boards"]:
            raise ValueError("No boards found. Plug them in with data USB cables.")
        return {"started": [s["label"] for s in started]}

    def bench_stop(self, a):
        if a.get("port"):
            return bench.stop(a["port"])
        for b in bench.status()["boards"]:
            bench.stop(b["port"])
        return {"ok": True}

    def bench_status(self, a):
        return bench.status(a.get("since"))

    def bench_send(self, a):
        text = (a.get("text") or "").strip()
        if not text:
            raise ValueError("Type a command first.")
        if a.get("port") == "*":
            n = 0
            for b in bench.status()["boards"]:
                try: bench.send(b["port"], text); n += 1
                except (ValueError, RuntimeError): pass
            return {"sent": n}
        return bench.send(a["port"], text)

    def bench_mark(self, a):
        return bench.mark(a.get("name", ""))

    def bench_qa(self, a):
        return bench.run_qa(a.get("minutes") or 15, a.get("since") or "")

    def bench_folder(self, a):
        os.makedirs(bench.LOG_DIR, exist_ok=True)
        if os.name == "nt":
            os.startfile(bench.LOG_DIR)                      # noqa - Windows only
        return {"dir": bench.LOG_DIR}

    # ---- test scripts (bb/script.py): typed in the BENCH tab or dropped in bench/inbox/
    def script_run(self, a):
        lines = (a.get("text") or "").splitlines()
        if not any(l.strip() and not l.strip().startswith("#") for l in lines):
            raise ValueError("The script is empty.")
        return script.submit(a.get("name") or "typed script", lines)

    def script_status(self, a):
        return script.status(int(a.get("since") or 0))

    def script_stop(self, a):
        return script.stop()

    def settings(self, a):
        allowed = {"pio_path", "project_dir", "owner_default", "auto_backup"}
        return paths.save_settings(**{k: v for k, v in a.items() if k in allowed})


API = Api()


class Handler(BaseHTTPRequestHandler):
    server_version = "KCBB"

    def log_message(self, *a):
        pass

    def _send(self, code, body, ctype="application/json", extra=None):
        data = body if isinstance(body, bytes) else json.dumps(body).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        for k, v in (extra or {}).items():
            self.send_header(k, v)
        self.end_headers()
        self.wfile.write(data)

    def _host_ok(self):
        host = (self.headers.get("Host") or "").split(":")[0]
        return host in ("127.0.0.1", "localhost")                # blocks DNS-rebinding

    def do_GET(self):
        if not self._host_ok():
            return self._send(403, {"error": "forbidden"})
        u = urlparse(self.path)
        if u.path.startswith("/sprite/"):
            q = parse_qs(u.query)
            if q.get("t", [""])[0] != TOKEN:
                return self._send(403, {"error": "forbidden"})
            try:
                im = buddies.sheet(u.path.split("/")[2])
            except ValueError:
                im = None
            if im is None:
                return self._send(404, {"error": "no sprite"})
            return self._send(200, sprites.png_bytes(im), "image/png")
        if u.path.startswith("/asset/"):                             # official sprite sheets (preview rival)
            q = parse_qs(u.query)
            name = u.path.split("/")[2]
            p = paths.inside(os.path.join(firmware.project_dir(), "assets", "sprites"), name)
            if q.get("t", [""])[0] != TOKEN or not p or not p.endswith(".png") or not os.path.isfile(p):
                return self._send(404, {"error": "no asset"})
            return self._send(200, open(p, "rb").read(), "image/png")
        rel = "index.html" if u.path in ("/", "") else u.path.lstrip("/")
        p = paths.inside(UI, rel)
        if not p or not os.path.isfile(p):
            return self._send(404, b"not found", "text/plain")
        ctype = mimetypes.guess_type(p)[0] or "application/octet-stream"
        if p.endswith(".js"): ctype = "text/javascript"
        if p.endswith(".woff2"): ctype = "font/woff2"
        self._send(200, open(p, "rb").read(), ctype,
                   {"Content-Security-Policy": "default-src 'self'; img-src 'self' data: blob:; style-src 'self' 'unsafe-inline'"} if rel == "index.html" else None)

    def do_POST(self):
        if not self._host_ok() or self.headers.get("X-KC-Token") != TOKEN:
            return self._send(403, {"error": "forbidden"})
        name = urlparse(self.path).path.rsplit("/", 1)[-1]
        fn = getattr(API, name, None)
        if not fn or name.startswith("_"):
            return self._send(404, {"error": f"unknown call {name}"})
        try:
            n = int(self.headers.get("Content-Length") or 0)
            if n > 20 * 1024 * 1024:
                return self._send(413, {"error": "too big"})
            args = json.loads(self.rfile.read(n) or b"{}")
            return self._send(200, {"ok": True, "data": fn(args)})
        except (ValueError, KeyError, RuntimeError, OSError) as e:
            return self._send(200, {"ok": False, "error": str(e) or e.__class__.__name__})
        except Exception as e:
            traceback.print_exc()
            return self._send(200, {"ok": False, "error": f"Unexpected error: {e}"})


def serve(port=0):
    httpd = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    httpd.daemon_threads = True
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    script.start()                                          # test-script runner + inbox watcher
    return httpd, f"http://127.0.0.1:{httpd.server_address[1]}/#t={TOKEN}"
