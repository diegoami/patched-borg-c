# Official Angband import df767401d

[Consumer #623](https://github.com/diegoami/patched-borg-c/issues/623) ·
[Official `df767401d`](https://github.com/angband/angband/commit/df767401d73577d5164d635fe8203eb5c95d0470)

Merges the 31 official commits after `87994255b` as `578c22524`, on the owner's
instruction to import the engine and merge the Borg changes too. The v18 release does
not contain them.

## What came in

| Commits | What | Taken |
| --- | --- | --- |
| 26 engine, build and documentation commits | Among them: prefer the current weapon when it ties as best digger (`bfdcf3a65`), monster detection teaches more attributes (`7df97c76f`), no forced redraw when a screen is saved (`f34f958e2`), `ui-visuals` renamed to `visuals`, unit tests for chest traps | Yes, as they are |
| `2c9a07de9`, `366c73d42`, `86b21e9b0` | Borg comments and documentation | Yes |
| `6f414b6f7` | Borg: waste of Phase Door scrolls | Yes, see below |
| `05e89a3c2` | Borg: moves the message block back that `2512255` had misplaced | Our file kept |

`05e89a3c2` caused the only conflict. It repairs a mistake that this product never took
over ([tracker #695](https://github.com/diegoami/neo-angband-tracker/issues/695)). A line-by-line
comparison of the repaired upstream file with ours found no handling that ours lacks.

The block also sits in a different place: ours comes before about 600 lines of other message
handlers, upstream's repaired one after them. The review checked every message handled in between
against the block's tables. The order makes no difference, given the "You " guard in our block. The
next import that touches this block will conflict again.

## The Phase Door change, `6f414b6f7`

- A stuck Borg no longer reads a Phase Door scroll in its first attempt to get unstuck, unless it has more than 10,000 gold.
- Below character level 5, a Borg that has been stuck more than three times decides to leave the level.

`tools/verify-phase-twitch.py` checks both, in five profiles:

| Case | v18 | With the import |
| --- | --- | --- |
| Level 10, 100 gold: first attempt reads Phase Door | yes | no |
| Level 10, 20,000 gold (control) | yes | yes |
| Level 3, stuck: decides to leave | no | yes |
| Level 10, stuck as often (control) | no | no |

**The change is incomplete upstream.** Later in the same turn `borg_twitchy()`
(`borg-flow-misc.c`) reads a Phase Door scroll without looking at the gold. In the fixture
the Borg therefore reads 23 scrolls with or without the change. This is not corrected here; it is reported as [tracker #726](https://github.com/diegoami/neo-angband-tracker/issues/726).

## Tests on `578c22524`

- Native gate: 986/986 unit (19 new upstream tests) and 5/5 frontend, no compiler warnings. Tooling: 148/148.
- Regression matrix: 371 cases, no failed group, all 371 logs identical to the [v18 receipt](impact-v18/regression-summary.json).
- Source kits of `0156` to `0175`: 515 cases, 0 unexpected.
- The matrix and kits ran with the clock at 11 December, because of the seasonal monsters.
- Use a new build directory after this import. An old one keeps the object of the renamed `ui-visuals.c`, and the fixtures then fail to link.

## Carries

None is retired: no upstream commit in this range replaces one. The ledger stays at 172
entries, 157 active. `eaf5912fd` stays skipped, as decided at the previous import.

## Whole games

Pilot of 72 paired starts against v18: 28 to 31 deaths, no new kind of stall or crash
([borg-zoo#1037](https://github.com/diegoami/borg-zoo/issues/1037)). Too small to show or exclude a regression.
Merged as `ade23f006` ([PR #624](https://github.com/diegoami/patched-borg-c/pull/624)).
