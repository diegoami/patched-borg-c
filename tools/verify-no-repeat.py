#!/usr/bin/env python3
"""Check that Borg staff and rod commands are not auto-repeated, in every mode profile."""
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
KINDS = ("staff", "rod")
SEEDS = range(1, 13)


def run_case(scenario, build, path, kind, seed):
    result = subprocess.run(
        [str(scenario), "-v"], cwd=build / "game", timeout=60,
        env=dict(os.environ, LC_ALL="C.UTF-8", NOREPEAT_KIND=kind,
                 NOREPEAT_SEED=str(seed), NOREPEAT_PROFILE=str(path)),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
    )
    (path / "result.log").write_text(result.stdout)
    queue = re.search(r"QUEUE kind=\w+ keys=(\d+) prefix=(\d)", result.stdout)
    tally = re.search(r"ATTEMPTS failures=(\d+) repeats_left=(\d+) game_turns=(\d+)", result.stdout)
    if result.returncode or not queue or not tally or "finished: 1/1 passed" not in result.stdout:
        raise RuntimeError(f"unexpected result in {path / 'result.log'}")
    return int(queue[1]), int(queue[2]), int(tally[1]), int(tally[3])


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
         "-I" + str(source / "src/tests"), str(ROOT / "tools/no-repeat-scenario.c"),
         *objects, "-lm", "-o", str(scenario)],
        check=True,
    )
    problems = 0
    for profile, (munchkin, lunal) in PROFILES.items():
        for kind in KINDS:
            turns_seen = []
            for seed in SEEDS:
                path = output / f"{profile}-{kind}-{seed}"
                path.mkdir()
                (path / "borg.txt").write_text(
                    "borg_munchkin_by_class = FALSE\n"
                    f"borg_munchkin_start = {str(munchkin).upper()}\n"
                    f"borg_lunal_mode = {str(lunal).upper()}\n"
                )
                keys, prefix, failures, turns = run_case(scenario, build, path, kind, seed)
                turns_seen.append(turns)
                if args.phase == "fixed":
                    good = prefix == 1 and keys == 5 and turns == 1
                else:
                    good = prefix == 0 and keys == 2
                if not good:
                    problems += 1
                print(f"{args.phase}/{profile}/{kind}/seed{seed}: keys={keys} "
                      f"prefix={prefix} failures={failures} game_turns={turns}"
                      f"{'' if good else '  UNEXPECTED'}", flush=True)
            if args.phase == "before" and sum(1 for t in turns_seen if t >= 2) < 2:
                problems += 1
                print(f"before/{profile}/{kind}: fewer than two seeds repeat; "
                      "the fixture cannot show the defect", flush=True)
    if problems:
        raise SystemExit(f"{problems} unexpected result(s)")


if __name__ == "__main__":
    main()
