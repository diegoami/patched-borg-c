# Port brief: milestones 18 and 19, for borg-rs

A handoff for the Rust worker, which owns the borg-rs adoption stage
([UPSTREAM.md](../../UPSTREAM.md), *Later Rust adoption path*). It continues
[BORG-RS-CARRIES.md](BORG-RS-CARRIES.md), which covers v16 and v17. This
repository does not fetch or poll borg-rs and has not looked at its source.

## Prompt

Paste the text below into a borg-rs session.

---

Carry milestones 18 and 19 of the native C Borg (https://github.com/diegoami/patched-borg-c) into borg-rs: twenty-one verified Borg fixes and one official Angband import. Fix a defect only where the Rust Borg really has it.

### Before you start

Read borg-rs's own instructions, rules, plan and latest checkpoint first, and check live issues, pull requests and claims. Place the work in the tracks borg-rs already uses, and follow its process for branches, reviews and gates. If its rules block a step, describe the conflict instead of working around it.

The C lane has not looked at borg-rs. Whether a defect exists there is for you to establish. Milestones 18 and 19 follow the earlier brief for v16 and v17 (`docs/measurement/BORG-RS-CARRIES.md`); if that one is unfinished, say so before you begin.

### Reference

Read everything at the tag, not at a moving `main`:

- Release tag `4.2.6-impact-v19`, commit `c06ea80861862434fbd4383876d0538cb3686bae`. It contains both milestones.
- Official base `df767401d73577d5164d635fe8203eb5c95d0470`. The base of v18 was `87994255bc60265f8176d23d2da5ed655e7a6c3d`, and of v17 `57ec343debeb743092e1b58de48eaeb1255268b0`.
- `docs/measurement/SOURCE-BATCH-20261224.md`: the twenty fixes, adaptations and limits.
- `docs/measurement/CRUSH-INJURY-84BF248.md`: carry `0155`.
- `docs/measurement/IMPORT-DF767401.md`: the official import.
- `patches/0155` to `patches/0175`, and the ledger `patches/series.json`, which gives each source issue, commit and `evidence_ref`.
- C fixtures: `scenario.c` of each kit in https://github.com/diegoami/neo-angband-tracker at the pin listed in `tools/verify-source-batch-20261224.py`.

### Part 1: the official import

Bring borg-rs to official `df767401d` by its own import process. For the Borg there are two code commits:

- `6f414b6`: a stuck Borg no longer starts by reading Phase Door unless it has over 10,000 gold, and below level 5, once stuck more than three times, it decides to leave the level. It is incomplete: `borg_twitchy()` still reads the scroll later in the same turn (https://github.com/diegoami/neo-angband-tracker/issues/726). Port it as it is, and do not claim that it saves scrolls. C fixture: `tools/phase-twitch-scenario.c`.
- `05e89a3`: repairs the misplaced monster-message block of `2512255` (tracker issue 695). It matters only if the Rust Borg copied the misplacement.

Check the engine commits for things the Rust side reads: `7df97c76f` (monster detection teaches more attributes), `bfdcf3a65` (the current weapon wins a digging tie) and `083678277` (`ui-visuals` renamed to `visuals`). The game data files changed only in comments. After the import use a new build directory.

### Part 2: the fixes

Suggested order, by kind. The number after each carry is its issue in neo-angband-tracker.

**The Borg misreads the game**
- `0156` (704): messages about cave spiders, cave orcs, cave bears and the like are read as earthquakes, so hits and deaths are missed.
- `0168` (649): "3 wolves die." is blamed on a player ghost and the dead monsters stay on the map.
- `0157` (646): haste, slow and similar effects still count after they have ended if the message was missed.
- `0164` (645): known stat curses on worn items are ignored.
- `0166` (663): danger uses a monster's base speed even when it is hasted or slowed.

**Sight and light**
- `0158` (654): passable rubble is treated as transparent.
- `0159` (653): a light beam is fired at passable rubble until the charges are gone.
- `0160` (658): Scrolls of Light are read again and again in a lit room.
- `0165` (657): an empty lantern can replace a burning torch.
- `0169` (692): an unlit Necromancer keeps believing in monsters it can see have left.
- `0170` (693): exploration skips the first dark square beyond the torch light.

**Movement, rest and stairs**
- `0161` (650): a caster low on mana paces between places too dangerous to rest at.
- `0162` (655): an old wish to dive is acted on after the Borg has become hungry or unprepared.
- `0163` (280): the Borg walks to quartz veins it cannot dig.
- `0167` (652): it walks to a vein it will not dig and then stalls.
- `0173` (715): it rests in a corridor beside an attacker.
- `0174` (716): it flees to a staircase and steps off again.
- `0175` (721): it hunts an invisible monster remembered on its own square.

**Items and spells**
- `0172` (714): in danger it swaps the same two items back and forth.
- `0171` (713): it can try forever to sell an item the shops value at nothing.
- `0155` (official `84bf248d3`): Crush applies the monster's wounds twice, so it is cast on monsters it cannot kill.

Known traps:
- `0155` is a trade. Rounding of the health bar makes the Borg skip some kills that Crush would have made.
- `0161` and `0167`: port the final, reviewed form. The first versions skipped places calm enough to recharge a rod, and no longer walked to distant vaults.
- `0169`: do not take the tracker's later light test `f1a2c5bd8` unchecked. It rates imagined squares as lit and fails a crash control in C.
- `0171`: its fixture already passes on the old C build. The evidence is `tools/sell-refused-sweep.c`: 3 worthless sales planned before, 0 after.
- `0174`: a reviewer noted that the wish for stairs may expire if the Borg spends four or more turns on spells first.

### For each fix

1. Decide **present**, **already correct** or **not applicable**, and support it with a Rust scenario that rebuilds the C staging through the real Rust input and action path. Do not mock the decision under test. The C fixtures link C objects and do not run in Rust; what carries over is the staging, the observation and the expected result.
2. Where it is present, show the failing result, the fix and the passing result, with an unchanged negative control. Do not weaken a control to get a pass.
3. Record the result for unrestricted, Munchkin only, Lunal only and normal only. Say which modes cannot reach the changed code; a mode that never runs is not a measurement.
4. Record the C carry, the tracker issue and the official commit where there is one, and keep the authors' credit.

Keep the pristine C/Rust parity baseline separate. If a fix makes Rust differ from a pinned pristine C Borg, ask the owner for the target change.

### What the C results do and do not show

- 1,800 paired normal-mode starts with `0156` to `0175`: 469 to 452 deaths by 100,000 turns, upper 95% limit +1.2 points. This excludes a rise of 4 points or more and shows no gain.
- An apparent rise in Priest deaths did not repeat on 600 new Priest starts: 144 to 132.
- The import has only a 72-start pilot, 28 to 31 deaths, and 600 Priest starts, 132 to 127.
- Lunal mode never ran in these whole games. No fix was measured alone.

These are C results. They say nothing about the Rust Borg, which needs its own measurement through its own process, smallest step first. Fix the game date outside 24 to 26 December: seasonal monsters on those days distort games and fixtures.

### Limits and report

Do not modify patched-borg-c or anyone else's open work, and post nothing to official Angband. Defects you find in the C Borg go to neo-angband-tracker first.

Report one table with every fix: present, already correct or not applicable, the scenario that shows it, and what was changed. Then list what remains and what needs the owner's decision.
