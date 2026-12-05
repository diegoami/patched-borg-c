# Do not auto-repeat Borg device commands

[Consumer #578](https://github.com/diegoami/patched-borg-c/issues/578) ·
[Official `9e4fdff`](https://github.com/angband/angband/commit/9e4fdff22be2e803850bccc43e28460b743ff080)
(Adam Goodman) · [Audit #572](https://github.com/diegoami/patched-borg-c/issues/572)

## Harm

When a staff, rod, wand or equipped activation fails, Angband repeats the
command, up to 99 times, unless a repeat count was given. The Borg decides one
action per game turn and keeps no state across a repeat, so each repeated
attempt spends a game turn without the Borg re-reading the situation.

The commit does three things: it sends `0`, `1`, Enter (a repeat count of one)
before the `z`, `u`, `a` and `A` item commands; it cancels a repeat after a
failure and clears the "Cancelled" message; and it moves the failure flag into
`borg.status` so the message parser can see it during a repeat. It is carried as
written (`fee0698e`, author kept). It overlaps no carry.

## Fixture

`tools/no-repeat-scenario.c` queues the production `borg_use_staff()` or
`borg_zap_rod()` keys and lets the game's text UI and main loop consume them
(a Human Warrior at character level 1 with a Staff of Detect Evil or a Rod of
Detection, which fail often). `tools/verify-no-repeat.py` runs staff and rod over
seeds 1 to 12 in each profile (unrestricted, munchkin, Lunal, normal): 96 cases.
The measure is game turns spent on one Borg decision.

| Case (every profile) | Before | After |
| --- | --- | --- |
| rod, seed 1 | 8 failures, 9 game turns | 1 failure, 1 game turn |
| rod, seeds 2 and 8 | 2 failures, 3 turns | 1 turn |
| rod, seed 4; staff, seed 4 | 2 failures, 3 turns | 1 turn |
| rod, seeds 3 and 11; staff, seed 3 | 1 failure, 2 turns | 1 turn |
| the remaining seeds (succeed first time, controls) | 1 turn | 1 turn |

Keys queued: 2 before, 5 after (`0`, `1`, Enter and the two use keys). All 96
cases take exactly one game turn after the change; at least two seeds per device
and profile repeat before it. The results are identical across the four
profiles. The code has no mode gate, so no profile is untested.

The "before" build is `main` at `245177f3`; the "after" build is the
cherry-pick `fee0698e`; the fixture commit `2e4bff48` precedes both.

## Gates

```sh
flock /tmp/angband-validation.lock python3 tools/verify-no-repeat.py --phase before --output <dir>   # build without the carry
flock /tmp/angband-validation.lock python3 tools/verify-no-repeat.py --phase fixed --output <dir>
flock /tmp/angband-validation.lock python3 tools/verify-native.py
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py --skip-kit --build build/native --output <dir>
```

Native gate: unit 967/967, frontend 5/5. Local matrix: 331 cases, every summary
row unchanged. Five logs differ from `main` only by the queued prefix:
`resielec-174/elec` and `rings/{both-ready,left-ready,right-control,right-charging-left-ready}`
(`01` plus Enter before the activation key, three more keys).

## Limits

- Wands and activations take the same prefix but are not exercised here; they
  need a target or an equipped activatable.
- The failure-cancel path in `generate_keypress()` and the "Cancelled" message
  handling are not reached by the fixture: with a repeat count of one there is
  no repeat left to cancel.
- Decision-level, not a whole game: no survival or progress measurement.
- Tracker-kit matrix groups (40 cases) were not run in this shallow clone; the milestone 17 package ran all 371 cases at the snapshot ([IMPACT-MILESTONE17.md](IMPACT-MILESTONE17.md)).
- The per-mode play effect is not measured; it is requested in [borg-zoo#989](https://github.com/diegoami/borg-zoo/issues/989).
