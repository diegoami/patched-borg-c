#!/usr/bin/env python3
"""Count where the two Crush tests cast, over every (monster, hp) state.

Mirrors borg_estimate_percentage_of_hp() (src/borg/borg-flow-kill.c), which
gives each monster one of ten health-bar classes, and the two tests of the
Crush blocks in borg_danger_one_kill() (src/borg/borg-danger.c):

  before carry 0155:   (power * (100 - injury)) // 100 < 4 * level
  with carry 0155:     power < 4 * level

where power = maxhp * class_percent // 100 and injury = 100 - class_percent.
Angband's Crush kills a monster exactly when its hp is below 4 * level.

Every state gets the same weight.  The counts are arithmetic, not a
frequency in play.  The classes are constant over ranges of hp, so the walk
is per class, not per hp; --brute-force walks every hp instead and is run
first on a small range to show the two agree.
"""
import argparse

BEFORE = "57ec343debeb743092e1b58de48eaeb1255268b0"


def tracked(hp, maxhp):
    """(power, class percent) as the Borg records them for a monster at hp."""
    pct = 100 * hp // max(maxhp, 1)
    pct = 10 if pct < 10 else (pct // 10 + 1) * 10 if pct < 90 else 100
    return maxhp * pct // 100, pct


def classes(maxhp):
    """(first hp, last hp, power, percent) for each health-bar class, covering 0..maxhp."""
    def first_with(raw):
        """The least hp whose 100 * hp // maxhp is raw."""
        return -(-raw * maxhp // 100)

    out = []
    for stars in range(1, 11):
        low, high = 10 * (stars - 1), 10 * stars - 1
        start = first_with(low)
        end = maxhp if stars == 10 else first_with(high + 1) - 1
        if start > maxhp:
            break
        pct = 10 * stars
        out.append((start, min(end, maxhp), maxhp * pct // 100, pct))
    return out


def old_casts(hp, maxhp, limit):
    power, pct = tracked(hp, maxhp)
    return power * pct // 100 < limit


def new_casts(hp, maxhp, limit):
    return tracked(hp, maxhp)[0] < limit


def brute_force(level, maxhp_max):
    limit = 4 * level
    both = lost = futile = new_only = never_below = 0
    for maxhp in range(1, maxhp_max + 1):
        for hp in range(0, maxhp + 1):
            power, _ = tracked(hp, maxhp)
            never_below += power >= hp
            old, new = old_casts(hp, maxhp, limit), new_casts(hp, maxhp, limit)
            if old and new:
                both += 1
            elif old:
                lost, futile = lost + (hp < limit), futile + (hp >= limit)
            elif new:
                new_only += 1
    return both, lost, futile, new_only, never_below


def by_class(level, maxhp_max):
    limit = 4 * level
    both = lost = futile = new_only = never_below = states = 0
    for maxhp in range(1, maxhp_max + 1):
        for first, last, power, pct in classes(maxhp):
            size = last - first + 1
            states += size
            never_below += size * (power >= first)
            old = power * pct // 100 < limit
            new = power < limit
            if old and new:
                both += size
            elif old:
                below = max(0, min(last, limit - 1) - first + 1)
                lost, futile = lost + below, futile + size - below
            elif new:
                new_only += size
    return both, lost, futile, new_only, never_below, states


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--levels", default="1-50", help="character levels, as N or N-M (default 1-50)")
    parser.add_argument("--maxhp", type=int, default=5000, help="highest monster maximum HP (default 5000)")
    parser.add_argument("--table", default="10,15,20,26,30,35,40,50",
                        help="levels to print one row for (default 10,15,20,26,30,35,40,50)")
    args = parser.parse_args()
    lo, _, hi = args.levels.partition("-")
    levels = range(int(lo), int(hi or lo) + 1)
    table = {int(x) for x in args.table.split(",") if x}

    for level in range(1, 4):
        small = brute_force(level, 60)
        if small != by_class(level, 60)[:5]:
            raise SystemExit(f"per-class count disagrees with the per-hp count at level {level}")
    print("per-class and per-hp counts agree for levels 1-3 and maximum HP up to 60")

    print(f"{'level':>5} {'limit':>5} | {'both cast (all kill)':>20} | {'old only, hp<limit: kill forgone':>33} "
          f"| {'old only, hp>=limit: futile cast removed':>38} | {'new only':>8}")
    totals = [0, 0, 0, 0, 0, 0]
    for level in levels:
        both, lost, futile, new_only, never_below, states = by_class(level, args.maxhp)
        totals = [a + b for a, b in zip(totals, (both, lost, futile, new_only, never_below, states))]
        if level in table:
            print(f"{level:>5} {4 * level:>5} | {both:>20} | {lost:>33} | {futile:>38} | {new_only:>8}")
    both, lost, futile, new_only, never_below, states = totals
    print(f"states (levels {lo}-{hi or lo}, maximum HP 1-{args.maxhp}, every hp): {states}")
    print(f"tracked power never below the real hp: {never_below == states}")
    print(f"states in which only the carried test casts: {new_only}")
    return 0 if new_only == 0 and never_below == states else 1


if __name__ == "__main__":
    raise SystemExit(main())
