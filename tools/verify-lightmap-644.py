#!/usr/bin/env python3
"""Compare source644 saved cases and personal-light geometry on native builds."""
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
KIT = "6246e51aee0adf9fa2fa144d0127b560fce81f3a"
GEOMETRY = ("torch", "lantern", "edge", "bright", "wall", "unlight", "capacity")
LIVE = ("live-bounce", "live-bounce-lit", "play-bounce")


def geometry(build, mount, directory):
    binary = mount(build, "geometry", ROOT / "tools/lightmap-geometry-scenario.c", directory)
    for mode in GEOMETRY:
        log = subprocess.check_output(
            [str(binary), "-v"], cwd=build / "game", text=True,
            env=dict(os.environ, LC_ALL="C.UTF-8", LIGHTMAP_GEOMETRY=mode),
        )
        (directory / f"geometry-{mode}.log").write_text(log)
        if not re.search(r"differences=0 center_first=1", log) or "finished: 1/1 passed" not in log:
            raise ValueError(f"Geometry failed in {directory}/geometry-{mode}.log")
        print(f"geometry/{mode}: pass", flush=True)


def unchanged_live(profile, case):
    return case == "live-bounce-lit" or (
        case in LIVE and profile in ("source", "unrestricted", "munchkin")
    )


def expected_patterns(profile, phase, case, original):
    if unchanged_live(profile, case):
        return 1, (r"^STATE live .* died=0 killer=- ", r"^OUTCOME died=0 left=1$")
    if case == "lure" and phase == "base" and profile in ("source", "unrestricted", "munchkin"):
        patterns = tuple(
            pattern.replace("Flowing toward up-stairs", "Flowing toward stairs")
            for pattern in original["matches"]
        )
        return original["passed"], patterns
    return original["passed"], original["matches"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--before-build", type=Path, required=True)
    parser.add_argument("--after-build", type=Path, default=ROOT / "build/native")
    parser.add_argument("--scenarios", type=Path, required=True)
    parser.add_argument("--source-tracker", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    before, after, out = args.before_build.resolve(), args.after_build.resolve(), args.output.resolve()
    out.mkdir(parents=True)
    helpers = runpy.run_path(str(ROOT / "tools/verify-killpower-662.py"))
    mount, observe, make_profile = (helpers[key] for key in ("mount_build", "observe", "make_profile"))

    for name in ("scenario.json", "savegen.c", "saveplay.c"):
        (out / name).write_bytes(helpers["git_show"](args.scenarios, KIT, f"lightmap-644/{name}"))
    manifest = json.loads((out / "scenario.json").read_text())
    config = subprocess.check_output(
        ["git", "-C", str(args.source_tracker), "show", manifest["borg_config"]],
    )
    geometry(after, mount, out)
    generated = make_profile(out / "generated", config)
    generator = mount(before, "savegen", out / "savegen.c", out)
    for mode, case in manifest["cases"].items():
        log = observe(before, generator, generated, mode, case["save"], out / f"generate-{mode}.log")
        if "finished: 1/1 passed" not in log:
            raise ValueError(f"Save generation failed for {mode}")

    builds = {"base": before, "fix": after}
    bins = {label: mount(build, "saveplay-" + label, out / "saveplay.c", out)
            for label, build in builds.items()}
    profiles = runpy.run_path(str(ROOT / "tools/verify-backup-ring.py"))["PROFILES"]
    stripped = re.sub(rb"(?m)^borg_(?:munchkin_start|munchkin_by_class|lunal_mode|self_lunal)\s*=.*\n",
                      b"", config)
    configs = {"source": config}
    for profile, (munchkin, lunal) in profiles.items():
        configs[profile] = stripped + (
            f"\nborg_munchkin_start = {str(munchkin).upper()}\n"
            "borg_munchkin_by_class = FALSE\n"
            f"borg_lunal_mode = {str(lunal).upper()}\n"
            "borg_self_lunal = FALSE\n"
        ).encode()

    errors = []
    for profile, settings in configs.items():
        for mode, case in manifest["cases"].items():
            name = case["save"]
            original = generated / "save" / name
            digest = hashlib.sha256(original.read_bytes()).digest()
            logs = {}
            for label, build in builds.items():
                directory = make_profile(out / profile / mode / label, settings)
                save = directory / "save" / name
                shutil.copyfile(original, save)
                path = directory / "result.log"
                log = observe(build, bins[label], directory, mode, name, path)
                logs[label] = log
                passed, patterns = expected_patterns(profile, label, mode, case["expect"][label])
                ok = (
                    re.findall(r"^.* finished: (\d+)/1 passed$", log, re.M) == [str(passed)]
                    and all(re.search(pattern, log, re.M) for pattern in patterns)
                    and hashlib.sha256(save.read_bytes()).digest() == digest
                    and re.search(r"^LOADED ", log, re.M)
                )
                if not ok:
                    errors.append(str(path))
                print(f"{profile}/{label}/{mode}: {'OK' if ok else 'MISMATCH'}", flush=True)
            if (unchanged_live(profile, mode) or mode == "stay") and logs["base"] != logs["fix"]:
                errors.append(f"{profile}/{mode}: matched control or live trace differs")
    if errors:
        raise ValueError("\n".join(errors))


if __name__ == "__main__":
    main()
