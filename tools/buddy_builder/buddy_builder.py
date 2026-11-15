#!/usr/bin/env python3
# =========================================================================================
#  KC BUDDY BUILDER - make your own Battle Buddy, then build + flash it. Its BENCH tab logs
#  every plugged-in board, marks tests and scans the logs for bugs (bb/bench.py, bb/qa.py).
#    python buddy_builder.py            open the app (its own window if pywebview is installed,
#                                       otherwise your browser)
#    python buddy_builder.py --browser  always use the browser
#    python buddy_builder.py --serve    just run the server (prints the URL; for testing)
#    python buddy_builder.py --flash ENV PORT [--backup]
#                                       flash firmware from the app's own copy, exactly like the
#                                       FLASH button (for scripted bench runs)
#  Packaged as BuddyBuilder.exe by build_exe.bat.
# =========================================================================================
import os, sys, time, webbrowser


def _attach_std_streams():
    """A windowed .exe starts with no console: sys.stdout is None and any print() crashes.
    Re-attach to the pipes our parent gave us (or a null sink)."""
    for name, fd in (("stdout", 1), ("stderr", 2)):
        if getattr(sys, name) is None:
            try:
                setattr(sys, name, open(fd, "w", encoding="utf-8", errors="replace", buffering=1, closefd=False))
            except OSError:
                setattr(sys, name, open(os.devnull, "w"))
        else:
            # redirected to a file / pipe on Windows = cp1252: an emoji or ✖ in the output would crash us
            try: getattr(sys, name).reconfigure(encoding="utf-8", errors="replace")
            except Exception: pass


def main():
    _attach_std_streams()
    # The packaged .exe doubles as esptool (backup / restore run it in a separate process)
    if len(sys.argv) > 1 and sys.argv[1] == "--esptool":
        import esptool
        sys.argv = ["esptool"] + sys.argv[2:]
        esptool._main() if hasattr(esptool, "_main") else esptool.main()
        return
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    if "--selftest" in sys.argv:
        return selftest()
    if "--flash" in sys.argv:
        return flash_cli()
    from bb import server, firmware
    ws = firmware.ensure_workspace()
    httpd, url = server.serve(int(os.environ.get("KCBB_PORT", "0")))
    print("KC Buddy Builder", server.VERSION, "-", url, flush=True)
    if "--serve" in sys.argv:
        try:
            while True: time.sleep(3600)
        except KeyboardInterrupt:
            return
    if "--browser" not in sys.argv:
        try:
            import webview                                    # pywebview (Edge WebView2 on Windows)
            webview.create_window("KC Buddy Builder", url, width=1280, height=840, min_size=(980, 640),
                                  background_color="#081020")
            webview.start()
            return
        except Exception as e:
            print("No app window available (", e, ") - opening your browser instead.")
    webbrowser.open(url)
    try:
        while True: time.sleep(3600)
    except KeyboardInterrupt:
        pass


def flash_cli():
    """--flash ENV PORT [--backup] [--buddy=ID]: the FLASH button without the window.
    Same code path (server API -> background job -> PlatformIO), output printed as it comes."""
    i = sys.argv.index("--flash")
    try:
        env, port = sys.argv[i + 1], sys.argv[i + 2]
    except IndexError:
        print("usage: --flash ENV PORT [--backup]   (or --flash buddy:<id> PORT)"); sys.exit(2)
    from bb import server, firmware, jobs
    print("KC Buddy Builder", server.VERSION, "- flash", env, "->", port, flush=True)
    ws = firmware.ensure_workspace(); print("workspace:", ws, flush=True)
    api = server.Api()
    try:
        if env.startswith("buddy:"):
            v = api.build({"id": env[6:], "port": port, "upload": True, "backup": "--backup" in sys.argv})
        else:
            v = api.flash_official({"env": env, "port": port, "backup": "--backup" in sys.argv})
    except (ValueError, RuntimeError) as e:
        print("REFUSED:", e, flush=True); sys.exit(2)
    job = jobs.get(v["id"]); shown = 0; last_pct = None
    while True:
        for ln in job.lines[shown:]:
            print("   |", ln, flush=True)
        shown = len(job.lines)
        if job.progress is not None and job.progress != last_pct and job.progress % 10 == 0:
            last_pct = job.progress; print(f"   progress {job.progress}%", flush=True)
        if job.state != "running":
            break
        time.sleep(0.3)
    print(f"FLASH {env} -> {port}: {job.state.upper()} in {round(job.ended - job.started)}s",
          (job.result or {}).get("hints", "") if isinstance(job.result, dict) else "", flush=True)
    sys.exit(0 if job.state == "done" else 1)


