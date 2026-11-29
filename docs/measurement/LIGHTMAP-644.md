# Match the Borg light map to the engine

[Source #644](https://github.com/diegoami/neo-angband-tracker/issues/644) ·
[Tracker #660](https://github.com/diegoami/neo-angband-tracker/pull/660) ·
[Official #6872](https://github.com/angband/angband/pull/6872) ·
[Consumer #561](https://github.com/diegoami/patched-borg-c/issues/561)

The Borg treated light strength as the map radius. It could forget an
awake monster that stepped from actual light into a square the Borg
incorrectly believed was lit.

## Comparison

Both candidates use light strength minus one and preserve the
Necromancer's unlight behavior. The official patch retains the old
shape of the lantern and brighter-light map. Tracker #660 uses the
engine's distance function and the Borg's line of sight over its known
terrain. The following are counts of known floor grids that differ
from the engine's personal light in each fixture. Unlight compares
against the existing Borg convention.

| Scenario | Product before | Official #6872 | Tracker #660 |
| --- | ---: | ---: | ---: |
| Torch, strength 2 | 12 | 0 | 0 |
| Lantern, strength 3 | 12 | 8 | 0 |
| Lantern at map edge | 4 | 4 | 0 |
| Bright light, strength 7 | 96 | 96 | 0 |
| Bright light next to a wall | 77 | 77 | 0 |
| Necromancer unlight | 0 | 0 | 0 |

The comparison relinked the two candidate lighting modules into the
same gated product core at `41eef0bfe`. The source commits were
`7e0aa79c4` and `d8d31359e`. Both fixed the torch monster-retention
probes. Their three live replay traces also match across all five
profiles, so the geometry checks distinguish the candidates.
Carry `0150` adopts #660 because it also fixes the engine
geometry at stronger lights, walls and map edges. The consumer limits
the scan to engine sight range and the list capacity. Its seventh
geometry fixture confirms that bound for an explicitly staged high
light value. The radius-2 test also covers both west and east near-edge
tiles, so the symmetric scan supersedes the separate local 0081 hunk.
The historical artifact and upstream-tracking issue remain available.

## Saved gameplay checks

The comparison uses the unchanged fixture and saved-input generator at
[scenario pin 6246e51](https://github.com/diegoami/angband-scenarios/tree/6246e51aee0adf9fa2fa144d0127b560fce81f3a/lightmap-644).
In every configured profile, Retreat, Worm and Lure forget the target
before and retain it after. In Lure the old build steps into the worm's
route. The corrected one keeps the danger estimate and reads Recall.

| Profile | Dark live and play replays before | With carry 0150 |
| --- | --- | --- |
| Source profile | Escapes | Same trace |
| Unrestricted | Escapes | Same trace |
| Munchkin-only | Escapes | Same trace |
| Lunal-only | Worm kills the Borg at turn 641 | Leaves the level at turn 251 |
| Normal-only | Worm kills the Borg at turn 641 | Leaves the level at turn 251 |

The before product's Source, Unrestricted and Munchkin-only dark
replays differ from the original pristine setup, which died. The
consumer verifier uses that measured baseline and keeps the original
death and escape checks in the normal and Lunal profiles. The Lure
log's stair description can omit the direction in the consumer while
all other source assertions still apply. All 70 saved observations
matched their expectations. The Stay and lit-replay controls match
byte-for-byte under all five profiles.

Before is product `41eef0bfe` (runtime snapshot `8d5acc5e7`). The
selected and bounded runtime is `046d18d54`. It passed 966/966 native
unit and 5/5 frontend checks. All 371 regression cases passed with the
same outcome rows. Four logs change only the lighting witness. The
glow-isglow door loses the extra torch flag (57 → 41), and the three
trapdead-122 cases count 21 lit squares instead of 37. The remaining
367 logs are byte-identical. These runs do not measure population
survival or progress.

## Reproduction

Run the native gate on both revisions, then from the after checkout:

```sh
flock /tmp/angband-validation.lock python3 tools/verify-lightmap-644.py \
  --before-build /path/to/before/build/native \
  --scenarios /path/to/angband-scenarios \
  --source-tracker /path/to/neo-angband-tracker \
  --output artifacts/lightmap-644
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --output artifacts/lightmap-644-matrix
```
