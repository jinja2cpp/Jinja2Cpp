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
`pack` measures its items in calls over the next ones it considers (at most 1024 items and about
256 KiB of text a call), each made when the loop reaches an unmeasured item while budget is left;
it passes no empty text and checks the result size (a wrong size fails as
`UserCallableException`). A text that fails ends a call before it and is tried again as the first
of the next call, so the kept items and errors are those of the per-item path, and a call keeps at
most its own texts alive (verifier round 1 found a single call over every item exceeding
`maxRenderMemory`). `Tokenizer` stays one `shared_ptr`: the overload adds an exported
constructor, not a layout change. Tests: `TokenBudget.BatchCountCalls`,
`TokenBudget.BatchCountWithinRenderMemory`, `TokenBudget.BatchCountResultSizeIsChecked`, and every token-filter row again with the batch
function (`NarrowBatch`, `WideBatch`).
