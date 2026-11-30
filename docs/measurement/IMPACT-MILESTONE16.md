# Milestone 16 · Angband c14fa18b0 and five Borg fixes

[Native C impact v16](https://github.com/diegoami/patched-borg-c/milestone/13) ·
[Review issue #563](https://github.com/diegoami/patched-borg-c/issues/563) ·
[Reviewer map](../review/MILESTONE16.md)

| Window | Pin |
| --- | --- |
| Previous milestone | `4.2.6-impact-v15` at `646ebfc2a3a80a0caf87f1ab72fe4bcee0d94343` |
| Product snapshot | `83e3827614c5812889e7fd79e1154f64352c7452` |
| Last runtime change | `046d18d5450a657659b0f811c63dfa13fcd4feb2`, with the same game files as the snapshot |
| Official base | `c14fa18b0c94c29904ce834f243a5d2af1152935`, 17 commits after `574b618c3` |
| Size | Nine first-parent merges through the snapshot, including five runtime PRs |

[Compare v15 to the snapshot](https://github.com/diegoami/patched-borg-c/compare/4.2.6-impact-v15...83e3827614c5812889e7fd79e1154f64352c7452)

## Runtime changes

| Unit | Change and measured result | Evidence |
| --- | --- | --- |
| Official import and `0146` | The import supplies the stair-escape and reincarnation fixes. The local ring guard sends the replacement key only with both ring slots full. All 12 ring layouts and profile combinations passed. | [PR #554](https://github.com/diegoami/patched-borg-c/pull/554), [import audit](IMPORT-C14FA18.md) |
| `0147` | Estimate tracked monster health from the health bar. The 1 HP floating-eye shot fires after the carry in every tested profile. The normal and Lunal-only live cases escape the reproduced death. | [PR #556](https://github.com/diegoami/patched-borg-c/pull/556), [saved scenarios](KILLPOWER-662.md) |
| `0148` | Score attacks against monsters at exactly 0 HP. The follow-up gets the shot against the small 0 HP eye and prevents the reproduced death in normal and Lunal-only. | [PR #559](https://github.com/diegoami/patched-borg-c/pull/559), [saved scenarios](ZERO-HP-ATTACK.md) |
| `0149` | Keep full-table replacements within tracked slots 1–254. Both endpoints were verified across the source and four explicit profiles. | [PR #560](https://github.com/diegoami/patched-borg-c/pull/560), [native endpoint checks](KILLSLOT-656.md) |
| `0150` | Adopt the distance-based light map from tracker #660. Both candidate patches produced the same 15 live traces. #660 also matched known floor lighting at stronger radii, walls and edges. The consumer bounds the scan by sight range and list capacity. | [PR #562](https://github.com/diegoami/patched-borg-c/pull/562), [comparison and replay](LIGHTMAP-644.md) |

The official import retires `0100` and `0123`. The unchanged stair
fixture matched the carried behavior. The reincarnation fixture kept
the correct race and class with the shorter built-in naming sequence.
The new distance-based map locally supersedes the west-only `0081`
hunk. Its upstream-tracking issue [#309](https://github.com/diegoami/patched-borg-c/issues/309)
remains open. The ledger has 147 total and 139 active entries.

## Evidence at the pinned snapshot

The last runtime gate passed 966/966 native unit checks and 5/5
frontend checks. The final carry's exact-head hosted native job also
passed 148 tooling tests, and GitGuardian passed.
[Final carry CI](https://github.com/diegoami/patched-borg-c/actions/runs/46223971761/job/141224790323)

The [frozen matrix receipt](impact-v16/regression-summary.json) has 121
groups, 371 cases and zero failed groups. It comes from the same game
tree as `83e382761`. Against the [v15 matrix](impact-v15/regression-summary.json):

- 362 logs are byte-identical.
- Five reincarnation logs and outcome rows reflect the new naming
  command. Race, class and queue completion match. The key counts are
  23/23/18/18/21 → 13/13/13/14/14.
- Four lighting logs change with matching outcome rows. The open-door
  fixture drops the extra light flag (57 → 41). Three trap fixtures
  report 21 lit squares instead of 37.

The matrix receipt SHA-256 is
`b3df12bc0998a4ef10691abb6eecd33d59641e83fb168839bdb5efb967c3fbd8`.

## Review scope

This is the implementer's evidence package. The targeted tests
exercise unrestricted, munchkin-only, Lunal-only and normal-only
configurations, with the source profiles where available. The saved
replays establish specific behavior. Population survival, progress
and ordinary-game per-mode impact are outside the measured window.

Post-v15 release tooling fixes and the [repository reorganization](https://github.com/diegoami/patched-borg-c/pull/552)
are in the comparison window. The reorganization separates the user
setup guide and developer guide, moves the C archive to Borg Cemetery
and adds the standalone viewer to Angband Tooling. The v16 package
covers the pinned runtime and verification.

## Independent review

The [reviewer approved v16](https://github.com/diegoami/patched-borg-c/issues/563#issuecomment-7265884508)
at `83e3827614c5812889e7fd79e1154f64352c7452`. The fresh 371-case matrix
matched the frozen v16 receipt. The four findings were informational
and the approval keeps this pin for the
[Zoo comparison](https://github.com/diegoami/borg-zoo/issues/846).

The ring table now labels the three phases explicitly (M16-F1), and
the health-bar reproduction command names the `0147`-only after build
(M16-F2). M16-F3 confirms that `0148` is required for the 0 HP case
with a low maximum HP. M16-F4 confirms the preserved Deep Descent
delay distinction and its two byte-identical matrix controls.

For light-map provenance, the adopted source file at `b571bc028`
matches `d8d31359e`. The final runtime includes the consumer sight and
list bounds from `046d18d54`. The independent reproduction covers the
geometry checks. The reviewer reported limits on reproducing the full
live crossings and exact worm replay turn counts.
