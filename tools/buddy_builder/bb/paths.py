"""Where everything lives. On Windows: Documents\\KC Buddy Builder\\ (firmware copy, buddies,
backups, toolchain, settings). Override with the KCBB_HOME environment variable (tests)."""
import os, sys, json, threading

FROZEN = getattr(sys, "frozen", False)
APP_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))          # tools/buddy_builder
RES_DIR = getattr(sys, "_MEIPASS", APP_DIR)                                      # bundled files


def _documents():
    if os.name == "nt":
        try:
            import ctypes.wintypes
            buf = ctypes.create_unicode_buffer(ctypes.wintypes.MAX_PATH)
            ctypes.windll.shell32.SHGetFolderPathW(None, 5, None, 0, buf)        # CSIDL_PERSONAL (handles OneDrive)
            if buf.value:
                return buf.value
        except Exception:
            pass
        return os.path.join(os.path.expanduser("~"), "Documents")
    return os.path.expanduser("~")


HOME = os.environ.get("KCBB_HOME") or os.path.join(_documents(), "KC Buddy Builder")
WORKSPACE = os.path.join(HOME, "firmware")
BUDDIES = os.path.join(HOME, "buddies")
BACKUPS = os.path.join(HOME, "backups")
TOOLCHAIN = os.path.join(HOME, "toolchain")
SETTINGS = os.path.join(HOME, "settings.json")
for d in (HOME, BUDDIES, BACKUPS):
    os.makedirs(d, exist_ok=True)

_lock = threading.Lock()


def resource(*parts):
    return os.path.join(RES_DIR, *parts)


def settings():
    try:
        with open(SETTINGS, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def save_settings(**kv):
    with _lock:
        s = settings(); s.update(kv)
        tmp = SETTINGS + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(s, f, indent=2)
        os.replace(tmp, SETTINGS)
        return s


def inside(base, rel):
    """Resolve rel under base; None if it escapes (../, absolute, drive letters)."""
    full = os.path.realpath(os.path.join(base, rel))
    root = os.path.realpath(base)
    return full if full == root or full.startswith(root + os.sep) else None
