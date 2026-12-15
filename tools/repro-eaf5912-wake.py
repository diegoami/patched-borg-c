#!/usr/bin/env python3
"""Reproduce Finding A of docs/review/AUDIT-87994255-BORG.md on official Angband.

Finding A: official commit eaf5912fd defines kill->power = kill->cur_hp + 1
but leaves nine `d <= kill->power` tests in src/borg/borg-fight-attack.c
unchanged (it converts a tenth, in borg_attack_aux_leap_into_battle()). With
power now "damage needed to kill", `d <= kill->power` treats a hit that
kills as one that does not.

Three trees of angband/angband are exported, built and measured:
  before   57ec343de   (before eaf5912fd)
  after    87994255b   (contains eaf5912fd)
  fixed    87994255b with the nine tests changed to `d <= kill->cur_hp`
The commits must be in the local repository (git fetch angband master).

Expected readings, before / after / fixed (the slay readings are the
fixture's auto, without and with values):
  slay/nonanimal (docs/audit/c-reports/slay, unchanged)   19/19/19, 10/10/10, 19/19/19
  slay/animal    (its control)                            20/17/20, 22/17/22, 22/17/22
  eaf5912-wake awake  (tools/eaf5912-wake-scenario.c)     19, 10, 19
  eaf5912-wake sleeping                                   15,  0, 15
The slay fixture's own contract passes on all three trees, because each of
its readings is equal across the three values; so it corroborates by value
only. The wake observer is the fail-before/pass-after evidence: its
contract fails on `after` and passes on `before` and `fixed`.

This repository's product does not contain the defect: eaf5912fd is not
taken (carry 0148 is kept, consumer #558).
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BEFORE = "57ec343debeb743092e1b58de48eaeb1255268b0"
AFTER = "87994255bc60265f8176d23d2da5ed655e7a6c3d"
TREES = ("before", "after", "fixed")
UNCONVERTED = "d <= kill->power"
CONVERTED = "d <= kill->cur_hp"
# fixture / mode -> for each tree, the OUTCOME values and whether the
# fixture's own contract passes
EXPECT = {
    "slay/nonanimal": (((19, 19, 19), True), ((10, 10, 10), True), ((19, 19, 19), True)),
    "slay/animal": (((20, 17, 20), True), ((22, 17, 22), True), ((22, 17, 22), True)),
    "eaf5912-wake/awake": (((19,), True), ((10,), False), ((19,), True)),
    "eaf5912-wake/sleeping": (((15,), True), ((0,), False), ((15,), True)),
}


def run(command, log, cwd=None, env=None, check=True, capture=False):
    with open(log, "a") as saved:
        saved.write("$ " + " ".join(map(str, command)) + "\n")
        saved.flush()
        result = subprocess.run(list(map(str, command)), cwd=cwd, env=env, stdout=saved if not capture
                                else subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if check and result.returncode:
        raise SystemExit(f"exit {result.returncode}: {' '.join(map(str, command))[:90]} (see {log})")
    return result.stdout if capture else ""


def tree_path(output, tree):
    return output / tree


def prepare(tree, output, log):
    """Export the official commit; for `fixed`, convert the nine tests."""
    dest = tree_path(output, tree)
    dest.mkdir()
    commit = BEFORE if tree == "before" else AFTER
    archive = subprocess.run(["git", "archive", "--format=tar", commit], cwd=ROOT, check=True,
                             capture_output=True).stdout
    tar = dest.parent / f"{tree}.tar"
    tar.write_bytes(archive)
    run(["tar", "-x", "-f", tar, "-C", dest], log)
    tar.unlink()
    if tree == "fixed":
        source = dest / "src/borg/borg-fight-attack.c"
        text = source.read_text()
        if text.count(UNCONVERTED) != 9:
            raise SystemExit(f"expected nine `{UNCONVERTED}` tests in {commit}, found {text.count(UNCONVERTED)}")
        source.write_text(text.replace(UNCONVERTED, CONVERTED))
        shutil.copyfile(ROOT / "docs/audit/c-reports/slay/scenario.c", output / "slay-scenario.c")


def build(tree, output, jobs):
    dest, log = tree_path(output, tree), output / f"{tree}.log"
    build_dir = dest / "build"
    flags = ["-DSUPPORT_BORG=ON", "-DSUPPORT_TEST_FRONTEND=ON", "-DSUPPORT_X11_FRONTEND=ON"]
    print(f"[{tree}] building {BEFORE if tree == 'before' else AFTER}{' + nine conversions' if tree == 'fixed' else ''}", flush=True)
    run(["cmake", "-S", dest, "-B", build_dir, *flags], log)
    run(["cmake", "--build", build_dir, "--parallel", jobs], log)
    run(["cmake", "--build", build_dir, "--target", "alltests", "--parallel", jobs], log)
    return build_dir


def link(build_dir, source, binary, log):
    objects = [str(p) for lib in ("OurCoreLib", "OurUnitTestLib")
               for p in sorted((build_dir / "CMakeFiles" / f"{lib}.dir").rglob("*.o"))]
    if len(objects) < 150:
        raise SystemExit(f"missing build objects in {build_dir}")
    run(["cc", "-g", "-DALLOW_BORG", f"-I{build_dir.parent / 'src'}", f"-I{build_dir.parent / 'src/tests'}",
         source, *objects, "-lm", "-o", binary], log)


def measure(binary, build_dir, profile, env, log):
    env = dict(os.environ, LC_ALL="C.UTF-8", **{k: str(v) for k, v in env.items()})
    result = subprocess.run([str(binary), "-v"], cwd=build_dir / "game", env=env, stdin=subprocess.DEVNULL,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=300)
    Path(log).write_text(result.stdout)
    clean = re.sub(r"\x1b\[[0-9;]*m", "", result.stdout)
    finished = re.findall(r"^.* finished: (\d)/1 passed$", clean, re.M)
    outcome = re.search(r"^OUTCOME (.*)$", clean, re.M)
    if not outcome or len(finished) != 1 or "SETUPFAIL" in clean:
        raise SystemExit(f"unexpected result, see {log}")
    return tuple(int(v) for v in re.findall(r"=(-?\d+)", outcome[1])), finished[0] == "1"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--output", type=Path, required=True, help="new directory for the three trees and logs")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True)        # must not exist: nothing is reused from an earlier run
    log = output / "commands.log"
    log.write_text("")

    for tree in TREES:
        prepare(tree, output, log)
    for tree in TREES:
        build_dir = build(tree, output, args.jobs)
        link(build_dir, output / "slay-scenario.c" if tree == "fixed" else ROOT / "docs/audit/c-reports/slay/scenario.c",
             output / f"{tree}-slay", log)
        link(build_dir, ROOT / "tools/eaf5912-wake-scenario.c", output / f"{tree}-wake", log)

    rows = {name: [] for name in EXPECT}
    for tree in TREES:
        build_dir = tree_path(output, tree) / "build"
        for fixture, binary, tag, modes, borg in (
                ("slay", output / f"{tree}-slay", "S239", ("nonanimal", "animal"),
                 ROOT / "docs/audit/c-reports/slay/profile/borg.txt"),
                ("eaf5912-wake", output / f"{tree}-wake", "WAKE", ("awake", "sleeping"), None)):
            for mode in modes:
                profile = output / "profiles" / f"{tree}-{fixture}-{mode}"
                profile.mkdir(parents=True)
                if borg:
                    shutil.copyfile(borg, profile / "borg.txt")
                else:
                    (profile / "borg.txt").write_text("")    # defaults
                values, passed = measure(binary, build_dir, profile, {f"{tag}_PROFILE": profile, f"{tag}_MODE": mode},
                                          output / f"{tree}-{fixture}-{mode}.log")
                rows[f"{fixture}/{mode}"].append((values, passed))

    print(f"{'fixture / mode':<24} {'before 57ec343de':>22} {'after 87994255b':>22} {'after + 9 conversions':>26}")
    problems = 0
    for name, expect in EXPECT.items():
        cells = []
        for tree, (values, passed), (want, want_pass) in zip(TREES, rows[name], expect):
            reading = "/".join(map(str, values))
            cells.append(f"{reading:>16} ({int(passed)}/1)")
            if values != want or passed != want_pass:
                problems += 1
        print(f"{name:<24} {cells[0]:>22} {cells[1]:>22} {cells[2]:>26}")
    print("readings are the fixture's OUTCOME values; (n/1) is its own contract")
    if problems:
        raise SystemExit(f"{problems} reading(s) differ from the expected table")
    return 0


if __name__ == "__main__":
    sys.exit(main())
