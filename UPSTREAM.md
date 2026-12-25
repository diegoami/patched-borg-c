# C source baseline

- Canonical source: https://github.com/angband/angband
- Imported pristine master: `e473720ed88a0f0c7ca66815cef3000eb4a38bc3`
- Current checked upstream master at bootstrap: the same commit.
- Source reports/proposals: https://github.com/diegoami/neo-angband-tracker
- Source C reference: `c-borg-reference`, not that fork's Neo `master`.
- Consumer checkpoint: https://github.com/diegoami/patched-borg-c/issues/1

The bootstrap preserves Angband ancestry and all runtime source/data. Its
changes are session documentation, build-verification tooling and contained CI.
Original README and inherited workflows are preserved in docs/upstream-reference;
licences, contributors and original technical docs are retained in place.
There are no gameplay patches at bootstrap. See patches/series.json for carries.

Use named read-only source remotes. Fetching a newer upstream does not itself
change the product baseline; record deliberate integrations and patch retirements
in a normal PR. No automatic version chase, publication or upstream submission.

## Delivery and official tracking (owner decision,2026-11-06)

Deliver our Angband build with the integrated Borg. The current C Borg is not
a drop-in module for an arbitrary stock executable. Keep official angband/angband
as the game base rather than evolving an unrelated engine fork.

Check/fetch the official master head through the named push-disabled angband
remote at each active integration cycle and before importing/delivering game
changes. Record exact official/product pins and the check receipt on checkpoint1.
The2026-11-06 check still returns e473720ed88a0f0c7ca66815cef3000eb4a38bc3;
there is no upstream source advance to import at that observation. Broad review
may remain a deliberate weekly activity; head tracking is part of normal work,
not an unattended watcher or automatic merge/release.

When upstream moves, integrate deliberately through a normal PR with native
gates, applicable controlled scenarios, compatibility review and patch-retirement
audit. Retire a local correction only after its upstream replacement is actually
incorporated/rebuilt/verified. Keep historical measurement/death source/build/data
identities immutable; a new product version does not rewrite old records.

## Import of official master 42cd156ac (2026-11-12)

Merged angband/angband master `42cd156ac9f95ddf4311e88dd7ad462292d6d1d6`
(12 commits past `e473720ed`) on `task/import-angband-42cd156`. The one
conflict, in `borg_backup_swap`, resolves to the upstream form. Upstream moved
`borg_dont_react` into `borg.dont_react`, so `generate_keypress` in `borg.c`
now uses the field again.

Patch retirement audit: carries 0001 (safer emergency swap) and 0002 (knockout
reaction gate) are retired because official master now contains the fixes.
The unchanged tracker fixtures fail with the upstream hunks reversed and pass
on the merged build (swap: 5 fail-before/pass-after, 4 controls identical;
knockout: 1 fail-before/pass-after, 3 controls identical). The knockout fixture
reads the removed global, so `tools/verify-knockout.py` maps the name at
compile time for the after phase only; the fixture file is unchanged. Native
gate on the merge: exit 0. Reproducing the "before" tree: from the import head, run
`git revert --no-commit 42cd156ac d90bdfcc7 8c75bdccb bc67c099e 9d062a64d`
(the five upstream Borg commits), commit on a scratch branch, then
`python3 tools/measure-native.py prepare --ref <scratch> --output <dir>` and
pass `<dir>/build` as `--baseline-build` / `--before-build` to
`tools/verify-swap.py` and `tools/verify-knockout.py`. Fixtures are the
unchanged tracker commits `1b67370d` (swap) and `3de1e312` (knockout);
`tools/regression-matrix.py` carries the same compile-time mapping for its
knockout group. Upstream range: 12 commits, 5 Borg and 7 non-Borg (four rest
handling, TERM_XTRA_CLEAR, object-file ordering, Windows open dialog).
The baseline `e473720ed` stays the pristine
reference for old measurements and death records. Per-mode (unrestricted,
Lunal-only, normal-only) effect of the merged hunks is not measured.

## Import of official master 574b618c3 (2026-11-19)

Merged angband/angband master `574b618c3bfec595f3503a58f8e488b1c4ae3a46`
(10 commits past `42cd156ac`: 3 Borg, 7 non-Borg). The three Borg commits
are the upstream versions of local carries:

| Carry | Ledger id | Upstream commit | File | Form |
|---|---|---|---|---|
| 0144 | TPORTCHECK-593 | `95387b06f` | borg-escape.c | byte-identical |
| 0092 | HEALCHANCE-364 | `b5747369b` | borg-caution.c | byte-identical |
| 0017 | CBUG-0239 | `007bea95c` | borg-trait.c | refined |

