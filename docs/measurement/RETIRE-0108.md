# Retirement of carry 0108

[Consumer #450](https://github.com/diegoami/patched-borg-c/issues/450) ·
[Carry record](CRUSHV2-66.md) ·
[Carry 0155 record](CRUSH-INJURY-84BF248.md) ·
Source [#66](https://github.com/diegoami/neo-angband-tracker/issues/66) (CBUG-0050)

Carry `0108` (`CRUSHV2-66`) changed one line in the second Crush block of
`borg_danger_one_kill()`: `v1 = 0` became `v2 = 0`. Official `84bf248d3`
([`84bf248d31647be79c4609dd7e2272d33915a4a0`](https://github.com/angband/angband/commit/84bf248d31647be79c4609dd7e2272d33915a4a0))
makes the same change. That commit is now carried as `0155`, adapted to
`kill->power`, and the two Crush blocks in the product differ from official
`87994255b` only in `kill->power` against `kill->cur_hp`. The ledger marks
`0108` inactive: its line is upstream's and is verified in the product.

One precision (review F7 of #594). The artifact of `0155`,
`patches/0155-crush-current-hp-once.patch`, carries `v2 = 0` as an unchanged
context line, because `0108` had already put it there; it does not add it.
So with `0108` inactive, no file under `patches/` adds that line. Nothing
depends on that: the product has the line, and the release patch is
`git diff` from the official base (`tools/make-release.py`), which carries
it. The retirement follows the precedent of `0029`, retired by `d6649b9`
carried as `0153` ([RETIRE-0029.md](RETIRE-0029.md)).

The patch file stays for history.

## Evidence

The product's two Crush blocks were compared with official `87994255b`
block by block: each differs in one line, `kill->power` against
`kill->cur_hp`.

The line is live. Two builds were gated (967/967 unit, 5/5 frontend each):

- **product:** `main` at `d73fb1219` (the `0155` merge);
- **reversed:** the same tree with the second Crush block put back to
  `v1 = 0` (a scratch commit, not pushed).

| Fixture | Product | Reversed |
| --- | --- | --- |
| `crushv2-66` (the carry's own fixture, unchanged): `caster`, `archer` | casts Crush, monster dies (1/1 each) | no action, monster alive (0/1 each) |
| `crushv2-66`: `melee`, `tough` (controls) | pass | **byte-identical** |
| `verify-crush-injury.py --phase fixed`: `below-band`, `ranged-below` (4 profiles each) | casts Crush, monster dies | no cast; danger stays at 384 and 2000 |
| `verify-crush-injury.py --phase fixed`: the two sweeps | Crush chosen up to 79 HP on the giant | never |

On the product the `crushv2-66` group passes 4/4 and
`verify-crush-injury.py` reports no unexpected case in 36; on the reversed
build the group fails (`caster`, `archer`) and the verifier reports 8
unexpected cases, all named above. The reversal also removes the kill in the
adjacent `below-band` case, because `borg_danger_one_kill()` returns the
larger of its melee and ranged dangers.

```sh
flock /tmp/angband-validation.lock python3 tools/regression-matrix.py \
  --only crushv2-66 --build build/native --output <dir>
flock /tmp/angband-validation.lock python3 tools/verify-crush-injury.py \
  --phase fixed --output <dir>
```

The artifact `patches/0108-crushv2-ranged-danger.patch` no longer
reverse-applies to the product: `0155` changed its context lines. It is kept
as the historical record, as `0018` is.

## Mode attribution

No product file changes: the retirement is a ledger and record change. The
retired line is unconditional shared code, and the fixtures above run it in
the unrestricted, munchkin, Lunal and normal profiles.

## Limits

- Fixtures, not play: no survival or progress measurement.
- Normal builds only; no sanitizer phase.
