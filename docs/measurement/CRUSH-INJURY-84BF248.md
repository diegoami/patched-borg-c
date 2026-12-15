# Crush is judged on the monster's current HP once

[Consumer #595](https://github.com/diegoami/patched-borg-c/issues/595) ·
[Official `84bf248d3`](https://github.com/angband/angband/commit/84bf248d31647be79c4609dd7e2272d33915a4a0)
(Adam Goodman) · [Review package #594](https://github.com/diegoami/patched-borg-c/issues/594)
(Finding B of [AUDIT-87994255-BORG.md](../review/AUDIT-87994255-BORG.md))

## Harm

`borg_danger_one_kill()` has two Crush blocks, one for the melee danger
(`v1`) and one for the ranged danger (`v2`). Each decides whether Crush will
kill the monster and then clears that danger, which is how
`borg_attack_aux_crush()` prices the spell. Before the carry the test is

    (kill->power * (100 - kill->injury)) / 100 < borg.trait[BI_CLEVEL] * 4

`kill->power` is already the monster's current estimated HP, read from the
health bar, and `kill->injury` is how far it is wounded. The test applies
the wound a second time. Its comment called `power` the total HP, which is
what the official commit's title refers to.

Angband's Crush (`lib/gamedata/class.txt`, the Necromancer's
`[Dark Rituals]`) kills a monster only when its HP is below four times the
caster's level, and leaves every other monster unharmed
(`src/project-mon.c`, `project_monster_handler_MON_CRUSH`). The caster pays
a turn, 6 mana and 1d(2 × level) HP either way. So whenever a monster's
double-wounded value is below the limit while its real HP is at or above
it, the Borg clears a danger that Crush cannot remove, casts, and loses HP
and mana for nothing.

## What the carry changes

Carry `0155` is the official commit adapted: both tests read
`kill->power < borg.trait[BI_CLEVEL] * 4`. This tree's `power` is the
health-bar estimate that upstream's `cur_hp` holds; upstream's `eaf5912fd`,
which introduces `cur_hp`, is not taken (#558). The commit's other two
hunks need nothing: its `v2 = 0` is already carried as `0108`, and its
comment change in `borg_thrust_damage_one()` describes `power` as the
damage needed to kill, which is not what `power` means here. Taken as
`99e3d14fc` (`cherry-pick -x`, author kept, the adaptation written into the
commit message) and merged in PR #596 as `d73fb1219`, the owner having
chosen on 2026-12-14 to take the trade as it is. The artifact of the carry
carries the `v2 = 0` line as an unchanged context line; it does not add it
([RETIRE-0108.md](RETIRE-0108.md)).

**This is a trade, not a one-way repair.** The health bar rounds HP up:
the tracked value is never below the monster's real HP and can be up to a
tenth of its maximum above it. The two tests therefore differ as follows.

- **Before:** Crush is cast whenever the double-wounded value is below the
  limit. That includes every situation in which the new test casts, and
  more. In the extra part the cast kills when the real HP is below the
  limit and is futile at or above it.
- **After:** Crush is cast only when the tracked HP is below the limit, so
  **every Crush the Borg casts kills**. But a monster whose real HP is
  below the limit while its tracked HP is rounded to the limit or above is
  no longer crushed, although Crush would kill it. The Borg finishes it by
  other means until the next health-bar step, when Crush is cast again.
  For a monster with ten times the limit or more in maximum HP (1,040 at
  level 26) the lowest step is already rounded to the limit, so Crush is
  never cast at it.

The same test is in official `84bf248d3`.

## Fixture

`tools/crush-injury-scenario.c` stages a level-26 Necromancer (Crush limit
104, self-damage 1d52) with one monster, runs the production `borg_attack()`
chooser and performs a chosen spell with the engine's cast command.
`tools/verify-crush-injury.py` runs eleven cases under each profile setting
(unrestricted, munchkin, Lunal, normal): 44 cases per build. A spell that
fails its cast roll leaves monster and caster untouched, which the checks
on effects reject.

| Case (every profile) | Before (`main`) | After |
| --- | --- | --- |
| **Defect.** Dark dwarven lord at 110 of 159 HP, 5 grids away: tracked 111, double-wounded 77 | casts Crush; monster 110 → 110; Borg loses 33 HP | no cast; loses 0 |
| **Defect.** Hill giant at 120 of 265 HP, adjacent: tracked 132, double-wounded 66 | casts Crush; monster 120 → 120; Borg loses 10 HP | attacks in melee; loses 0 |
| **Trade.** Hill giant at 95 HP, adjacent: tracked 106, double-wounded 42 | casts Crush; giant dies; Borg loses 34 HP | attacks in melee; giant stays at 95 HP |
| **Defect, munchkin path.** Level-11 Necromancer on a staircase, munchkin mode on, stone golem at 50 of 130 HP, 2 grids away: tracked 52, double-wounded 20, limit 44 | `borg_munchkin_mage()` casts Crush; golem 50 → 50; Borg loses 7 HP | no action; loses 0 |
| Same, golem at 30 HP: tracked 39 | casts Crush; golem dies; loses 8 HP | byte-identical |
| Hill giant at 79 HP, adjacent: tracked 79 | casts Crush; giant dies; loses 34 HP | byte-identical |
| Dark dwarven lord at 70 HP, 5 grids away: tracked 79 | casts Crush; lord dies; loses 24 HP | byte-identical |
| Dark dwarven lord at full HP (159), 5 grids away | no cast | byte-identical |
| Hill giant at full HP (265), adjacent | attacks in melee | byte-identical |

The three defect rows flip under all four profile settings (12 cases): the
Borg no longer casts a Crush that cannot kill. The trade row also flips
under all four (4 cases): the Borg no longer casts the Crush that would
have killed a giant at 95 HP. The other 20 logs are byte-identical between
the builds. The rows are the same under all four settings.

Before is `main` at `d0aefd9f0` and after is `99e3d14fc`.

## Sweeps

Two more cases ask the chooser at every HP value from the monster's
maximum down to 0, refreshing the record through the production update
each time. No spell is performed.

| Monster (rolled maximum HP), limit 104 | Before: Crush chosen at HP | After: Crush chosen at HP |
| --- | --- | --- |
| Hill giant (265) | 0 to 158; 104 to 158 cannot kill | 0 to 79; all kill |
| Eog golem (1159), no spells | 0 to 231; 104 to 231 cannot kill | never |

The result is the same under all four profile settings. An arithmetic
check with the product's rounding function, `tools/check-crush-arithmetic.py`,
agrees with both rows and covers more: over character levels 1 to 50,
maximum HP 1 to 5000 and every HP value (625 million states), there is no
state in which only the carried test casts.
At level 26 the states the carry removes split into 1,181,354 with real HP
at or above the limit and 430,489 with it below. These counts weight every
state equally and are not frequencies in play.

## Mode attribution (RULES 19)

Corrected on review (F2 of #594). The first version said the fixture shows
the change executing in the munchkin configuration. It did not.

The changed lines have no mode gate. Two choosers evaluate them:
`borg_attack()`, used by the normal and the brave think, and
`borg_munchkin_mage()`, the caster attack of the munchkin think.

- **Normal, and the profile settings.** The nine level-26 cases ran under the
  four profile settings, but munchkin mode is off at level 26 in every one of
  them: it is entered only while the maximum character level is below 12
  (`src/borg/borg-think-dungeon.c:1482`). The Lunal think takes no attack
  decision of its own. Those runs are one configuration repeated, and their
  logs are byte-identical. The Lunal and munchkin settings do not gate the
  lines.
- **Munchkin mode.** Shown by the two `munchkin-*` cases, added with the
  corrections: a level-11 Necromancer with `borg.munchkin_mode` on, asking
  `borg_munchkin_mage()`. The changed branch executes there and flips
  exactly as at level 26. The window in which this is possible is
  Necromancer levels 10 and 11: Crush is a level-10 spell and munchkin mode
  ends at 12.
- **Unreachable by construction.** Every other class. Crush is a Necromancer
  spell: the only spell source of `MON_CRUSH` in `lib/gamedata` is the
  Necromancer's `[Dark Rituals]`, and `borg_crush_spell` is set only in
  `borg_attack_aux_crush()`, which returns before setting it when
  `borg_spell_okay(CRUSH)` is false. That includes the frozen v1 cohort
  (Human Warrior, seeds 11, 29 and 47): a run there would compare the build
  with itself, so it is recorded as not exercised, not as neutral.

Not measured: how often each situation occurs in play, what a Necromancer
does instead in the trade row over a whole fight, and the effect on
survival or progress in any configuration. That belongs to a Necromancer
arm in the zoo ([borg-zoo#1026](https://github.com/diegoami/borg-zoo/issues/1026)).

## Gates

```sh
flock /tmp/angband-validation.lock python3 tools/verify-native.py
flock /tmp/angband-validation.lock python3 tools/verify-crush-injury.py \
  --build /path/to/main/build/native --phase before --output <dir>
flock /tmp/angband-validation.lock python3 tools/verify-crush-injury.py \
  --phase fixed --compare-with <dir> --output <other-dir>
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --build build/native --output <dir>
```

Native gate: unit 967/967, frontend 5/5, on `main` and on `99e3d14fc`.
The verifier exits 0 in both phases with no unexpected case in 44; the 20
logs that must not change are byte-identical. Full regression matrix on
`99e3d14fc`: 121 groups, 371 cases, zero failed groups, and all 371 case
logs and outcome rows byte-identical to
`impact-v17/regression-summary.json`, including the four `crushv2-66` cases
(carry `0108`). Tooling tests 148/148.

## Limits

- One decision per case, not a fight. The fixture runs the attack chooser;
  the caution phase, which runs first in a real turn, and the monster's own
  turns are not modelled. In particular it does not show how often the old
  build repeats a futile Crush: `borg_attack_aux_crush()` refuses the spell
  at low caster HP (`CURHP + 10 < 4 × level`, and in simulation
  `CURHP − 2 × level <= 50`), so the number of repeats depends on the
  caster's HP and the self-damage rolls.
- Whether the trade is a net gain is not established. Established: the old
  build casts Crush at monsters it cannot kill, and the carried build never
  does; the carried build forgoes Crush where the old one used it to kill.
- Crush fails its cast roll at seed 84 for the level-11 caster, so the two
  munchkin cases use seed 2, where the cast succeeds in both. A failed cast
  is not a successful one and is rejected by the checks on effects.
- Normal builds only; no sanitizer phase.

## Follow-up (not part of this carry)

The health bar's lower bound for a monster's HP is one step below its
tracked value. A test that casts while that lower bound is below the limit
would keep Crush against large monsters at low HP, at the price of a known
chance of a futile cast inside the last step. That is a new rule, not a
carry: it would go to the source tracker first with its own evidence and
wait for review.
