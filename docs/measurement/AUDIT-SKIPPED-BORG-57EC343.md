# Audit of the Borg commits skipped by the 57ec343de import

[Audit issue #572](https://github.com/diegoami/patched-borg-c/issues/572) ·
[Import issue #570](https://github.com/diegoami/patched-borg-c/issues/570)

The import of official master `57ec343de` kept every file under `src/borg/`
as it was (see [UPSTREAM.md](../../UPSTREAM.md)). Seven upstream Borg commits
were not taken. This audit asks of each: does it overlap a local carry, does
it behave the same as that carry on the carry's own fixtures, and what would
adopting it change. It changes no product file. Nothing here retires a carry
or adopts a commit; those are recommendations for the owner.

**Status (2026-12-05):** the owner chose to merge the skipped commits in while keeping
our carries (step 5 of this audit). `380ab30` and `53a2faa` retired carries 0102
and 0147; `f514618`, `9e4fdff`, `d6649b9` and `2512255` are carries 0151 to 0154;
`559d1c5` needs nothing adopted (0150 kept, its other hunk already on `main`).
The table below is the audit as first written, updated in its last column.

## Result

| Upstream commit | Overlapping carry | Finding | Recommendation |
| --- | --- | --- | --- |
| `380ab30` per-monster state in `borg_flow_kill()` | 0102 FLOWKILLHALL-98 | Same behaviour: 331 matrix cases, no row or log difference | Retire 0102 in favour of the upstream form |
| `53a2faa` monster health from the health bar | 0147 KILLPOWER-662 | `main` already contains every change of the commit: the cherry-pick is empty | Retire 0147; no code change |
| `559d1c5` light map radius | 0150 LIGHTMAP-644 | Not equivalent: the upstream form fails 5 of the 7 geometry fixtures that the carry passes | Kept 0150. Its other hunk (`borg-light.c`) is already on `main` as our own `b571bc02`: nothing to adopt |
| `2512255` haste handling | 0120 LUNALTELE-193, 0071 PAINMSG-197 and the knockout reaction path (all in `borg-messages.c`) | Upstream wins every conflict: 13 matrix cases in three carry groups fail. Cause: the commit moves the whole monster-message block inside the Word of Destruction handler | Hand-merged without that move, with a pain-message guard: carried as 0154, [#582](https://github.com/diegoami/patched-borg-c/issues/582) |
| `9e4fdff` repeated commands | none | Clean apply; item-use keys gain a `0 1 Enter` prefix; fixture rows unchanged | Carried as 0152, [#578](https://github.com/diegoami/patched-borg-c/issues/578) |
| `f514618` no Recall rest while poisoned or cut | none | Clean apply; no fixture exercises it | Candidate bug carry: needs a source issue and a fixture (carried as 0151, [#576](https://github.com/diegoami/patched-borg-c/issues/576)) |
| `d6649b9` brand handling | none | Clean apply; one swap valuation changes (113399 to 118799) | Carried as 0153, [#580](https://github.com/diegoami/patched-borg-c/issues/580). The audit first said no carry overlaps; the milestone 17 review found carry 0029 (light modifier counted once) is the same change as one hunk of this commit, retired in [RETIRE-0029.md](RETIRE-0029.md) |

Retiring 0102 or 0147 follows RULES 5 and 8: replace the carry only in a
normal PR that rebuilds and re-verifies. Doing so would put upstream text into
`src/borg/`, so it waits for the owner to lift the 2026-12-04 instruction to
prefer our Borg for these hunks.

## Method

Each commit is applied alone on top of `main` (`7e5d0f0a1`) in a scratch
worktree. A commit that conflicts with a carry is applied with the upstream
side winning, which is what retiring the carry would do. The resulting tree
is built and the local regression matrix (331 cases, every earlier carry's
fixture whose files live in this repository) is run and compared with the
matrix on `main`, per case: the summary row and the byte content of the log.
The 40 cases of the tracker-kit groups need tracker commits that a shallow
clone lacks, so they were not run (`--skip-kit`, added with this audit).

The matrix baseline on `main` has one failing group, `takestair-71` (case
`lunal`: `goes_for_item` 0, expected 1). It fails identically on the
pre-import head `0847a73`, so it is not caused by the import. The cause is
[#567](https://github.com/diegoami/patched-borg-c/pull/567): the fixture
reaches the Lunal path through the Warrior's class default
(`borg_munchkin_by_class`), which is now off. It needs the fixture's profile
to say so explicitly; that is separate from this audit and unchanged here.
Every commit below shows the same failing case and no other, unless noted.

## Per commit

### `380ab30` and carry 0102 (source #98)

The commit declares `skip_monster` inside the monster loop and sums the
neighbouring walls with `hall_walls` reset per monster and the test made
after counting. Carry 0102 clears both per monster in the same places. The
differences are the declaration scope and a moved comment.

With the upstream form: 331 cases, failing group `takestair-71` only, zero
row differences, zero byte-different logs. That includes the four
`flowkillhall-98` cases (`hall`, `hallctl`, `leak`, `reverse`) and
`newkill-95`.

### `53a2faa` and carry 0147 (source #662)

`git cherry-pick --no-commit 53a2faa` on `main` leaves an empty diff, and
`git diff main angband/master -- src/borg/borg-flow-kill.c` shows no line
about monster health. The carry and the upstream commit are the same change
to `borg-flow-kill.c`. The related carry 0148 (zero-hit-point attack scoring,
`borg-fight-attack.c`) is not in this commit and stays.

### `559d1c5` and carry 0150 (source #644)

The commit is the official radius-only fix that
[LIGHTMAP-644.md](LIGHTMAP-644.md) compared and passed over. Carry 0150 uses
the engine's distance and line of sight. Applied as the commit's two files
(`borg-cave-light.c`, `borg-light.c`), the unchanged
`tools/lightmap-geometry-scenario.c` gives, as differences from the engine's
personal light:

| Fixture | `main` (0150) | `559d1c5` form |
| --- | ---: | ---: |
| torch | 0 | 0 |
| lantern | 0 | 10 |
| edge | 0 | 4 |
| bright | 0 | 98 |
| wall | 0 | 79 |
| unlight | 0 | 0 |
| capacity | 0 | 1126 |

`main` passes all seven; the upstream form passes torch and unlight only. The
counts for lantern, edge, bright and wall differ slightly from the
comparison table in LIGHTMAP-644.md, which measured the earlier official
patch, not this merged commit. The saved gameplay scenarios of that document
were not rerun here.

### `2512255` haste handling

The commit rewrites `borg-messages.c` (292 lines added, 234 removed across six
files). Applied with upstream winning the conflicts, the build passes but
three groups regress: `knockout` 4 cases (reaction counts 7/3/4/6 become
4/1/2/4), `painmsg-197` 6 cases (`recognised` 1 to 0) and `lunaltele-193` 3
cases (`lunal_after` 0 to 1). The removed lines include the carries' message
handling. The haste change itself is taken by a manual merge that keeps those carries
(carry 0154, [HASTE-2512255.md](HASTE-2512255.md)): the failures come from the
commit moving the whole monster-message block (about 220 lines) inside the
handler for "There is a searing blast of light!", not from the haste change.

### `9e4fdff` repeated commands

Adds `borg_no_repeat_action()`, which sends `0`, `1`, Enter before the
`z`, `u`, `a` and `A` item commands so the game does not repeat them, and
moves `borg_failure` into `borg.status`. No carry overlaps and the commit
applies cleanly. All 331 rows are unchanged; five logs differ only by the
key prefix (`resielec-174/elec`, and four in `rings`: `both-ready`,
`left-ready`, `right-control`, `right-charging-left-ready`). No fixture
exercises the repeat itself, so the benefit is unproven here.

### `f514618` recall rest while poisoned or cut

Rests for Recall only when not poisoned or cut and heals while fleeing and
waiting. No carry overlaps; zero log differences because no fixture reaches
it. The commit message describes a real harm (resting to death with a cure in
the pack). To become a carry it needs a fail-before/pass-after fixture and a
source-tracker issue first (RULES 14).

### `d6649b9` brand handling

Twelve files, 481 lines added. The commit applies cleanly. One of its
hunks (the duplicate light modifier line) is the same change as carry 0029;
the first version of this audit missed that. All rows are unchanged. Two `swaptrial-31` logs differ:
`weapon_swap_value` 113399 becomes 118799. It changes how branded weapons are
valued, which is a behaviour change: RULES 19 requires a result per mode
configuration before adoption.

## Reproduce

```sh
git fetch angband master   # push-disabled remote of angband/angband
git worktree add --detach ../audit-wt main
cd ../audit-wt
cmake -S . -B build/native -DSUPPORT_BORG=ON -DSUPPORT_TEST_FRONTEND=ON -DSUPPORT_X11_FRONTEND=ON
cmake --build build/native --parallel 4
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --skip-kit --build build/native --output ../matrix-main
# per commit C in 380ab30 9e4fdff f514618 d6649b9 2512255:
git reset --hard main
git cherry-pick --no-commit C || { git cherry-pick --abort; git cherry-pick --no-commit -X theirs C; }
cmake --build build/native --parallel 4
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --skip-kit --build build/native --output ../matrix-C
# 559d1c5 is taken as its two files, because -X theirs does not compile:
git reset --hard main && git checkout 559d1c5 -- src/borg/borg-cave-light.c src/borg/borg-light.c
```

Compare the `matrix-C` and `matrix-main` case logs and the summary rows with
`diff`. The geometry fixture is linked against the build's objects as in
`tools/verify-lightmap-644.py`.

## Limits

- No survival, progress or per-mode measurement. Nothing was adopted, so
  RULES 19 is owed to whichever commits the owner chooses to adopt.
- The kit groups (40 cases) were not run, and the saved-scenario verifiers
  of 0147, 0149 and 0150 need the tracker checkout and scenario repository,
  which this session did not have. The equivalence of 0147 rests on the empty
  cherry-pick, and that of 0102 on the matrix and the code comparison.
- The matrix and the geometry scenario are fixtures, not play. "Same" means
  the same outcome rows and logs on those fixtures.
