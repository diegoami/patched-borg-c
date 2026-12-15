# Review package: 87994255b skipped-Borg findings (`eaf5912fd` and `84bf248d3`)

[Import record](../measurement/IMPORT-87994255.md) ·
[Import issue #591](https://github.com/diegoami/patched-borg-c/issues/591) ·
[PR #592](https://github.com/diegoami/patched-borg-c/pull/592)

**Status:** working notes and reproducible evidence, reviewed.

- **Verdict (2026-12-15, independent reviewer MiniMax-M4): approve with
  corrections.** All nine claims reproduced on the reviewer's own builds.
  The findings F1 to F7 are applied in this revision: records, the Finding A
  reproduction script and the arithmetic check. No product file changes.
  Finding A's disposition may proceed.

- **Finding A** has no carry: it is a `diegoami/neo-angband-tracker` report
  and awaits independent review under the 2026-11-09 non-carried bug-work
  rule. Nothing has been posted to the tracker or to `angband/angband`.
- **Finding B** has a carry, which the owner directed on 2026-12-14
  ([#595](https://github.com/diegoami/patched-borg-c/issues/595)). Its
  verification showed that the carry is a trade (C9, added below); the
  owner chose on 2026-12-14 to merge it as it was (PR #596, `d73fb1219`).

## Scope and pins

The `87994255b` import (`0bd3a45ee`, merge `823729434`) kept every file under
`src/borg/` as the product version (`4.2.6-impact-v17` bytes) and skipped the
two upstream Borg commits past `57ec343de`:

- Official `eaf5912fdfd83be70371ab6b2085604ffbef0890` ("borg: handle zero hp kills")
- Official `84bf248d31647be79c4609dd7e2272d33915a4a0` ("borg: for some reason I thought power was max hp when coding crush")

Pins used in this review package:

| Label | Commit | Role |
| --- | --- | --- |
| Pristine before | `57ec343debeb743092e1b58de48eaeb1255268b0` | Official master before `eaf5912fd` / `84bf248d3` |
| Pristine after | `87994255bc60265f8176d23d2da5ed655e7a6c3d` | Official master containing `eaf5912fd` + `84bf248d3` |
| Consumer `main` | `0bd3a45ee8c87950a5e1ca846c74ed9f0bc6f107` | Imported `87994255b` keeping our `src/borg/` |

## Finding A: upstream `eaf5912fd` leaves 9 of 10 `d <= kill->power` non-kill checks unconverted

### Observation

Official `eaf5912fd` splits `struct borg_kill`'s health field into:

- `kill->cur_hp = (m_ptr->maxhp * pct) / 100` (estimated HP from the health bar)
- `kill->power = kill->cur_hp + 1` ("damage needed to kill")

Under that definition, an attack dealing `d` kills the monster iff `d >= kill->power`
(i.e. `d > kill->cur_hp`), and fails to kill iff `d < kill->power` (i.e. `d <= kill->cur_hp`).
In `src/borg/borg-fight-attack.c`, `eaf5912fd` converted **one** of ten
`d <= kill->power` non-kill checks (`borg_attack_aux_leap_into_battle()`,
line 3345 in `87994255b`, changed to `d <= kill->cur_hp`), and left the other
**nine** comparing `d <= kill->power`:

| Line in `87994255b` | Function | Check kind |
| ---: | --- | --- |
| 316 | `borg_attack_aux_thrust()` | Sleeping-monster wake veto (`continue`) |
| 332 | `borg_attack_aux_thrust()` | Partial-kill danger bonus reduction (`p = p / 10`) |
| 3231 | `borg_attack_aux_whirlwind_attack()` | Sleeping-monster wake veto (`continue`) |
| 3247 | `borg_attack_aux_whirlwind_attack()` | Partial-kill danger bonus reduction (`p = p / 10`) |
| 3329 | `borg_attack_aux_leap_into_battle()` | Sleeping-monster wake veto (`continue`; 16 lines above converted line 3345) |
| 3449 | `borg_attack_aux_maim_foe()` | Sleeping-monster wake veto (`continue`) |
| 3465 | `borg_attack_aux_maim_foe()` | Partial-kill danger bonus reduction (`p = p / 10`) |
| 3599 | `borg_attack_aux_vampire_strike()` | Sleeping-monster wake veto (`return 0`) |
| 3611 | `borg_attack_aux_vampire_strike()` | Partial-kill danger bonus reduction (`p = p / 10`) |

The other ten uses of `kill->power` in `87994255b` are all in
`src/borg/borg-fight-attack.c` and consistent with `power = cur_hp + 1`: the
two caps of twice `power` (lines 201 to 202 and 1148 to 1149), `MIN(dam,
kill->power)` for Tap Unlife (1109), the bolt veto `d < kill->power` (1314)
and the kill bonus `d >= kill->power` (1334), which are the right tests when
`power` is the damage needed to kill, and the spell cap `kill->power > dam +
4` (2589). (`borg-caution.c:820`, `borg_thrust_damage_one(i) >= kill->power`,
is this repository's own line, from improvement I-001 `fe205198d`; the first
version of this map cited it and three wrong line numbers as upstream's.)
(F1.)

### Reproducible evidence on pristine official Angband

Three pristine builds (each built with `-DSUPPORT_BORG=ON -DSUPPORT_TEST_FRONTEND=ON -DSUPPORT_X11_FRONTEND=ON`, each passing **967/967** unit and **5/5** frontend checks):

1. `p-57ec343`: official `57ec343de`
2. `p-8799425`: official `87994255b`
3. `p-8799425-9fix`: official `87994255b` with the 9 `d <= kill->power` expressions in `src/borg/borg-fight-attack.c` changed to `d <= kill->cur_hp`

Measured with the unchanged `docs/audit/c-reports/slay/scenario.c` (`S239`) and
the diagnostic observer `tools/eaf5912-wake-scenario.c` (`WAKE`, level-31
Human Warrior, plain Broad Sword (2d5) (+0,+0), adjacent 8-HP `Small kobold`,
exact lethal damage `d = 9`):

| Fixture / mode | `57ec343de` (before `eaf5912fd`) | `87994255b` (with `eaf5912fd`) | `87994255b` + 9-line fix |
| --- | --- | --- | --- |
| `slay/nonanimal` (exact lethal `d=9`, `p=10`) | `19 / 19 / 19` | **`10 / 10 / 10`** (`p = 10/10 = 1`) | **`19 / 19 / 19`** |
| `slay/animal` (control: White harpy, capped) | `20 / 17 / 20` | `22 / 17 / 22` | `22 / 17 / 22` (unchanged) |
| `eaf5912-wake / awake` (`p_player=10`) | `19` (1/1 passed) | **`10`** (0/1 failed) | **`19`** (1/1 passed) |
| `eaf5912-wake / sleeping` (`avoidance=1`, `p_mon=3`) | `15` (1/1 passed) | **`0`** (0/1 failed — skips lethal kill!) | **`15`** (1/1 passed) |

This defect is in official `eaf5912fd`, **not** in our product `main` (which
keeps carry `0148` and did not take `eaf5912fd`). Duplicate check on
`diegoami/neo-angband-tracker`: no existing issue covers these 9 sites.

## Finding B: `84bf248d3` Crush double-injury fix (active defect in our product `main`)

### Observation

`borg_danger_one_kill()` in `src/borg/borg-danger.c` (lines 2521 and 2780 on
`main` `0bd3a45ee`) tests whether Crush will kill a monster with:

```c
if ((kill->power * (100 - kill->injury)) / 100 < borg.trait[BI_CLEVEL] * 4)
```

in both the melee (`v1 = 0`) and ranged (`v2 = 0`) blocks. Because `kill->power`
is already the current estimated HP (`(m_ptr->maxhp * pct) / 100`), multiplying
by `(100 - kill->injury) / 100` applies the wound fraction twice. In the game
engine (`lib/gamedata/class.txt:1038`, `src/project-mon.c:1036`
`project_monster_handler_MON_CRUSH`), Crush kills strictly when
`mon->hp < 4 * player->lev` and otherwise leaves the monster completely
unharmed while still costing a turn, 6 mana, and `1d(2 * player->lev)` self-damage.

Therefore, for any wounded monster in the band
`4 * clevel <= kill->power` and `(kill->power * (100 - kill->injury)) / 100 < 4 * clevel`,
the Borg clears the monster's danger (`v1` or `v2`) to 0, believes Crush will
kill it, and casts Crush.

*Correction (2026-12-14, found while verifying the carry):* this paragraph first
said every cast in that band has zero effect. It does not. The health bar rounds
HP up, so in part of the band the monster's real HP is below `4 * clevel` and
the cast kills. The carried test stops those casts as well; see C9.

Official commit `84bf248d3` fixes both lines upstream (`if (kill->cur_hp < borg.trait[BI_CLEVEL] * 4)`),
and also contains the `v1 = 0 -> v2 = 0` fix already carried here as `0108`
(`CRUSHV2-66`, #450). On our product (without `eaf5912fd`), the equivalent
standalone fix is `if (kill->power < borg.trait[BI_CLEVEL] * 4)` in both blocks
(a 2-line change to `src/borg/borg-danger.c`, preserving `v2 = 0`).

### Reproducible evidence on consumer `main` (`0bd3a45ee`)

Two builds (each passing **967/967** unit and **5/5** frontend checks):

1. `prod-main`: `main` (`0bd3a45ee`)
2. `prod-crushfix`: `0bd3a45ee` with the two Crush checks changed to `kill->power < borg.trait[BI_CLEVEL] * 4`

Measured with `tools/crush-injury-scenario.c` across all four explicit mode
profiles (unrestricted, munchkin-only, Lunal-only, normal-only; level-26
Necromancer, Crush limit `104`, self-damage `1d52`):

| Mode (identical across all 4 profiles) | `prod-main` (`0bd3a45ee`) | `prod-crushfix` |
| --- | --- | --- |
| `ranged-band`: `dark dwarven lord` (`maxhp=159`, `hp=110`, `power=111`, `injury=30`, `double=77`, dist 5) | `2000 -> 0`, casts Crush (`mbb`), **monster `110->110` alive, player loses 33 HP** (`0/1` fail) | `2000 -> 2000`, `cast_crush=0`, `player_hp_lost=0` (`1/1` pass) |
| `melee-band`: `hill giant` (`maxhp=265`, `hp=120`, `power=132`, `injury=50`, `double=66`, dist 1) | `384 -> 0`, casts Crush (`mbb`), **monster `120->120` alive, player loses 10 HP** (`0/1` fail) | `384 -> 384`, `cast_crush=0`, chooses melee (`+2`), `player_hp_lost=0` (`1/1` pass) |
| `ranged-below` (control: `hp=70`, `power=79 < 104`) | `2000 -> 0`, casts Crush, kills monster | **byte-identical** |
| `ranged-full` (control: full rolled `hp=159`, `injury=0`) | `2000 -> 2000`, `cast_crush=0` | **byte-identical** |
| `melee-full` (control: full rolled `hp=265`, `injury=0`) | `384 -> 384`, `cast_crush=0` | **byte-identical** |

The other direction, measured with the extended fixture
(`tools/verify-crush-injury.py`, nine cases in each of the four profiles):

| Case (every profile) | `main` | With the fix |
| --- | --- | --- |
| Hill giant at 95 HP, adjacent: tracked 106, double-wounded 42, so Crush would kill | casts Crush; giant dies; Borg loses 34 HP | attacks in melee; giant stays at 95 HP |
| Sweep over every HP of a hill giant (265): Crush chosen at HP | 0 to 158 | 0 to 79 |
| Sweep over every HP of an Eog golem (1159): Crush chosen at HP | 0 to 231 | never |

Full 371-case accumulated regression matrix on `prod-crushfix`:
**121 groups / 371 cases, zero failures, `ok: True`, 371/371 byte-identical**
to `docs/measurement/impact-v17/regression-summary.json` (0 log/row/ok diffs,
including `crushv2-66` 4/4).

## Numbered claims for independent review

- **C1 (Finding A, source):** In `87994255b:src/borg/borg-fight-attack.c`, `eaf5912fd` sets `kill->power = kill->cur_hp + 1`, converts line 3345 to `d <= kill->cur_hp`, and leaves the nine listed `d <= kill->power` lines unconverted.
- **C2 (Finding A, `slay/nonanimal`):** On pristine official builds, `docs/audit/c-reports/slay/scenario.c` (`nonanimal`) moves `19 -> 10` from `57ec343de` to `87994255b` and returns `10 -> 19` when the 9 lines are changed to `d <= kill->cur_hp`; `slay/animal` moves `20 -> 22 -> 22`. This fixture corroborates by value only: its own contract passes on all three trees. The fail-before/pass-after evidence is C3.
- **C3 (Finding A, sleeping veto):** On pristine official builds, `tools/eaf5912-wake-scenario.c` moves `awake` `19 -> 10 -> 19` and `sleeping` `15 -> 0 -> 15` across `57ec343de` / `87994255b` / `87994255b + 9fix`.
- **C4 (Finding A, product safety):** Consumer `main` (`0bd3a45ee`) does not suffer from Finding A because `eaf5912fd` was skipped and `0148` was kept.
- **C5 (Finding B, source):** On `0bd3a45ee:src/borg/borg-danger.c`, lines 2521 and 2780 apply `(100 - kill->injury) / 100` to `kill->power` even though `kill->power` is already current estimated HP; no other `kill->injury` site in `src/borg/` double-applies injury.
- **C6 (Finding B, failure and controls):** Run under the four profile settings (unrestricted, munchkin, Lunal, normal), `tools/crush-injury-scenario.c` reproduces futile self-damaging Crush casts on `0bd3a45ee` in both `ranged-band` (`player_hp_lost=33`, `monster_alive=1`) and `melee-band` (`player_hp_lost=10`, `monster_alive=1`) and passes both with the 2-line fix. The cases that must not change are byte-identical between the builds: `ranged-below`, `ranged-full` and `melee-full` (12 pairs), plus `below-band` and `munchkin-below`, added with C9 and the review corrections (20 pairs in all). (F5.)
- **C7 (Finding B, matrix):** The 2-line fix passes the native gate (967/967 + 5/5) and all 371 regression-matrix cases with 0 diffs against `impact-v17/regression-summary.json`.
- **C8 (Mode attribution and limits; corrected, F2):** *Finding B:* the two changed lines have no mode gate. Two choosers evaluate them: `borg_attack()`, used by the normal and the brave think, and `borg_munchkin_mage()`, the caster attack of the munchkin think. The level-26 cases ran under the four profile settings, but munchkin mode is off at that level in every one of them (it is entered only while the maximum character level is below 12, `borg-think-dungeon.c:1482`) and the Lunal think takes no attack decision of its own, so those runs are one configuration repeated and their logs are byte-identical. The munchkin path is measured separately, by two cases added with the corrections: a level-11 Necromancer with munchkin mode on asks `borg_munchkin_mage()` about a stone golem at 50 of 130 HP (tracked 52, limit 44) and casts a useless Crush on `0bd3a45ee` (golem 50 to 50, 7 HP lost), finding nothing to do with the fix; at 30 HP both cast and kill, byte-identically. *Finding A:* five of the nine sites (316, 3231, 3329, 3449, 3599) are skipped while munchkin mode is on (`&& !borg.munchkin_mode`); they act whenever it is off. The other four need `BI_MAXCLEVEL > 15`. Finding A was measured in one configuration only: the slay profile's `borg.txt` (`borg_munchkin_start = FALSE`, `borg_lunal_mode = FALSE`) for the slay runs, and an empty `borg.txt`, the defaults, for the wake runs, which also force `borg.munchkin_mode = false`. Whole-run survival/progress effect is not measured for either finding; normal builds only (no ASan/UBSan).
- **C9 (Finding B, the other direction; added 2026-12-14):** The health bar rounds HP up, so the fix does not only remove futile casts. It casts in a subset of the old test's situations: over character levels 1 to 50, maximum HP 1 to 5000 and every HP value (625 million states) there is no state in which only the fixed test casts (`tools/check-crush-arithmetic.py` reproduces the counts; F3). Among the situations it removes, the cast kills whenever the monster's real HP is below `4 * level`. Measured: a hill giant at 95 HP (tracked 106) is crushed and killed on `main` and attacked in melee with the fix, in all four profiles; Crush is chosen up to 158 HP on a 265-HP giant before and up to 79 HP after; up to 231 HP on a 1159-HP Eog golem before and never after.

## Reproduction

From a checkout on `main` at `0bd3a45ee` or later, with the official commits
present (`git fetch angband master`). (F4: the first version of this section
was prose.)

```sh
# Finding A: exports, builds and measures the three official trees
# (57ec343de, 87994255b, 87994255b with the nine conversions) and prints
# the table; exits 0 when every reading matches.
flock /tmp/angband-validation.lock python3 tools/repro-eaf5912-wake.py \
  --output <new-dir> --jobs 8

# Finding B: the product before the carry against the product with it.
flock /tmp/angband-validation.lock python3 tools/verify-crush-injury.py \
  --build /path/to/0bd3a45ee/build/native --phase before --output <dir>
flock /tmp/angband-validation.lock python3 tools/verify-crush-injury.py \
  --phase fixed --compare-with <dir> --output <other-dir>
flock /tmp/angband-validation.lock python3 tools/verify-native.py
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --build build/native --output <dir>

# C9: the exhaustive count.
python3 tools/check-crush-arithmetic.py
```

## Dispositions

1. **Finding A (`eaf5912fd`):** a canonical `diegoami/neo-angband-tracker` issue, with the corrected citations, the reproduction script, the statement that this product is unaffected and keeps carry `0148`, and the limits (no frequency in play; one configuration measured). Nothing goes to `angband/angband` under the standing pause, and no `borg-rs` proposal is owed: the fix is C-expressible. Filed after the verdict.
2. **Finding B (`84bf248d3` Crush check):** the owner directed the carry on 2026-12-14; it is carry `0155` ([#595](https://github.com/diegoami/patched-borg-c/issues/595), official `84bf248d3` adapted to `kill->power`), prepared and verified. Because C9 shows it is a trade, it was put to the owner, who chose to merge it as it was (PR #596, `d73fb1219`). `0108` is retired against `84bf248d3` ([record](../measurement/RETIRE-0108.md)).

## Review prompt

```text
Review the 87994255b skipped-Borg findings package in diegoami/patched-borg-c
(docs/review/AUDIT-87994255-BORG.md, tools/eaf5912-wake-scenario.c,
tools/crush-injury-scenario.c). Independently verify claims C1 through C9 on
fresh builds of pristine 57ec343de, pristine 87994255b, 87994255b with the 9
`d <= kill->power` sites changed to `d <= kill->cur_hp`, consumer main
0bd3a45ee, and 0bd3a45ee with the 2-line Crush double-injury fix. Check that
no other `kill->power` or `kill->injury` sites were missed, that the controls
are honest and byte-identical, and that the proposed dispositions follow
RULES 5, 14, 19 and the standing pause on angband/angband posts.

Post a verdict of approve, approve with corrections, or do not approve on the
review issue, with numbered findings (severity, file/line, evidence) and a
list of checks performed and claims not verified.
```
