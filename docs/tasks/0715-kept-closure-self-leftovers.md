---
status: open
priority: low
area: parity
depends: [0703, 0704]
touches: [src/statements.cpp#FindSelf, src/statements.cpp#SelfBlockCall, src/name_resolver_resets.cpp]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# Kept closures and `self`: what the random comparison of 0703 and 0704 still finds

**Problem.** 48000 random template sets of nested blocks, macros, loops, includes, imports and chains, compared with
Python, leave about one difference in 1500, all but the last the same before 0703 and 0704. Seven kinds, each pinned in
`test/parity/cases/statements.py`:
- `extends_child_nested_macro_keeps_name_macro_read`: a name a macro of a child reads is a local of the call in Jinja2,
  which a macro defined in it keeps. The kept macro finds what the parent sets later. In a template with no parent both
  read the live value.
- `extends_loop_macro_reads_child_name_next_round`: a macro kept by a loop of a parent, called in the next round before
  the loop's body stores the name again, reads the child's value; Jinja2 reads undefined.
- `include_reads_includer_own_self`: Jinja2 gives a template a `self` only when it reads the name before any store of it
  in the source, in a macro too. One that has none reads the includer's, which an include passes as a local.
- `extends_child_macro_self_set_in_macro_before`: the same rule for a child, whose macro reads the parent's `self`.
- `block_kept_macro_self_top_level_sets_later`: a kept macro of an unscoped block reads the `self` that the top level
  sets later, not the block's own.
- `scoped_block_self_set_block_in_it`: an unscoped block in a scoped one reads the `self` the body around it set.
- `scoped_block_kept_self_before_third_template`: the context of a scoped block has a copy of the block lists. A `self`
  it stored before the chain's next template loads renders the blocks with no `super()` of that template;
  here it sees the live lists. `self.b.super`, new with 0704, shows the same.

**Approach.** For the first, NameResolver::MakeAliases with a macro of a template that extends another as a home of its
own. For the last, SelfBlockCall keeps the length of its block's chain when the context is derived. The `self` ones need
FindSelf to tell a body with none from one whose `self` is set: a flag beside `selfFromContext` for the child
(RenderContext::BindChainSelf), and the block's `self` in the copy its closures keep.

**Done when.** The seven divergence lines are gone, with `bench/count.py` flat on the block and macro rows.
