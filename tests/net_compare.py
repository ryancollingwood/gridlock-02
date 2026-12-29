#!/usr/bin/env python3
"""Compares what guests saw with what the host had at the same moment.

    net_compare.py host.log guest1.log [guest2.log ..]

Lines, written by tests/net_test.inc:  S time seat x y z cash stars health mode   a player as his own screen has him
M time seat x y z   another player    V time slot generation x y z   a vehicle    N time slot person x y z   somebody on foot
J time seat took   the test has put this player somewhere else, and the host was busy with that for so many seconds
H time 0 took   the host has been held up by something else, for so many seconds: for guests that is the same

Ends with 0 when they agree and with 1 when they do not. Whether the computer had time for it all is for net_busy.py to say.
"""
import bisect
import sys
from collections import defaultdict


def dist(a, b):
    return sum((p - q) ** 2 for p, q in zip(a, b)) ** 0.5


def read(path):
    tracks, moves, held = defaultdict(list), [], 0
    for line in open(path):
        w = line.split()
        t = float(w[1])
        if w[0] in "JH":
            # what he has not yet caught up with after the last time comes on top
            left = max(0, moves[-1][1] - 0.15 * (t - moves[-1][0])) if moves else 0
            moves.append((t, float(w[3]) + left))
            held += float(w[3]) if w[0] == "H" else 0
            continue
        if w[0] == "S":
            tracks["S", int(w[2])].append((t, tuple(map(float, w[3:6])), (int(w[6]), float(w[7]), float(w[8]), int(w[9]))))
        elif w[0] == "M":
            tracks["M", int(w[2])].append((t, tuple(map(float, w[3:6])), None))
        else:
            tracks[w[0], int(w[2]), int(w[3])].append((t, tuple(map(float, w[4:7])), None))
    return tracks, moves, held


def at(track, keys, t):
    """Where it was at that moment, or None when it was not there or has just been put somewhere else."""
    i = bisect.bisect_left(keys, t)
    if i == 0 or i == len(track):
        return None
    a, b = track[i - 1], track[i]
    if b[0] - a[0] > 0.12 or dist(a[1], b[1]) > 4:
        return None
    u = (t - a[0]) / (b[0] - a[0])
    return tuple(p + (q - p) * u for p, q in zip(a[1], b[1]))


def lateness(t, moves):
    return max((took + 0.15 for when, took in moves if -0.15 < t - when < 0.3 + took / 0.15), default=0)


def state_error(track, keys, t, more, moves):
    """Discrete state must be one the host had in the same loading-aware window as positions."""
    late = lateness(t, moves)
    if late:
        near = track[bisect.bisect_left(keys, t - late):bisect.bisect_right(keys, t + 0.15)]
    else:
        i = bisect.bisect_left(keys, t)
        near = track[max(0, i - 4):i + 4]
    return bool(near) and not any(n[2][0] == more[0] and abs(n[2][1] - more[1]) < 0.02 and n[2][3] == more[3] for n in near)


def error(track, keys, t, p, moves):
    """How far p is from where it really was at that moment, or None when that cannot be said.

    While the host loads the place to which the test has moved somebody, guests hear nothing. Their clock goes on, and then falls back by 0.15 s in every second.
    So for a while after a move p may be late by as long as the host was silent, but it must be a place where it really was. Without a move: exactly then."""
    q = at(track, keys, t)
    best = dist(p, q) if q else None
    late = lateness(t, moves)
    if late and (best is None or best > 0.1):
        # 0.15 s early: between two reports far apart the newer one counts at once
        around = track[bisect.bisect_left(keys, t - late):bisect.bisect_right(keys, t + 0.15)]
        best = min([dist(p, e[1]) for e in around] + ([best] if q else []), default=None)
    return best


def share(v, q):
    return sorted(v)[min(len(v) - 1, int(len(v) * q))] if v else float("nan")


def main():
    host, moves, held = read(sys.argv[1])
    keys = {k: [e[0] for e in v] for k, v in host.items()}
    bad = 0

    def check(ok, what):
        nonlocal bad
        if not ok:
            bad += 1
            print("FAIL:", what)

    for path in sys.argv[2:]:
        guest, _, _ = read(path)
        seat = next(k[1] for k in guest if k[0] == "S")
        me = {e[0]: e[1] for e in guest["S", seat]}
        off = defaultdict(list)
        money = 0
        for k, track in guest.items():
            h = ("S", k[1]) if k[0] == "M" else k
            for t, p, more in track:
                if h not in host:
                    off[k[0] + "?"].append(1)
                    continue
                if k[0] == "M":  # near him, or shown near him: farther away he is told of less often, and shown a little later
                    q = at(host[h], keys[h], t)
                    if t not in me or min(dist(x, me[t]) for x in (p, q or p)) > 80:
                        continue
                e = error(host[h], keys[h], t, p, moves)
                if e is not None:
                    off[k[0]].append(e)
                if k[0] == "S":
                    money += state_error(host[h], keys[h], t, more, moves)
        # what the host has near him and he does not see
        seen = defaultdict(set)
        for k, track in guest.items():
            if k[0] in "VN":
                for e in track:
                    seen[k[0], e[0]].add(k[1:])
        missing, there = defaultdict(int), defaultdict(int)
        sample = sorted(me)[::5]
        for k, track in host.items():
            if k[0] not in "VN":
                continue
            for t in sample[bisect.bisect_left(sample, track[0][0] + 0.4):bisect.bisect_right(sample, track[-1][0])]:
                p = at(track, keys[k], t)
                if p and dist(p[::2], me[t][::2]) < 45:
                    there[k[0]] += 1
                    missing[k[0]] += k[1:] not in seen[k[0], t]
        print(f"{path}: player {seat}, {len(me)} pictures compared")
        for k, name, limit in (("S", "himself", 0.3), ("M", "the host", 1.0), ("V", "vehicles", 0.6), ("N", "people", 0.5)):
            v = off[k]
            print(f"  {name:9} {len(v):6} times: {share(v, .5):.3f} m off in the middle, {share(v, .95):.2f} m for one in twenty, {share(v, .99):.2f} m for one in a hundred")
            check(len(v) > 20, f"{name} can be compared")
            check(not v or share(v, 0.95) < limit, f"{name}: nineteen in twenty are within {limit} m")
        for k, name in (("V", "vehicles"), ("N", "people")):
            print(f"  {missing[k]} of {there[k]} {name} within 45 m are missing")
            check(missing[k] <= there[k] * 0.02, f"hardly any {name} are missing")
        print(f"  money, stars or what he does are wrong in {money} pictures")
        check(money <= len(me) * 0.03, "money and stars are right")
    print(f"apart from the moves of the test the host was held up for {held:.2f} s")
    sys.exit(bad > 0)


if __name__ == "__main__":
    main()
