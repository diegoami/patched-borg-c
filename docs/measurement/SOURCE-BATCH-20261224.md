# Fifteen source fixes, 2026-12-24

Carries `0156` to `0170`, applied on branch `claude/focused-dijkstra-shhji7` from
`main` at `220eeb19b`. Not merged.

## Result

- Every fix does what its source kit says: 199 of 400 cases go from wrong to right, and none goes the other way.
- Nothing else in the regression matrix changes outcome.
- No survival gain is shown. In whole games the batch is neutral for the Borg as far as these samples can tell, and a small cost is not ruled out (see below).

| Carry | Source | Issue | What was wrong | Cases fixed |
| --- | --- | --- | --- | --- |
| `0156` | [704](https://github.com/diegoami/neo-angband-tracker/issues/704) | [#599](https://github.com/diegoami/patched-borg-c/issues/599) | Every message about a cave spider, lizard, orc, bear, ogre or troll was read as an earthquake, so the Borg never learned that it was hit or that the monster died. | 30 of 40 |
| `0157` | [646](https://github.com/diegoami/neo-angband-tracker/issues/646) | [#600](https://github.com/diegoami/patched-borg-c/issues/600) | The Borg kept counting a haste, sprint, terror, stone skin or slow effect that had ended if it missed the message. | 25 of 35 |
| `0158` | [654](https://github.com/diegoami/neo-angband-tracker/issues/654) | [#601](https://github.com/diegoami/patched-borg-c/issues/601) | Passable rubble was treated as transparent, so the Borg planned shots and rated danger through it. | 15 of 40 |
| `0159` | [653](https://github.com/diegoami/neo-angband-tracker/issues/653) | [#602](https://github.com/diegoami/patched-borg-c/issues/602) | A light beam was fired again and again at passable rubble, using every charge for nothing. | 5 of 15 |
| `0160` | [658](https://github.com/diegoami/neo-angband-tracker/issues/658) | [#603](https://github.com/diegoami/patched-borg-c/issues/603) | Scrolls of Light were read over and over in a room that was already lit. | 10 of 15 |
| `0161` | [650](https://github.com/diegoami/neo-angband-tracker/issues/650) | [#604](https://github.com/diegoami/patched-borg-c/issues/604) | A caster low on mana paced between resting places that were too dangerous to rest at. | 3 of 15 |
| `0162` | [655](https://github.com/diegoami/neo-angband-tracker/issues/655) | [#605](https://github.com/diegoami/patched-borg-c/issues/605) | An old wish to dive was acted on after the Borg had become hungry, short of food or unprepared. | 11 of 40 |
| `0163` | [280](https://github.com/diegoami/neo-angband-tracker/issues/280) | [#606](https://github.com/diegoami/patched-borg-c/issues/606) | The Borg walked towards quartz veins that it cannot dig. | 5 of 15 |
| `0164` | [645](https://github.com/diegoami/neo-angband-tracker/issues/645) | [#607](https://github.com/diegoami/patched-borg-c/issues/607) | Known stat curses on worn items were ignored, so the Borg planned with strength and other stats it does not have. | 20 of 25 |
| `0165` | [657](https://github.com/diegoami/neo-angband-tracker/issues/657) | [#608](https://github.com/diegoami/patched-borg-c/issues/608) | An empty lantern could be wielded in preference to a burning torch. | 10 of 25 |
| `0166` | [663](https://github.com/diegoami/neo-angband-tracker/issues/663) | [#609](https://github.com/diegoami/patched-borg-c/issues/609) | Danger and retreat checks used a monster's base speed even while it was hasted or slowed. | 20 of 30 |
| `0167` | [652](https://github.com/diegoami/neo-angband-tracker/issues/652) | [#610](https://github.com/diegoami/patched-borg-c/issues/610) | Exploration walked to a vein it would not dig and then did nothing. | 5 of 20 |
| `0168` | [649](https://github.com/diegoami/neo-angband-tracker/issues/649) | [#611](https://github.com/diegoami/patched-borg-c/issues/611) | Messages such as "3 wolves die." were blamed on a player ghost and the dead monsters stayed on the map. | 25 of 30 |
| `0169` | [692](https://github.com/diegoami/neo-angband-tracker/issues/692) | [#612](https://github.com/diegoami/patched-borg-c/issues/612) | An unlit Necromancer went on believing in monsters that it could see had left. | 10 of 20 |
| `0170` | [693](https://github.com/diegoami/neo-angband-tracker/issues/693) | [#613](https://github.com/diegoami/patched-borg-c/issues/613) | Nearby exploration skipped the first dark grid beyond a torch's light. | 5 of 10 |

The kit `necrosight-692` covers both `0169` and `0170`.

## Adaptations

The other carries applied without conflict.

- `0166`: Two code comments lose their tracker number.
- `0167`: Conflict in one comment only: the product wording from carry `0127` (no "visible trap") is kept.
- `0168`: Conflict in one condition: the product's exact match on "It" (carry `0007`) is kept and the group test is added to it.
- `0169`: The product already has its own light scan (carry 0150). Only the sight radius is taken; the source's ring-by-ring code is not.

## Not carried

| Source | Reason |
| --- | --- |
| [647](https://github.com/diegoami/neo-angband-tracker/issues/647) | Already corrected here by carry `0154`; its kit passes on the unchanged product. |
| [696](https://github.com/diegoami/neo-angband-tracker/issues/696) | Does not apply. `kill->power` is the monster's current HP here, so `d <= kill->power` already means "does not kill". |
| [616](https://github.com/diegoami/neo-angband-tracker/issues/616) | Duplicate of carry `0004`; the pick is empty. |
| [615](https://github.com/diegoami/neo-angband-tracker/issues/615) | Held for the owner's policy decision. |
| [629](https://github.com/diegoami/neo-angband-tracker/issues/629), [595](https://github.com/diegoami/neo-angband-tracker/issues/595) | Blocked earlier; no newer source fix. |

## Fixtures

Each kit's unchanged `scenario.c` ran on both builds with the product's settings and with
the unrestricted, munchkin, Lunal and normal profiles. All 400 cases per build match the
expectation. Control logs are byte-identical, except `restwalk-650` `refuge`, which stops
one step earlier, as the source records.

Mode limits:

- `0161` cannot run in Lunal mode: `borg_flow_recover()` returns at once.
- `0162` is partly exempt in Lunal mode: the dive gate does not ask `borg_prepared()`.
- Most kits use a character above the level where munchkin mode ends, so their munchkin rows show that setting, not munchkin mode itself.

## Gates

- Native gate: 967/967 unit and 5/5 frontend on both builds, no compiler warnings. Tooling: 148/148.
- Regression matrix: 371 cases with the same outcomes on both builds, 370 logs byte-identical. The other, `granitesim-68` `rubble`, now reports that a shot through passable rubble is blocked, which is `0158`.
- `deskstair-153`, the control that blocked source 629, passes.
- The four `knockout` cases do not match their recorded counts on this machine. They fail the same way on the unchanged `main`: the kobold starts with 12 HP, not 10. The cause was not found.

## Whole games

Observer builds, 20000 game turns, saves off. "Random" is a random race and class with
munchkin and Lunal off.

| Sample | Games | Deaths before | Deaths after | Two-sided sign test |
| --- | --- | --- | --- | --- |
| Frozen cohort, 3 Warrior seeds in 4 profiles | 12 | 1 | 4 | too small |
| Warrior, seeds 1000-1059, normal | 60 | 11 | 6 | p = 0.27 |
| Random, seeds 3000-3159 | 160 | 62 | 83 | p = 0.003 |
| Random, seeds 4000-4319 (fresh, run to check the row above) | 320 | 156 | 160 | p = 0.76 |

The first random sample showed clearly more deaths, mostly in town. Two variants on the
same seeds did not isolate a cause: 76 deaths with only `0158` and `0159`, 72 without them.
The fresh sample did not repeat the loss, and leaving out `0158` and `0159` did not help
there either (166 deaths). Both random samples together give 218 before and 243 after
(p = 0.05), so a small cost remains possible. No game stalled, crashed or timed out.

Not measured: each carry alone, games past 20000 turns, and larger samples in the
munchkin and Lunal profiles. The deaths in these samples have no Cemetery records.

## Official master

`df767401d` on 2026-12-24, 31 commits past the imported `87994255b`. Not imported here.

## Reproduce

Use a full clone, with a second worktree at `220eeb19b` for the "before" build.

```bash
git fetch https://github.com/diegoami/neo-angband-tracker '+refs/heads/task/*:refs/remotes/source-tracker/task/*'
```

```bash
flock /tmp/angband-validation.lock python3 tools/verify-native.py
```

```bash
python3 tools/verify-source-batch-20261224.py --phase before --build BEFORE_WORKTREE/build/native --output artifacts/batch
```

```bash
python3 tools/verify-source-batch-20261224.py --phase after --build build/native --output artifacts/batch
```

Run the matrix from the worktree that made the build, because it compiles against that
worktree's headers:

```bash
python3 tools/regression-matrix.py --build build/native --output artifacts/matrix
```