def selftest():
    """End-to-end check without the UI: fresh workspace -> sample buddy -> generated profile +
    sprite pack -> real PlatformIO build. Writes selftest.log next to the app's files."""
    import tempfile, traceback
    here = os.path.dirname(sys.executable if getattr(sys, "frozen", False) else os.path.abspath(__file__))
    home = os.environ.get("KCBB_HOME") or os.path.join(here, "_selftest")
    if not os.environ.get("KCBB_HOME") and os.path.isdir(home):
        import shutil; shutil.rmtree(home, ignore_errors=True)        # always start from a clean slate
    os.environ["KCBB_HOME"] = home
    os.makedirs(home, exist_ok=True)
    log_path = os.path.join(home, "selftest.log")
    out = open(log_path, "w", encoding="utf-8")
    def say(*a):
        line = " ".join(str(x) for x in a)
        out.write(line + "\n"); out.flush()
        try: print(line, flush=True)
        except Exception: pass
    ok = True
    try:
        from bb import paths, firmware, buddies, toolchain, devices, jobs
        say("KCBB SELFTEST home:", home, "frozen:", paths.FROZEN)
        ws = firmware.ensure_workspace(say); say("workspace:", ws)
        cat = firmware.catalog(); say("catalog: moves", len(cat["moves"]), "elements", len(cat["elements"]))
        bid = buddies.create("Selftest Bot")
        b = buddies.load(bid); b.update(element="MACHINE", moves=["MV_STATIC_BARK", "MV_GEAR_GRIND", "MV_SERVO_SLAM", "MV_QUICK_STRIKE", "MV_AUTO_TRUST"],
                                        emoji="⚙", ping_texts=["{name} says \"hi\" \\ hums..."], quotes=["It's 50/50!"])
        buddies.save(bid, b)
        r = buddies.write_firmware_files(bid); say("generate:", {k: v for k, v in r.items() if k != "warnings"})
        if not r.get("ok"): raise SystemExit("generator refused a valid buddy")
        j = jobs.Job("selftest", "esptool")
        rc = jobs.run_process(j, devices.esptool_cmd() + ["version"]); say("esptool:", rc, j.lines[-1] if j.lines else "")
        if rc != 0: ok = False
        pio, where = toolchain.find_pio(); say("pio:", pio, where)
        envs = [e for e in sys.argv if e.startswith("--env=")]
        for env in ([] if "--nobuild" in sys.argv else [e[6:] for e in envs] or ["my_buddy"]):
            j = jobs.Job("build", env)
            good = toolchain.run_pio(j, env) if pio else False
            for ln in j.lines[-25:]: say("   |", ln)
            say(f"BUILD {env}:", "PASS" if good else "FAIL", (j.result or {}).get("hints", ""))
            ok = ok and good
        for arg in sys.argv:
            if arg.startswith("--backup-port="):          # real board: identify + full-flash backup (read-only)
                port = arg.split("=", 1)[1]
                say("identify:", devices.identify(port))
                j = jobs.Job("backup", port)
                res = devices.backup(j, port, "selftest")
                for ln in j.lines[-12:]: say("   |", ln)
                good = bool(res) and os.path.getsize(res["file"]) in (4 << 20, 8 << 20, 16 << 20, 32 << 20)
                say("BACKUP:", "PASS" if good else "FAIL", res and res["file"], res and os.path.getsize(res["file"]))
                say("backups list:", devices.list_backups())
                ok = ok and good
    except BaseException as e:
        ok = False; say("ERROR:", e); say(traceback.format_exc())
    say("SELFTEST", "PASS" if ok else "FAIL", "-", log_path)
    out.close()
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    try:
        main()
    except SystemExit:
        raise
    except BaseException:
        # never let the packaged (windowed) .exe show its "Unhandled exception" popup: in a
        # scripted run (--flash / --selftest) that popup waits for a click and blocks everything
        import traceback
        try: traceback.print_exc()
        except Exception: pass
        os._exit(1)
