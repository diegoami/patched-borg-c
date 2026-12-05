# Do not rest for Recall while poisoned or cut

[Consumer #576](https://github.com/diegoami/patched-borg-c/issues/576) ·
[Official `f514618`](https://github.com/angband/angband/commit/f5146180785e286e175eab3e2e897086b16bc06e) ·
[Audit #572](https://github.com/diegoami/patched-borg-c/issues/572) ·
Related death investigation [#403](https://github.com/diegoami/patched-borg-c/issues/403)

## Harm

While waiting for Word of Recall, `borg_caution()` rests whenever the Borg is
safe, fed and below town. It does not look at poison or cuts, which cost hit
points every game turn. With no cure to hand the Borg rests until it dies.
Every other resting path in `borg_recover()` already refuses to rest while
poisoned or cut; this block was the exception.

Carry `0151` is the official commit as written: the recall rest additionally
requires `!BI_ISPOISONED && !BI_ISCUT`, and a fleeing Borg that is waiting
for Recall tries `borg_heal()` when it does not rest.

## Fixture

`tools/recall-rest-scenario.c` drives one production `borg_caution()`
decision at a safe grid (Dwarf Ranger, DL21, Recall read, fed, five rations).
`tools/verify-recall-rest.py` runs eight cases in each profile (unrestricted,
munchkin, Lunal, normal), 32 in all. The result is whether the first queued
key is the rest (`R`).

| Case | Before | After |
| --- | --- | --- |
| poisoned, calm, no cure | rests | no rest |
| poisoned, fleeing, no cure | rests | no rest |
| cut, calm, no cure | rests | no rest |
| cut, fleeing, no cure | rests | no rest |
| healthy, calm (control) | rests | rests |
| healthy, fleeing (control) | rests | rests |
| poisoned, fleeing, Cure Critical Wounds and Herbal Curing (control) | cures | cures |
| poisoned, fleeing, hill giant adjacent (control) | no rest | no rest |

All four profiles give the same table: 16 of 16 affliction cases flip, 16 of
16 controls are identical. The branch executes in every profile, so none is
recorded as untested. The code has no mode gate.

The "before" build is `main` at `2b140fd5` and the "after" build is the
cherry-pick `2264471e`; the fixture commit `a314ec9d` precedes both.

## Gates

```sh
flock /tmp/angband-validation.lock python3 tools/verify-native.py
flock /tmp/angband-validation.lock python3 tools/verify-recall-rest.py \
  --phase before --output <dir>     # on a build without the carry
flock /tmp/angband-validation.lock python3 tools/verify-recall-rest.py \
  --phase fixed --output <dir>
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --skip-kit --build build/native --output <dir>
```

Native gate: unit 967/967, frontend 5/5. Local regression matrix: 331 case
logs byte-identical to `main`, including the I-002 `fleeheal-408` group
(`flee-low`, `flee-highdanger`, `noflee-wounded`, `flee-full`).

## Limits

- The second hunk (heal while fleeing and waiting for Recall) showed no
  difference on any fixture: our improvement I-002 already heals in the
  survivable case, and the dangerous case is unchanged. It is carried as the
  official commit wrote it, not proven separately.
- The fixture covers the decision, not a whole game. No survival or progress
  measurement was made, and no source-tracker report for this commit was
  located from this lane.
- The first draft of the fixture found that `borg_check_rest()` also needs
  two food items; the I-002 fixture only rests because its potions count as
  food. The rations here make the control honest.
- Tracker-kit matrix groups (40 cases) were not run in this shallow clone; the milestone 17 package ran all 371 cases at the snapshot ([IMPACT-MILESTONE17.md](IMPACT-MILESTONE17.md)).
- The per-mode play effect is not measured; it is requested in [borg-zoo#989](https://github.com/diegoami/borg-zoo/issues/989).
