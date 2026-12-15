"""Check the end of each search branch using direct distances on the five-cube.

The C++ program proves exhaustion. This checker verifies every reported
class independently of its coloring routine, ignoring all size and
distinctness constraints on the two colors.
"""

import argparse
import itertools
import math
from collections import Counter
from pathlib import Path

WORDS = tuple("".join(x) for x in itertools.product("012", repeat=5))
UNIVERSE = set(WORDS)
ORBITS = (5, 35, 490, 11075)
SIZES = {15: (0, 1, 1, 1), 16: (0, 10, 55, 131)}


def require(test, reason):
    if not test:
        raise ValueError(reason)


def distance(x, y):
    return sum(a != b for a, b in zip(x, y))


def obstruction(a, rows):
    """Produce three or four queries with inconsistent prefix demands."""
    need = {}
    for q in WORDS:
        dist = [distance(q, x) for x in rows]
        if min(dist) <= 1:
            continue
        require(min(dist[:a]) == 2, "the zero slice is not covered")
        hits = tuple(i for i, d in enumerate(dist[a:]) if d == 2)
        require(len(hits) >= 2, "not enough nonzero contacts")
        need.setdefault(hits, q)
    # An edge of size two forces opposite colors. Three such edges in
    # a triangle conflict. More generally, a common neighbor forces an
    # entire edge to be one color, though both colors are required.
    for count in (2, 3):
        for edge, q in sorted(need.items()):
            if len(edge) != count:
                continue
            for center in range(len(rows) - a):
                pairs = [tuple(sorted((center, i))) for i in edge]
                if all(pair in need for pair in pairs):
                    return [q] + [need[p] for p in pairs]
    raise ValueError("no short obstruction " + str(rows))


def audit(path):
    lines = iter(path.read_text(encoding="ascii").splitlines())
    require(next(lines) == "controls 729 targets 17 deletions 1 recovered", "controls")
    size = None
    for a in range(2, 6):
        row = next(lines).split()
        require(
            row[::2] == ["size", "group", "anchors", "weight", "lists", "classes"],
            "header",
        )
        k, g, anchors, total, raw, count = map(int, row[1::2])
        if size is None:
            size = k
        require(size in SIZES and k == size and g == a, "branch order")
        require(anchors == ORBITS[a - 2] and total == math.comb(243, a), "group count")
        require(count == SIZES[k][a - 2] and raw >= count, "class count")
        last = None
        for _ in range(count):
            record = next(lines).split()
            require(record[:2] == ["check", str(a)] and len(record) == k + 2, "record")
            rows = record[2:]
            require(set(rows) <= UNIVERSE and len(set(rows[:a])) == a, "suffixes")
            require(rows == sorted(rows[:a]) + sorted(rows[a:]), "multiset order")
            require(last is None or last < rows, "class order")
            last = rows
            yield a, rows, obstruction(a, rows)
    require(
        next(lines) == f"no covering with {size} centers" and not list(lines), "end"
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("transcript", type=Path)
    parser.add_argument(
        "--show", action="store_true", help="print the conflicting suffix queries"
    )
    args = parser.parse_args()
    hist = Counter()
    for a, rows, queries in audit(args.transcript):
        hist[len(queries)] += 1
        if args.show:
            print(a, *rows, "|", *queries)
    print(
        sum(hist.values()),
        "classes,",
        hist[3],
        "triangles,",
        hist[4],
        "four-query obstructions",
    )


if __name__ == "__main__":
    main()
