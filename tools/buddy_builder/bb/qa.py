# =========================================================================================
#  KC BATTLE BUDDIES :: bench log scanner ("did anything obviously break?")
#  Lives in the Buddy Builder (bb/qa.py, its BENCH tab uses it); tools/kc_qa.py is the
#  command-line front end the bench script calls.
#
#  Reads bench/logs/<device>.log and flags the problems a player would notice, not just the
#  feature you were testing:
#    FAIL  crashes / reboots, a manual turn that timed out instantly, HP stuck below full,
#          error lines flooding the log, the main loop freezing for seconds
#    WARN  repeated sounds/messages, partner lost, combat timeouts, falling free memory,
#          no SD card, slow loops
#
#  Usage:
#    python tools/kc_qa.py                         scan the last 15 minutes of every log
#    python tools/kc_qa.py --minutes 60            a longer window
#    python tools/kc_qa.py --since "MANUAL TEST"   from the last "!mark MANUAL TEST" line on
#    python tools/kc_qa.py --logs path/to/logs     another folder
#  Exit code: 0 = all PASS, 1 = WARNs only, 2 = at least one FAIL.
# =========================================================================================
import argparse, glob, os, re, sys
from collections import Counter, defaultdict


TS = re.compile(r"^\[(\d\d):(\d\d):(\d\d)\.(\d{3})\] ?(.*)$")
SHOT_ROW = re.compile(r"^R\d+ [A-Za-z0-9+/=]+$")

# Lines that repeat by design (heartbeats, screenshots, the bench's own notes)
BENIGN = [
    re.compile(r"^\[RADAR\] Target found"),
    re.compile(r"^\[DBG\] "),
    re.compile(r"^R\d+ "), re.compile(r"^SHOT"),
    re.compile(r"^=== BENCH"), re.compile(r"^#{5,}"), re.compile(r"^>>> "),
    re.compile(r"^\[RADAR\] Rival is faster"),
    re.compile(r"^\[TOUCH\] raw"),
    re.compile(r"^\s*$"),
]
BOOT = [re.compile(p) for p in (r"^BUDDY CORE v", r"^=== KC Handheld", r"^ESP-ROM:", r"^rst:0x")]
CRASH = [re.compile(p) for p in (r"Guru Meditation", r"^Backtrace:", r"abort\(\) was called",
                                 r"assert failed", r"Stack canary", r"LoadProhibited", r"StoreProhibited",
                                 r"Task watchdog got triggered")]
ERRLINE = re.compile(r"\[E\]\[|\]\[E\]\[")
DBG = re.compile(r"^\[DBG\] up (\d+)s .*?HP (\d+)/(\d+) Lv\d+ (\w+) (\w+) .*?heap (\d+) \| slowest loop (\d+)ms \| SD (\w+)")
SLOW = re.compile(r"^\[SLOW\] (\w+) took (\d+)ms")


def norm(text):
    text = re.sub(r"\[ *\d+\]", "", text)
    return re.sub(r"\d+", "#", text).strip()


def load(path, minutes, since, end_at=None):
    rows = []
    day = 0; last = None
    with open(path, encoding="utf-8", errors="replace") as f:
        for raw in f:
            m = TS.match(raw.rstrip("\r\n"))
            if not m:
                continue
            h, mi, s, ms, text = m.groups()
            t = int(h) * 3600 + int(mi) * 60 + int(s) + int(ms) / 1000
            if last is not None and t < last - 3600:
                day += 1                                   # crossed midnight
            last = t
            rows.append((t + day * 86400, text))
    if not rows:
        return rows
    # Lines carry a time but no date: anchor the last line to the file's modified time, so
    # logs from different days compare correctly (yesterday's 23:59 is older than today's 23:01).
    shift = os.path.getmtime(path) - rows[-1][0]
    rows = [(t + shift, x) for t, x in rows]
    if since:
        # the LAST "!mark <since>" line exactly (so "TEST" doesn't match "TEST DONE"),
        # falling back to the last mark that merely contains it
        exact = contains = None
        for i, (_, text) in enumerate(rows):
            if text.startswith("#####"):
                label = text.strip("# ").upper()
                if label == since.strip().upper(): exact = i
                elif since.strip().upper() in label: contains = i
        idx = exact if exact is not None else contains
        if idx is None:
            return []
        return rows[idx:]
    end = end_at if end_at is not None else rows[-1][0]
    return [r for r in rows if end - minutes * 60 <= r[0] <= end]


