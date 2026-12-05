# Milestone 17 review map

[Evidence package](../measurement/IMPACT-MILESTONE17.md) ·
[Review issue #584](https://github.com/diegoami/patched-borg-c/issues/584)

Review the range from the v16 snapshot
`83e3827614c5812889e7fd79e1154f64352c7452` to the product snapshot
`4e9d1fd5ef419dcea8c7890572c861a07fa363a9`. The package records the
implementer's claims; no independent verdict exists yet.

## Source and ledger checks

1. Confirm the second parent of import merge `779952b9a` is official
   `57ec343debeb743092e1b58de48eaeb1255268b0` and that
   `git diff 0847a73 7e5d0f0a1 -- src/borg` is empty (the import left the Borg
   as it was).
2. Check each patch artifact `0151` to `0154` against the application and
   source commits in `patches/series.json`. `0154` records two applied commits:
   the official hunks (`f05c8186`, author kept) and our guard (`6afb44eb`).
3. Read the official commit `2512255` and confirm the claim that it moves the
   monster-message block of `borg_parse_aux()` inside the handler for
   "There is a searing blast of light!", and that taking the haste hunks without
   that move keeps carries 0071, 0120 and the knockout path.
4. Check that `0102` (upstream text) and `0147` (already identical) are
   justified retirements against `380ab30` and `53a2faa`.

```sh
git clone https://github.com/diegoami/patched-borg-c.git patched-borg-c-review
cd patched-borg-c-review
git switch --detach 4e9d1fd5ef419dcea8c7890572c861a07fa363a9
git remote add angband https://github.com/angband/angband.git
git fetch angband 25122558fc599061ec23787cfa28802039896b08 57ec343debeb743092e1b58de48eaeb1255268b0
git diff --exit-code 6afb44eb HEAD -- src lib CMakeLists.txt configure.ac
git log --first-parent --oneline 83e3827614c5812889e7fd79e1154f64352c7452..HEAD
```

## Native checks

```sh
flock /tmp/angband-validation.lock python3 tools/verify-native.py
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --output artifacts/v17-review-matrix
```

Expect 967/967 unit and 5/5 frontend checks, then 121 groups and 371 cases.
Compare the case rows and log hashes with the
[frozen v17 summary](../measurement/impact-v17/regression-summary.json) and with
the [v16 summary](../measurement/impact-v16/regression-summary.json): the eleven
log differences are three `knockout` (carry 0154), two `swaptrial-31` (0153),
five key-prefix logs (0152) and `clockreset-246/main` (I-003). The 40 kit cases
need the source tracker's evidence objects; fetch each commit of `KIT_GROUPS` in
`tools/regression-matrix.py` by its full SHA from `diegoami/neo-angband-tracker`,
or pass `--skip-kit` for the 104 local groups and 331 cases.

The targeted verifiers run from the snapshot checkout and take the build to
test with `--build`; the fixture source is always the snapshot's. Build each
pin with the native gate and pass its `build/native`. "Before" is the first
parent of the carry's merge, "after" is the merge.

| Carry | Before / after | Command and expected result |
| --- | --- | --- |
| 0151 | `4b9b5a18b` / `245177f36` | `tools/verify-recall-rest.py --phase before`, then `--phase fixed`: 16 of 16 affliction cases flip in four profiles, healthy controls rest on both. [Record](../measurement/RECALL-REST-F514618.md) |
| 0152 | `245177f36` / `ccc6013da` | `tools/verify-no-repeat.py --phase before`, then `--phase fixed`: 96 cases, every one a single game turn after. [Record](../measurement/NO-REPEAT-9E4FDFF.md) |
| 0153 | `ccc6013da` / `47309b30a` | `tools/verify-brand-d6649b9.py --phase before`, then `--phase fixed`: 40 of 44 misread before, 44 of 44 after. [Record](../measurement/BRAND-D6649B9.md) |
| 0154 | `47309b30a` / `4e9d1fd5e` | `tools/verify-haste-2512255.py --phase before`, then `--phase fixed`. For the negative control build `f05c8186` (the official hunks without the guard) and run `--phase unguarded`: haste and slow outlive their end messages. [Record](../measurement/HASTE-2512255.md) |
| 0102, 0147 | `0847a733f` / `4b9b5a18b` | Unchanged `flowkillhall-98` and `newkill-95` fixtures via the matrix `--only` options. [Record](../measurement/RETIRE-0102-0147.md) |

The fixtures' positive cases matter less than their controls: the unbranded
dagger (0153), the no-effect case (0154), the healthy rest (0151) and the
seeds that succeed first time (0152).

## Review prompt

```text
Review milestone 17 for diegoami/patched-borg-c, from
83e3827614c5812889e7fd79e1154f64352c7452 to
4e9d1fd5ef419dcea8c7890572c861a07fa363a9. Read the milestone package and
review map first. Check the import and the two retirements, then each of the
four carries 0151 to 0154 against its official commit. Pay particular
attention to 0154: verify that official commit 2512255 moves the
monster-message block inside the Word of Destruction handler, that the
hand-merge keeps the carries, that the "You ..." guard is necessary (negative
control) and sufficient, and that the knockout count change is the spurious
reaction it is said to be. Reproduce the gate, the matrix and the targeted
fixtures you can run, and check that all ten differing logs against v16 have
the one cause stated. Do not infer a population performance gain from these
fixtures; per-mode play effect is not measured.

Post a verdict of approve, approve with corrections, or do not approve.
Use M17-F1 onward for findings with severity, file and line, concrete
evidence and any reproducer. List which checks you performed and which
claims remain unverified. Record the verdict on issue #584.
```
