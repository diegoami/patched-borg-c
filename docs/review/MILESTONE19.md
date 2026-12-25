# Milestone 19 review map

[Evidence package](../measurement/IMPACT-MILESTONE19.md) ·
[Review issue #625](https://github.com/diegoami/patched-borg-c/issues/625)

Review the range from the v18 snapshot `7aba8060a75e8602ad82443ebc857999afdab065` to the product snapshot
`ade23f006b9f06ebff409603a153f6a072e90fe7`. The package records the implementer's claims. Verdict of
2026-12-25: approve with corrections, all made since.

## Setup

```sh
git clone https://github.com/diegoami/patched-borg-c.git patched-borg-c-review
cd patched-borg-c-review
git switch --detach ade23f006b9f06ebff409603a153f6a072e90fe7
git remote add angband https://github.com/angband/angband.git
git fetch angband df767401d73577d5164d635fe8203eb5c95d0470
git remote add source-tracker https://github.com/diegoami/neo-angband-tracker.git
git fetch source-tracker '+refs/heads/*:refs/remotes/source-tracker/*'
```

Use a new build directory: `ui-visuals.c` was renamed, and an old object breaks the fixtures.
The second fetch is needed: the matrix and the source kits read fixtures from tracker commits.

If the date is 24 to 26 December, preload `tools/clock-offset.c` (see its header; it needs no
root), which is on `main` but not in the snapshot. The game adds seasonal monsters
then, and the four `knockout` matrix cases miss their recorded counts.

## The import

1. `578c22524` is the merge of `2b8350958` and `df767401d`. Redo it: `src/borg/borg-messages.c` should be the only conflict.
2. Compare `git show df767401d:src/borg/borg-messages.c` with ours. Every difference should be one of our carries, a comment, or the place of the monster-message block, which ours has before the other handlers.
3. Outside `borg-messages.c`, `git diff 87994255b df767401d -- src lib` and `git diff 2b8350958 578c22524 -- src lib` should make the same changes.
4. Check that no active carry became redundant in the 31 commits.

## Native checks

```sh
flock /tmp/angband-validation.lock python3 tools/verify-native.py
python3 tools/regression-matrix.py --build build/native --output artifacts/v19-matrix
python3 tools/verify-source-batch-20261224.py --phase after --build build/native --output artifacts/v19-kits
python3 tools/verify-phase-twitch.py --phase after --build build/native --output artifacts/v19-phase
```

On a compiler that rejects undeclared functions (GCC 14 and later), take
`tools/phase-twitch-scenario.c` from `main`; the snapshot's copy lacks one include.

Expect 986/986 and 5/5; 371 cases with no failed group; 515 and 20 cases with 0 unexpected.
For the "before" side of the last one, build a worktree at `2b8350958` and pass `--phase before`.

## Whole games

Results are on the `results` branch of borg-zoo: `results/bbc-import-df767401-modes-pilot` for
the import, and `results/bbc-carries-0156-0175-small`, `-medium`, `-big` and `-full` for v18.
The Priest test is in `results/bbc-priests-600-pilot`, `-medium` and `-full`.
Recompute deaths paired by seed.

## Review prompt

```text
Review milestone 19 for diegoami/patched-borg-c, from
7aba8060a75e8602ad82443ebc857999afdab065 to
ade23f006b9f06ebff409603a153f6a072e90fe7. Read the milestone package and
review map first. The runtime change is one import of official Angband
df767401d. Check the conflict resolution in borg-messages.c, the Phase Door
change 6f414b6 and its fixture, and whether any active carry became redundant.
Reproduce the gate, the matrix, the source kits and the Phase Door fixture.
Recompute the zoo figures and check that the wording claims no more than they
support, in particular for the import pilot and for the Priest test.

Post a verdict of approve, approve with corrections, or do not approve. Use
M19-F1 onward for findings, with severity, file and line, concrete evidence and
any reproducer. List which checks you performed and which claims remain
unverified. Record the verdict on issue #625.
```
