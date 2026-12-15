#!/usr/bin/env python3
"""Check which monsters the Borg casts Crush at, in every mode profile and through the munchkin attack."""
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
# mode -> kind of case:
#   "defect":     Crush cannot kill the monster (hp at or above the limit):
#                 cast before, not after
#   "trade":      Crush would kill it, but the health bar rounds its hp to
#                 the limit or above: cast before (and it kills), not after
#   "kills":      cast, and the monster dies, in both builds
#   "control":    too tough to crush in both builds
#   "sweep":      hill giant; the chooser is asked at every hp from the
#                 maximum to 0.  Before: Crush is chosen above the limit too.
#                 After: only below it.
#   "sweep-big":  Eog golem, more than ten times the limit.  Before: as the
#                 giant.  After: never.
# The munchkin cases ask borg_munchkin_mage() with munchkin mode on, as a
# level-11 Necromancer on a staircase; they run under every profile setting
# and the rows do not depend on it.
MODES = {
    "ranged-band": "defect",
    "melee-band": "defect",
    "late-band": "trade",
    "below-band": "kills",
    "ranged-below": "kills",
    "ranged-full": "control",
    "melee-full": "control",
    "sweep": "sweep",
    "sweep-big": "sweep-big",
    "munchkin-band": "defect",
    "munchkin-below": "kills",
}
SWEEPS = ("sweep", "sweep-big")
CHANGING = ("defect", "trade", "sweep", "sweep-big")


def run_case(scenario, build, path, mode):
    result = subprocess.run(
        [str(scenario), "-v"], cwd=build / "game", timeout=120,
        env=dict(os.environ, LC_ALL="C.UTF-8", CRUSHINJ_MODE=mode,
                 CRUSHINJ_PROFILE=str(path)),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
    )
    (path / "result.log").write_text(result.stdout)
    summary = re.findall(r"^.* finished: (\d)/1 passed$", result.stdout, re.M)
    outcome = re.search(r"^OUTCOME (.*)$", result.stdout, re.M)
    if not outcome or len(summary) != 1 or "SETUPFAIL" in result.stdout:
        raise RuntimeError(f"unexpected result in {path / 'result.log'}")
    row = {k: int(v) for k, v in re.findall(r"(\w+)=(-?\d+)", outcome[1])}
    row["passed"] = summary[0] == "1"
    sweep = re.search(r"SWEEP race=.* limit=(\d+) ", result.stdout)
    if sweep:
        row["limit"] = int(sweep[1])
        return row
    engine = re.search(r"ENGINE spell=(\S+) cast=(\d) monster_alive=(\d) "
                       r"monster_hp=(-?\d+)->(-?\d+)", result.stdout)
    if not engine:
        raise RuntimeError(f"no engine line in {path / 'result.log'}")
    row.update({"spell": engine[1], "hp_before": int(engine[4]), "hp_after": int(engine[5])})
    return row


def expected(kind, phase):
    """Rows a case must show: (casts Crush, monster stays alive, loses HP, danger cleared)."""
    if kind == "defect":
        return (1, 1, True, True) if phase == "before" else (0, 1, False, False)
    if kind == "trade":
        return (1, 0, True, True) if phase == "before" else (0, 1, False, False)
    if kind == "kills":
        return 1, 0, True, True
    return 0, 1, False, False


def sweep_ok(kind, phase, row):
    """Crush is chosen at a contiguous run of hp from 0 up to a top."""
    top, low, count = row["sweep_crush_hp_max"], row["sweep_crush_hp_min"], row["sweep_crush_hp_count"]
    if count == 0:
        return phase == "fixed" and top == -1 and low == -1
    if not (low == 0 and count == top - low + 1):
        return False
    if phase == "before":
        return top >= row["limit"]                      # chosen where it cannot kill
    return kind == "sweep" and top < row["limit"]       # chosen only where it kills


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=ROOT / "build/native")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--phase", choices=("before", "fixed"), default="fixed")
    parser.add_argument("--compare-with", type=Path,
                        help="output directory of the other phase; the logs of every case "
                             "that does not change between the builds must be byte-identical")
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
         "-I" + str(source / "src/tests"), str(ROOT / "tools/crush-injury-scenario.c"),
         *objects, "-lm", "-o", str(scenario)],
        check=True,
    )
    problems = 0
    for profile, (munchkin, lunal) in PROFILES.items():
        for mode, kind in MODES.items():
            path = output / f"{profile}-{mode}"
            path.mkdir()
            (path / "borg.txt").write_text(
                "borg_munchkin_by_class = FALSE\n"
                f"borg_munchkin_start = {str(munchkin).upper()}\n"
                f"borg_lunal_mode = {str(lunal).upper()}\n"
            )
            row = run_case(scenario, build, path, mode)
            line = f"{args.phase}/{profile}/{mode}: "
            if kind in SWEEPS:
                good = sweep_ok(kind, args.phase, row) and row["passed"] == (args.phase == "fixed")
                line += (f"crush at hp {row['sweep_crush_hp_min']}..{row['sweep_crush_hp_max']} "
                         f"({row['sweep_crush_hp_count']} of {row['sweep_hp_values']} values, "
                         f"limit {row['limit']})")
            else:
                cast, stays_alive, loses_hp, cleared = expected(kind, args.phase)
                good = (
                    row["cast_crush"] == cast
                    and row["monster_alive"] == (1 if stays_alive else 0)
                    and (row["player_hp_lost"] > 0) == loses_hp
                    and (row["with_crush"] == 0) == cleared
                    and row["with_crush"] <= row["without_crush"]
                    and row["passed"] == (kind not in CHANGING or args.phase == "fixed")
                    and (not stays_alive or row["hp_after"] == row["hp_before"])
                    and row["spell"] == ("Crush" if cast else "-")
                )
                line += (f"crush={row['cast_crush']} alive={row['monster_alive']} "
                         f"hp_lost={row['player_hp_lost']} "
                         f"danger={row['without_crush']}->{row['with_crush']}")
            label = ("defect case" if kind == "defect" else "trade case" if kind == "trade"
                     else "sweep" if kind in SWEEPS else "control")
            problems += not good
            print(line + f" ({label}){'' if good else '  UNEXPECTED'}", flush=True)
    if args.compare_with:
        other = args.compare_with.resolve()
        for profile in PROFILES:
            for mode, kind in MODES.items():
                if kind in CHANGING:
                    continue
                name = f"{profile}-{mode}/result.log"
                if (output / name).read_bytes() != (other / name).read_bytes():
                    problems += 1
                    print(f"control differs between phases: {profile}/{mode}", flush=True)
    if problems:
        raise SystemExit(f"{problems} unexpected result(s)")


if __name__ == "__main__":
    main()
