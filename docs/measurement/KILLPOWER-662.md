# Tracked health from the monster health bar

[Source #662](https://github.com/diegoami/neo-angband-tracker/issues/662) ·
[Official candidate #6862](https://github.com/angband/angband/pull/6862) ·
[Consumer #555](https://github.com/diegoami/patched-borg-c/issues/555)

The old tracker rounded health to a percentage and back, so a 1 HP
floating eye could have tracked power 0. Ranged attack scoring caps
damage by that power and would pass up the killing shot. Carry `0147`
uses the game's visible health-bar rounding in both the new and
refreshed monster records. The final change matches the cumulative
source patch ending at `d13398c3f` (stable Git patch ID
`9f0b1e0831241230db8ec070b2d8c97cb54404c3`).

## Native saved scenarios

The verifier reads the unchanged C fixtures, original expectations and
configuration from the recorded source and scenario repositories. It
generates each save once on the before build, checks its hash for both
phases, and compares the required results for both builds. Before is
product `490e8aca0`; after is `8f4ea49e8`. Fifteen cases ran on both
builds with the source configuration and four explicit mode profiles,
for 150 observations. The three full-health controls are byte-identical
in each profile.

| Profile | 1 HP eye in the live crossing | 1 HP ranged attack probe |
| --- | --- | --- |
| Source configuration | Before dies; after casts Magic Missile early and survives | No shot → casts |
| Unrestricted | Both take a gaze and kill the eye in melee; tracked power flips 0 → 1 | No shot → casts |
| Munchkin-only | Both take a gaze and kill the eye in melee; tracked power flips 0 → 1 | No shot → casts |
| Lunal-only | Before dies; after casts early and survives | No shot → casts |
| Normal-only | Before dies; after casts early and survives | No shot → casts |

In the staged crossing before phase, the source, munchkin and normal
profiles end at x=11 without casting on the product. The source kit's
original upstream base reached x=15. The verifier pins the actual
product coordinate and the still-failing no-cast witness. In the live
crossings with munchkin enabled, it checks the melee hit, gaze,
remaining HP, tracked power and position in both phases. The untouched
fixture source and original manifest remain available at the
[scenario pin](https://github.com/diegoami/angband-scenarios/tree/42292ec145c7a7c1b1358ef42a28c7369c84382e/killpower-662).

A separate live boundary occurs at exactly 0 HP on a creature with
maximum HP below 10. That case still tracks as power 0 under the
health-bar rule, and either build can still lose the normal-mode
crossing. The source lane tracks the distinct damage-cap fix in
[tracker draft #679](https://github.com/diegoami/neo-angband-tracker/pull/679).

## Reproduction

Run the normal native gate at `490e8aca0` and `8f4ea49e8`. Pass the
`0147`-only `8f4ea49e8` build explicitly as `--after-build`. The
`shoot-hp0` case expects the old no-shot behavior after `0147`. For a
build containing `0148`, follow the separate
[exact-zero verification](ZERO-HP-ATTACK.md) and its `--zero-cap` command.

Run from the verifier checkout:

```sh
flock /tmp/angband-validation.lock python3 tools/verify-killpower-662.py \
  --before-build /path/to/490e8aca0/build/native \
  --after-build /path/to/8f4ea49e8/build/native \
  --scenarios /path/to/angband-scenarios \
  --source-tracker /path/to/neo-angband-tracker \
  --output artifacts/killpower-662
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --build /path/to/8f4ea49e8/build/native \
  --output artifacts/killpower-662-matrix
```

Native gate: 966/966 unit tests and 5/5 frontend tests. All 371
regression-matrix cases match the preceding product run byte-for-byte.
The saved runs are specific scenarios and do not measure population
survival or progress.
