#!/usr/bin/env python3
"""Check the Borg's speed under timed speed effects, in every mode profile.

Phases: fixed (all cases right), before (a build without the haste handling:
every effect case wrong, the no-effect control right) and unguarded (the haste
handling without the message-order guard: the two "You feel yourself ..." end
messages, haste and slow, are taken for a monster's pain, so their effects
outlive them; the other three cases are right).
"""
import argparse
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
PROFILES = {
    "unrestricted": (True, True),
    "munchkin": (True, False),
    "lunal": (False, True),
    "normal": (False, False),
}
CASES = ("none", "fast", "sprint", "terror", "slow", "stone")


def run_case(scenario, build, path, case):
    result = subprocess.run(
        [str(scenario), "-v"], cwd=build / "game", timeout=60,
        env=dict(os.environ, LC_ALL="C.UTF-8", HASTE_CASE=case, HASTE_PROFILE=str(path)),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
    )
    (path / "result.log").write_text(result.stdout)
    line = re.search(r"CASE (\w+) during: engine=(\d+) borg=(\d+) after: engine=(\d+) "
                     r"borg=(\d+) stale_fast=(\d)", result.stdout)
    outcome = re.search(r"OUTCOME right=(\d)", result.stdout)
    if not line or not outcome or "finished:" not in result.stdout:
        raise RuntimeError(f"unexpected result in {path / 'result.log'}")
    return line.group(0).split(" ", 2)[2], int(outcome[1])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=ROOT / "build/native")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--phase", choices=("before", "fixed", "unguarded"), default="fixed")
    args = parser.parse_args()
    build = args.build.resolve()
    output = args.output.resolve()
    output.mkdir(parents=True)
    cache = (build / "CMakeCache.txt").read_text()
    source = Path(re.search(r"^CMAKE_HOME_DIRECTORY:INTERNAL=(.+)$", cache, re.M)[1])
    objects = [
        str(path)
        for library in ("OurCoreLib", "OurUnitTestLib")
        for path in sorted((build / "CMakeFiles" / (library + ".dir")).rglob("*.o"))
    ]
    if len(objects) < 150:
        raise ValueError(f"Build objects missing in {build}")
    scenario = output / "scenario"
    subprocess.run(
        ["cc", "-g", "-DALLOW_BORG", "-I" + str(source / "src"),
         "-I" + str(source / "src/tests"), str(ROOT / "tools/haste-scenario.c"),
         *objects, "-lm", "-o", str(scenario)],
        check=True,
    )
    problems = 0
    for profile, (munchkin, lunal) in PROFILES.items():
        wrong = 0
        for case in CASES:
            path = output / f"{profile}-{case}"
            path.mkdir()
            (path / "borg.txt").write_text(
                "borg_munchkin_by_class = FALSE\n"
                f"borg_munchkin_start = {str(munchkin).upper()}\n"
                f"borg_lunal_mode = {str(lunal).upper()}\n"
            )
            text, right = run_case(scenario, build, path, case)
            if args.phase == "fixed" or case == "none":
                good = right == 1
            elif args.phase == "before":
                good = right == 0
                wrong += not right
            else:
                # Unguarded: the speed during the effect is right, but the
                # effect outlives its end message for haste and slow.
                stuck = case in ("fast", "slow")
                good = right == (0 if stuck else 1)
                wrong += stuck and not right
            problems += not good
            print(f"{args.phase}/{profile}/{case}: {text} right={right}"
                  f"{'' if good else '  UNEXPECTED'}", flush=True)
        if args.phase == "before" and wrong < 5:
            problems += 1
            print(f"before/{profile}: fewer than five effects misread", flush=True)
        if args.phase == "unguarded" and wrong < 2:
            problems += 1
            print(f"unguarded/{profile}: no effect outlived its end message", flush=True)
    if problems:
        raise SystemExit(f"{problems} unexpected result(s)")


if __name__ == "__main__":
    main()
