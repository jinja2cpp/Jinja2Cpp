---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1073
priority: low
area: parity
depends: [0638]
touches: [src/statements.cpp#SelfBlockCall, src/statements.cpp#BlockStatement::RenderBody]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A block that `self.b()` calls in a scoped block's body reads the top level live

**Problem.** Found by the verifier of 0638 (batch 19 A); the same on master 9abdc02. Jinja2 3.1.6 calls a block that
`self.b()` names in a scoped block's body with that block's derived context (the `self` there is its
TemplateReference), so a macro the called block defines reads the top level as the call saw it. Jinja2C++'s
`SelfBlockCall` makes the block's context without `SetSelfOf`, so the block's end (`BlockStatement::RenderBody`,
`ReadsSelfOfParent`) does not copy the top level and the macro reads it live: `|<1><3>` where Jinja2 prints `|<1><1>`.
Pinned by `statements.macro_in_block_called_by_self_in_scoped_block`.

**Proposal.** When the `self` a `SelfBlockCall` belongs to is a scoped call's derived one (TopLevelBlockSelf,
DerivedBlockSelf), mark the block context as that call's (as `BlockStatement::Render` does with `SetSelfOf`), so its
end copies from `DerivedCopyFrom`.

**Done when.** The divergence line is gone, narrow and wide, and the 0596, 0607, 0626 and 0638 corpus cases still match.
