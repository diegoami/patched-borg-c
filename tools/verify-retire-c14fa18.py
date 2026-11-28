#!/usr/bin/env python3
"""Run the unchanged stair and reincarnation scenarios across mode profiles."""
import argparse
from pathlib import Path
import re
import runpy
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
PRE_IMPORT = "a2698c30625f3237fb20ee70e7729db6a0b91c1b"
FIXTURES = (
    ("stairphase-34", "borg-escape", "e06a84ce4a727df556de0a1e991b12198d458966",
     ("upstair", "antisummon")),
    ("rebirthkey-52", "borg-reincarnate", "374cea77bf134ee73020a3e4ddda2c2b3631cfb9",
     ("race8", "class8", "race7")),
)


def compile_overlay(out, module, phase, commit):
    source = out / f"{module}-{phase}.c"
    code = subprocess.check_output(
        ["git", "show", f"{commit}:src/borg/{module}.c"], cwd=ROOT,
    )
    # The upstream import renamed this function. Match the remaining objects
    # without changing the historical implementation under test.
    source.write_bytes(code.replace(b"borg_caution_phase", b"borg_safe_to_phase"))
    target = out / f"{module}-{phase}.o"
    subprocess.run(
        ["cc", "-g", "-DALLOW_BORG", "-I" + str(ROOT / "src"),
         "-I" + str(ROOT / "src/borg"), "-c", str(source), "-o", str(target)],
        check=True,
    )
    return target


def verify_rows(suite, modes, defect_modes, overrides, reports):
    for mode in modes:
        before = reports["before"][mode]["outcome"]
        carry = reports["carry"][mode]["outcome"]
        after = reports["after"][mode]["outcome"]
        changes = overrides.get(mode, {})
        if not carry or after != dict(carry, **changes):
            raise ValueError(f"{suite}/{mode}: carried and upstream outcomes differ: {carry}, {after}")
        if mode not in defect_modes:
            if not before or after != dict(before, **changes):
                raise ValueError(f"{suite}/{mode}: negative control differs: {before}, {after}")
        elif suite == "rebirthkey-52":
            if not before or before["right_character"] != 0:
                raise ValueError(f"{suite}/{mode}: wrong-character witness missing: {before}")
        elif not before or before["scroll_read_on_new_level"] != 1:
            raise ValueError(f"{suite}/{mode}: stale escape command witness missing: {before}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=ROOT / "build/native")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    build, out = args.build.resolve(), args.output.resolve()
    out.mkdir(parents=True)

    matrix = runpy.run_path(str(ROOT / "tools/regression-matrix.py"))
    profiles = runpy.run_path(str(ROOT / "tools/verify-backup-ring.py"))["PROFILES"]
    objects = [
        obj for library in ("OurCoreLib", "OurUnitTestLib")
        for obj in sorted((build / "CMakeFiles" / (library + ".dir")).rglob("*.o"))
    ]
    if len(objects) < 150:
        raise ValueError(f"Build objects missing in {build}")

    for suite, module, before, defect_modes in FIXTURES:
        _, rel, tag, modes, opts = next(group for group in matrix["GROUPS"] if group[0] == suite)
        baseline = ROOT / rel
        without = [obj for obj in objects if obj.name != module + ".c.o"]
        phases = {
            "before": without + [compile_overlay(out, module, "before", before)],
            "carry": without + [compile_overlay(out, module, "carry", PRE_IMPORT)],
            "after": objects,
        }
        original = (baseline / "profile/borg.txt").read_text()
        original = re.sub(r"(?m)^borg_(?:munchkin_start|munchkin_by_class|lunal_mode)\s*=.*\n",
                          "", original)
        for profile, (munchkin, lunal) in profiles.items():
            settings = (original + "\n"
                        f"borg_munchkin_start = {str(munchkin).upper()}\n"
                        "borg_munchkin_by_class = FALSE\n"
                        f"borg_lunal_mode = {str(lunal).upper()}\n")
            reports = {}
            for phase, core in phases.items():
                dest = out / suite / profile / phase
                (dest / "profile").mkdir(parents=True)
                shutil.copy2(baseline / "scenario.c", dest)
                (dest / "profile/borg.txt").write_text(settings)
                report = matrix["run_group"](
                    suite, tag, modes, dest, core,
                    {"fail": defect_modes if phase == "before" else (),
                     "fail_reason": "original Borg behavior"}, build,
                )
                if any(not case["ok"] or case["exit"] for case in report.values()):
                    raise ValueError(f"{suite}/{profile}/{phase}: check logs at {dest}")
                reports[phase] = report
            verify_rows(suite, modes, defect_modes, opts.get("rows_override", {}), reports)
            print(f"{suite}/{profile}: five before/carry/after rows verified", flush=True)


if __name__ == "__main__":
    main()
