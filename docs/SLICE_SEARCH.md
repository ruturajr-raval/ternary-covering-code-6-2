# A one-coordinate search at length six and radius two

Can 16 centers cover all 729 ternary words? This search gives a negative
answer. It tests all 16-element sets up to the reductions below. Together
with the existing [17-center reference](../data/reference_17_code.txt)
this gives `K_3(6,2) = 17`, subject to audit of the argument and code.
The archived branch certificates and their scope are unchanged.

## Reproduce

From the repository root run

```sh
make replay-slices
```

This builds the [C++20 search](../src/slice_search.cpp), checks the upper
bound, runs the lower-bound search on one CPU, compares the complete output
with [the transcript](../evidence/slices.txt), and checks the obstructions
with [a standard-library Python program](../tools/check_slice_search.py).
No downloads, external solver, floating-point tolerances or random choices
are involved. A covering would be printed as a list of integers in base ten
and would terminate the run with an error.

To see just the short obstructions, or to run the smaller case, use

```sh
python3 tools/check_slice_search.py evidence/slices.txt --show
build/slice_search data/reference_17_code.txt 15 > build/slices-15.txt
python3 tools/check_slice_search.py build/slices-15.txt
```

Checking the listed suffixes alone does not establish completeness. The
enumeration generating them is part of the proof. The run on 15 centers is
a cross-check. Any cover with fewer than 16 distinct words could be extended
to 16 by adding new distinct words.

## 1. Fix a smallest symbol class

Regard the proposed code as 16 rows. Among the 18 choices of one coordinate
and a symbol, take a class of minimum size `a`. Move it to the first
coordinate and name its symbol zero. Every class in every coordinate then
has size between `a` and `16 - 2a`. In particular `a <= 5`.

Erase the first coordinate. Call the `a` suffixes in the chosen class
`A`, and the remaining multiset `B`. The elements of `A` are distinct
because the original words were distinct and all have prefix zero.
Repetitions in `B` and coincidences between `A` and `B` are allowed.

The targets with first symbol zero must be covered by `a` balls of radius
two and `16-a` balls of radius one in the five-cube. Their respective
volumes are 51 and 11. For `a <= 1` the sum of these volumes is at most
216, less than 243. Hence exactly four sizes of `A` need examination.

## 2. Enumerate the first class

A column of `A` is a partition of its row indices into at most three parts.
In order of first appearance, name the parts 0, 1 and 2. Generate each such
column by starting at 0 and allowing any old label or the next unused label.
Permuting coordinates amounts to sorting a multiset of five columns.

For each multiset, try all `a!` row permutations, renaming and sorting the
columns again. Keep a lexicographic minimum, rejecting repeated rows.
This covers the isometry group of the suffix space. It also gives a check
on the enumeration. For each representative let

- `t` be the number of row permutations that return the same multiset,
- `m_j` be the multiplicities of equal columns, and
- `c` be the number of constant columns.

The stabilizer has order `s = t * product(m_j!) * 2^c`. For every row
permutation we may match identical columns arbitrarily. The letters are
then determined except for the two unused letters in a constant column.
Distinct rows make the induced row permutation unique. Summing
`933120 / s` gives exactly the binomial coefficient for each row below.

| a | Classes of A | Sets of A before symmetry | Completed lists of B | Mixed classes |
|--:|--:|--:|--:|--:|
| 2 | 5 | 29,403 | 0 | 0 |
| 3 | 35 | 2,362,041 | 486 | 10 |
| 4 | 490 | 141,722,460 | 284 | 55 |
| 5 | 11,075 | 6,774,333,588 | 1,425 | 131 |

## 3. Complete the two remaining classes together

For a target suffix `y`, any center at suffix distance at most one covers
all three possible first symbols. Otherwise a center at distance two covers
only its own first symbol. This gives two families of demands on `B`.

- Every suffix outside the radius-two balls of `A` needs a center of
  `B` at distance at most one. Call the unmet set `inner`.
- Every suffix outside the radius-one balls of `A` needs two units.
  A center of `B` contributes two within distance one, one at distance
  two and zero elsewhere. These demands relax the requirement to see
  **both** nonzero first symbols. We test the actual symbols afterwards.

With `r` slots left, at most `11r` inner demands and `62r` units can be
met, since `2 * 11 + 40 = 62`. Also any set of pairwise distance at least
three in `inner` needs different centers. Two greedy packing orders supply
lower bounds. No optimality of either packing is needed.

When `inner` is nonempty, choose a member and take its neighbors within
distance one as the options. Otherwise choose a remaining unit demand
and take neighbors within distance two. A remaining demand of two with
one slot left needs distance at most one. Among allowed options, branch
on the first one that belongs to the intended completion. Exclude earlier
options from this branch, allowing another copy of the chosen suffix.

The five suffix coordinates must still admit the lower and upper class
sizes in Section 1. Stop using a symbol when its class is full. Force it
when every remaining row is needed to reach the lower bound. If the demands
are met before the slots are filled, try all remaining multisets, including
repeats. Thus early completion does not discard suffixes that can affect the
coloring.

For reporting only, two lists related by suffix isometry are identified.
Send one member of `A` to zero in all possible ways, then permute the five
coordinates and swap the two nonzero letters independently. Sort the two
groups separately and keep the least pair. A minimum must contain zero in
the first group, so these choices suffice.

## 4. A short contradiction for every surviving class

For each suffix without a center within distance one, form the set of indices
of `B` at distance two. Each such set must have both colors, representing
the first symbols 1 and 2. The C++ test tries all colorings up to color
exchange and checks size and distinctness. The Python test recomputes the
sets by direct distance and even drops those last two constraints.

In 195 of the 196 mixed classes there are three size-two sets forming a
triangle. Their three indices would need pairwise different colors.
In the remaining case the second through fifth suffixes of `B` are
`11012`, `11120`, `11201`, `12021`, counting from one.

| Target suffix | Indices that must have both colors |
|---|---|
| `10011` | 2, 5 |
| `10121` | 3, 5 |
| `10221` | 4, 5 |
| `11111` | 2, 3, 4 |

The first three rows force indices 2, 3 and 4 to have the same color.
The last row forbids it. The 15-center run has just three mixed classes,
all excluded by triangles.

## Controls

All 729 words are tested directly against the reference. Deleting any
center breaks coverage. For every smallest symbol class of the reference
the program also erases the first symbols, restricts the pool of available
suffix values to those of the reference, and recovers a cover by the same
search and coloring functions. This is a positive control, separate from
the unrestricted search at size 16. The reference is credited in
[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