def fmt(t):
    import time as _t
    lt = _t.localtime(t); t = lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec
    return "%02d:%02d:%02d" % (t // 3600, t // 60 % 60, t % 60)


def scan(name, rows):
    out = []                                   # (level, message)
    def add(level, msg): out.append((level, msg))
    if not rows:
        add("INFO", "silent in this window (unplugged, or its console is on another USB port)")
        return out
    span_min = max(1.0, (rows[-1][0] - rows[0][0]) / 60)

    # --- crashes and reboots
    boots = [t for t, x in rows if any(p.search(x) for p in BOOT)]
    flashes = [t for t, x in rows if "flash finished" in x or "build + upload started" in x or "BENCH: opened" in x]
    crashes = [(t, x) for t, x in rows if any(p.search(x) for p in CRASH)]
    for t, x in crashes[:3]:
        add("FAIL", f"crash at {fmt(t)}: {x[:90]}")
    unexpected = [b for b in boots if not any(0 <= b - f < 90 for f in flashes)]
    if unexpected:
        add("FAIL", f"{len(unexpected)} reboot(s) not caused by a flash (first {fmt(unexpected[0])})")

    # --- failed flashes: the device is still running the OLD firmware, so nothing else here counts
    for t, x in rows:
        m = re.search(r"BENCH: flash finished, exit (\d+)", x)
        if m and m.group(1) != "0":
            add("FAIL", f"flash FAILED at {fmt(t)} - it is still running the old firmware (see flash_{name}.log)")

    # --- error spam
    errs = Counter(norm(x) for t, x in rows if ERRLINE.search(x))
    for line, n in errs.most_common(3):
        rate = n / span_min
        add("FAIL" if rate > 30 else "WARN", f"error line x{n} ({rate:.0f}/min): {line[:80]}")

    # --- flooding: the same non-benign line over and over
    counts = Counter()
    for t, x in rows:
        if SHOT_ROW.match(x) or ERRLINE.search(x) or any(p.search(x) for p in BENIGN):
            continue
        counts[norm(x)] += 1
    for line, n in counts.most_common(4):
        rate = n / span_min
        if rate >= 6:                                  # more than once every 10 s, all window long
            add("WARN", f"repeats {rate:.0f}/min (x{n}): {line[:80]}")

    # --- handshake / greeting replay (was a real bug: sound + eyes every 2 s)
    hs = [t for t, x in rows if x.startswith("[HANDSHAKE] Establishing")]
    if len(hs) >= 4 and len(hs) / span_min > 1:
        add("FAIL", f"handshake replays {len(hs)} times ({len(hs)/span_min:.1f}/min) - greeting sound/eyes loop")

    # --- debug heartbeat: freezes, memory, stuck HP, SD
    dbg = []
    for t, x in rows:
        m = DBG.search(x)
        if m:
            up, hp, mhp, mode, calm, heap, slow, sd = m.groups()
            dbg.append((t, int(hp), int(mhp), mode, calm, int(heap), int(slow), sd))
    if dbg:
        worst = max(d[6] for d in dbg)
        frozen = sum(1 for d in dbg if d[6] >= 1000)
        if worst >= 3000:
            add("FAIL", f"main loop froze for {worst} ms")
        elif frozen >= 3:
            add("WARN", f"loop stalls over 1 s in {frozen} of {len(dbg)} 15 s windows (worst {worst} ms)")
        heaps = [d[5] for d in dbg]
        if len(heaps) >= 8:
            first = sorted(heaps[:4])[1]; lastv = sorted(heaps[-4:])[1]
            if first - lastv > 12000:
                add("WARN", f"free memory fell {first - lastv} bytes ({first} -> {lastv}) - possible leak")
        if all(d[7] == "none" for d in dbg):
            add("WARN", "no SD card: no saves (XP lost on reboot) and no music")
        # HP below full while ACTIVE and calm, and not changing -> it will never heal
        run_start = None; run_hp = None
        for t, hp, mhp, mode, calm, *_ in dbg:
            if mode == "ACTIVE" and calm == "calm" and hp < mhp:
                if run_start is None or hp != run_hp:
                    run_start, run_hp = t, hp
                elif t - run_start >= 180:
                    add("FAIL", f"HP stuck at {hp}/{mhp} while ACTIVE since {fmt(run_start)} - it never heals")
                    break
            else:
                run_start = None
        regen = [(t, hp) for t, hp, mhp, mode, *_ in dbg if mode == "REGEN"]
        if len(regen) >= 14 and regen[-1][1] == regen[0][1] and regen[-1][0] - regen[0][0] >= 200:
            add("FAIL", f"REGEN but HP stays {regen[0][1]} for {int((regen[-1][0]-regen[0][0])/60)} min")

    slows = Counter()
    for t, x in rows:
        m = SLOW.match(x)
        if m:
            slows[m.group(1)] = max(slows[m.group(1)], int(m.group(2)))
    for part, ms in slows.items():
        add("WARN" if ms < 3000 else "FAIL", f"'{part}' part of the loop blocked {ms} ms")

    # --- manual battle sanity
    your_move = None
    for t, x in rows:
        if x.startswith("[MANUAL] Your move!"):
            your_move = t
        elif x.startswith("[MANUAL] Time's up"):
            if your_move is None or t - your_move < 15:
                add("FAIL", f"manual turn timed out instantly at {fmt(t)} (no full turn clock)")
            your_move = None
        elif x.startswith("[MANUAL] Owner picked"):
            your_move = None

    # --- battle health
    timeouts = sum(1 for t, x in rows if "[COMBAT TIMEOUT]" in x)
    resyncs = sum(1 for t, x in rows if "[AUTO-RESYNC]" in x)
    if timeouts:
        add("WARN", f"{timeouts} combat timeout(s) - a fight lost its rival")
    if resyncs >= 3:
        add("WARN", f"{resyncs} stalled-turn resends")
    blocked = sum(1 for t, x in rows if "[FIREWALL] Blocked" in x)
    if blocked:
        add("WARN", f"firewall blocked {blocked} attack(s) - check move stats")

    # --- wild encounters (core/wild.h): a tally, plus fights that never finish
    appeared = [t for t, x in rows if "[WILD]" in x and "a wild" in x and "appears" in x]
    if appeared:
        won = sum(1 for t, x in rows if "[WILD] Victory" in x or "fainted from its condition" in x)
        lostw = sum(1 for t, x in rows if "[WILD] We lost" in x)
        left = sum(1 for t, x in rows if "[WILD] It got bored" in x)
        gaps = [round((b - a) / 60, 1) for a, b in zip(appeared, appeared[1:])]
        add("INFO", f"wild encounters: {len(appeared)} (won {won}, lost {lostw}, it left {left})"
                    + (f", minutes between: {gaps}" if gaps else ""))
        if left:
            add("WARN", f"{left} wild fight(s) dragged on until the creature left - fights too long?")
        ended = won + lostw + left + sum(1 for t, x in rows if "[WILD] Fight ended" in x or "[WILD] Ended from" in x)
        if len(appeared) - ended > 1:
            add("WARN", f"{len(appeared) - ended} wild fight(s) never reported an ending")
    due = sum(1 for t, x in rows if "[WILD] Encounter due, waiting" in x)
    if due >= 5:
        add("WARN", f"wild encounter kept waiting x{due} - buddy stuck busy/healing?")

    # --- handhelds
    lost =[t for t, x in rows if re.search(r"Partner: .* LOST", x)]
    if lost:
        add("WARN", f"partner reported LOST {len(lost)} time(s) (first {fmt(lost[0])})")
    return out


LEVELS = {"PASS": 0, "QUIET": 0, "WARN": 1, "FAIL": 2}
VERDICT = {0: "ALL PASS", 1: "WARNINGS - look before calling it done", 2: "FAILURES - not done"}


def report(logs, minutes=15, since=""):
    """Scan every device log in a folder. Returns {text, worst, devices: [{name, level, lines, items}]}."""
    files = sorted(f for f in glob.glob(os.path.join(logs, "*.log"))
                   if not os.path.basename(f).startswith(("flash_", "bench_", "qa_", "run")))
    # One clock for every log: a device that went quiet shows as silent instead of being judged
    # on its own (old) last lines. Logs are all stamped by the same PC clock.
    end_at = None
    for f in files:
        r = load(f, 1e9, "")
        if r: end_at = r[-1][0] if end_at is None else max(end_at, r[-1][0])
    lines = []; worst = 0; devs = []
    window = f"since mark '{since}'" if since else f"last {minutes:g} min"
    lines.append(f"KC QA report - {window}")
    lines.append("=" * 60)
    for f in files:
        name = os.path.basename(f)[:-4]
        rows = load(f, minutes, since, end_at)
        res = scan(name, rows)
        level = "FAIL" if any(l == "FAIL" for l, _ in res) else "WARN" if any(l == "WARN" for l, _ in res) else "PASS"
        if not rows: level = "QUIET"                    # not judged: nothing to read
        worst = max(worst, LEVELS[level])
        devs.append({"name": name, "level": level, "lines": len(rows), "items": [[l, m] for l, m in res]})
        lines.append(f"[{level}] {name}  ({len(rows)} lines)")
        for l, msg in res:
            lines.append(f"    {l:4}  {msg}")
    lines.append("=" * 60)
    lines.append(VERDICT[worst])
    return {"text": "\n".join(lines), "worst": worst, "verdict": VERDICT[worst], "devices": devs, "window": window}


def main(default_logs):
    ap = argparse.ArgumentParser(description="Scan KC bench logs for obvious problems")
    ap.add_argument("--logs", default=default_logs)
    ap.add_argument("--minutes", type=float, default=15)
    ap.add_argument("--since", default="")
    ap.add_argument("--out", default="")
    a = ap.parse_args()
    r = report(a.logs, a.minutes, a.since)
    print(r["text"])
    if a.out:
        with open(a.out, "w", encoding="utf-8") as fo:
            fo.write(r["text"] + "\n")
    sys.exit(r["worst"])
