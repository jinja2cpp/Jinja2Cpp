---
status: open
priority: medium
area: perf
depends: [0758]
touches: [src/template_parser.h, src/template_parser.cpp, src/expression_parser.cpp, src/node_arena.h, src/node_arena.cpp]
---
# MiniJinja loads nine templates of thirty faster than we do

**Problem.** Load is level with MiniJinja on average (1.12x), but behind on nine templates, most of them full of short tags. Median of
three bare-metal rounds (task 0758, master c772e7e; the number is Jinja2Cpp's lead, below 1.00 MiniJinja is faster):

| Load | Lead | Load | Lead |
|---|---:|---|---:|
| `strings` | 0.82x | `hf_hermes2pro` | 0.91x |
| `for_loop_vars` | 0.87x | `for_filter_if` | 0.92x |
| `config_file` | 0.89x | `for_range` | 0.92x |
| `dict_ops` | 0.90x | `pair_filters` | 0.94x |
| `many_tags` | 0.91x | `int_arith` | 1.00x |

Callgrind of the whole program over 3,000 loads (clang-18 Release), self cost: no frame dominates, but the lexer leads
in each.

| Frame | `strings` (77 k instructions a load) | `for_loop_vars` (44 k) | `for_range` (15 k) |
|---|---:|---:|---:|
| `TagLexer::LexToEnd` | 11.1% | 10.5% | 8.5% |
| `NodeArena::MoveNodes` | 3.3% | 3.4% | 1.5% |
| `TemplateParser::MatchTagAt`, `ParseRoughMatch`, `FindNextMatch` | 3.7% or more | 8.4% | 7.7% |
| `TemplateParser::GetKeyword` | 2.0% | 2.2% | 1.8% |

**Proposal.** Investigate first, then take the pieces that pay:
1. Count tokens and instructions per token in `LexToEnd`; compare with MiniJinja's lexer on the same source.
2. See whether a tag is found twice: the rough match (`MatchTagAt`, `FindNextMatch`) and then the lexer.
3. See whether the arena can be sealed without moving the nodes.

**Done when** each row above is at 1.00x or better on bare metal, or this file names what the rest pays for; no Render
row more than 0.5% up in `bench/count.py`.
