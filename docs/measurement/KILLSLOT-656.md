# Keep the full monster table inside its active slots

[Source #656](https://github.com/diegoami/neo-angband-tracker/issues/656) ·
[Source fix #676](https://github.com/diegoami/neo-angband-tracker/pull/676) ·
[Source evidence #677](https://github.com/diegoami/neo-angband-tracker/pull/677) ·
[Consumer #557](https://github.com/diegoami/patched-borg-c/issues/557)

Once its monster table filled, the Borg chose replacement slots from
2 through 255. Scans cover slots 1 through 254. A record in slot 255
could therefore go stale and leave the active count inflated. Carry
`0149` selects from the scanned range. It is an exact cherry-pick of
`2939fb2d9` with stable patch ID
`4626c224cb018e59a02f90e3215697ba94666fcc`.

## Native checks

Before is product `b378656d9` (runtime snapshot `ab2d16952`). After is
`8d5acc5e7`. The unchanged fixture fills the table, pins the original
random draw at each endpoint, then introduces a visible monster through
the production Borg update. Ordinary allocation uses a nonfull table.

| Fixture | Before slot / count / scanned | After slot / count / scanned |
| --- | --- | --- |
| Upper endpoint | 255 / 255 / no | 254 / 254 / yes |
| Lower endpoint | 2 / 254 / yes | 1 / 254 / yes |
| Ordinary allocation | 1 / 1 / yes | 1 / 1 / yes |

All 30 observations matched the exact source rows across the source
profile and unrestricted, munchkin-only, Lunal-only and normal-only
configurations. The ordinary allocation control log is byte-identical
in each profile. Native gate passed 966/966 unit and 5/5 frontend checks.
The table is deliberately filled for the two defect cases. These runs
do not measure ordinary-game survival or progress.

Run the native gate on the before and after builds. The verifier reads
the fixture, profile, original runner and expectations from evidence
commit `e7a766b34f8d696d3cb879e81d3f1a855b81c8c9` in the source tracker.

```sh
flock /tmp/angband-validation.lock python3 tools/verify-killslot-656.py \
  --source-tracker /path/to/neo-angband-tracker \
  --before-build /path/to/before/build/native \
  --output artifacts/killslot-656
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --output artifacts/killslot-656-matrix
```
