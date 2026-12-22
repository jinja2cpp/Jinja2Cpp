# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (291 so far, latest [95c52e4](https://github.com/jinja2cpp/Jinja2Cpp/commit/95c52e48181a54c13afcfdc9e1879ae8273e9795) on 2026-12-22). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,557 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,983 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,766 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 292,859 | +0.48% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,112 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 497,054 | -0.04% |  | 392 | 0% |  | 9,944 | +0.32% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 263,971 | +0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 273,844 | -0.18% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 94,969 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,251,825 | -0.14% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,196 | 0% | -78.21% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,972 | -0.03% | -57.59% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,458 | 0% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 416,039 | 0% | -54.09% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,104 | 0% | -75.55% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,068 | 0% | -71.73% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,840 | 0% | -78.70% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,803 | -0.01% | -69.17% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,610 | 0% | -78.63% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 171,404 | 0% | -84.02% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,707 | 0% | -77.58% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,205 | 0% | -59.65% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,645 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,541 | -0.17% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,875 | 0% |  | 282 | 0% |  | 75,240 | 0% | +1.37% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,804 | +0.28% |  | 153 | 0% |  | 6,064 | -0.52% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,580 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,905 | -0.11% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,090 | 0% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,724 | -0.17% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,109 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,198,220 | +0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,553 | 0% | -81.11% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,985 | -0.09% | -82.49% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,588 | 0% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,829 | -0.13% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,244 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,286 | -0.02% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,467 | 0% | -83.36% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,515 | 0% | -72.70% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,650 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 20,078 | +0.30% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,778 | 0% | -75.97% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 646,285 | 0% | -74.78% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,799,582 | 0% | -80.08% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 733,080 | 0% | -64.81% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,968 | 0% | -81.07% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,135,567 | 0% | -58.44% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,062,772 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,135,123 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,450 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,481,823 | 0% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,304,862 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,481,107 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 458,093 | +0.06% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,953 | 0% | -69.48% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,401 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,452 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,368 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,999 | 0% | -76.36% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,670 | -0.01% | -72.03% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,691 | 0% | -77.59% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,629 | 0% | -81.52% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,334 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,434 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 95 | +3.26% | 60 | -3.23% | 0 |  | 2,085 | -1.60% |
| Render/big_int_radix | 364,035 | +0.03% | 350,932 | -0.01% | 0 |  | 3,840 | -12.93% |
| Load/chat_llama | 804 | +2.03% | 776 | 0% | 0 |  | 8,772 | -0.40% |
| Render/chat_llama | 1,211 | +0.17% | 544 | +2.06% | 0 |  | 4,457 | -3.42% |
| Load/chat_mistral | 1,157 | -1.36% | 1,120 | -0.44% | 0 |  | 9,854 | -0.41% |
| Render/chat_mistral | 2,002 | -0.60% | 637 | -0.78% | 0 |  | 10,611 | -6.49% |
| Load/chat_qwen | 570 | +1.97% | 658 | +0.77% | 0 |  | 5,571 | -0.61% |
| Render/chat_qwen | 1,101 | -2.57% | 417 | -6.29% | 0 |  | 3,798 | -0.42% |
| Load/config_file | 220 | +4.76% | 190 | -2.06% | 0 |  | 2,989 | -0.93% |
| Render/config_file | 6,293 | -5.21% | 1,643 | -8.82% | 0 |  | 48,064 | +1.70% |
| Load/dict_ops | 42 | +5.00% | 27 | +8.00% | 0 |  | 1,429 | -0.49% |
| Render/dict_ops | 666 | -3.76% | 408 | +3.03% | 0 |  | 785 | -2.73% |
| Load/expressions | 37 | +23.33% | 30 | +7.14% | 0 |  | 1,425 | -1.38% |
| Render/expressions | 15 | +150.00% | 11 | +120.00% | 0 |  | 299 | -0.33% |
| Load/filters | 93 | +6.90% | 52 | +8.33% | 0 |  | 1,926 | +6.76% |
| Render/filters | 19 | -36.67% | 5 | -37.50% | 0 |  | 714 | -1.65% |
| Load/for_filter_if | 5 | 0% | 3 | 0% | 0 |  | 1,195 | +1.70% |
| Render/for_filter_if | 1,700 | -0.29% | 84 | +3.70% | 0 |  | 138 | -9.21% |
| Load/for_loop_vars | 17 | +6.25% | 13 | 0% | 0 |  | 1,269 | +3.09% |
| Render/for_loop_vars | 4 | +33.33% | 1 | 0% | 0 |  | 134 | +20.72% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 796 | +5.43% |
| Render/for_range | 2 | +100.00% | 0 |  | 0 |  | 143 | +14.40% |
| Load/hf_deepseek_v31 | 987 | +0.20% | 980 | +0.10% | 0 |  | 7,467 | +2.78% |
| Render/hf_deepseek_v31 | 369 | +0.54% | 78 | -1.27% | 0 |  | 1,496 | -2.54% |
| Load/hf_gpt_oss | 4,812 | +0.73% | 3,435 | +0.12% | 0 |  | 26,632 | -1.51% |
| Render/hf_gpt_oss | 1,328 | -0.60% | 407 | -2.40% | 0 |  | 5,047 | -1.66% |
| Load/hf_mistral_small | 1,952 | -0.26% | 1,679 | +0.66% | 0 |  | 12,743 | -0.69% |
| Render/hf_mistral_small | 992 | -0.40% | 310 | -0.64% | 0 |  | 3,854 | -0.23% |
| Load/hf_qwen3 | 1,516 | -0.13% | 1,277 | +0.24% | 0 |  | 10,728 | -0.45% |
| Render/hf_qwen3 | 687 | -1.58% | 238 | +4.85% | 0 |  | 2,819 | -1.57% |
| Load/html_autoescape | 476 | +1.49% | 544 | -0.37% | 0 |  | 4,779 | +0.97% |
| Render/html_autoescape | 5,778 | +39.03% | 1,916 | +14.32% | 0 |  | 37,567 | +0.79% |
| Load/inheritance | 6 | +200.00% | 4 | +33.33% | 0 |  | 727 | +1.68% |
| Render/inheritance | 559 | -0.89% | 101 | -0.98% | 0 |  | 740 | +0.54% |
| Load/int_arith | 69 | -5.48% | 62 | -7.46% | 0 |  | 2,312 | +0.35% |
| Render/int_arith | 17 | -5.56% | 12 | +33.33% | 0 |  | 769 | -1.28% |
| Module/keep | 2 | -33.33% | 3 | 0% | 0 |  | 531 | +6.41% |
| Module/keep_written | 1,154 | -0.26% | 572 | 0% | 0 |  | 810 | +3.32% |
| Load/large_static | 1,915 | -0.05% | 905 | 0% | 0 |  | 229 | -26.37% |
| Render/large_static | 695 | -0.14% | 571 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 2 | +100.00% | 0 |  | 0 |  | 3 | +50.00% |
| RenderTo/large_static | 676 | 0% | 570 | -1.89% | 0 |  | 4 | +33.33% |
| Load/macros | 63 | +1.61% | 58 | +16.00% | 0 |  | 1,857 | +0.38% |
| Render/macros | 757 | -0.39% | 244 | -13.78% | 0 |  | 849 | -22.47% |
| Load/many_tags | 29,253 | +2.91% | 22,916 | +0.11% | 0 |  | 259,784 | +1.56% |
| Render/many_tags | 6,131 | +0.46% | 793 | -1.12% | 0 |  | 83 | -17.82% |
| Load/mitsuhiko_table | 34 | -5.56% | 51 | -1.92% | 0 |  | 954 | +0.74% |
| Render/mitsuhiko_table | 10,020 | -0.46% | 6,335 | -0.17% | 0 |  | 359 | +8.79% |
| RenderSink/mitsuhiko_table | 9,965 | +0.13% | 1,197 | +1.27% | 0 |  | 297 | +1.71% |
| RenderTo/mitsuhiko_table | 10,042 | -0.22% | 6,283 | -0.03% | 0 |  | 323 | +3.19% |
| Load/mitsuhiko_table_wide | 81 | -3.57% | 83 | -4.60% | 0 |  | 1,163 | +2.02% |
| Render/mitsuhiko_table_wide | 10,202 | +0.24% | 22,430 | +0.08% | 0 |  | 340 | -0.87% |
| RenderSink/mitsuhiko_table_wide | 10,017 | -0.31% | 1,256 | +0.72% | 0 |  | 319 | +6.33% |
| RenderTo/mitsuhiko_table_wide | 10,175 | -0.12% | 22,659 | 0% | 0 |  | 344 | -2.27% |
| Nested/new_template | 2,350 | +2.53% | 1,614 | -3.58% | 0 |  | 25,375 | +0.27% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 16 | -11.11% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | +20.00% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 63 | -1.56% | 47 | +23.68% | 0 |  | 1,460 | +0.83% |
| Render/prompt_budget | 4,783 | -0.10% | 543 | +0.56% | 0 |  | 815 | -0.49% |
| Nested/shared_globals | 307 | -19.21% | 90 | -37.06% | 0 |  | 9,843 | -0.08% |
| Load/strings | 132 | +3.94% | 81 | +8.00% | 0 |  | 2,913 | -0.38% |
| Render/strings | 413 | -4.62% | 487 | +0.21% | 0 |  | 1,645 | +1.17% |
| Load/substitute | 1 | 0% | 4 | +33.33% | 0 |  | 95 | -23.39% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |

