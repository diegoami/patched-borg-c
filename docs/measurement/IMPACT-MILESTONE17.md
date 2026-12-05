# Milestone 17 · Angband 57ec343de and four adopted Borg carries

[Native C impact v17](https://github.com/diegoami/patched-borg-c/milestone/14) ·
[Review issue #584](https://github.com/diegoami/patched-borg-c/issues/584) ·
[Reviewer map](../review/MILESTONE17.md)

| Window | Pin |
| --- | --- |
| Previous milestone | v16 product snapshot `83e3827614c5812889e7fd79e1154f64352c7452` (the `4.2.6-impact-v16` tag, if the owner has pushed one, points here) |
| Product snapshot | `4e9d1fd5ef419dcea8c7890572c861a07fa363a9`; the game tree equals the one the matrix ran on (`6afb44eb`) |
| Official base | `57ec343debeb743092e1b58de48eaeb1255268b0`, 21 commits after `c14fa18b0` |
| Size | 12 first-parent merges through the snapshot: 7 runtime or ledger PRs, 5 docs or tooling |

[Compare v16 to the snapshot](https://github.com/diegoami/patched-borg-c/compare/83e3827614c5812889e7fd79e1154f64352c7452...4e9d1fd5ef419dcea8c7890572c861a07fa363a9)

## Runtime changes

| Unit | Change and measured result | Evidence |
| --- | --- | --- |
| I-003 | The class-specific munchkin start is opt-in (`borg_munchkin_by_class` defaults to false). 63 profile-loader cases before and after (seven profiles, nine classes); survival and depth not measured. | [PR #567](https://github.com/diegoami/patched-borg-c/pull/567), [#566](https://github.com/diegoami/patched-borg-c/issues/566) |
| Official import | Official master `57ec343de` merged keeping our `src/borg/`: the Borg bytes equal `0847a73`. Only non-Borg engine files changed (SDL2 dialogs, monster recall text, learnable REGENERATE, chest-trap parsing, a Windows crash, option pages, randart frequency). | [PR #571](https://github.com/diegoami/patched-borg-c/pull/571), [#570](https://github.com/diegoami/patched-borg-c/issues/570) |
| `0102`, `0147` retired | Official `380ab30` and `53a2faa` replace them. 0102 takes the upstream text; 0147 was already byte-identical. 331 of 331 case logs unchanged. | [PR #575](https://github.com/diegoami/patched-borg-c/pull/575), [record](RETIRE-0102-0147.md) |
| `0151` | Official `f514618`: no Recall rest while poisoned or cut. A new fixture flips 16 of 16 affliction cases in four profiles. | [PR #577](https://github.com/diegoami/patched-borg-c/pull/577), [record](RECALL-REST-F514618.md) |
| `0152` | Official `9e4fdff`: no auto-repeat of staff, rod, wand and activation commands. 96 cases in four profiles: a failed command takes one game turn after, up to nine before. | [PR #579](https://github.com/diegoami/patched-borg-c/pull/579), [record](NO-REPEAT-9E4FDFF.md) |
| `0153` | Official `d6649b9`: weapon brands read through the right index. 40 of 44 fixture cases misread before, 44 of 44 right after. One swap valuation moves (113399 to 118799). | [PR #581](https://github.com/diegoami/patched-borg-c/pull/581), [record](BRAND-D6649B9.md) |
| `0154` | Official `2512255` haste handling, hand-merged without its relocation of the message block, plus a pain-message guard. 24 cases in four profiles; all five effects misread before. | [PR #583](https://github.com/diegoami/patched-borg-c/pull/583), [record](HASTE-2512255.md) |

The source of the four carries is the audit
[AUDIT-SKIPPED-BORG-57EC343.md](AUDIT-SKIPPED-BORG-57EC343.md) ([#572](https://github.com/diegoami/patched-borg-c/issues/572)).
`559d1c5` (light-map radius) was audited and not adopted: carry 0150 is kept.
Docs and tooling in the window: the v16 package and verdict (PRs 564, 565),
the Parametrized-Borg references (569), the audit and `--skip-kit` flag (573)
and the takestair-71 profile fix in the matrix tool (574). The ledger has 151
entries and 140 active (v16: 147 and 139): carry 0029 is retired by
correction M17-F2 ([record](RETIRE-0029.md)) after the review found it redundant.

## Evidence at the pinned snapshot

Every runtime PR passed the native gate before merge: 967/967 unit and 5/5
frontend checks, and the hosted `native` job (which includes the 148 tooling
tests) and GitGuardian. The final carry's hosted run:
[native on PR 583](https://github.com/diegoami/patched-borg-c/actions/runs/47462771315/job/145492089817).

The [frozen matrix receipt](impact-v17/regression-summary.json) has 121
groups and 371 cases, zero failed groups, the same shape as the v16 matrix. It
was first frozen as the 104 local groups (331 cases, `--skip-kit`); the 17 kit
groups (40 cases) need tracker commits that a shallow checkout lacks. The
independent review fetched them from `diegoami/neo-angband-tracker` by the exact
commits of `KIT_GROUPS`, and the receipt was refreshed to the full matrix
(correction M17-F7). The 331 local cases are identical to the first receipt.
Against the [v16 matrix](impact-v16/regression-summary.json), over the 371
common cases:

- 360 logs are byte-identical and 368 outcome rows are identical.
- Three `knockout` logs and rows move (reaction counts `1/7`, `1/3`, `1/4`
  become `0/6`, `0/2`, `0/3`; the deltas 6, 2 and 3 are unchanged). Cause:
  carry 0154's guard no longer takes the player's own "You are no longer
  stunned." for a monster in pain ([tracker #647](https://github.com/diegoami/neo-angband-tracker/issues/647)).
- Two `swaptrial-31` logs change one line (`weapon_swap_value` 113399 to
  118799), no outcome row. Cause: carry 0153.
- Five logs change only by the `0 1 Enter` key prefix (`resielec-174/elec` and
  four `rings` cases), no outcome row. Cause: carry 0152.
- One kit log, `clockreset-246/main`, loses one note line
  (`# Leaving Munchkin Mode. (No Stairs seen)`), outcome row identical. Cause:
  I-003: the kit's profile does not set `borg_munchkin_by_class`, so it follows
  the default I-003 flipped. The review bisected it: the v16 pin reproduces the
  recorded hash and the I-003 merge `da1ae9487` already gives the new one.

That is eleven log differences over 371 cases (ten over the 331 local cases),
each with one cause and none unattributed. Matrix receipt SHA-256:
`c34609670c30971626d26b9633f302030a2325cc8b4e7bde459723ecd8aaeb9a`.

## Review scope

This is the implementer's evidence package. The targeted fixtures exercise
unrestricted, munchkin-only, Lunal-only and normal-only configurations; none of
the four carries has a mode gate. Nothing here measures survival, depth or
progress: the per-mode play effect of 0151 to 0154 is not measured in any
configuration and is requested from the zoo in
[borg-zoo#989](https://github.com/diegoami/borg-zoo/issues/989); that of I-003
is requested in [borg-zoo#992](https://github.com/diegoami/borg-zoo/issues/992).

Known limits stated up front:

- The danger hunk of 0154 (a real haste is no longer counted twice) is not
  observable on any fixture, because danger has a floor on monster energy; it is
  taken by code inspection. The `borg_find_all_items()` call at each step and
  the sprint check in the haste-cast decision are not exercised.
- Official `2512255` moves about 220 lines of monster-message parsing inside the
  Word of Destruction handler. That is not taken. It is reported on the source
  tracker as [#695](https://github.com/diegoami/neo-angband-tracker/issues/695)
  (correction M17-F1); nothing is posted to official Angband.
- Wands and activations are not exercised by the 0152 fixture.
