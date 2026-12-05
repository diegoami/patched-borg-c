# Port brief: the v16 and v17 Borg carries, for borg-rs

This is a handoff for the Rust worker, which owns the borg-rs adoption stage
([UPSTREAM.md](../../UPSTREAM.md), *Later Rust adoption path*). It lists nine
verified C Borg fixes from the two latest releases, with the evidence a Rust
fix can reuse. It is not an instruction to import C code, and it does not change
the pristine C/Rust parity baseline. This repository (the C lane) does not fetch
or poll borg-rs and has not looked at its source: whether each defect exists in
the Rust Borg is for the Rust worker to establish.

## Pins

| What | Pin |
| --- | --- |
| v16 release | tag `4.2.6-impact-v16`, commit `9a360134c860074c8dfc455ce34e51e80c9a29e7`; official base `c14fa18b0c94c29904ce834f243a5d2af1152935` |
| v17 release | tag `4.2.6-impact-v17`, commit `e08c901ee5fe2eeab41be66efe1809450437fc1c`; official base `57ec343debeb743092e1b58de48eaeb1255268b0` |
| Carries | `patches/0146` to `patches/0154` at the v17 tag; ledger `patches/series.json` |
| Previous release | `4.2.6-impact-v15`, `646ebfc2a3a80a0caf87f1ab72fe4bcee0d94343` (carries up to 0145 are earlier and not covered here) |

Read the files at the v17 tag, not at a moving `main`. The evidence records are
under `docs/measurement/`; the fixtures and verifiers under `tools/`.

## Scope and classification

Each carry is either a fix for a defect in the pristine C Borg, reported on the
source tracker first, or an official Angband Borg commit adopted by the audit
([AUDIT-SKIPPED-BORG-57EC343.md](AUDIT-SKIPPED-BORG-57EC343.md)). Both are bug
fixes, not improvements; the improvement units (I-001 to I-003) are local to
this fork and are not in this brief.

Whether a carry matters to borg-rs depends on what the Rust Borg was ported
from. For every unit, first record one of: **defect present** (reproduce it with
a Rust scenario), **already correct** (say how, with the scenario that shows it),
or **not applicable** (the code path does not exist). Do not port a fix for a
defect that the Rust Borg does not have. A unit that exists in the C Borg only as
a consequence of a C-only structure (for example 0149, a C array index) may have
no Rust equivalent.

## The units

Order is by suggested priority: units with a measured, reproducible harm and a
source-tracker report first. "Before/after" is the C result on this repository's
own fixture.