## Charts

### Load/big_int_radix

![Load/big_int_radix](charts/Load_big_int_radix.svg)

### Render/big_int_radix

![Render/big_int_radix](charts/Render_big_int_radix.svg)

### Load/chat_llama

![Load/chat_llama](charts/Load_chat_llama.svg)

### Render/chat_llama

![Render/chat_llama](charts/Render_chat_llama.svg)

### Load/chat_mistral

![Load/chat_mistral](charts/Load_chat_mistral.svg)

### Render/chat_mistral

![Render/chat_mistral](charts/Render_chat_mistral.svg)

### Load/chat_qwen

![Load/chat_qwen](charts/Load_chat_qwen.svg)

### Render/chat_qwen

![Render/chat_qwen](charts/Render_chat_qwen.svg)

### Load/config_file

![Load/config_file](charts/Load_config_file.svg)

### Render/config_file

![Render/config_file](charts/Render_config_file.svg)

### Load/dict_ops

![Load/dict_ops](charts/Load_dict_ops.svg)

### Render/dict_ops

![Render/dict_ops](charts/Render_dict_ops.svg)

### Load/expressions

![Load/expressions](charts/Load_expressions.svg)

### Render/expressions

![Render/expressions](charts/Render_expressions.svg)

### Load/filters

![Load/filters](charts/Load_filters.svg)

