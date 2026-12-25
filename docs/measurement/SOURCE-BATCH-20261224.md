# Twenty source fixes, 2026-12-24 and 25

Carries `0156` to `0175`, applied on branch `claude/focused-dijkstra-shhji7` from
`main` at `220eeb19b`. Merged as `7aba8060a` (PR #614) on 2026-12-25.

## Result

- Every fix does what its source kit says: 237 of 515 cases go from wrong to right, and none goes the other way.
- Nothing else in the regression matrix changes outcome.
- No survival gain is shown. In the zoo, 900 paired normal-mode starts at 100000 turns went from 243 deaths to 218 with all twenty carries (p = 0.14). There is no sign of a regression, but one is not excluded (see [Zoo ladder](#zoo-ladder)).

| Carry | Source | Issue | What was wrong | Cases fixed |
| --- | --- | --- | --- | --- |
| `0156` | [704](https://github.com/diegoami/neo-angband-tracker/issues/704) | [#599](https://github.com/diegoami/patched-borg-c/issues/599) | Every message about a cave spider, lizard, orc, bear, ogre or troll was read as an earthquake, so the Borg never learned that it was hit or that the monster died. | 30 of 40 |
| `0157` | [646](https://github.com/diegoami/neo-angband-tracker/issues/646) | [#600](https://github.com/diegoami/patched-borg-c/issues/600) | The Borg kept counting a haste, sprint, terror, stone skin or slow effect that had ended if it missed the message. | 25 of 35 |
| `0158` | [654](https://github.com/diegoami/neo-angband-tracker/issues/654) | [#601](https://github.com/diegoami/patched-borg-c/issues/601) | Passable rubble was treated as transparent, so the Borg planned shots and rated danger through it. | 15 of 40 |
| `0159` | [653](https://github.com/diegoami/neo-angband-tracker/issues/653) | [#602](https://github.com/diegoami/patched-borg-c/issues/602) | A light beam was fired again and again at passable rubble, using every charge for nothing. | 5 of 15 |
| `0160` | [658](https://github.com/diegoami/neo-angband-tracker/issues/658) | [#603](https://github.com/diegoami/patched-borg-c/issues/603) | Scrolls of Light were read over and over in a room that was already lit. | 10 of 15 |
| `0161` | [650](https://github.com/diegoami/neo-angband-tracker/issues/650) | [#604](https://github.com/diegoami/patched-borg-c/issues/604) | A caster low on mana paced between resting places that were too dangerous to rest at. | 6 of 25 |
| `0162` | [655](https://github.com/diegoami/neo-angband-tracker/issues/655) | [#605](https://github.com/diegoami/patched-borg-c/issues/605) | An old wish to dive was acted on after the Borg had become hungry, short of food or unprepared. | 11 of 40 |
| `0163` | [280](https://github.com/diegoami/neo-angband-tracker/issues/280) | [#606](https://github.com/diegoami/patched-borg-c/issues/606) | The Borg walked towards quartz veins that it cannot dig. | 5 of 15 |
| `0164` | [645](https://github.com/diegoami/neo-angband-tracker/issues/645) | [#607](https://github.com/diegoami/patched-borg-c/issues/607) | Known stat curses on worn items were ignored, so the Borg planned with strength and other stats it does not have. | 20 of 25 |
| `0165` | [657](https://github.com/diegoami/neo-angband-tracker/issues/657) | [#608](https://github.com/diegoami/patched-borg-c/issues/608) | An empty lantern could be wielded in preference to a burning torch. | 10 of 25 |
| `0166` | [663](https://github.com/diegoami/neo-angband-tracker/issues/663) | [#609](https://github.com/diegoami/patched-borg-c/issues/609) | Danger and retreat checks used a monster's base speed even while it was hasted or slowed. | 20 of 30 |
| `0167` | [652](https://github.com/diegoami/neo-angband-tracker/issues/652) | [#610](https://github.com/diegoami/patched-borg-c/issues/610) | Exploration walked to a vein it would not dig and then did nothing. | 10 of 30 |
| `0168` | [649](https://github.com/diegoami/neo-angband-tracker/issues/649) | [#611](https://github.com/diegoami/patched-borg-c/issues/611) | Messages such as "3 wolves die." were blamed on a player ghost and the dead monsters stayed on the map. | 25 of 30 |
| `0169` | [692](https://github.com/diegoami/neo-angband-tracker/issues/692) | [#612](https://github.com/diegoami/patched-borg-c/issues/612) | An unlit Necromancer went on believing in monsters that it could see had left. | 10 of 35 |
| `0170` | [693](https://github.com/diegoami/neo-angband-tracker/issues/693) | [#613](https://github.com/diegoami/patched-borg-c/issues/613) | Nearby exploration skipped the first dark grid beyond a torch's light. | 5 of 10 |
| `0171` | [713](https://github.com/diegoami/neo-angband-tracker/issues/713) | [#615](https://github.com/diegoami/patched-borg-c/issues/615) | The Borg could try forever to sell an item that the shops value at nothing. | 0 of 15 |
| `0172` | [714](https://github.com/diegoami/neo-angband-tracker/issues/714) | [#616](https://github.com/diegoami/patched-borg-c/issues/616) | In danger, the Borg swapped the same two items back and forth, because it forgot the weight of the replaced one. | 10 of 15 |
| `0173` | [715](https://github.com/diegoami/neo-angband-tracker/issues/715) | [#617](https://github.com/diegoami/patched-borg-c/issues/617) | The Borg rested in a corridor while a monster next to it attacked. | 5 of 15 |
| `0174` | [716](https://github.com/diegoami/neo-angband-tracker/issues/716) | [#618](https://github.com/diegoami/patched-borg-c/issues/618) | The Borg fled to a staircase and stepped off it again. | 10 of 20 |
| `0175` | [721](https://github.com/diegoami/neo-angband-tracker/issues/721) | [#619](https://github.com/diegoami/patched-borg-c/issues/619) | The Borg kept hunting an invisible monster that it remembered on its own square. | 5 of 15 |

The kit `necrosight-692` covers both `0169` and `0170`.

## Adaptations

The other carries applied without conflict.

- `0166`: Two code comments lose their tracker number.
- `0167`: Conflict in one comment only: the product wording from carry `0127` (no "visible trap") is kept.
- `0168`: Conflict in one condition: the product's exact match on "It" (carry `0007`) is kept and the group test is added to it.
- `0169`: The product already has its own light scan (carry 0150). Only the sight radius is taken; the source's ring-by-ring code is not.

## Source updates after review, 2026-12-25

External reviews on the source board changed four of these fixes.

| Source | Update | Here |
| --- | --- | --- |
| 650 | The first version skipped places calm enough to recharge a rod. | Carried in `0161` as `622ca9cc5` |
| 652 | The first version no longer walked to distant vaults. | Carried in `0167` as `df3168cde` |
| 692, 693 | The first version added the lit-grid spell penalty in the dark. | Not needed: carry `0099` already asks the game whether the grid is lit, with a bounds check |

The source later replaced that light test for squares the Borg only imagines
(`f1a2c5bd8`, because its version could crash). It is not carried. It rates every
imagined square as lit when the character carries a light, which fails the
`necrolight-crash` control here, and this product already has the bounds check.

Carries `0171` to `0175` were added after the source board recorded their external
review as applied. For `0171`, the source kit already passes on the unchanged
product, which prices the amulet right. `tools/sell-refused-sweep.c` tries every
stock item: 3 planned sales of worthless items before (a badly damaged lantern, an
artificial item), 0 after.

The revised kits cover all of these. The local observer games below ran before the updates and before `0171` to `0175`, on `753fc1ec`. The zoo ladder ran after them, on `a6fa8bb47`.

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
the unrestricted, munchkin, Lunal and normal profiles. All 515 cases per build match the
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
- The four `knockout` cases depend on the date. On 24 to 26 December the game's seasonal monsters change its random numbers, so the kobold starts with 12 HP instead of 10 and the recorded counts do not match, on `main` too. With the clock set back 14 days all four match.

## Whole games

Observer builds, 20000 game turns, saves off, random race and class, munchkin and
Lunal off, seeds 4000-4319, with the game's clock set back 14 days (to 10 and 11 December):

| Games | Deaths before | Deaths after | New / avoided | Two-sided sign test |
| --- | --- | --- | --- | --- |
| 320 | 60 | 46 | 33 / 47 | p = 0.15 |

The change is -4.4 percentage points; its upper one-sided 95% limit is about +0.2.
No game stalled, crashed or timed out.

### Earlier samples, confounded by the date

These ran on 24 and 25 December. From 24 to 26 December the game adds "red-hatted
elves" to the town, which kill new characters. They caused about two thirds of the
random-character deaths, so do not use these rows to judge the carries.

| Sample | Games | Deaths before | Deaths after |
| --- | --- | --- | --- |
| Frozen cohort, 3 Warrior seeds in 4 profiles | 12 | 1 | 4 |
| Warrior, seeds 1000-1059, normal | 60 | 11 | 6 |
| Random, seeds 3000-3159 | 160 | 62 | 83 |
| Random, seeds 4000-4319 | 320 | 156 | 160 |

The third row first looked like a regression (p = 0.003). It did not repeat in the
fourth, and the fourth repeated on a neutral date is the table above.

### Zoo ladder

[borg-zoo#1033](https://github.com/diegoami/borg-zoo/issues/1033) compares `220eeb19b` with `a6fa8bb47`, whose game tree is
the merged one, on a fixed game date (2026-12-11) at 100000 turns, paired by start:

| Profile | Starts | Deaths before | Deaths after | New / avoided | McNemar p | Reached level 5 |
| --- | --- | --- | --- | --- | --- | --- |
| normal | 900 | 243 | 218 | 123 / 148 | 0.14 | 353 to 351 |
| munchkin only | 360 | 139 | 124 | 55 / 70 | 0.21 | 269 to 282 |

In normal mode the death rate changes by -2.8 points, with an upper one-sided 95% limit
of +0.2. There is no sign of a regression. The agreed rule calls one excluded only after
all 1800 starts, and 900 have been played. The pilots (18 starts) are not pooled in.

Every normal-mode game finished. In the munchkin profile most Blackguards did not, because
of a known stair loop ([borg-zoo#865](https://github.com/diegoami/borg-zoo/issues/865)): 36 of 40 before (28 wall timeouts, 8 stalls) and
25 of 40 after (15 and 10). Without Blackguards that row is 320 starts, 139 to 122 deaths,
53 new and 70 avoided, p = 0.15.

Not measured: each carry alone, games past 100000 turns, and Lunal mode in whole games: the 18-start pilot enabled it, but no game met its entry condition. The deaths in these samples have no Cemetery records.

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
