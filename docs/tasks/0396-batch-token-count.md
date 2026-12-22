---
status: in-progress
priority: low
area: api
depends: [0359]
touches: [src/token_budget.cpp, include/jinja2cpp/prompt.h]
---
# Batch count callback for `pack`

Filed by the 0358/0359 plan (Ruslan 2026-11-05).

**Problem.** Hugging Face tokenizers count a batch of texts much faster than one text at a time;
`pack` calls the count callback once per item.

**Proposal.** An additive `Tokenizer` constructor overload taking a batch count function; `pack`
measures the items it may take in one call when it is set, keeping its "at most once per item"
rule.

**Done when.** A test with a fake batch tokenizer shows one batch call for a pack over many items
and the same result as the per-item path.

**State (2026-12-22, batch 24 H).** Implemented: `Tokenizer(count, prefix, countBatch)` with
`Tokenizer::BatchCountFunction` (`std::vector<std::size_t>(const std::vector<std::string_view>&)`).
`pack` measures every item it considers in one call when the budget is not already spent, passes no
empty text, and checks the result size (a wrong size fails as `UserCallableException`). An item
whose text fails (StrictUndefined) ends the batch's texts and fails the render only where the
per-item path would reach it. `Tokenizer` stays one `shared_ptr`: the overload adds an exported
constructor, not a layout change. Tests: `TokenBudget.BatchCountCalls`,
`TokenBudget.BatchCountResultSizeIsChecked`, and every token-filter row again with the batch
function (`NarrowBatch`, `WideBatch`).
