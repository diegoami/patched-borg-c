#!/usr/bin/env python3
"""Run the unchanged source kits of the 2026-12-24 batch on two native builds.

Each kit's scenario.c is read from its pinned evidence commit, linked against
the build's own objects and run once per mode, with the product's borg.txt and
with four explicit mode profiles.  "before" is the product without the carry
under test, "after" is the product with it.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import runpy
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ANSI = re.compile(r"\x1b\[[0-9;]*m")

# name: (evidence commit, environment tag, modes, modes that fail before)
KITS = {
    "cavemsg-704": ("f2907a571ed42524042b8a5612d920ec18618eb1", "FIX",
                    "spider lizard orc bear ogre troll wolf quake",
                    "spider lizard orc bear ogre troll"),
    "youpain-647": ("fbb973421ddf6fbdcd0aa1ea21e00f1afa882f78", "FIX",
                    # already corrected here by carry 0154
                    "stun confused held monster hurt", ""),
    "speedflag-646": ("b8b07f4f286d061763b9f1bc6e0282868bb09267", "FIX",
                      "fast sprint terror stone slow lasting message",
                      "fast sprint terror stone slow"),
    "groupmsg-649": ("af89cd74c29c3ecda2e20b2a81fd3e12678f3689", "FIX",
                     "die dark derived stun unseen one",
                     "die dark derived stun unseen"),
    "staledive-655": ("3a57bef16421eaf223ad0870786b9b82a977189b", "FIX",
                      "lowfood hungry unprepared fit noup flee scary danger",
                      "lowfood hungry unprepared"),
    "darkvein-652": ("86690a410fac2cd656d1f1c2b4a03ec4d6da1112", "FIX",
                     "vein clean rubble mine vault vaultmagma",
                     "vein vaultmagma"),
    "rubbleview-654": ("cbab98cbd3ec543be660e20898b91004469f848e", "FIX",
                       "view project viewfloor viewwall projectfloor "
                       "projectwall danger dangerat", "view project danger"),
    "beamrubble-653": ("b162b0b3a2e41bdfc5d290633458944eb0a8347c", "FIX",
                       "rubble open wall", "rubble"),
    "litroom-658": ("b683df96be8d2b4e4cc18ac3d32ed09f33f1883e", "FIX",
                    "litroom darkroom corridor", "litroom darkroom"),
    "restwalk-650": ("44cf3f3e3b4ee5b7e5f4286ca3c563bad16d0560", "FIX",
                     "uneasy refuge safe rod hurt", "uneasy hurt"),
    "necrosight-692": ("8f58b967573a9c1754ff555699dc368fd15cbf9e", "NS692",
                       # faillit and failoff already pass here with carry 0099
                       "sweep gone fail faillit failoff torch gonetorch frontier known",
                       "sweep gone frontier"),
    "killspeed-663": ("6d2c69f1790d917b3359f748dc5826c29b1faabb", "MP663",
                      "hasted_new hasted_refresh slowed persists_offscreen "
                      "plain expired",
                      "hasted_new hasted_refresh slowed persists_offscreen"),
    "lantern-657": ("13ba2ecdab2ffe0a40ef2ea72b742917774605a7", "LTN657",
                    "torchpref no_false_need fueledlantern spentlantern_oil "
                    "torchonly", "torchpref no_false_need"),
    "statcurse-645": ("b76ab4e30fa36eb4c4de0e1a850733b41f96c817", "SC645",
                      "plain weak weak_clum sickly dull",
                      "weak weak_clum sickly dull"),
    "veinmode-280": ("7129434494a5be14a12fcf87087a2eb38bef9961", "V280",
                     "mixed magma-only capable", "mixed"),
    "sellrefused-713": ("134222314a6c02cbbf4449271d1e32dc9130501a", "FIX",
                        # the amulet is already priced right here; see
                        # tools/sell-refused-sweep.c for what still changes
                        "inertia dagger spear", ""),
    "swapweight-714": ("146ad3c35acc98fccb61447a71fc174669395d07", "FIX",
                       "loaded stack light", "loaded stack"),
    "corridorrest-715": ("0d291b67e849327bf797721b6c3fc86a1086a0e4", "FIX",
                         "adjacent distant asleep", "adjacent"),
    "desperatestair-716": ("3cad40972a737edca8f7dd805a284c143eeb7581", "FIX",
                           "danger down later calm", "danger down"),
    "ownfoe-721": ("ff66a9c9a26e53e552b8ceadae13284fdb8fba33", "FIX",
                   "under elsewhere visible", "under"),
}

# The Borg skips these checks on purpose in Lunal mode, so the outcome is the
# same in both phases: borg_flow_recover() returns at once, and the dive gate
# does not ask borg_prepared().
LUNAL = ("unrestricted", "lunal")
EXEMPT = {
    ("restwalk-650", "uneasy"): True,
    ("restwalk-650", "refuge"): False,
    ("restwalk-650", "rod"): False,
    ("restwalk-650", "hurt"): True,
    ("staledive-655", "lowfood"): False,
    ("staledive-655", "unprepared"): False,
}


def profiles(config):
    stripped = re.sub(
        rb"(?m)^borg_(?:munchkin_start|munchkin_by_class|lunal_mode|self_lunal)\s*=.*\n",
        b"", config)
    result = {"product": config}
    table = runpy.run_path(str(ROOT / "tools/verify-backup-ring.py"))["PROFILES"]
    for name, (munchkin, lunal) in table.items():
        result[name] = stripped + (
            f"\nborg_munchkin_start = {str(munchkin).upper()}\n"
            "borg_munchkin_by_class = FALSE\n"
            f"borg_lunal_mode = {str(lunal).upper()}\n"
            "borg_self_lunal = FALSE\n").encode()
    return result


def link(build, source, binary):
    """Link a scenario, leaving out any object whose .c file it includes."""
    cache = (build / "CMakeCache.txt").read_text()
    tree = Path(re.search(r"^CMAKE_HOME_DIRECTORY:INTERNAL=(.+)$", cache, re.M)[1])
    included = {Path(name).name + ".o" for name in
                re.findall(r'#include "([^"]+\.c)"', source.read_text())}
    objects = [str(obj) for lib in ("OurCoreLib", "OurUnitTestLib")
               for obj in sorted((build / "CMakeFiles" / (lib + ".dir")).rglob("*.o"))
               if obj.name not in included]
    if len(objects) < 150:
        raise SystemExit(f"Missing build objects in {build}")
    result = subprocess.run(
        ["cc", "-g", "-DALLOW_BORG", f"-I{tree / 'src'}", f"-I{tree / 'src/tests'}",
         str(source), *objects, "-lm", "-o", str(binary)],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if result.returncode:
        raise SystemExit(f"Cannot link {source}:\n{result.stdout[-2000:]}")
    return binary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-tracker", type=Path, default=ROOT)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--phase", choices=("before", "after"), required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--kit", action="append", choices=sorted(KITS))
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    out, build = args.output.resolve(), args.build.resolve()
    out.mkdir(parents=True, exist_ok=True)
    configs = profiles((ROOT / "src/borg/borg.txt").read_bytes())
    for name, config in configs.items():
        (out / "profile" / name).mkdir(parents=True, exist_ok=True)
        (out / "profile" / name / "borg.txt").write_bytes(config)

    jobs = []
    for kit in args.kit or KITS:
        pin, tag, modes, fails = KITS[kit]
        target = out / kit
        target.mkdir(exist_ok=True)
        (target / "scenario.c").write_bytes(subprocess.check_output(
            ["git", "-C", str(args.source_tracker), "show",
             f"{pin}:docs/audit/c-reports/{kit}/scenario.c"]))
        binary = link(build, target / "scenario.c", target / f"scenario-{args.phase}")
        jobs += [(kit, tag, mode, profile, binary, mode in fails.split())
                 for mode in modes.split() for profile in configs]

    def run(job):
        kit, tag, mode, profile, binary, fails_before = job
        env = dict(os.environ, LC_ALL="C.UTF-8", **{
            f"{tag}_PROFILE": str(out / "profile" / profile), f"{tag}_MODE": mode})
        process = subprocess.run(
            [str(binary), "-v"], cwd=build / "game", env=env, timeout=120,
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        text = ANSI.sub("", process.stdout.decode(errors="replace"))
        (out / kit / f"{args.phase}-{mode}-{profile}.log").write_text(text)
        rows = re.findall(r"((?:OUTCOME|SUMMARY|SETUP).*)", text)
        passed = "finished: 1/1 passed" in text
        expected = args.phase == "after" or not fails_before
        if profile in LUNAL:
            expected = EXEMPT.get((kit, mode), expected)
        return {"kit": kit, "mode": mode, "profile": profile,
                "exit": process.returncode, "passed": passed, "rows": rows,
                "expected": expected}

    with ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(run, jobs))
    (out / f"{args.phase}.json").write_text(json.dumps(results, indent=1) + "\n")
    bad = [r for r in results if r["passed"] != r["expected"] or r["exit"] < 0]
    for r in bad:
        print("UNEXPECTED", r["kit"], r["mode"], r["profile"], "passed", r["passed"],
              "exit", r["exit"], (r["rows"] or ["no outcome"])[-1][:200])
    print(f"{args.phase}: {len(results)} cases, {len(bad)} unexpected")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
