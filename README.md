# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (292 so far, latest [8ebe1ea](https://github.com/jinja2cpp/Jinja2Cpp/commit/8ebe1eaa8249f31b16ee63bd151c866aad407cc4) on 2026-12-22). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,557 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,983 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,766 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 292,859 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,112 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 497,054 | 0% |  | 392 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 263,971 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 273,844 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 94,969 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,251,825 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,196 | 0% | -78.21% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,972 | 0% | -57.59% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,458 | 0% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 416,039 | 0% | -54.09% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,104 | 0% | -75.55% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,068 | 0% | -71.73% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,840 | 0% | -78.70% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,803 | 0% | -69.17% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,610 | 0% | -78.63% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 171,404 | 0% | -84.02% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,707 | 0% | -77.58% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,205 | 0% | -59.65% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,645 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,541 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,875 | 0% |  | 282 | 0% |  | 75,240 | 0% | +1.37% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,804 | 0% |  | 153 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,580 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,905 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,090 | 0% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,724 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,084 | -0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,198,220 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,553 | 0% | -81.11% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,985 | 0% | -82.49% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,588 | 0% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,829 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,244 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,286 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,467 | 0% | -83.36% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,515 | 0% | -72.70% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,650 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 20,078 | 0% |  | 0 |  |  | 0 |  |  |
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
| [Nested/new_template](#nestednew_template) | 458,143 | +0.01% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,953 | 0% | -69.48% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,401 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,452 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,418 | +0.03% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,999 | 0% | -76.36% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,670 | 0% | -72.03% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,691 | 0% | -77.59% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,629 | 0% | -81.52% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,334 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,434 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 95 | 0% | 60 | 0% | 0 |  | 2,147 | +2.97% |
| Render/big_int_radix | 364,035 | 0% | 350,932 | 0% | 0 |  | 3,182 | -17.14% |
| Load/chat_llama | 804 | 0% | 776 | 0% | 0 |  | 8,815 | +0.49% |
| Render/chat_llama | 1,211 | 0% | 544 | 0% | 0 |  | 4,325 | -2.96% |
| Load/chat_mistral | 1,157 | 0% | 1,120 | 0% | 0 |  | 10,137 | +2.87% |
| Render/chat_mistral | 2,002 | 0% | 637 | 0% | 0 |  | 11,441 | +7.82% |
| Load/chat_qwen | 570 | 0% | 658 | 0% | 0 |  | 5,841 | +4.85% |
| Render/chat_qwen | 1,101 | 0% | 417 | 0% | 0 |  | 3,753 | -1.18% |
| Load/config_file | 220 | 0% | 190 | 0% | 0 |  | 3,029 | +1.34% |
| Render/config_file | 6,293 | 0% | 1,643 | 0% | 0 |  | 47,466 | -1.24% |
| Load/dict_ops | 42 | 0% | 27 | 0% | 0 |  | 1,439 | +0.70% |
| Render/dict_ops | 666 | 0% | 408 | 0% | 0 |  | 805 | +2.55% |
| Load/expressions | 37 | 0% | 30 | 0% | 0 |  | 1,417 | -0.56% |
| Render/expressions | 15 | 0% | 11 | 0% | 0 |  | 324 | +8.36% |
| Load/filters | 93 | 0% | 52 | 0% | 0 |  | 1,905 | -1.09% |
| Render/filters | 19 | 0% | 5 | 0% | 0 |  | 714 | 0% |
| Load/for_filter_if | 5 | 0% | 3 | 0% | 0 |  | 1,187 | -0.67% |
| Render/for_filter_if | 1,700 | 0% | 84 | 0% | 0 |  | 143 | +3.62% |
| Load/for_loop_vars | 17 | 0% | 13 | 0% | 0 |  | 1,267 | -0.16% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 105 | -21.64% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 786 | -1.26% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 132 | -7.69% |
| Load/hf_deepseek_v31 | 987 | 0% | 980 | 0% | 0 |  | 7,687 | +2.95% |
| Render/hf_deepseek_v31 | 369 | 0% | 78 | 0% | 0 |  | 1,498 | +0.13% |
| Load/hf_gpt_oss | 4,812 | 0% | 3,435 | 0% | 0 |  | 28,520 | +7.09% |
| Render/hf_gpt_oss | 1,328 | 0% | 407 | 0% | 0 |  | 5,091 | +0.87% |
| Load/hf_mistral_small | 1,952 | 0% | 1,679 | 0% | 0 |  | 13,217 | +3.72% |
| Render/hf_mistral_small | 992 | 0% | 310 | 0% | 0 |  | 3,929 | +1.95% |
| Load/hf_qwen3 | 1,516 | 0% | 1,277 | 0% | 0 |  | 11,153 | +3.96% |
| Render/hf_qwen3 | 687 | 0% | 238 | 0% | 0 |  | 2,820 | +0.04% |
| Load/html_autoescape | 476 | 0% | 544 | 0% | 0 |  | 4,819 | +0.84% |
| Render/html_autoescape | 5,778 | 0% | 1,916 | 0% | 0 |  | 37,072 | -1.32% |
| Load/inheritance | 6 | 0% | 4 | 0% | 0 |  | 710 | -2.34% |
| Render/inheritance | 559 | 0% | 101 | 0% | 0 |  | 735 | -0.68% |
| Load/int_arith | 69 | 0% | 62 | 0% | 0 |  | 2,354 | +1.82% |
| Render/int_arith | 17 | 0% | 12 | 0% | 0 |  | 782 | +1.69% |
| Module/keep | 2 | 0% | 3 | 0% | 0 |  | 511 | -3.77% |
| Module/keep_written | 1,154 | 0% | 572 | 0% | 0 |  | 799 | -1.36% |
| Load/large_static | 1,915 | 0% | 905 | 0% | 0 |  | 235 | +2.62% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 676 | 0% | 570 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 63 | 0% | 58 | 0% | 0 |  | 1,839 | -0.97% |
| Render/macros | 757 | 0% | 244 | 0% | 0 |  | 736 | -13.31% |
| Load/many_tags | 29,253 | 0% | 22,916 | 0% | 0 |  | 265,102 | +2.05% |
| Render/many_tags | 6,131 | 0% | 793 | 0% | 0 |  | 91 | +9.64% |
| Load/mitsuhiko_table | 34 | 0% | 51 | 0% | 0 |  | 936 | -1.89% |
| Render/mitsuhiko_table | 10,020 | 0% | 6,335 | 0% | 0 |  | 351 | -2.23% |
| RenderSink/mitsuhiko_table | 9,965 | 0% | 1,197 | 0% | 0 |  | 291 | -2.02% |
| RenderTo/mitsuhiko_table | 10,042 | 0% | 6,283 | 0% | 0 |  | 329 | +1.86% |
| Load/mitsuhiko_table_wide | 81 | 0% | 83 | 0% | 0 |  | 1,136 | -2.32% |
| Render/mitsuhiko_table_wide | 10,202 | 0% | 22,430 | 0% | 0 |  | 330 | -2.94% |
| RenderSink/mitsuhiko_table_wide | 10,017 | 0% | 1,256 | 0% | 0 |  | 302 | -5.33% |
| RenderTo/mitsuhiko_table_wide | 10,175 | 0% | 22,659 | 0% | 0 |  | 315 | -8.43% |
| Nested/new_template | 2,350 | 0% | 1,614 | 0% | 0 |  | 25,659 | +1.12% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 9 | -43.75% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 63 | 0% | 47 | 0% | 0 |  | 1,452 | -0.55% |
| Render/prompt_budget | 4,783 | 0% | 543 | 0% | 0 |  | 805 | -1.23% |
| Nested/shared_globals | 307 | 0% | 90 | 0% | 0 |  | 9,867 | +0.24% |
| Load/strings | 132 | 0% | 81 | 0% | 0 |  | 2,968 | +1.89% |
| Render/strings | 413 | 0% | 487 | 0% | 0 |  | 1,624 | -1.28% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 146 | +53.68% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 5 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |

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
