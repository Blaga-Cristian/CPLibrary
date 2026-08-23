# CBCommon — Competitive Programming Library

A compact, header-only C++20 library for advanced competitive-programming data
structures.

The goal is not to hide the algorithms behind a framework. It is to make them
reusable without hiding their invariants: aggregation and lazy propagation are
configured at compile time, callback contracts stay explicit, and the core
structures are tested against simple reference implementations.

## What is included

| Component | Capabilities | Complexity |
| --- | --- | --- |
| `Combinatorics.h` | Modular exponentiation, extended Euclid, modular inverses, primality testing, permutations and combinations under a compile-time modulus | `O(N + log M)` precomputation, `O(1)` permutation/combination queries |
| `FenwickTree.h` | Recursive `D`-dimensional Fenwick tree, point updates, inclusive prefix queries and result projections | `O(product(log n_i))` per operation |
| `SegTree.h` | Generic segment tree, inclusive range updates and queries, optional lazy propagation and callback metadata | `O(N)` build, `O(log N)` lazy operations |
| `Treap.h` | Intrusive implicit treap, split/merge operations, range aggregation and optional lazy propagation | `O(log N)` expected per operation |
| `amalgamate.py` | Recursive expansion of quoted includes into one C++ source file, with include deduplication and cycle handling | Linear in the expanded source size |

Every data structure is independent and can be included on its own.

## Design highlights

### Compile-time policies

Merge, propagation and recalculation operations are non-type template
parameters. The compiler sees the complete policy at the call site: there is no
virtual dispatch, type erasure or runtime policy storage.

### Flexible callbacks

The segment tree accepts short callbacks when only the stored value matters and
richer callbacks when an operation needs segment boundaries or the internal
node index. Dispatch is resolved with `if constexpr`.

For example, all of the following update shapes are supported:

```cpp
void update(T& value);
void update(T& value, std::size_t left, std::size_t right);
void update(
    T& value,
    std::size_t node,
    std::size_t left,
    std::size_t right
);
```

Projection and lazy-propagation callbacks provide the analogous levels of
context.

### Explicit lazy-propagation contract

A node aggregate is always logically current. Before structural descent, the
propagation callback updates the children and consumes the parent's pending
state. After child links or aggregates change, the corresponding merge or
recalculation callback restores the parent aggregate.

This convention is shared by the segment tree and the treap, which keeps their
customization model predictable.

### Explicit Treap ownership

The implicit treap is intrusive. It never allocates, relocates or destroys
nodes: callers own the storage and keep nodes at stable addresses. Copy and move
operations are disabled to protect that invariant.

### Debug and release contracts

Defining `LOCAL` enables assertion-based contract checks. Without `LOCAL`,
invalid public inputs are reported with standard exceptions.

## Quick start

```cpp
#include "Combinatorics.h"
#include "FenwickTree.h"
#include "SegTree.h"

#include <functional>
#include <vector>

inline constexpr auto sum_merge = [](
    const long long& left,
    const long long& right
) {
    return left + right;
};

int main() {
    using CBCommon::FenwickTree;
    using CBCommon::SegTree;
    using CBCommon::combinatorics::Combinatorics;

    Combinatorics<1'000'000'007> combinatorics(1'000);
    const auto ways = combinatorics.comb(100, 4);

    FenwickTree<2, long long> fenwick(8, 8);
    fenwick.Update(
        [](long long& aggregate) { aggregate += 7; },
        2,
        5
    );
    const auto prefix_sum = fenwick.Query<long long>(
        std::plus<long long>{},
        4,
        6
    );

    const std::vector<long long> values{3, 1, 4, 1, 5, 9};
    SegTree<long long, sum_merge> segment_tree(values.size());
    segment_tree.Build([&](
        long long& aggregate,
        std::size_t left,
        std::size_t right
    ) {
        // Build invokes this callback only for leaves.
        if (left == right) {
            aggregate = values[left];
        }
    });
    const auto range_sum = segment_tree.Query(1, 4);

    return ways == 0 || prefix_sum != 7 || range_sum != 11;
}
```

The Treap's aggregation and propagation policies depend on the fields chosen by
the caller. See [`tests/test_treap.cpp`](tests/test_treap.cpp) for a complete
example supporting range addition, range assignment and range-sum queries.

## Range conventions

| Operation | Convention |
| --- | --- |
| Fenwick query | Inclusive multidimensional prefix ending at the supplied point |
| Segment-tree update/query | Inclusive range `[left, right]` |
| `lsplit(root, count)` | The left result contains exactly `count` elements |
| `rsplit(root, count)` | The right result contains exactly `count` elements |
| `split3(root, left, right)` | Half-open middle range `[left, right)` |
| Treap `query(root, left, right)` | Inclusive range `[left, right]`; the tree is reassembled before returning |

## Correctness and testing

The repository uses a dependency-free test harness and deterministic random
seeds. Tests cover:

- Exhaustive modular-arithmetic checks against straightforward reference
  calculations, including valid composite moduli.
- Randomized one-, two- and three-dimensional Fenwick trees checked against
  plain arrays.
- Every supported segment-tree build, update, projection and propagation
  callback signature.
- Thousands of randomized lazy segment-tree operations checked against a
  vector model.
- Treap splitting, recombination, aggregation, lazy addition and lazy
  assignment—including assignment to zero.
- Ten thousand randomized Treap operations checked against a vector model.
- Release-mode exception paths and compile-time ownership properties.
- Recursive include expansion, deduplication, cycle handling and generated-file
  freshness for the amalgamation tool.

The runner compiles and executes the C++ suites in three configurations:

1. Assertion-enabled `LOCAL` build.
2. Optimized release build with `NDEBUG`.
3. AddressSanitizer and UndefinedBehaviorSanitizer build.

Run everything from Bash or WSL:

```bash
./tests/run_tests.sh
```

Requirements are a C++20-capable `g++`, Python 3 and Bash. Build products are
written under `tests/.build/` and ignored by Git.

## Generating a single-file source

`amalgamate.py` recursively replaces quoted includes with their contents. Each
local dependency is expanded at most once, `#pragma once` directives are
removed, and standard-library includes remain untouched.

```bash
python3 amalgamate.py \
    --input-file main.cpp \
    --output-file cbmain.cpp
```

The test suite verifies that the checked-in `cbmain.cpp` matches a fresh
generation from `main.cpp`.

## Repository layout

| Path | Purpose |
| --- | --- |
| `Combinatorics.h` | Modular combinatorics |
| `FenwickTree.h` | Multidimensional Fenwick tree |
| `SegTree.h` | Generic lazy segment tree |
| `Treap.h` | Intrusive implicit treap |
| `__common.h` | Shared callback utilities |
| `main.cpp` | Minimal integration entry point |
| `cbmain.cpp` | Generated single-file version |
| `amalgamate.py` | Amalgamation tool |
| `tests/` | C++ and Python test suites |

## Scope

This is a contest-oriented toolkit rather than a general-purpose framework. It
is single-threaded, deliberately exposes customization contracts, and favors
small independent headers and predictable asymptotic behavior over API or ABI
stability.

Built by [Cristian Blaga](https://github.com/Blaga-Cristian).
