# Retirement of carry 0029

[Consumer #586](https://github.com/diegoami/patched-borg-c/issues/586)
(correction M17-F2 of the [milestone 17 review](https://github.com/diegoami/patched-borg-c/issues/584)) ·
Carry issue [#105](https://github.com/diegoami/patched-borg-c/issues/105) ·
[Carry record](LIGHT-MODIFIER.md)

Carry 0029 (`CBUG-0238`, source #238) dropped a second, stray
`borg.trait[BI_LIGHT] += item->modifiers[OBJ_MOD_LIGHT];` in
`borg_notice_equipment()`, which counted an item's light modifier twice (the
Phial's LIGHT[4] read as 8). Official `d6649b9`
([`d6649b9fcce5963d326c4383d57e783dcb32a604`](https://github.com/angband/angband/commit/d6649b9fcce5963d326c4383d57e783dcb32a604)),
carried here as 0153, deletes the same line (hunk `@@ -1544,8 +1559,6 @@` of
`borg-trait.c`). The audit of the skipped commits said `d6649b9` overlaps no
carry; that was wrong, and the milestone 17 reviewer caught it. The change was
already in the product from 0029, so cherry-picking `d6649b9` did not show it.

The patch file stays for history; `series.json` marks the carry inactive.

## Evidence

The light block of `borg_notice_equipment()` in `src/borg/borg-trait.c`
(lines 1540 to 1562) is identical to official master `57ec343de`'s (lines 1546 to
1568): `diff` of the two ranges is empty. The product has one
`BI_LIGHT += OBJ_MOD_LIGHT` in that function, as upstream does.

The unchanged `light` matrix group is the carry's own fixture (the Phial and the
Wooden Torch). With the carry's hunk reversed on the product
(`git apply -R patches/0029-light-modifier-once.patch`, then a rebuild) the Phial
reads `bi_light 8` and the group fails; with the product as it stands, which has
the upstream text, it reads `bi_light 4` and the Torch control stays `2` in both.

| Build | `light/phial` `bi_light` | `light/torch` |
| --- | ---: | ---: |
| 0029's hunk reversed (duplicate restored) | 8, fails | 2 |
| product (upstream text) | 4, passes | 2 |

## Mode attribution

The hunk is unconditional code in the equipment notice and there is no product
change here, so there is nothing to measure per mode. The line was already absent
before this retirement.

## Limits

- No product file changes: the retirement is a ledger and record change.
- The saved-scenario verifier `tools/verify-light-modifier.py` needs the retained
  twenty-eight-carry before tree and an ASan build; it was not rerun. The matrix
  fixture above is the same Phial and Torch comparison.
