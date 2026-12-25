#!/usr/bin/env python3
"""Check official 6f414b6 (waste of Phase Door scrolls) on a native build.

Runs tools/phase-twitch-scenario.c with the product's borg.txt and the four
explicit mode profiles.  "before" is a build without the change (for example
4.2.6-impact-v18), "after" is one with it.  Link each build against its own
checkout, as tools/verify-source-batch-20261224.py does.
"""
import argparse
import os
from pathlib import Path
import re
import runpy
import subprocess

ROOT = Path(__file__).resolve().parents[1]
FAILS_BEFORE = {"poor": True, "rich": False, "low": True, "grown": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--phase", choices=("before", "after"), required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    out, build = args.output.resolve(), args.build.resolve()
    out.mkdir(parents=True, exist_ok=True)
    batch = runpy.run_path(str(ROOT / "tools/verify-source-batch-20261224.py"))
    binary = batch["link"](build, ROOT / "tools/phase-twitch-scenario.c", out / f"scenario-{args.phase}")
    bad = total = 0
    for profile, config in batch["profiles"]((ROOT / "src/borg/borg.txt").read_bytes()).items():
        folder = out / "profile" / profile
        folder.mkdir(parents=True, exist_ok=True)
        (folder / "borg.txt").write_bytes(config)
        for mode, fails_before in FAILS_BEFORE.items():
            text = subprocess.run(
                [str(binary), "-v"], cwd=build / "game", timeout=120, text=True, errors="replace",
                env=dict(os.environ, LC_ALL="C.UTF-8", FIX_PROFILE=str(folder), FIX_MODE=mode),
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT).stdout
            (out / f"{args.phase}-{mode}-{profile}.log").write_text(text)
            total += 1
            passed = "finished: 1/1 passed" in text
            wrong = passed != (args.phase == "after" or not fails_before)
            bad += wrong
            row = re.search(r"OUTCOME (.*?) keys=", text)
            print("UNEXPECTED" if wrong else "ok", profile, row[1] if row else text[-200:])
    print(f"{args.phase}: {total} cases, {bad} unexpected")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
