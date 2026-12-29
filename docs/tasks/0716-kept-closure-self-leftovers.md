---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1211
priority: low
area: parity
depends: [0703, 0704]
touches: [src/statements.cpp#FindSelf, src/statements.cpp#SelfBlockCall, src/name_resolver_resets.cpp]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# Kept closures and `self`: what the random comparison of 0703 and 0704 still finds

**Problem.** 48000 random template sets of nested blocks, macros, loops, includes, imports and chains, compared with
Python, leave about one difference in 1500, all but the eighth the same before 0703 and 0704. Nine kinds, each pinned in
`test/parity/cases/statements.py`:
- `extends_child_nested_macro_keeps_name_macro_read`: a name a macro of a child reads is a local of the call in Jinja2,
  which a macro defined in it keeps. The kept macro finds what the parent sets later. In a template with no parent both
  read the live value.
- `extends_loop_macro_reads_child_name_next_round`: a macro kept by a loop of a parent, called in the next round before
  the loop's body stores the name again, reads the child's value; Jinja2 reads undefined.
- `include_reads_includer_own_self`: Jinja2 gives a template a `self` only when it reads the name before any store of it
  in the source, in a macro too. One that has none reads the includer's, which an include passes as a local.
  A child of an included chain with a `self` stored before the read raises `'self' is undefined` where the includer's
  would be read.
- `block_kept_macro_self_top_level_sets_later`: a kept macro of an unscoped block reads the `self` that the top level
  sets later, not the block's own.
- `scoped_block_self_set_block_in_it`: an unscoped block in a scoped one reads the `self` the body around it set.
- `scoped_block_kept_self_before_third_template`: the context of a scoped block has a copy of the block lists. A `self`
  it stored before the chain's next template loads renders the blocks with no `super()` of that template;
  here it sees the live lists. `self.b.super`, new with 0704, shows the same.
- `block_kept_self_no_own_self`: a block that has no `self` of its own, called through a stored one once its template has
  ended, reads that one; Jinja2 reads undefined.
- `include_kept_self_super_reads_parent_name_after`: a stored `self.b.super` called once the chain has ended reads the
  child's value of a name the parent set later. While the chain runs it is right.
- `kept_macro_calls_back_macro_no_own_self` (found with 0717, older): a macro of a template that has no blocks, passed
  to a macro kept from an ended template that has them, reads the `self` of that template; Jinja2 reads undefined.
  `kept_macro_calls_back_call_block_self` and `.._is_escaped`: with blocks of its own too, so `self.d()` in a call block
  renders the ended template's `d` under that one's setting. With a block that turns escaping off, its output is taken
  as safe where the caller's own block would have escaped: do this one first.

A block whose kept macro reads many names that are not set keeps each as an entry of its copy: 1000 calls of a block
with 1000 such names take 238 MB, 16 MB before 0703 and 93 MB when the names are set. A copy of the undefined ones could
be shared.

**Approach.** For the called-back closures, FindSelf leaves the frame of the ended template as BlockStatement::Render
does (`IsOutsideFrame`). For the first, NameResolver::MakeAliases with a macro of a template that extends another as a home of its
own. For the last, SelfBlockCall keeps the length of its block's chain when the context is derived. The `self` ones need
FindSelf to tell a body with none of its own from one whose `self` is set, an include to pass on the includer's own
`self`, and the block's `self` in the copy that its closures keep.

**Done when.** The divergence lines are gone, with `bench/count.py` flat on the block and macro rows.

**As built (2026-12-29).**
- A closure's call runs in the frame of its own template, found by the template's EvalContext among the frames of its
  home (`HomeCall::OwnFrame`), not in whichever frame is entered there. So a closure of the caller that a macro kept from
  an ended template calls back has its own `self` and blocks, and so has one that macro made for the call. This was where
  escaping could be lost: of 3743 valid random template sets with call-backs, blocks in macros and mixed settings, one in
  six differed from Python before, 41 of the first 1608 escaping less; none differs now.
- A super() that such a macro calls back renders the parent block in the frame of its own chain.
- A block that such a macro calls back from a scoped block of the caller reads the caller's `self` (`MadeSelf`), found by
  the same comparison: it read that of the ended template.
- A stored `self.b.super` called once the chain has ended reads the context the chain shared, as a stored `self.b` did.
- The other seven are listed as deliberate. Four need a template that binds the name `self` itself: which `self` a body
  then reads follows from the order of the first read and store in the source. Two read a Python local of the generated
  code where the engine reads the name live. The last is a snapshot of the block lists in a scoped block's context.
- The memory of a block's unset names, and one more kind the comparison found, are 0729.