### Render/filters

![Render/filters](charts/Render_filters.svg)

### Load/for_filter_if

![Load/for_filter_if](charts/Load_for_filter_if.svg)

### Render/for_filter_if

![Render/for_filter_if](charts/Render_for_filter_if.svg)

### Load/for_loop_vars

![Load/for_loop_vars](charts/Load_for_loop_vars.svg)

### Render/for_loop_vars

![Render/for_loop_vars](charts/Render_for_loop_vars.svg)

### Load/for_range

![Load/for_range](charts/Load_for_range.svg)

### Render/for_range

![Render/for_range](charts/Render_for_range.svg)

### Load/hf_deepseek_v31

![Load/hf_deepseek_v31](charts/Load_hf_deepseek_v31.svg)

### Render/hf_deepseek_v31

![Render/hf_deepseek_v31](charts/Render_hf_deepseek_v31.svg)

### Load/hf_gpt_oss

![Load/hf_gpt_oss](charts/Load_hf_gpt_oss.svg)

### Render/hf_gpt_oss

![Render/hf_gpt_oss](charts/Render_hf_gpt_oss.svg)

### Load/hf_mistral_small

![Load/hf_mistral_small](charts/Load_hf_mistral_small.svg)

### Render/hf_mistral_small

![Render/hf_mistral_small](charts/Render_hf_mistral_small.svg)

