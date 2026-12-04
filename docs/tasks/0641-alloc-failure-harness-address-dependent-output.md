---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1059
priority: medium
area: robustness
depends: []
touches: [fuzz/alloc_failure_target.cpp, fuzz/CMakeLists.txt, src/printed_address.h, src/internal_value.cpp, src/value_visitors.h, src/global_functions.cpp, src/serialize_filters.cpp]
---
# The allocation-failure fuzz target compares renders whose output hides an address

**Problem.** `fuzz alloc_failure` replay failed on PR #1059 (runs 47290421558, 47309420280) on corpus input
`2b4247908193abf2bf9c5801cdfcc9245ccbb980` with "the environment renders differently after the failure
(allocation 0 failing)". The input (hex, first two bytes the failing allocation, third the settings byte):

```
0000007b25207365742061203d206e6f706520257d7b7b205b615d203d3d205b615d207d7d7c7c0b0a0a7b7b2068746d6c7c65207d7d
7b252066696c746572207472696d207c206c697374207c20736f727428726576657273653d7472756529207c20756e69717565207c20
6a6f696e28222b222920257d7b7b2078202a2a2033207d7d7b25207365742061203d206e6f706520257d7b7b205b615d203d3d205b61
5d207d7d7c7c0b0a0a7b7b20642e6974656d73207d7d7b7b20277b305b615d7d272e666f726d61747d7d7b2520656e6466696c746572
20257d
```

Its `{% filter list | sort(reverse=true) | unique | join("+") %}` block takes the characters of
`{{ d.items }}` (`<built-in method items of dict object at 0x...>`): the output keeps the set of the address's hex
digits but not the `0x` that `Reproducible` looks for. The three renders before the injection happened to agree
(`...+7+5+4+2+1+0+...`), the one after it did not (`...+9+7+6+5+4+3+2+1+0+...`). Not an engine defect: the
harness cannot tell that the output depends on the heap. The same input can fail on master and on any PR.

**Proposal.** Make the reprs that print an address deterministic in fuzz builds (one formatting helper for
`at 0x...` reprs, behind the fuzz configuration's define, printing a per-render sequence number), or let the
harness mark a render non-comparable when any value it formats carries an address. Shifting the heap between
the comparison renders does not suffice: a different address often has the same digit set.

**Done when.** The input above replays clean in the `fuzz alloc_failure` job, and a regression input under
`fuzz/regressions/` keeps it.

**Done** (PR #1059). The input sits in master's nightly corpus, so every PR that touches the engine replayed it.
Every repr that prints an address (functions, bound methods, generators, host and utils objects, the `tojson`
recursion id) goes through `PrintedAddress`, which returns the object's address, or one fixed address once
`UseStableAddressesForTesting()` ran. Only the allocation-failure target turns it on (process-wide), so its compared
renders print the same reprs; identity checks never read the printed address. The input is kept as
`fuzz/regressions/alloc-failure-address-digits.j2`. The harness keeps its `0x` check and now prints the input in hex
and both runs on a mismatch.
