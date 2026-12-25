# Milestone 18 review map

[Evidence package](../measurement/IMPACT-MILESTONE18.md) ·
[Review issue #620](https://github.com/diegoami/patched-borg-c/issues/620)

Review the range from the v17 snapshot `4e9d1fd5ef419dcea8c7890572c861a07fa363a9` to the product
snapshot `7aba8060a75e8602ad82443ebc857999afdab065`. The package records the
implementer's claims; no independent verdict exists yet.

## Setup

```sh
git clone https://github.com/diegoami/patched-borg-c.git patched-borg-c-review
cd patched-borg-c-review
git switch --detach 7aba8060a75e8602ad82443ebc857999afdab065
git remote add angband https://github.com/angband/angband.git
git remote add source-tracker https://github.com/diegoami/neo-angband-tracker.git
git fetch angband 87994255bc60265f8176d23d2da5ed655e7a6c3d
git fetch source-tracker '+refs/heads/task/*:refs/remotes/source-tracker/task/*'
git log --first-parent --oneline 4e9d1fd5ef419dcea8c7890572c861a07fa363a9..HEAD
```

If the date is 24 to 26 December, set the clock back or wait: the game adds seasonal
monsters then, and the four `knockout` cases miss their recorded counts.

## Source and ledger

1. Confirm that the import changes no Borg file: `git diff --exit-code b645b3ac6 823729434 -- src/borg`.
2. Compare each patch `0155` to `0175` with its source and applied commits in `patches/series.json`.
3. Read the three adapted picks, `0167`, `0168` and `0169`, against their source commits.
4. Check the reason for leaving out source commit `f1a2c5bd8`: applied to the snapshot, it should fail the matrix group `necrolight-crash`.
5. `0155` and the retirement of `0108` were already reviewed in [#594](https://github.com/diegoami/patched-borg-c/issues/594).

## Native checks

```sh
flock /tmp/angband-validation.lock python3 tools/verify-native.py
python3 tools/regression-matrix.py --build build/native --output artifacts/v18-matrix
python3 tools/verify-source-batch-20261224.py --phase after --build build/native --output artifacts/v18-kits
```

Expect 967/967 and 5/5; 121 groups and 371 cases with no failed group; 515 kit cases with
0 unexpected. Compare the matrix with the
[v18 receipt](../measurement/impact-v18/regression-summary.json) and the
[v17 receipt](../measurement/impact-v17/regression-summary.json): one log differs from v17,
`granitesim-68` `rubble`.

For the "before" side of the kits, build a worktree at `220eeb19b` and pass its
`build/native` with `--phase before`: 515 cases, 0 unexpected.

`tools/sell-refused-sweep.c` is the sweep for `0171`. Link it like a kit scenario (`link()`
in `tools/verify-source-batch-20261224.py`) and run it with `FIX_MODE=inertia` and
`FIX_PROFILE` set to one of the verifier's profile directories: 3 planned sales of
worthless items at `220eeb19b`, 0 at the snapshot.

## Whole games

Results are on the `results` branch of borg-zoo under
`results/bbc-carries-0156-0175-small`, `-medium` and `-big`. Recompute deaths paired by
seed. Check that the package claims no gain and no exclusion.

## Review prompt

```text
Review milestone 18 for diegoami/patched-borg-c, from
4e9d1fd5ef419dcea8c7890572c861a07fa363a9 to
7aba8060a75e8602ad82443ebc857999afdab065. Read the milestone package and
review map first. Check the official import and the four retirements, then the
twenty carries 0156 to 0175 against their source commits. Pay particular
attention to the adapted picks 0167, 0168 and 0169, to the interaction of 0162
and 0174 in borg_caution(), to 0171, whose source kit does not fail before, and
to the source 692 light test that was left out. Reproduce the gate, the matrix
and the source kits. Recompute the zoo figures from the results branch and check
that the wording claims no more than they support.

Post a verdict of approve, approve with corrections, or do not approve. Use
M18-F1 onward for findings, with severity, file and line, concrete evidence and
any reproducer. List which checks you performed and which claims remain
unverified. Record the verdict on issue #620.
```
