# Attack scoring at exactly zero HP

[Source PR #681](https://github.com/diegoami/neo-angband-tracker/pull/681)
is a separate follow-up to the health-bar estimate in carry `0147`.
A monster at 0 HP is still alive. A small monster can still have tracked
power 0 after that carry. Its damage cap then makes attacks score zero.
Carry `0148` uses at least 1 for the melee and ranged damage caps and
treats bolt damage equal to tracked health as nonlethal.

## Verification

Before is product `631b0fabf`. After is `ab2d16952`, a cherry-pick of
`446ddac23` with stable patch ID
`551560a585af36b3cf1f9d4b97e30c87d8d355df`. Both builds used the same
[scenario pin](https://github.com/diegoami/angband-scenarios/tree/42292ec145c7a7c1b1358ef42a28c7369c84382e/killpower-662),
fixture source and saved inputs.

| Profile | 0 HP ranged probe | Live 0 HP eye before | Live 0 HP eye after |
| --- | --- | --- | --- |
| Source profile | No shot → Magic Missile | Dies after paralysis | Early cast, survives |
| Unrestricted | No shot → Magic Missile | Survives by melee | Survives by melee |
| Munchkin-only | No shot → Magic Missile | Survives by melee | Survives by melee |
| Lunal-only | No shot → Magic Missile | Dies after paralysis | Early cast, survives |
| Normal-only | No shot → Magic Missile | Dies after paralysis | Early cast, survives |

All 150 observations matched, including the exact-zero failures before.
Fifty control log comparisons were byte-identical. These runs exercise
the fix in the shared attack path, including in configurations whose
live crossing takes the melee route. They do not measure survival rates
across ordinary games.

Run the native gate on each build. From the after checkout:

```sh
flock /tmp/angband-validation.lock python3 tools/verify-killpower-662.py \
  --zero-cap --before-build /path/to/before/build/native \
  --scenarios /path/to/angband-scenarios \
  --source-tracker /path/to/neo-angband-tracker \
  --output artifacts/zero-cap
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --output artifacts/zero-cap-matrix
```

The after build passed 966/966 native unit and 5/5 frontend checks.