The first two merge cleanly with no change to the product tree. The one
conflict, in `borg_notice_equipment()`, resolves to the upstream form: it
keeps the largest slay multiplier across slots (`MAX`) where carry 0017
OR-ed the multipliers (`|=`). The two differ only when two slots hold the
same race slay with different multipliers (3 and 5 OR to 7, a value no
item has); the upstream form is the one the combat code uses. The
kill-trait (`BI_WK_*`) lines are identical. Other carries in that file are
untouched.

Non-Borg range: trap display consistency (`574b618c3`), SDL2 control values
(`3c8ed38`), discarded-const warnings (`fb3c9ea`), Windows open dialog
(`7e8bad3`) and three workflow changes, which land under
`docs/upstream-reference/workflows/` (rename-detected, as in the previous
import); `.github/` is unchanged.

Patch retirement audit (`tools/verify-retire-574b618.py`): the three
unchanged tracker fixtures (`382acb7b9` tportcheck-593, `f88fee1e3`
healchance-364, `25b011863` slay-239) run against three builds, each
behind its own native gate:

- before: the import head with only `007bea95c b5747369b 95387b06f`
  reverted (scratch commit, not pushed);
- carry: the pre-import product `b0bacee06`, where the carries apply;
- after: the import head.

Results: every defect mode fails before and passes carry and after with
the outcome rows its carry verifier recorded (scrolls: landing_ok 0 -> 1,
uses_destruction 1 -> 0; danger/unique/risky heals 0/18/27 -> 100/32/20;
animal auto 17 = without -> 20 = with). Every control is byte-identical
across all three phases. Carry and after logs are byte-identical for all
eight modes, so the upstream form replaces each carry on its fixture. The
slay fixture uses a single Slay Animal x2 weapon, so it cannot tell `MAX`
from `|=`. Native gates: after (merge `ec5778b92`) unit 966/966, frontend
5/5; before 966/966, 5/5; carry 965/965, 5/5 (upstream adds one unit
check). Normal builds only: the ASan phases of the original slay verifier
were not rerun. The per-carry verifiers keep their original carry-PR
provenance asserts and are historical.