### Load/hf_qwen3

![Load/hf_qwen3](charts/Load_hf_qwen3.svg)

### Render/hf_qwen3

![Render/hf_qwen3](charts/Render_hf_qwen3.svg)

### Load/html_autoescape

![Load/html_autoescape](charts/Load_html_autoescape.svg)

### Render/html_autoescape

![Render/html_autoescape](charts/Render_html_autoescape.svg)

### Load/inheritance

![Load/inheritance](charts/Load_inheritance.svg)

### Render/inheritance

![Render/inheritance](charts/Render_inheritance.svg)

### Load/int_arith

![Load/int_arith](charts/Load_int_arith.svg)

### Render/int_arith

![Render/int_arith](charts/Render_int_arith.svg)

### Module/keep

![Module/keep](charts/Module_keep.svg)

### Module/keep_written

![Module/keep_written](charts/Module_keep_written.svg)

### Load/large_static

![Load/large_static](charts/Load_large_static.svg)

### Render/large_static

![Render/large_static](charts/Render_large_static.svg)

### RenderSink/large_static

![RenderSink/large_static](charts/RenderSink_large_static.svg)

### RenderTo/large_static

![RenderTo/large_static](charts/RenderTo_large_static.svg)

### Load/macros

![Load/macros](charts/Load_macros.svg)

### Render/macros

![Render/macros](charts/Render_macros.svg)

### Load/many_tags

![Load/many_tags](charts/Load_many_tags.svg)

### Render/many_tags

![Render/many_tags](charts/Render_many_tags.svg)

### Load/mitsuhiko_table

![Load/mitsuhiko_table](charts/Load_mitsuhiko_table.svg)

### Render/mitsuhiko_table

![Render/mitsuhiko_table](charts/Render_mitsuhiko_table.svg)

### RenderSink/mitsuhiko_table

![RenderSink/mitsuhiko_table](charts/RenderSink_mitsuhiko_table.svg)

### RenderTo/mitsuhiko_table

![RenderTo/mitsuhiko_table](charts/RenderTo_mitsuhiko_table.svg)

### Load/mitsuhiko_table_wide

![Load/mitsuhiko_table_wide](charts/Load_mitsuhiko_table_wide.svg)

### Render/mitsuhiko_table_wide

![Render/mitsuhiko_table_wide](charts/Render_mitsuhiko_table_wide.svg)

### RenderSink/mitsuhiko_table_wide

![RenderSink/mitsuhiko_table_wide](charts/RenderSink_mitsuhiko_table_wide.svg)

### RenderTo/mitsuhiko_table_wide

![RenderTo/mitsuhiko_table_wide](charts/RenderTo_mitsuhiko_table_wide.svg)

### Nested/new_template

![Nested/new_template](charts/Nested_new_template.svg)

### Load/plain_text

![Load/plain_text](charts/Load_plain_text.svg)

### Render/plain_text

![Render/plain_text](charts/Render_plain_text.svg)

### RenderSink/plain_text

![RenderSink/plain_text](charts/RenderSink_plain_text.svg)

### RenderTo/plain_text

![RenderTo/plain_text](charts/RenderTo_plain_text.svg)

### Load/prompt_budget

![Load/prompt_budget](charts/Load_prompt_budget.svg)

### Render/prompt_budget

![Render/prompt_budget](charts/Render_prompt_budget.svg)

### Nested/shared_globals

![Nested/shared_globals](charts/Nested_shared_globals.svg)

### Load/strings

![Load/strings](charts/Load_strings.svg)

### Render/strings

![Render/strings](charts/Render_strings.svg)

### Load/substitute

![Load/substitute](charts/Load_substitute.svg)

### Render/substitute

![Render/substitute](charts/Render_substitute.svg)

### RenderSink/substitute

![RenderSink/substitute](charts/RenderSink_substitute.svg)

### RenderTo/substitute

![RenderTo/substitute](charts/RenderTo_substitute.svg)
