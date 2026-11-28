# Official Angband import c14fa18b0

[Consumer #553](https://github.com/diegoami/patched-borg-c/issues/553) covers
the 17 official commits from `574b618c3` to `c14fa18b0`. The import merge
`c5c6dba80` takes upstream's stair-escape control flow and preserves the
local flag passed to `borg_teleport_off_level(false)` at danger level 1.
Upstream's Windows and DOS workflow edits remain archived under
`docs/upstream-reference/workflows/`.

## Emergency backup ring

[Official #6831](https://github.com/angband/angband/pull/6831) supplies the
replacement key when both ring slots are occupied. With either slot empty,
Angband takes the open slot directly and the extra key remains queued.
[Source #683](https://github.com/diegoami/neo-angband-tracker/issues/683)
records that case. Local carry `0146` guards the selection key with both
ring slots occupied.

The fixture selects a real Ring of Ice as the backup at depth 50 and
supplies a high danger estimate. The production Borg evaluates the swap.
The game consumes the queued input through its text UI and main loop.
The result records which rings are worn and whether any input remains.

| Layout | Before import | Upstream as written | Adapted import |
| --- | --- | --- | --- |
| Both slots occupied | Two keys, no replacement choice | Three keys, equips correctly | Three keys, equips correctly |
| Left slot open | Two keys, equips correctly | Three keys, equips with one key still queued | Two keys, equips correctly |
| Right slot open | Two keys, equips correctly | Three keys, equips with one key still queued | Two keys, equips correctly |

Each row reproduced under unrestricted, munchkin-only, Lunal-only and
normal-only configurations. Before and unadapted results substituted only
the respective `borg-item-wear.c` object on the imported runtime. The
adapted build passed all 12 cases. The full-ring raw-upstream control and
open-slot pre-import controls keep their equipment and key outcomes.

```sh
flock /tmp/angband-validation.lock python3 tools/verify-native.py
flock /tmp/angband-validation.lock python3 tools/verify-backup-ring.py \
  --output artifacts/verify-backup-ring
```

The verifier also accepts `--phase before` or `--phase upstream` with a
native build of the matching revision. The fixture qualifies the shared
swap path. Whole-run survival and progress effects were not measured.

## Carry replacement audit

- Stair escape `0100`. The unchanged source34 fixture passed all five
  cases with byte-identical logs against the carried baseline. The two
  formerly failing cases climb exactly once and leave Phase Door and
  Teleportation unused. Downstair, floor and climb controls pass.
  [Official #6846](https://github.com/angband/angband/pull/6846)
- Reincarnation `0123`. The unchanged source52 fixture passed all five
  cases. The requested race and class and the empty key queue match the
  carried baseline. Angband's own random-name command changes the name and
  reduces keys from 23/23/18/18/21 to 13/13/13/14/14, in the fixture order
  race8, class8, race7, dwarfpriest and humanwarrior. The matrix expects
  precisely those key-count changes and preserves the original logs.
  [Official #6845](https://github.com/angband/angband/pull/6845)

Run the two original fixture groups on the imported build with
`tools/regression-matrix.py --only stairphase-34 --only rebirthkey-52`.
Supply a fresh `--output` directory.

The corrected core at `293cb7ebc` passed 966/966 native unit tests and
5/5 frontend checks.

The mode audit uses the same fixture source on the imported core and
overlays the original pre-fix or pre-import Borg module for its other two
phases. It ran all five cases per fixture across unrestricted,
munchkin-only, Lunal-only and normal-only profiles. The stair name
compatibility mapping follows the upstream function rename. The pre-fix
stair cases replayed an extra scroll command after climbing and the
pre-fix reincarnation cases chose the wrong race or class. The carried
and imported results match across these profiles apart from the
declared reincarnation key counts. This checks staged execution of the
affected paths. Reincarnation requires respawn to be enabled.

```sh
flock /tmp/angband-validation.lock python3 tools/verify-retire-c14fa18.py \
  --output artifacts/verify-retire-c14fa18
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --output artifacts/c14fa18-matrix
```

The full matrix passed 371 cases in 121 groups. Compared with
[the milestone 15 receipt](impact-v15/regression-summary.json), 366
case logs and outcomes are identical. The five affected reincarnation
cases differ only in the naming-related output and key counts. No
population or survival-rate comparison was run.