Accumulated regression matrix (`tools/regression-matrix.py`, every earlier
carry's fixture, local and tracker kit groups): 371 cases, no failed group,
on both the import build and the pre-import build `b0bacee06`. All 371
logs and outcome rows are byte-identical between the two builds; the 15
cases whose logs differ from their recorded baselines (rows unchanged) are
the same on both, so none of them comes from this import.

Reproducing the before tree: from the import merge, run
`git revert --no-commit 007bea95c b5747369b 95387b06f`, commit on a scratch
branch or detached worktree, run `tools/verify-native.py` there, do the same
in a checkout of `b0bacee06`, then
`python3 tools/verify-retire-574b618.py --before-tree <before> --carry-tree <carry> --output <dir>`.

The pristine baseline `e473720ed` and the previous import `42cd156ac` stay
the references for old measurements and death records. The per-mode effect
(unrestricted, Lunal-only, normal-only) of the merged hunks is not measured:
on their fixtures the product behaves exactly as it did with the carries.

## Import of official master c14fa18b0 (2026-11-28)

Imported 17 commits after `574b618c3` in the integration tracked by
[consumer #553](https://github.com/diegoami/patched-borg-c/issues/553).
The import retires `0100` and `0123` after testing their upstream
replacements. The upstream emergency ring fix also gets a local prompt
guard (`0146`) so an open ring slot leaves no stray keys in the queue.
See [the import verification](docs/measurement/IMPORT-C14FA18.md) for
the native gate, ring layouts and carry replacement evidence.

## Import of official master 57ec343de (2026-12-04)

Merged angband/angband master `57ec343debeb743092e1b58de48eaeb1255268b0`
(21 commits past `c14fa18b0`) with the owner's instruction to prefer our
Borg. Every file under `src/borg/` is the pre-import product version: no
upstream Borg hunk is taken, including the three files that conflicted
(`borg-cave-light.c`, `borg-flow-kill.c`, `borg-messages.c`) and the 21 that
merged cleanly. Everything outside `src/borg/` takes upstream (UI/SDL2
dialogs, headers and doxygen comments, monster recall frightened text,
learnable REGENERATE, chest-trap parsing, artifact activation message,
Windows paint crash, option page indexing, randart tv_freq).

Upstream Borg commits not taken (audited against our carries in
[docs/measurement/AUDIT-SKIPPED-BORG-57EC343.md](docs/measurement/AUDIT-SKIPPED-BORG-57EC343.md),
consumer #572): `380ab30` flow_kill per monster, `9e4fdff` repeated
commands, `53a2faa` health-bar monster health, `f514618` no Recall rest
while poisoned/cut, `d6649b9` Borg brand, `559d1c5` light-map radius,
`2512255` haste handling. No carry is retired by this import: a carry is
retired only after its upstream replacement is incorporated and verified
(RULES 5, 8), so `patches/series.json` is unchanged. Choosing which of
these to adopt, or to retire carries against, is a later patch-retirement
audit.

Native gate on the merge: unit 967/967, frontend 5/5, exit 0. The one extra
unit check is upstream's. The regression matrix and mode-per-configuration
measurement were not rerun: the Borg sources are byte-identical to the
pre-import product, so only the non-Borg engine changes are new.

Follow-up (2026-12-05): carries 0102 and 0147 are retired against upstream
`380ab30` and `53a2faa`; see
[docs/measurement/RETIRE-0102-0147.md](docs/measurement/RETIRE-0102-0147.md).

Follow-up (2026-12-05): the other skipped Borg commits are adopted as carries
0151 `f514618`, 0152 `9e4fdff`, 0153 `d6649b9` and 0154 `2512255` (the last
without its move of the message-parsing block, which is an upstream defect, and
with a pain-message guard); `559d1c5` needs nothing adopted (0150 kept). Each
carries a fixture and per-profile result in docs/measurement. At the next import
the carries that are official commits taken as written (0151, 0152 and 0153) are
retired the same way as 0102 and 0147; 0154 stays, as it differs from the
official commit.

Follow-up (2026-12-05, milestone 17 review corrections): carry 0029 is also
retired, because official `d6649b9` contains the same hunk; see
[docs/measurement/RETIRE-0029.md](docs/measurement/RETIRE-0029.md). The official
commit `2512255`'s relocation of the message block is reported on the source
tracker as #695.

## Import of official master 87994255b (2026-12-14)

Merged angband/angband master `87994255bc60265f8176d23d2da5ed655e7a6c3d`
(`4.2.6-333-g87994255b`, 16 commits past `57ec343de`: 2 Borg, 14 non-Borg)
tracked in [consumer #591](https://github.com/diegoami/patched-borg-c/issues/591),
keeping the "prefer our Borg" policy. Every file under `src/borg/` keeps the
pre-import product version (`b645b3ac6`): `borg-fight-attack.c` conflicted with
carry `0148`, and the four cleanly merging Borg files (`borg-danger.c`,
`borg-flow-kill.c`, `borg-flow-kill.h`, `borg-projection.c`) were also kept as
ours. All 30 non-Borg files take upstream cleanly (module cleanup refactor,
`o*.h` doxygen markup, SDL2 disabled controls, chest-trap parser leaks/init and
unit test tweaks, monster lore counters/flags/recall text, `character_dungeon`
clear timing, idle animation and recall redraw cleanup, curse timeout decrement
and savefile load filter).

Patch-retirement audit ([docs/measurement/IMPORT-87994255.md](docs/measurement/IMPORT-87994255.md)):

- **Retired:** `0151` (`f514618`), `0152` (`9e4fdff`) and `0153` (`d6649b9`).
  All three official commits were already in the product tree verbatim
  (`git cherry-pick --no-commit` empty on `main`), and their unchanged fixtures
  pass on the `87994255b` build across all four mode profiles (32/32, 96/96,
  44/44). `0154` (`2512255`) stays active because it omits upstream's
  message-block relocation defect (tracker #695) and keeps the pain-message
  guard (24/24 on `87994255b`). Ledger moves to 151 entries, 137 active.
- **Kept (`ZEROHP-681`, `0148`, #558):** upstream `eaf5912fd` + `84bf248d3`
  were not taken. Tested against the `0148`-reversed `87994255b` base, carry
  `0148` passes all 150 `ZERO-HP-ATTACK` observations + 50 controls and tracker
  `zero-681` (`ant_zero` 0 -> 6, controls identical). Upstream `eaf5912fd` +
  `84bf248d3` fixes the 0-HP decisions and gives `ant_zero` = 6, but fails the
  unchanged `ZERO-HP-ATTACK` fixture (48 mismatches, 50 differing controls from
  `power = cur_hp + 1`), shifts `zero-681`'s `ant_one` control (6 -> 8), and
  fails 5 matrix groups (9 cases, 49 log diffs), including a real regression in
  `slay/nonanimal` (`19 -> 10`) where `eaf5912fd` left 9 of 10 `d <= kill->power`
  non-kill checks in `borg-fight-attack.c` unconverted. Because `84bf248d3` is
  not taken, `0108` (`CRUSHV2-66`, whose `v2 = 0` hunk appears in `84bf248d3`
  alongside the crush injury change) also stays active.
- **Re-confirmed kept:** `0150` (`LIGHTMAP-644`, #561; no upstream light-map
  changes after `559d1c5`, 7/7 geometry checks pass on `87994255b`) and `0146`
  (`BACKUPRING-683`, #553; no upstream `borg-item-wear.c` change, 12/12 ring
  checks pass).

Follow-up (2026-12-14): on owner direction the Crush check of `84bf248d3`
is carried as `0155`, adapted to `kill->power` (author kept); see
[docs/measurement/CRUSH-INJURY-84BF248.md](docs/measurement/CRUSH-INJURY-84BF248.md).
It is a trade: the Borg no longer casts a Crush that cannot kill, and
casts Crush one health-bar step later than before, never at a monster with
ten times the limit in maximum HP. `eaf5912fd` stays skipped. `0108` is
retired against `84bf248d3`, whose `v2 = 0` line the product has; the
artifact of `0155` carries it as unchanged context
([docs/measurement/RETIRE-0108.md](docs/measurement/RETIRE-0108.md)).

Gates on `823729434`: native unit 967/967, frontend 5/5, tooling 148/148;
full regression matrix 121 groups / 371 cases, zero failures, 371/371
byte-identical to pre-import `main` and frozen Milestone 17 receipt. Whole-run
per-mode effect was not measured (owed to `borg-zoo`). Historical baselines
(`e473720ed` through `57ec343de`) remain immutable for old records.

## Check of official master df767401d (2026-12-24)

31 commits past the imported `87994255b`; not imported. The Borg code changes
are `6f414b6` (Phase Door waste) and `05e89a3` (message block). Both need the
usual import audit. See
[the source batch record](docs/measurement/SOURCE-BATCH-20261224.md).

## Import of official master df767401d (2026-12-25)

Merged the 31 commits after `87994255b` as `578c22524` ([#623](https://github.com/diegoami/patched-borg-c/issues/623)),
including the new Borg commits. Only `src/borg/borg-messages.c` keeps the product version. No
carry is retired. See [the import record](docs/measurement/IMPORT-DF767401.md).

## Later Rust adoption path

The owner confirmed a second-stage path: canonical native C tracker reports and
fixes -> verified C consumer here -> borg-rs adoption. The Rust worker owns that
stage. It may target behavior parity with a pinned corrected consumer version,
or implement individual verified fixes directly in Rust with linked provenance
and the same native scenarios/controls. Preserve the original pristine C/Rust
parity baseline separately; known C bugs must not disappear from that contract
without an explicit target change. C-only patches are not automatically present
in a Rust implementation when those C Borg files are excluded from linking.

Improvements (owner decision, 2026-11-09): behavior/strategy improvements are
local to this fork, implemented as labelled improvement units; they are never
proposed to the source tracker or official Angband, and never represented as
carries. Only verified bug fixes take the upstream/carry routing.

Escape hatch (owner decision, 2026-11-09): a bug that does not seem fixable in
C can be proposed to borg-rs even without a C fix, because it may be more
feasible in Rust. Record the proposal on the canonical source-tracker issue
with the C infeasibility evidence and the verified C fixtures/scenarios a Rust
fix could reuse, cross-linked from the consumer investigation. Proposals are
outbound write-ups only; the C lane still does not poll or fetch borg-rs,
dispatch Rust work, or alter the parity contract without an explicit target
change.

The existing borg-rs project already builds a Rust static library and its engine
integration selects BORG_IMPL=c or rust using the native input seam/FFI. A future
adoption here would bring that integration into the same official-tracking C
engine, pinning engine/data/options/ABI and verifying both implementations. This
repository remains C-only now; this is the agreed later-stage contract, not a
claim that Rust is already integrated or permission for proactive Rust polling.

A port brief for the v16 and v17 carries (0146 to 0154), with the evidence a Rust fix can reuse and a prompt for the Rust worker, is [docs/measurement/BORG-RS-CARRIES.md](docs/measurement/BORG-RS-CARRIES.md). It is a handoff only; this lane does no Rust work.

Interface references inspected only at the owner's request:
- https://github.com/diegoami/borg-rs/blob/main/borg-rs/Cargo.toml
- https://github.com/diegoami/borg-rs/blob/main/angband/CMakeLists.txt
- https://github.com/diegoami/borg-rs/blob/main/docs/REVIEW.md

### Targeted Borg-fork survey at the owner's request

On2026-11-06, agoodman00/angband is the maintained Borg-focused development
fork found in the targeted C survey. Its published borg1 and do_not_use heads
both equal e473720ed, also official master at the check. It is not currently
a separate ahead-of-official behavior reference. APW's public VBorg/ZBorg posts
contain useful historical fixes, but verified updates found were2018–2019 for
older Angband3.4.1/Zangband2.4.0. AngbandPlus describes a variant archive. These
are candidate donor histories, not proof of superior performance on current
Angband. Route a reusable defect/fix through canonical tracker evidence and
consumer controls; do not merge an old fork wholesale or assume equal rules.

- https://github.com/agoodman00/angband/branches
- https://www.innovapain.com/borg/
- https://github.com/NickMcConnell/AngbandPlus/blob/master/README
