# Weapon brands read through the right index

[Consumer #580](https://github.com/diegoami/patched-borg-c/issues/580) ·
[Official `d6649b9`](https://github.com/angband/angband/commit/d6649b9fcce5963d326c4383d57e783dcb32a604)
(Adam Goodman) · [Audit #572](https://github.com/diegoami/patched-borg-c/issues/572)

## Harm

The Borg keeps an item's brands in an array indexed by the game's brand table
(`obj->brands[i]`), but the weapon-brand traits were filled through the element
enumeration. A wielded weapon was therefore read as the wrong element, or as
unbranded. The commit maps each brand by its resistance flag and multiplier to
a trait of its own, keeps weak (x2) and strong (x3) brands apart, adds poison,
and adjusts the power and `borg.txt` valuation to the new traits. It is carried
as written (`36300222`, author kept). It overlaps no carry.

## Fixture

`tools/brand-scenario.c` wields a Dagger that carries exactly one brand (set in
both the object and its known copy), runs the production `borg_equipment()` and
`borg_notice()`, and lists the weapon-brand traits the Borg then holds. The
expected trait is derived from the brand's own table entry. Case 0 is an
unbranded control; cases 1 to 10 are the game's ten brands.
`tools/verify-brand-d6649b9.py` runs all eleven in each profile (unrestricted,
munchkin, Lunal, normal): 44 cases.

| Brand (every profile) | Before (`main`) | After |
| --- | --- | --- |
| none (control) | no brand trait | no brand trait |
| weak poison | lightning | `poison2` |
| weak cold | fire | `cold2` |
| weak fire | cold | `fire2` |
| weak lightning | poison | `elec2` |
| weak acid | nothing | `acid2` |
| strong poison, cold, fire, lightning, acid | nothing | `poison3`, `cold3`, `fire3`, `elec3`, `acid3` |

Before: 40 of 44 cases misread (ten brands in each profile); the four controls
are right. After: all 44 right, each with exactly the one expected trait. The
results are identical across the four profiles.

The "before" build is `main` at `ccc6013d` with the fixture commit `dc867601`;
the "after" build is the cherry-pick `36300222`.

## Mode attribution (RULES 19)

The trait code in `borg_notice()` and the weapon valuation have no mode gate, so
the changed branch executes in the unrestricted, munchkin/Lunal-only and
normal-only configurations; the fixture shows it in all four profiles. None is
unreachable. The effect on one fixture valuation is in the next section; the
effect on survival or depth is not measured in any configuration, and a
branded weapon's changed valuation can change which weapon is wielded, so that
is owed to the zoo arms ([borg-zoo#989](https://github.com/diegoami/borg-zoo/issues/989)).

## Gates

```sh
flock /tmp/angband-validation.lock python3 tools/verify-brand-d6649b9.py --phase before --output <dir>   # build without the carry
flock /tmp/angband-validation.lock python3 tools/verify-brand-d6649b9.py --phase fixed --output <dir>
flock /tmp/angband-validation.lock python3 tools/verify-native.py
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py --skip-kit --build build/native --output <dir>
```

Native gate: unit 967/967, frontend 5/5. Local matrix: 331 cases, every summary
row unchanged against `main`. Two logs differ, both `swaptrial-31`
(`no-candidate` and `swap-held`): `weapon_swap_value` 113399 becomes 118799,
the armour value is unchanged. That is the new valuation of a branded weapon
under the corrected brand and the multiplier weights. (`rebirthkey-52`'s
archive log differs by its timestamp only.)

## Limits

- Decision-level fixture, not play: no survival or progress measurement in any
  configuration.
- The commit's own note says the arbitrary brand power values may need
  adjustment; they are carried as written.
- The race-resist hunk (`BI_RACID`) is not exercised: no race has an elemental
  resist in `p_race.txt`.
- Tracker-kit matrix groups (40 cases) were not run in this shallow clone; the milestone 17 package ran all 371 cases at the snapshot ([IMPACT-MILESTONE17.md](IMPACT-MILESTONE17.md)).
