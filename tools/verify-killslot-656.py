#!/usr/bin/env python3
"""Run the unchanged source656 build phases and exact native controls."""
import argparse
import json
import os
from pathlib import Path
import re
import runpy
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
KIT = "e7a766b34f8d696d3cb879e81d3f1a855b81c8c9"
PREFIX = "docs/audit/c-reports/killslot-656"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-tracker", type=Path, required=True)
    parser.add_argument("--before-build", type=Path, required=True)
    parser.add_argument("--after-build", type=Path, default=ROOT / "build/native")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True)

    helpers = runpy.run_path(str(ROOT / "tools/verify-killpower-662.py"))
    for name in ("scenario.c", "run-cases.py", "profile/borg.txt",
                 "before-results.json", "after-results.json"):
        target = out / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(helpers["git_show"](args.source_tracker, KIT, f"{PREFIX}/{name}"))
    config = (out / "profile/borg.txt").read_bytes()
    stripped = re.sub(rb"(?m)^borg_(?:munchkin_start|munchkin_by_class|lunal_mode|self_lunal)\s*=.*\n",
                      b"", config)
    profiles = runpy.run_path(str(ROOT / "tools/verify-backup-ring.py"))["PROFILES"]
    configs = {"source": config}
    for label, (munchkin, lunal) in profiles.items():
        configs[label] = stripped + (
            f"\nborg_munchkin_start = {str(munchkin).upper()}\n"
            "borg_munchkin_by_class = FALSE\n"
            f"borg_lunal_mode = {str(lunal).upper()}\n"
            "borg_self_lunal = FALSE\n"
        ).encode()

    env = dict(os.environ, LC_ALL="C.UTF-8")
    env.pop("KS656_SEED", None)
    for phase, build in (("before", args.before_build.resolve()),
                         ("after", args.after_build.resolve())):
        expected = json.loads((out / f"{phase}-results.json").read_text())
        binary = helpers["mount_build"](build, "killslot-656", out / "scenario.c", build / "game")
        for profile, settings in configs.items():
            case_dir = out / profile
            (case_dir / "profile").mkdir(parents=True, exist_ok=True)
            (case_dir / "profile/borg.txt").write_bytes(settings)
            subprocess.run(
                [sys.executable, str(out / "run-cases.py"), phase, str(binary), str(case_dir)],
                check=True, env=env,
            )
            actual = json.loads((case_dir / f"{phase}-results.json").read_text())
            if actual != expected:
                raise ValueError(f"{phase}/{profile}: expected {expected}, got {actual}")
            print(f"{phase}/{profile}: exact endpoint and control rows verified", flush=True)

    for profile in configs:
        case_dir = out / profile
        before = (case_dir / "before-ordinary.log").read_bytes()
        if before != (case_dir / "after-ordinary.log").read_bytes():
            raise ValueError(f"{profile}: ordinary control differs")


if __name__ == "__main__":
    main()
