#!/usr/bin/env python3
"""Run the pinned source662 saved scenarios on two consumer native builds."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SCENARIOS = "42292ec145c7a7c1b1358ef42a28c7369c84382e"


def git_show(repo, ref, path):
    return subprocess.check_output(["git", "-C", str(repo), "show", f"{ref}:{path}"])


def mount_build(build, phase, source, out):
    cache = (build / "CMakeCache.txt").read_text()
    include = Path(re.search(r"^CMAKE_HOME_DIRECTORY:INTERNAL=(.+)$", cache, re.M)[1])
    objects = [
        str(obj) for lib in ("OurCoreLib", "OurUnitTestLib")
        for obj in sorted((build / "CMakeFiles" / (lib + ".dir")).rglob("*.o"))
    ]
    if len(objects) < 150:
        raise ValueError(f"Missing build objects in {build}")
    binary = out / f"scenario-{phase}"
    subprocess.run(
        ["cc", "-g", "-DALLOW_BORG", "-I" + str(include / "src"),
         "-I" + str(include / "src/tests"), str(source), *objects, "-lm", "-o", str(binary)],
        check=True,
    )
    return binary


def observe(build, binary, profile, mode, name, log):
    env = dict(os.environ, LC_ALL="C.UTF-8", SCENARIO_PROFILE=str(profile),
               SCENARIO_MODE=mode, SCENARIO_SAVE=name)
    env.pop("KP_SEED", None)
    process = subprocess.run([str(binary), "-v"], cwd=build / "game", env=env,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             text=True, timeout=40)
    log.write_text(process.stdout)
    if process.returncode:
        raise ValueError(f"Scenario exited {process.returncode}. See {log}")
    return re.sub(r"\x1b\[[0-9;]*m", "", process.stdout)


def make_profile(directory, config):
    (directory / "save").mkdir(parents=True)
    (directory / "borg.txt").write_bytes(config)
    return directory


def product_expectation(profile, mode, phase, original):
    if phase == "base" and mode == "cross" and profile in ("source", "munchkin", "normal"):
        return {"passed": 0, "matches": (
            r"^TURN 2 x=11 flowed=1 keys=1 sequence=6$",
            r"^OUTCOME crossed=0 cast=0 x=11$",
        )}
    live_modes = ("live-cross", "live-cross-full", "live-cross-hp0", "play-cross")
    if profile in ("munchkin", "unrestricted") and mode in live_modes:
        # The existing munchkin route trades a gaze for a melee attack in
        # both builds. Verify the changed estimate even on this route.
        full = mode == "live-cross-full"
        hp_zero = mode == "live-cross-hp0"
        power = 13 if full else int(phase != "base" and not hp_zero)
        game_hp = 13 if full else int(not hp_zero)
        max_hp = 9 if hp_zero else 13
        commands, hp = (14, 1) if full else (9, 10)
        return {"passed": 1, "matches": (
            rf"KILLINFO .*maxhp={max_hp} game_hp={game_hp} borg_power={power} .*attack_cap={power * 2}$",
            r"The floating eye gazes at you\.",
            r"You hit the floating eye\.",
            rf"^STATE live cmds={commands} died=0 killer=- hp={hp} x=15 depth=5 eye_alive=0$",
            r"^OUTCOME died=0 paralyzed=0 eye_killed=1$",
        )}
    return original


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--before-build", type=Path, required=True)
    parser.add_argument("--after-build", type=Path, default=ROOT / "build/native")
    parser.add_argument("--scenarios", type=Path, required=True)
    parser.add_argument("--source-tracker", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--zero-cap", action="store_true",
                        help="compare the health-bar carry with the zero-HP scoring follow-up")
    args = parser.parse_args()
    before, after, out = args.before_build.resolve(), args.after_build.resolve(), args.output.resolve()
    out.mkdir(parents=True)
    kit = "killpower-662/"
    for name in ("scenario.json", "savegen.c", "saveplay.c"):
        (out / name).write_bytes(git_show(args.scenarios, SCENARIOS, kit + name))
    manifest = json.loads((out / "scenario.json").read_bytes())
    config = subprocess.check_output(
        ["git", "-C", str(args.source_tracker), "show", manifest["borg_config"]],
    )
    generator_dir = out / "savegen"
    generator_dir.mkdir()
    generator = mount_build(before, "savegen", out / "savegen.c", generator_dir)
    generated = make_profile(out / "generated", config)
    builds = {"fix": before, "zero": after} if args.zero_cap else {"base": before, "fix": after}
    binaries = {}
    for label, build in builds.items():
        dest = out / label
        dest.mkdir()
        binaries[label] = mount_build(build, "saveplay", out / "saveplay.c", dest)

    for mode, case in manifest["cases"].items():
        name = case["save"]
        log = out / f"generate-{mode}.log"
        text = observe(before, generator, generated, mode, name, log)
        if not re.search(r"^.* finished: 1/1 passed$", text, re.M):
            raise ValueError(f"Could not generate {name}, see {log}")

    profiles = runpy.run_path(str(ROOT / "tools/verify-backup-ring.py"))["PROFILES"]
    stripped = re.sub(rb"(?m)^borg_(?:munchkin_start|munchkin_by_class|lunal_mode|self_lunal)\s*=.*\n",
                      b"", config)
    configurations = {"source": config}
    for label, (munchkin, lunal) in profiles.items():
        configurations[label] = stripped + (
            f"\nborg_munchkin_start = {str(munchkin).upper()}\n"
            "borg_munchkin_by_class = FALSE\n"
            f"borg_lunal_mode = {str(lunal).upper()}\n"
            "borg_self_lunal = FALSE\n"
        ).encode()

    failures = []
    for profile, settings in configurations.items():
        texts = {}
        for mode, case in manifest["cases"].items():
            name = case["save"]
            original = generated / "save" / name
            digest = hashlib.sha256(original.read_bytes()).digest()
            for label, build in builds.items():
                directory = make_profile(out / profile / mode / label, settings)
                save = directory / "save" / name
                shutil.copyfile(original, save)
                log = directory / "result.log"
                text = observe(build, binaries[label], directory, mode, name, log)
                texts[label, mode] = text
                expect = product_expectation(profile, mode, label, case["expect"][label])
                counts = re.findall(r"^.* finished: (\d+)/1 passed$", text, re.M)
                missing = [pattern for pattern in expect["matches"]
                           if not re.search(pattern, text, re.M)]
                ok = (counts == [str(expect["passed"])] and re.search(r"^LOADED ", text, re.M)
                      and not missing and hashlib.sha256(save.read_bytes()).digest() == digest)
                if not ok:
                    failures.append(f"{profile}/{label}/{mode}: see {log}")
                print(f"{profile}/{label}/{mode}: {'OK' if ok else 'MISMATCH'}", flush=True)
        for first, second, mode in manifest["identical_logs"]:
            if first in builds and second in builds and texts[first, mode] != texts[second, mode]:
                failures.append(f"{profile}/{mode}: fixture control differs")
    if failures:
        raise ValueError("\n".join(failures))


if __name__ == "__main__":
    main()