| Unit | Defect | Evidence record | C fixture and verifier | Before / after in C |
| --- | --- | --- | --- | --- |
| 0148 `ZEROHP-681` | A monster at exactly 0 HP is still alive, but the damage caps make every attack score 0, so the Borg passes up the killing shot and dies to a small monster (paralysis from a floating eye) | [ZERO-HP-ATTACK.md](ZERO-HP-ATTACK.md); tracker [#662](https://github.com/diegoami/neo-angband-tracker/issues/662), [PR #681](https://github.com/diegoami/neo-angband-tracker/pull/681) | `tools/verify-killpower-662.py --zero-cap`; saved scenarios in `diegoami/angband-scenarios` at `42292ec145c7a7c1b1358ef42a28c7369c84382e` (`killpower-662`) | 0 HP ranged probe: no shot, then Magic Missile. Live 0 HP eye in the normal and Lunal-only profiles: dies after paralysis before, early cast and survives after. 150 observations matched; 50 controls byte-identical |
| 0147 (now official `53a2faa`) | Tracked monster health rounded through a percentage, so a 1 HP floating eye had tracked power 0 and the 1 HP shot was never fired. 0148 depends on this | [KILLPOWER-662.md](KILLPOWER-662.md); tracker [#662](https://github.com/diegoami/neo-angband-tracker/issues/662), official [#6862](https://github.com/angband/angband/pull/6862) | `tools/verify-killpower-662.py` | 15 cases, 150 observations; the 1 HP eye shot fires after the fix in every profile; 3 full-health controls byte-identical. The local patch is retired in v17 because official `53a2faa` replaces it: port the behaviour, not the patch |
| 0149 `KILLSLOT-656` | Once the monster table is full, replacement slots were drawn from 2 to 255 but scans cover 1 to 254; a record in slot 255 went stale and inflated the active count | [KILLSLOT-656.md](KILLSLOT-656.md); tracker [#656](https://github.com/diegoami/neo-angband-tracker/issues/656), [PR #676](https://github.com/diegoami/neo-angband-tracker/pull/676) | `tools/verify-killslot-656.py` (fixture read from tracker evidence commit `e7a766b34f8d696d3cb879e81d3f1a855b81c8c9`) | Upper endpoint slot 255 / count 255 / unscanned before; slot 254 / 254 / scanned after. Lower endpoint 2 / 254 before, 1 / 254 after. Ordinary allocation unchanged. 30 observations |
| 0150 `LIGHTMAP-644` | The Borg took light strength as the map radius, so it forgot an awake monster stepping from real light into a square it wrongly believed lit | [LIGHTMAP-644.md](LIGHTMAP-644.md); tracker [#644](https://github.com/diegoami/neo-angband-tracker/issues/644), [#660](https://github.com/diegoami/neo-angband-tracker/pull/660), official [#6872](https://github.com/angband/angband/pull/6872) | `tools/lightmap-geometry-scenario.c`, `tools/verify-lightmap-644.py` | Known floor grids that differ from the engine's personal light: torch 12 to 0, lantern 12 to 0, lantern at map edge 4 to 0, bright light 96 to 0, bright light next to a wall 77 to 0, unlight 0 to 0. The official patch alone leaves lantern 8, edge 4, bright 96, wall 77. The C consumer additionally bounds the scan by sight range and list capacity |
| 0151 `RECALLREST-F514618` | While waiting for Word of Recall the Borg rests whenever safe, even poisoned or cut, and can rest until death; every other rest path already refused | [RECALL-REST-F514618.md](RECALL-REST-F514618.md); official [`f514618`](https://github.com/angband/angband/commit/f5146180785e286e175eab3e2e897086b16bc06e) | `tools/recall-rest-scenario.c`, `tools/verify-recall-rest.py` | 8 cases per profile (unrestricted, munchkin, Lunal, normal), 32 total. 16 of 16 affliction cases flip from resting to not resting; 16 of 16 controls identical, including cure-in-pack and adjacent monster |
| 0152 `NOREPEAT-9E4FDFF` | A failed staff, rod, wand or activation repeats up to 99 times in the game, each repeat a game turn the Borg does not re-read | [NO-REPEAT-9E4FDFF.md](NO-REPEAT-9E4FDFF.md); official [`9e4fdff`](https://github.com/angband/angband/commit/9e4fdff22be2e803850bccc43e28460b743ff080) | `tools/no-repeat-scenario.c`, `tools/verify-no-repeat.py` | 96 cases, seeds 1 to 12, staff and rod, four profiles. Rod seed 1: 8 failures and 9 game turns before, 1 and 1 after. All 96 take exactly one game turn after the fix. The fix is the repeat count sent with the command, so this applies to the Rust Borg only if it issues the same commands |
| 0153 `BRAND-D6649B9` | Weapon brands were read through the wrong index, so the Borg misjudged brand multipliers and swap values | [BRAND-D6649B9.md](BRAND-D6649B9.md); official `d6649b9` | `tools/brand-scenario.c`, `tools/verify-brand-d6649b9.py` | 44 fixture cases: 40 misread before, 44 right after; one swap valuation moves 113399 to 118799. Brand names are `wep brand <element>2` or `3` in the trait table |
| 0154 `HASTE-2512255` | The speed trait followed the game's timed effects only in part: haste and sprint +10, terror +5, slow and stone skin not at all | [HASTE-2512255.md](HASTE-2512255.md); official `2512255`; guard from tracker [#647](https://github.com/diegoami/neo-angband-tracker/issues/647); relocation defect [#695](https://github.com/diegoami/neo-angband-tracker/issues/695) | `tools/haste-scenario.c`, `tools/verify-haste-2512255.py` | 24 cases in four profiles; all five effects misread before. Speed trait after: haste or sprint +10, terror +10, slow -10, stone skin -5. See the warning below |
| 0146 `BACKUPRING-683` | Official #6831 always sends the replacement-ring key in the emergency ring swap; the game asks for it only when both ring slots are full, so with a slot open the key stayed queued. The carry sends it only with both slots full | [IMPORT-C14FA18.md](IMPORT-C14FA18.md); tracker [#683](https://github.com/diegoami/neo-angband-tracker/issues/683), official [#6831](https://github.com/angband/angband/pull/6831) | `tools/backup-ring-scenario.c`, `tools/verify-backup-ring.py` | 12 cases (3 layouts, 4 profiles): both slots full, three keys and correct equip; one slot open, two keys and correct equip with no leftover key. Only relevant if the Rust Borg has the official three-key swap |

Four of these (0151 to 0154) and the replacement of 0147 are official Angband
Borg commits, so a Rust port tracking upstream Borg changes may already contain
them, or may reach them through its own upstream tracking. Check before porting.

## Warning for 0154: the official commit hides a defect

Official `2512255` moves about 220 lines of monster-message parsing (equipment
"is unaffected", monster pain, kills and deaths, spell messages, fear states)
inside the handler for the Word of Destruction message, so those messages are
parsed only just after a Word of Destruction. The C carry does not take that
relocation; it is reported as tracker #695 and was never posted to official
Angband. If the Rust Borg follows `2512255` literally it inherits the defect:
13 regression-matrix fixtures failed in C until the relocation was left out.

The C carry also adds a guard: the monster pain loop skips messages that begin
with "You ", because the player's own "You feel yourself slow down." and "You are
no longer stunned." were taken for a monster in pain. Port the guard with the
speed handling, not separately.

## What the C evidence does and does not cover

- **Decision level.** Every fixture tests one Borg decision or one state update
  at a staged position. None measures survival, depth or progress. The per-mode
  play effect is not measured in any configuration; the zoo is asked in
  [borg-zoo#989](https://github.com/diegoami/borg-zoo/issues/989) (0151 to 0154)
  and [borg-zoo#992](https://github.com/diegoami/borg-zoo/issues/992).
- **Modes.** The C fixtures run in the unrestricted, munchkin-only, Lunal-only
  and normal-only profiles where the branch can be reached (RULES 19), and say
  where a configuration is unreachable by construction. Do the same: a gate that
  disables the change makes two builds identical, which is not a measurement.
- **Fixtures link C objects.** The C scenarios are linked against the C Borg
  objects and drive production functions such as `borg_caution()`,
  `borg_use_staff()` and `borg_zap_rod()` plus the game's own text UI and main
  loop. They do not transfer to Rust unchanged. What transfers is the staging
  (character, inventory, position, seed), the observation (which key was queued,
  which slot was used, which trait value was read) and the expected before and
  after values in the table above. Build the Rust scenario against the real Rust
  input and action seam; do not mock the decision.
- **Not in the C evidence:** wands and activations for 0152; the danger hunk of
  0154 (not observable on any fixture, taken by inspection); the failure-cancel
  path of 0152.
- **Regression matrix.** C regression is the 121-group, 371-case matrix
  (`tools/regression-matrix.py`, [IMPACT-MILESTONE17.md](IMPACT-MILESTONE17.md)).
  It is a C artefact; a Rust equivalent must be built, not assumed.

## Constraints for the Rust worker

- Follow borg-rs's own instructions, rules, plan and checkpoint first. If they
  conflict with this brief, describe the conflict; do not work around it.
- Keep the original pristine C/Rust parity baseline separate. A fix that makes
  Rust diverge from a pinned pristine C Borg needs an explicit target change, as
  [UPSTREAM.md](../../UPSTREAM.md) states.
- Every unit gets a fail-before / pass-after scenario and a negative control in
  the Rust implementation, with the per-mode results recorded; do not
  generalise from one mode.
- Record provenance for each ported fix: the C carry, the source-tracker issue
  and the official commit where there is one. Keep the credit of the official
  authors (Adam Goodman wrote `9e4fdff`, `d6649b9` and `2512255`).
- Nothing here is to be posted to official Angband. Reusable defects found while
  porting go to the source tracker first, per the standing routing.
- This repository will not fetch borg-rs. Reply on the relevant
  source-tracker issue or hand results back through the owner.

## Prompt

Paste the text below into a borg-rs session.

---

Port the verified C Borg fixes listed in
`docs/measurement/BORG-RS-CARRIES.md` of https://github.com/diegoami/patched-borg-c
to the Rust Borg, where the Rust Borg has the same defect.

Freeze the reference at the v17 release tag `4.2.6-impact-v17`
(commit `e08c901ee5fe2eeab41be66efe1809450437fc1c`; official base
`57ec343debeb743092e1b58de48eaeb1255268b0`) and read that document and the
evidence records it links at that tag, not at a moving main branch. The v16
window is `4.2.6-impact-v16` (`9a360134c860074c8dfc455ce34e51e80c9a29e7`, base
`c14fa18b0c94c29904ce834f243a5d2af1152935`). Read the carries as
`patches/0146` to `patches/0154` and the ledger `patches/series.json`.

Before doing any work, read **borg-rs's own** instructions, rules, plan or
session notes and latest checkpoint, and inspect its live ownership, issues and
pull requests. Follow that repository's process and any existing owner
authorization. This handoff prescribes no branches, labels, numbering, merge
policy or gate names. If its rules block a step, describe the conflict instead
of working around it. Do not modify patched-borg-c, the source tracker's
historical records or another session's work.

For each of the nine units, in the suggested order (0148, 0147 behaviour, 0149,
0150, 0151, 0152, 0153, 0154, 0146):

1. Decide whether the Rust Borg has the defect: **present**, **already correct**
   or **not applicable**. Support the decision with a Rust scenario that
   reproduces the C staging (character, inventory, position, seed) through the
   real Rust input and action seam. Do not mock the decision under test.
2. Where present, show the failing result first, then the fix, then the passing
   result, with the same observation and expected values as the C record, and
   an unchanged negative control. Record the result per mode configuration
   (unrestricted, munchkin or Lunal only, normal only), and state which
   configurations cannot reach the changed branch. A gate that disables the
   change is not a measurement.
3. Several units are official Angband Borg commits (0147, 0151 to 0154). Check
   whether borg-rs already has them through its own upstream tracking before
   porting. For 0154, do **not** take official `2512255`'s relocation of the
   monster-message block into the Word of Destruction handler (reported as
   https://github.com/diegoami/neo-angband-tracker/issues/695), and port the
   "You " guard on the monster pain messages together with the speed handling.
4. Keep the original pristine C/Rust parity baseline separate. A change that
   makes Rust diverge from a pinned pristine C Borg needs the owner's explicit
   target change; ask rather than assume. Do not use the C Borg in place of the
   Rust Borg unnoticed.
5. Record provenance for each ported fix (the C carry, the source-tracker issue
   and the official commit), and keep the credit of the official authors.

Decision-level scenarios are the requested evidence. Survival, depth and
per-mode play effect are not claimed and are requested separately of the zoo.
Report what was ported, what was found already correct or not applicable, and
what remains, with exact results. Nothing is to be posted to official Angband.
