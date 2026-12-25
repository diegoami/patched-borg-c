# Milestone 19 · Official Angband df767401d

[Native C impact v19](https://github.com/diegoami/patched-borg-c/milestone/16) ·
[Review issue #625](https://github.com/diegoami/patched-borg-c/issues/625) ·
[Reviewer map](../review/MILESTONE19.md)

| Window | Pin |
| --- | --- |
| Previous milestone | v18 product snapshot `7aba8060a75e8602ad82443ebc857999afdab065` (same game tree as the `4.2.6-impact-v18` tag) |
| Product snapshot | `ade23f006b9f06ebff409603a153f6a072e90fe7` |
| Official base | `df767401d73577d5164d635fe8203eb5c95d0470`, 31 commits after `87994255b` |
| Runtime merges | One: [PR #624](https://github.com/diegoami/patched-borg-c/pull/624) |
| Ledger | 172 entries, 157 active, unchanged from v18 |

[Compare v18 to the snapshot](https://github.com/diegoami/patched-borg-c/compare/7aba8060a75e8602ad82443ebc857999afdab065...ade23f006b9f06ebff409603a153f6a072e90fe7)

## Runtime change

The official import, with its Borg commits. Details, the one conflict and the test of the Phase
Door change are in the [import record](IMPORT-DF767401.md). In short:

- `6f414b6`: a stuck Borg does not start by reading Phase Door unless it has over 10,000 gold, and below level 5 it decides to leave the level. Incomplete upstream: another routine still reads the scroll later in the same turn ([tracker #726](https://github.com/diegoami/neo-angband-tracker/issues/726)).
- `05e89a3`: our file is kept, because it repairs a mistake that this product never took over.
- The engine is taken as it is.

## Evidence at the snapshot

- **Native gate:** 986/986 unit (19 new upstream tests) and 5/5 frontend, no compiler warnings. Tooling tests: 148/148.
- **Regression matrix:** 371 cases, no failed group. The receipt is identical to the [v18 receipt](impact-v18/regression-summary.json), SHA-256 `51f0eeaf32f87a563b8076e14cfe22210555f46bd1a875655f93c68afbc03d37`, so no second copy is stored. The receipt records the build path, so a run from another directory matches only after that line is replaced.
- **Source kits of `0156` to `0175`:** 515 cases, 0 unexpected.
- **Phase Door fixture:** 20 cases on v18 and 20 on the snapshot, 0 unexpected.
- **Patch asset:** applied to `df767401d` it gives the snapshot's `src` and `lib`.
- **Date:** matrix and kits ran with the clock at 2026-12-11, because of the seasonal monsters.

## Whole games

**The import against v18**, pilot of 72 paired starts, 100,000 turns ([borg-zoo#1037](https://github.com/diegoami/borg-zoo/issues/1037)):

| Profile | Starts | Deaths, v18 | Deaths, import | New / avoided |
| --- | --- | --- | --- | --- |
| normal | 18 | 4 | 5 | 1 / 0 |
| Lunal enabled, never entered | 18 | 6 | 8 | 2 / 0 |
| Munchkin only | 18 | 9 | 9 | 1 / 1 |
| unrestricted | 18 | 9 | 9 | 0 / 0 |

**Lunal mode was not exercised.** The Borg enters it only when it has once been 15 levels deeper
than it is now, and no game of that profile went below level 7 (level 12 when unrestricted). That
row shows ordinary play with the option on. The Munchkin rows did run Munchkin mode.

No new kind of stall or crash. A pilot of this size only catches gross breakage: a regression
from the import is neither shown nor excluded.

**The twenty fixes that v18 added, now read in full** ([borg-zoo#1033](https://github.com/diegoami/borg-zoo/issues/1033#issuecomment-8072739056)): normal profile,
1,800 paired starts, 469 to 452 deaths by 100,000 turns (+264 / -281, p = 0.49). The change is
-0.9 points with an upper one-sided 95% limit of +1.2, so by the rule fixed in advance (below 4)
a rise of 4 points or more is excluded. No gain is shown.

**Priests: checked and cleared.** Read per class afterwards, Priest deaths in that study went from
39 to 61 in 200 starts (p = 0.010, one of nine classes). A test on 600 new Priest starts, with its
rule fixed first, did not repeat it ([borg-zoo#1039](https://github.com/diegoami/borg-zoo/issues/1039#issuecomment-8075370715)):

| Comparison | Deaths | New / avoided | p | Upper 95% limit |
| --- | --- | --- | --- | --- |
| before the twenty fixes to v18 (primary) | 144 to 132 | 92 / 104 | 0.43 | +1.8 points |
| before the twenty fixes to this version | 144 to 127 | 93 / 110 | 0.26 | +1.1 points |
| v18 to this version | 132 to 127 | 17 / 22 | 0.52 | +0.9 points |

For the primary comparison, the first row, the rule excludes a rise of 4 points or more. The rule
does not cover the two rows with this version: they are descriptive. The last one is the largest
comparison of the import itself, for Priests only.

## Review

Independent review on 2026-12-25: [approve with corrections](https://github.com/diegoami/patched-borg-c/issues/625). No defect was found
in the import. The eight findings, M19-F1 to M19-F8, concern records, tooling and wording and are
corrected. The game code is that of the reviewed snapshot.

## Not measured

- Lunal mode in whole games.
- The import beyond the pilot and the Priest starts, and games past 100,000 turns.
- The engine commits one by one.
