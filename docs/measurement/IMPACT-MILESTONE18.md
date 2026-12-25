# Milestone 18 · Angband 87994255b and twenty-one Borg carries

[Native C impact v18](https://github.com/diegoami/patched-borg-c/milestone/15) ·
[Review issue #620](https://github.com/diegoami/patched-borg-c/issues/620) ·
[Reviewer map](../review/MILESTONE18.md)

| Window | Pin |
| --- | --- |
| Previous milestone | v17 product snapshot `4e9d1fd5ef419dcea8c7890572c861a07fa363a9` (same game tree as the `4.2.6-impact-v17` tag) |
| Product snapshot | `7aba8060a75e8602ad82443ebc857999afdab065` |
| Official base | `87994255bc60265f8176d23d2da5ed655e7a6c3d`, 16 commits after `57ec343de` |
| Size | 11 first-parent merges. #585 and #587 belong to the v17 package and its corrections. Of the nine after the `4.2.6-impact-v17` tag (`e08c901ee`), five change runtime or ledger (#592, #596, #597, #598, #614) and four are docs or tooling |
| Ledger | 172 entries, 157 active. At the v17 tag: 151 and 140. At the v17 snapshot: 151 and 141, because #587 then retired `0029` |

[Compare v17 to the snapshot](https://github.com/diegoami/patched-borg-c/compare/4e9d1fd5ef419dcea8c7890572c861a07fa363a9...7aba8060a75e8602ad82443ebc857999afdab065)

## Runtime changes

| Unit | Change | Evidence |
| --- | --- | --- |
| Official import | 16 commits merged; every Borg file kept as ours, 30 engine files from upstream. | [PR #592](https://github.com/diegoami/patched-borg-c/pull/592), [record](IMPORT-87994255.md) |
| `0151` to `0153` retired | Official Angband already contains them word for word. | [PR #592](https://github.com/diegoami/patched-borg-c/pull/592) |
| `0155` | Official `84bf248d3`, adapted: Crush is judged on the monster's current HP once. This is a trade: one kill in the fixture is no longer attempted. | [PR #596](https://github.com/diegoami/patched-borg-c/pull/596), [record](CRUSH-INJURY-84BF248.md) |
| `0108` retired | `0155` carries the same line. | [PR #597](https://github.com/diegoami/patched-borg-c/pull/597), [record](RETIRE-0108.md) |
| `0156` to `0175` | Twenty fixes from the source tracker, listed below. | [PR #614](https://github.com/diegoami/patched-borg-c/pull/614), [record](SOURCE-BATCH-20261224.md) |

| Carry | What was wrong | Issue |
| --- | --- | --- |
| `0156` | Every message about a cave spider, lizard, orc, bear, ogre or troll was read as an earthquake, so the Borg never learned that it was hit or that the monster died. | [#599](https://github.com/diegoami/patched-borg-c/issues/599) |
| `0157` | The Borg kept counting a haste, sprint, terror, stone skin or slow effect that had ended if it missed the message. | [#600](https://github.com/diegoami/patched-borg-c/issues/600) |
| `0158` | Passable rubble was treated as transparent, so the Borg planned shots and rated danger through it. | [#601](https://github.com/diegoami/patched-borg-c/issues/601) |
| `0159` | A light beam was fired again and again at passable rubble, using every charge for nothing. | [#602](https://github.com/diegoami/patched-borg-c/issues/602) |
| `0160` | Scrolls of Light were read over and over in a room that was already lit. | [#603](https://github.com/diegoami/patched-borg-c/issues/603) |
| `0161` | A caster low on mana paced between resting places that were too dangerous to rest at. | [#604](https://github.com/diegoami/patched-borg-c/issues/604) |
| `0162` | An old wish to dive was acted on after the Borg had become hungry, short of food or unprepared. | [#605](https://github.com/diegoami/patched-borg-c/issues/605) |
| `0163` | The Borg walked towards quartz veins that it cannot dig. | [#606](https://github.com/diegoami/patched-borg-c/issues/606) |
| `0164` | Known stat curses on worn items were ignored, so the Borg planned with strength and other stats it does not have. | [#607](https://github.com/diegoami/patched-borg-c/issues/607) |
| `0165` | An empty lantern could be wielded in preference to a burning torch. | [#608](https://github.com/diegoami/patched-borg-c/issues/608) |
| `0166` | Danger and retreat checks used a monster's base speed even while it was hasted or slowed. | [#609](https://github.com/diegoami/patched-borg-c/issues/609) |
| `0167` | Exploration walked to a vein it would not dig and then did nothing. | [#610](https://github.com/diegoami/patched-borg-c/issues/610) |
| `0168` | Messages such as "3 wolves die." were blamed on a player ghost and the dead monsters stayed on the map. | [#611](https://github.com/diegoami/patched-borg-c/issues/611) |
| `0169` | An unlit Necromancer went on believing in monsters that it could see had left. | [#612](https://github.com/diegoami/patched-borg-c/issues/612) |
| `0170` | Nearby exploration skipped the first dark grid beyond a torch's light. | [#613](https://github.com/diegoami/patched-borg-c/issues/613) |
| `0171` | The Borg could try forever to sell an item that the shops value at nothing. | [#615](https://github.com/diegoami/patched-borg-c/issues/615) |
| `0172` | In danger, the Borg swapped the same two items back and forth, because it forgot the weight of the replaced one. | [#616](https://github.com/diegoami/patched-borg-c/issues/616) |
| `0173` | The Borg rested in a corridor while a monster next to it attacked. | [#617](https://github.com/diegoami/patched-borg-c/issues/617) |
| `0174` | The Borg fled to a staircase and stepped off it again. | [#618](https://github.com/diegoami/patched-borg-c/issues/618) |
| `0175` | The Borg kept hunting an invisible monster that it remembered on its own square. | [#619](https://github.com/diegoami/patched-borg-c/issues/619) |

Adapted: `0167`, `0168` and `0169`. Left out: the later light test of source 692, which
fails the `necrolight-crash` control here. `0171`'s source kit already passes on the old
product; a sweep over all stock items shows what it still changes.

## Evidence at the snapshot

- **Native gate:** 967/967 unit and 5/5 frontend. Tooling tests: 148/148.
- **Source kits:** 515 cases per build, 237 from wrong to right against `220eeb19b`, none the other way.
- **Regression matrix:** 121 groups, 371 cases, no failed group ([receipt](impact-v18/regression-summary.json)). Against v17, 370 logs and all 371 outcome rows are identical. The other log, `granitesim-68` `rubble`, shows a shot blocked by passable rubble, which is `0158`.
- **Date:** the receipt ran with the clock set back 14 days, to 2026-12-11. On 24 to 26 December the game's seasonal monsters make the four `knockout` cases miss their counts.
- **Receipt SHA-256:** `51f0eeaf32f87a563b8076e14cfe22210555f46bd1a875655f93c68afbc03d37`

## Whole games

The zoo played the twenty carries against the `main` before them ([borg-zoo#1033](https://github.com/diegoami/borg-zoo/issues/1033)), 100000 turns, paired by start, on a fixed game date:

| Profile | Starts | Deaths before | Deaths after | New / avoided | McNemar p |
| --- | --- | --- | --- | --- | --- |
| normal | 900 | 243 | 218 | 123 / 148 | 0.14 |
| munchkin only | 360 | 139 | 124 | 55 / 70 | 0.21 |

There is no sign of a regression, and no proven gain. In normal mode the change is -2.8
points, with an upper one-sided 95% limit of +0.2. The rule fixed in advance calls a
regression excluded only after 1800 starts; the last 900 have not been played.

## Review

Independent review on 2026-12-25: [approve with corrections](https://github.com/diegoami/patched-borg-c/issues/620#issuecomment-8068620283). No defect was found in
the game changes. The four findings, M18-F1 to M18-F4, concern records and are corrected.

The reviewer also noted, as no defect, that `0174` could forget its wish for stairs if the
Borg spends four or more turns on spells before going down. Not changed here.

## Not measured

- The import and `0155` in whole games: both arms of the zoo ladder contain them.
- Each of the twenty carries alone, games past 100000 turns, and Lunal mode in whole games: the 18-start pilot enabled it, but no game met its entry condition.
- Munchkin-start Blackguards: 36 of 40 games before and 25 after did not finish (a known stair loop, [borg-zoo#865](https://github.com/diegoami/borg-zoo/issues/865)).

## Official master

`df767401d` on 2026-12-24 is 31 commits past the imported base, with two Borg code
changes (`6f414b6`, `05e89a3`). Not imported.
