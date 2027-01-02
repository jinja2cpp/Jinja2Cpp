---
status: open
priority: medium
area: perf
depends: []
touches: [src/big_int.cpp, src/value_methods.cpp]
---
# `int(base=16)` of a long digit string is about five times slower than Python

**Problem.** `Render/big_int_radix` is the one Render case where Python Jinja2 can still win: ten nightly runs gave
0.90x to 1.33x, by the runner's CPU, and 1.17x in each of three bare-metal rounds (task 0758). Split into its steps on a 2.3 GHz Xeon, clang-18 Release against
Python 3.12.3, whole render:

| Template | Jinja2Cpp | Python Jinja2 |
|---|---:|---:|
| `('f' * 262144)\|int(base=16)` alone | 1.98 ms | 0.35 ms |
| the same, then 20 times `bit_count()` | 2.31 ms | 1.29 ms |
| the same, then 20 times `'{:x}'.format(x)\|length` | 9.06 ms | 5.47 ms |

So we are behind on parsing (about 7.5 ns a digit) and on hex formatting (about 0.35 ms against 0.26 ms a call), and
the whole case is ahead only because `x is odd` is constant time here and a long division in Python.

**Proposal.** Profile the parse first: `PackPowerOfTwoDigits` pushes one digit at a time, and the digits are read again
to validate and to measure them. For base 16 pack eight digits a word in one pass. Then look at `WordsDigits` and the
copies after it in `FormatValue` (task 0577 did the first round of both).

**Done when** the first row is within 1.5x of Python, `big_int_radix` is ahead of Python on every nightly runner for a
week, and `bench/count.py` shows no other row more than 0.5% up.
