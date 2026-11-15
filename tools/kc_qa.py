#!/usr/bin/env python3
# =========================================================================================
#  KC BATTLE BUDDIES :: tools/kc_qa.py  -  bench log scanner ("did anything obviously break?")
#
#  Reads bench/logs/<device>.log and flags the problems a player would notice, not just the
#  feature you were testing (crashes, reboots, stuck HP, error spam, frozen loops, repeated
#  sounds, lost partners, wild fights that never end...).
#  The scanner itself lives in the Buddy Builder (tools/buddy_builder/bb/qa.py) so the app's
#  BENCH tab and this script always agree.
#
#  Usage:
#    python tools/kc_qa.py                         scan the last 15 minutes of every log
#    python tools/kc_qa.py --minutes 60            a longer window
#    python tools/kc_qa.py --since "MANUAL TEST"   from the last "!mark MANUAL TEST" line on
#    python tools/kc_qa.py --logs path/to/logs     another folder
#  Exit code: 0 = all PASS, 1 = WARNs only, 2 = at least one FAIL.
# =========================================================================================
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "buddy_builder"))
from bb import qa  # noqa: E402

if __name__ == "__main__":
    qa.main(os.path.join(HERE, "..", "bench", "logs"))
