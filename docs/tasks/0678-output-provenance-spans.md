---
status: open
priority: low
area: perf
depends: [0613]
touches: [include/jinja2cpp/template.h, include/jinja2cpp/prompt.h, src/]
shares: [bench/README.md]
---
# Tell the host which parts of a rendered prompt came from untrusted values

**Problem.** Found by 0613's injection comparison (bench/README.md, "Injection safety"). llama.cpp's engine marks every
string part that came from the request (`is_input`), and its server tokenizes the marked parts without parsing special
tokens, so the user's text reaches the model byte for byte. Jinja2C++'s prompt mode neutralizes instead: it inserts a
space into each special token a value holds, so no special token can come out of a value, but the model reads
`< |im_start|>` where the user typed `<|im_start|>`. A server that must keep the user's text verbatim, or that uses
provenance for anything else (what to log, what to redact), cannot move from llama.cpp's engine to Jinja2C++: the
render result has no per-part provenance. `RenderOptions::generationSpans` (0377) reports where assistant output
lands, which is the same kind of output-unit offsets for a different question.

**Proposal.** Decide first whether it is wanted: it would be a second mechanism next to neutralizing, and the guarantee of
prompt mode (no token from a value) is simpler to state than "the host must honour the marks". If wanted, add
`RenderOptions::untrustedSpans` that records the output ranges written from values that are not Markup, in output units, as
`generationSpans` does, kept through the same escape path; the cost for renders that do not ask is one flag check per
write (the per-node render path allows no more, REVIEW.md). Measure with `bench/count.py` before and after. The finding to
check on the way is llama.cpp's loss of the mark through `tojson`; spans must survive every filter that rebuilds text, or
say which ones do not.

**Done when.** A decision is recorded here; if the spans are built, `injection_probe` shows 0 leaks for a host that
tokenizes the marked ranges as plain text, and the instruction counts do not move.
