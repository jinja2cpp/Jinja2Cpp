---
status: open
priority: medium
area: parity
depends: []
touches: [src/statements.cpp#CaptureClosuresImpl, src/statements.cpp#SuperBlockCall]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A `super()` kept past its block sees the names the child block set

**Problem.** Found by the verifier of 0677 and 0675; the same on master b44c3eb. A block's frame ends with one copy of
its names for every capture that ends with it, super()'s too (0501), so a `super()` stored past the block (`{% set ns.s
= super %}{% set z = 'LOCAL' %}`) renders the parent block with `z`: `[LOCAL]`, Jinja2 `[]`, whose parent block sees the
(derived) context only, never the child block function's locals. Pinned by `statements.super_stored_sees_child_block_names`.
Since 0677 a super() a kept macro reads once its own holder let go takes the macro's capture, with the same copy, so it
shows the same names (`statements.super_in_kept_macro_after_other_holder_drops_sees_child_block_names`; master printed
`[]` there only because it lost every name of the frame, the 0677 bug). Random comparison: about 1 template in 15,000.

**Approach.** Give super()'s capture, whose site is below the block's scopes, a copy of the scopes below them only (made
only when it escapes), and let the captures of the block's closures hold it (one way: its copy holds no closure of the
block's own scopes, so no cycle), instead of 0677's adoption.

**Done when.** Both divergence lines are gone and the memory tests of 0529 and 0542 pass unchanged.
