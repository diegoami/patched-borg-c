# Milestone 16 review map

[Evidence package](../measurement/IMPACT-MILESTONE16.md) ·
[Review issue #563](https://github.com/diegoami/patched-borg-c/issues/563)

Review the range from `4.2.6-impact-v15` to
`83e3827614c5812889e7fd79e1154f64352c7452`. The latter is the product
snapshot. Its last runtime change is `046d18d5450a657659b0f811c63dfa13fcd4feb2`.
The package records the implementer’s claims. The
[independent verdict is approve](https://github.com/diegoami/patched-borg-c/issues/563#issuecomment-7265884508).

## Source and ledger checks

1. Confirm the second parent of import merge `c5c6dba806066da18d3673664acb1f8d020ff32d`
   is official `c14fa18b0c94c29904ce834f243a5d2af1152935`. Inspect the
   escape merge, including the local distinction between delayed
   Deep Descent and immediate escape.
2. Check each of the five patch artifacts against the application and
   source commits in `patches/series.json`. The ring carry adds the
   two-occupied-slots guard. The light-map carry takes #660's geometry
   and adds sight and list bounds. Verify that #6872 and #660 use the
   same torch radius but differ at larger radii.
3. Check whether the two upstream replacements justify retiring
   `0100` and `0123`. Check that radius-two east and west floor coverage
   survives the local supersession of `0081`. The `0081` tracking issue
   keeps its upstream lifecycle.

```sh
git clone https://github.com/diegoami/patched-borg-c.git patched-borg-c-review
cd patched-borg-c-review
git switch --detach 83e3827614c5812889e7fd79e1154f64352c7452
git show -s --format='%H %P' c5c6dba806066da18d3673664acb1f8d020ff32d
git diff --exit-code 046d18d54 HEAD -- src lib CMakeLists.txt configure.ac
git log --first-parent --oneline 4.2.6-impact-v15..HEAD
```

## Native checks

Run the normal native gate at the snapshot. When rerunning the matrix
from a fresh clone, the historical kit groups require evidence Git
objects from the source tracker. Fetch a missing kit by exact commit
as listed in `KIT_GROUPS` in `tools/regression-matrix.py`.

```sh
flock /tmp/angband-validation.lock python3 tools/verify-native.py
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --output artifacts/v16-review-matrix
```

Expect 966/966 unit and 5/5 frontend checks, then 121 groups and 371
matrix cases. Compare the individual outcome rows and log hashes
against the [frozen v16 summary](../measurement/impact-v16/regression-summary.json)
and verify the nine changes relative to v15. Any environmental log
differences should be identified by case.

The targeted verifiers use historical before/after worktrees. Build
each pin with the native gate and pass its `build/native` to the
documented verifier. Retrieve the pinned fixture source commits as
specified in each evidence document. The fixture and mode controls
matter as much as the positive test.

| Check | Before / tested runtime | Commands and expected result |
| --- | --- | --- |
| Ring and retirements | Before import `a2698c306`, unadapted import `c5c6dba80`, guarded `0146` `293cb7ebc` | [Import audit](../measurement/IMPORT-C14FA18.md). Use `--phase before`, `--phase upstream` and `--phase fixed` respectively. Check every ring layout and both retired carries' fixture controls. |
| 1 HP scoring | `490e8aca0` / `8f4ea49e8` | [Health-bar scenarios](../measurement/KILLPOWER-662.md). Pass the `0147`-only build at `8f4ea49e8` explicitly as `--after-build`. Keep the original fixture and the documented consumer movement difference. |
| Exact-zero scoring | `631b0fabf` / `ab2d16952` | [Zero-HP scenarios](../measurement/ZERO-HP-ATTACK.md). Check that the exact-zero case still fails before this follow-up. |
| Full table | `b378656d9` / `8d5acc5e7` | [Slot endpoint kit](../measurement/KILLSLOT-656.md). Confirm the ordinary-allocation control logs match. |
| Light map | `41eef0bfe` / `046d18d54` | [Light map comparison](../measurement/LIGHTMAP-644.md). Check floor geometry, the sight/list bound, Necromancer control, and the normal/Lunal live replay with the original save. |

For the #6872 geometry comparison, start from `41eef0bfe` in an
isolated worktree and apply the pinned diff for `7e0aa79c4`. Run the
same geometry fixture with that build as well as the selected build.
The smaller variant should match the torch and unlight checks. The
four other geometry rows in the evidence package quantify the differences.

Build the smaller variant in a scratch worktree, then link the geometry
fixture from the selected snapshot to each build. The geometry test
prints its witness even when its parity assertion fails.

```sh
git worktree add --detach ../m16-short 41eef0bfe
git fetch --no-tags https://github.com/diegoami/neo-angband-tracker.git \
  7e0aa79c4d7798a8d6c1b967e284aa534ebb3a34
git diff 7e0aa79c4^ 7e0aa79c4 -- src/borg/borg-cave-light.c src/borg/borg-light.c \
  | git -C ../m16-short apply
(cd ../m16-short && flock /tmp/angband-validation.lock python3 tools/verify-native.py)

flock /tmp/angband-validation.lock python3 - build/native ../m16-short/build/native <<'PY'
import os
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

mount = runpy.run_path("tools/verify-killpower-662.py")["mount_build"]
fixture = Path("tools/lightmap-geometry-scenario.c").resolve()
with tempfile.TemporaryDirectory() as scratch:
    for label, argument in zip(("selected", "short"), sys.argv[1:]):
        build = Path(argument).resolve()
        binary = mount(build, label, fixture, Path(scratch))
        for mode in ("torch", "lantern", "edge", "bright", "wall", "unlight"):
            result = subprocess.check_output(
                [str(binary), "-v"], cwd=build / "game", text=True,
                env=dict(os.environ, LC_ALL="C.UTF-8", LIGHTMAP_GEOMETRY=mode),
            )
            print(label, next(line for line in result.splitlines() if "GEOMETRY " in line))
PY
```

## Review prompt

```text
Review milestone 16 for diegoami/patched-borg-c, from 4.2.6-impact-v15
to 83e3827614c5812889e7fd79e1154f64352c7452. Read the milestone package
and review map first. Check source provenance, merge interactions, the
two retirements and local supersession, then reproduce the gate, matrix
and targeted scenarios you can run. Verify that the lighting comparison
justifies selecting tracker PR #660 and that the staged and live
results support the precise claims in the package. Do not infer a
population performance gain from these fixtures.

Post a verdict of approve, approve with corrections, or do not approve.
Use M16-F1 onward for findings with severity, file and line, concrete
evidence and any reproducer. List which checks you performed and which
claims remain unverified. Record the verdict on issue #563.
```
