#!/usr/bin/env python3
"""Check that a wielded branded weapon is noticed as its own brand, in every mode profile."""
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
CASES = range(0, 11)  # 0 is the unbranded control, 1..10 the game's ten brands


def run_case(scenario, build, path, case):
    result = subprocess.run(
        [str(scenario), "-v"], cwd=build / "game", timeout=60,
        env=dict(os.environ, LC_ALL="C.UTF-8", BRAND_CASE=str(case),
                 BRAND_PROFILE=str(path)),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
    )
    (path / "result.log").write_text(result.stdout)
    head = re.search(r"CASE (\d+) brand=(\S+) multiplier=(\d+) expect=(.*)", result.stdout)
    traits = re.search(r"^TRAITS(.*)$", result.stdout, re.M)
    outcome = re.search(r"OUTCOME listed=(\d+) right=(\d)", result.stdout)
    if not head or not traits or not outcome or "finished:" not in result.stdout:
        raise RuntimeError(f"unexpected result in {path / 'result.log'}")
    return head[2], head[4], traits[1].strip(), int(outcome[2])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=ROOT / "build/native")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--phase", choices=("before", "fixed"), default="fixed")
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
         "-I" + str(source / "src/tests"), str(ROOT / "tools/brand-scenario.c"),
         *objects, "-lm", "-o", str(scenario)],
        check=True,
    )
    problems = 0
    for profile, (munchkin, lunal) in PROFILES.items():
        wrong_before = 0
        for case in CASES:
            path = output / f"{profile}-{case}"
            path.mkdir()
            (path / "borg.txt").write_text(
                "borg_munchkin_by_class = FALSE\n"
                f"borg_munchkin_start = {str(munchkin).upper()}\n"
                f"borg_lunal_mode = {str(lunal).upper()}\n"
            )
            brand, expect, traits, right = run_case(scenario, build, path, case)
            if args.phase == "fixed":
                good = right == 1
            elif case == 0:
                good = right == 1  # the control must pass in both builds
            else:
                good = right == 0
                wrong_before += not right
            problems += not good
            print(f"{args.phase}/{profile}/case{case} brand={brand} expect={expect} "
                  f"noticed={traits or '(none)'} right={right}"
                  f"{'' if good else '  UNEXPECTED'}", flush=True)
        if args.phase == "before" and wrong_before < 10:
            problems += 1
            print(f"before/{profile}: fewer than ten brands misread; "
                  "the fixture cannot show the defect", flush=True)
    if problems:
        raise SystemExit(f"{problems} unexpected result(s)")


if __name__ == "__main__":
    main()
