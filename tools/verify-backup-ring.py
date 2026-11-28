#!/usr/bin/env python3
"""Check the emergency ring swap against all ring layouts and mode profiles."""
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
LAYOUTS = ("both", "left", "right")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=ROOT / "build/native")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--phase", choices=("before", "upstream", "fixed"), default="fixed")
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
         "-I" + str(source / "src/tests"), str(ROOT / "tools/backup-ring-scenario.c"),
         *objects, "-lm", "-o", str(scenario)],
        check=True,
    )

    for profile, (munchkin, lunal) in PROFILES.items():
        for layout in LAYOUTS:
            both = layout == "both"
            path = output / f"{profile}-{layout}"
            path.mkdir()
            (path / "borg.txt").write_text(
                f"borg_munchkin_by_class = FALSE\n"
                f"borg_munchkin_start = {str(munchkin).upper()}\n"
                f"borg_lunal_mode = {str(lunal).upper()}\n"
                "borg_uses_swaps = TRUE\n"
            )
            result = subprocess.run(
                [str(scenario), "-v"], cwd=build / "game", timeout=30,
                env=dict(os.environ, LC_ALL="C.UTF-8", BACKUP_RING_LAYOUT=layout,
                         BACKUP_RING_PROFILE=str(path)),
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            )
            log = result.stdout
            (path / "result.log").write_text(log)
            expected_pass = args.phase == "fixed" or (both == (args.phase == "upstream"))
            expected_keys = 2 if args.phase == "before" else 3 if both or args.phase == "upstream" else 2
            queue = (rf"QUEUE layout={layout} keys={expected_keys} selection=\d+ "
                     rf"munchkin={int(munchkin)} lunal={int(lunal)}")
            wield = "WIELD new=1 keep=1 pending=" + str(int(not expected_pass))
            if (result.returncode or not re.search(queue, log)
                    or f"finished: {int(expected_pass)}/1 passed" not in log
                    or ((expected_pass or not both) and wield not in log)):
                raise RuntimeError(f"{profile}/{layout}: unexpected result in {path / 'result.log'}")
            print(f"{args.phase}/{profile}/{layout}: {expected_keys} keys, "
                  f"{'passed' if expected_pass else 'expected failure'}", flush=True)


if __name__ == "__main__":
    main()
