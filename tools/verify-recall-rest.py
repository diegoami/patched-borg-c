#!/usr/bin/env python3
"""Check that the Recall wait does not rest over poison or a cut, in every mode profile."""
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
# mode -> (rest before, rest after, is a defect case)
MODES = {
    "poison-calm": (1, 0, True),
    "poison-fleeing": (1, 0, True),
    "cut-calm": (1, 0, True),
    "cut-fleeing": (1, 0, True),
    "healthy-calm": (1, 1, False),
    "healthy-fleeing": (1, 1, False),
    "cure-poison-fleeing": (0, 0, False),
    "danger-poison-fleeing": (0, 0, False),
}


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
         "-I" + str(source / "src/tests"), str(ROOT / "tools/recall-rest-scenario.c"),
         *objects, "-lm", "-o", str(scenario)],
        check=True,
    )
    failures = 0
    for profile, (munchkin, lunal) in PROFILES.items():
        for mode, (before, after, defect) in MODES.items():
            path = output / f"{profile}-{mode}"
            path.mkdir()
            (path / "borg.txt").write_text(
                "borg_munchkin_by_class = FALSE\n"
                f"borg_munchkin_start = {str(munchkin).upper()}\n"
                f"borg_lunal_mode = {str(lunal).upper()}\n"
            )
            result = subprocess.run(
                [str(scenario), "-v"], cwd=build / "game", timeout=60,
                env=dict(os.environ, LC_ALL="C.UTF-8", RECALLREST_MODE=mode,
                         RECALLREST_PROFILE=str(path)),
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
            )
            log = result.stdout
            (path / "result.log").write_text(log)
            want = before if args.phase == "before" else after
            found = re.search(r"OUTCOME rest=(\d) heal=(\d)", log)
            expected_pass = want == after
            line = f"{args.phase}/{profile}/{mode}"
            if (not found or int(found[1]) != want
                    or f"finished: {int(expected_pass)}/1 passed" not in log
                    or "SETUPFAIL" in log):
                failures += 1
                print(f"{line}: UNEXPECTED see {path / 'result.log'}", flush=True)
            else:
                print(f"{line}: rest={found[1]} heal={found[2]} "
                      f"{'(defect case)' if defect else '(control)'}", flush=True)
    if failures:
        raise SystemExit(f"{failures} unexpected result(s)")


if __name__ == "__main__":
    main()
