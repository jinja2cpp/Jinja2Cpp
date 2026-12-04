# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (281 so far, latest [033b77a](https://github.com/jinja2cpp/Jinja2Cpp/commit/033b77ac275d4e337de1a4919f3a58679359a174) on 2026-12-04). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,614 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,809 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,904 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,335 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,153 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 496,378 | -0.01% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,065 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 273,858 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,113 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,251,963 | -0.08% |  | 882 | 0% |  | 26,088 | +0.06% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,231 | 0% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,310 | 0% | -57.69% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,468 | 0% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 414,232 | -0.10% | -54.29% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,285 | 0% | -75.48% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,048 | 0% | -71.75% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,871 | 0% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,199 | 0% | -69.24% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,656 | 0% | -78.60% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 170,806 | 0% | -84.08% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,016 | -0.53% | -59.86% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,059 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,409 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,937 | 0% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,326 | -0.06% |  | 153 | 0% |  | 6,128 | 0% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,922 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,103 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,476 | 0% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,587 | -0.02% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,325 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,196,856 | -0.06% |  | 674 | 0% |  | 46,352 | +0.03% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,565 | 0% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,437 | +0.07% | -82.56% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,645 | 0% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 823,914 | -0.05% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,229 | -0.19% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,276 | -0.05% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,718 | 0% | -83.33% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,321 | 0% | -72.95% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,608 | +0.01% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,874 | +0.01% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,837 | 0% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 644,885 | -0.48% | -74.84% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,816,979 | 0% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 730,335 | 0% | -64.94% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,018 | 0% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,113,063 | -0.33% | -58.62% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,042,837 | -0.34% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,112,620 | -0.33% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,495 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,459,093 | -0.31% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,284,870 | -0.32% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,458,361 | -0.31% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 458,196 | -0.07% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 951 | +0.11% | -86.00% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 655 | +0.15% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 752 | +0.13% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,478 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,325,299 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,296 | -0.21% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,311 | 0% | -76.25% | 29 | 0% | -87.05% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,108 | -0.07% | -72.06% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,698 | 0% | -77.57% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,632 | +0.06% | -81.48% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,338 | +0.07% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,437 | +0.07% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 100 | +4.17% | 61 | -8.96% | 0 |  | 2,067 | -2.64% |
| Render/big_int_radix | 363,966 | -0.02% | 350,972 | 0% | 0 |  | 5,151 | +1.82% |
| Load/chat_llama | 799 | -0.99% | 779 | 0% | 0 |  | 7,859 | -5.64% |
| Render/chat_llama | 1,232 | +1.48% | 534 | -0.19% | 0 |  | 4,804 | -1.03% |
| Load/chat_mistral | 1,166 | +0.52% | 1,115 | -0.09% | 0 |  | 9,077 | -5.43% |
| Render/chat_mistral | 2,008 | -0.05% | 637 | +1.76% | 0 |  | 12,073 | +0.84% |
| Load/chat_qwen | 551 | -0.18% | 650 | +0.15% | 0 |  | 4,890 | -4.16% |
| Render/chat_qwen | 1,126 | +1.81% | 437 | +0.69% | 0 |  | 3,828 | -5.36% |
| Load/config_file | 210 | +3.45% | 185 | +3.93% | 0 |  | 2,950 | -1.60% |
| Render/config_file | 6,584 | -0.57% | 1,806 | +5.55% | 0 |  | 45,053 | -2.54% |
| Load/dict_ops | 33 | -8.33% | 24 | 0% | 0 |  | 1,437 | -2.71% |
| Render/dict_ops | 703 | -1.13% | 393 | -1.26% | 0 |  | 779 | -2.14% |
| Load/expressions | 35 | +2.94% | 29 | +7.41% | 0 |  | 1,377 | -2.82% |
| Render/expressions | 7 | +133.33% | 5 | +150.00% | 0 |  | 329 | +5.45% |
| Load/filters | 93 | -4.12% | 55 | 0% | 0 |  | 1,718 | -4.40% |
| Render/filters | 21 | -22.22% | 6 | -14.29% | 0 |  | 694 | -3.07% |
| Load/for_filter_if | 12 | -7.69% | 4 | -33.33% | 0 |  | 1,106 | -1.86% |
| Render/for_filter_if | 1,710 | +0.59% | 84 | -4.55% | 0 |  | 170 | -8.11% |
| Load/for_loop_vars | 20 | 0% | 15 | -6.25% | 0 |  | 1,169 | -1.76% |
| Render/for_loop_vars | 10 | +42.86% | 1 | 0% | 0 |  | 157 | +6.80% |
| Load/for_range | 5 | 0% | 8 | +14.29% | 0 |  | 776 | -1.27% |
| Render/for_range | 1 | -50.00% | 0 |  | 0 |  | 147 | +18.55% |
| Load/hf_deepseek_v31 | 985 | +0.92% | 986 | +0.20% | 0 |  | 6,729 | -6.52% |
| Render/hf_deepseek_v31 | 373 | -0.80% | 87 | 0% | 0 |  | 1,585 | +1.34% |
| Load/hf_gpt_oss | 4,790 | +0.08% | 3,396 | +0.06% | 0 |  | 24,702 | -3.70% |
| Render/hf_gpt_oss | 1,304 | -2.40% | 408 | -0.97% | 0 |  | 5,139 | -1.98% |
| Load/hf_mistral_small | 1,977 | -0.15% | 1,680 | -0.18% | 0 |  | 11,762 | -6.17% |
| Render/hf_mistral_small | 1,024 | -0.87% | 322 | +1.90% | 0 |  | 3,951 | +0.20% |
| Load/hf_qwen3 | 1,527 | -0.46% | 1,315 | +0.23% | 0 |  | 9,816 | -4.60% |
| Render/hf_qwen3 | 721 | +2.12% | 233 | -1.69% | 0 |  | 2,812 | -3.53% |
| Load/html_autoescape | 478 | -3.43% | 546 | -0.73% | 0 |  | 4,412 | -5.99% |
| Render/html_autoescape | 4,253 | -0.30% | 1,690 | +2.61% | 0 |  | 36,492 | -2.90% |
| Load/inheritance | 5 | -37.50% | 4 | 0% | 0 |  | 725 | +0.14% |
| Render/inheritance | 554 | -1.95% | 107 | 0% | 0 |  | 676 | -3.57% |
| Load/int_arith | 79 | +2.60% | 62 | +5.08% | 0 |  | 2,175 | -4.27% |
| Render/int_arith | 20 | -20.00% | 12 | +33.33% | 0 |  | 773 | +1.71% |
| Module/keep | 1 | -83.33% | 2 | -50.00% | 0 |  | 499 | +0.40% |
| Module/keep_written | 1,155 | 0% | 571 | -0.17% | 0 |  | 798 | -1.85% |
| Load/large_static | 1,920 | +0.10% | 905 | 0% | 0 |  | 282 | -4.73% |
| Render/large_static | 699 | 0% | 571 | 0% | 0 |  | 5 | -16.67% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 679 | 0% | 573 | -0.17% | 0 |  | 4 | -20.00% |
| Load/macros | 68 | +11.48% | 55 | +12.24% | 0 |  | 1,818 | -1.30% |
| Render/macros | 1,115 | +43.50% | 385 | +37.99% | 0 |  | 714 | -42.79% |
| Load/many_tags | 29,300 | +0.23% | 23,015 | +0.01% | 0 |  | 252,941 | -3.92% |
| Render/many_tags | 6,095 | -0.46% | 803 | +0.63% | 0 |  | 127 | -1.55% |
| Load/mitsuhiko_table | 41 | -10.87% | 52 | -5.45% | 0 |  | 933 | -1.58% |
| Render/mitsuhiko_table | 10,061 | -0.08% | 6,139 | -0.03% | 0 |  | 363 | +3.42% |
| RenderSink/mitsuhiko_table | 9,965 | -0.12% | 1,181 | -0.76% | 0 |  | 295 | -2.32% |
| RenderTo/mitsuhiko_table | 10,078 | +0.03% | 6,248 | -0.03% | 0 |  | 336 | -1.18% |
| Load/mitsuhiko_table_wide | 91 | +2.25% | 82 | +1.23% | 0 |  | 1,037 | -7.33% |
| Render/mitsuhiko_table_wide | 10,167 | -0.06% | 22,402 | -0.01% | 0 |  | 352 | -0.28% |
| RenderSink/mitsuhiko_table_wide | 10,031 | -0.17% | 1,233 | -0.88% | 0 |  | 253 | -6.64% |
| RenderTo/mitsuhiko_table_wide | 10,165 | -0.14% | 22,644 | -0.02% | 0 |  | 325 | -3.27% |
| Nested/new_template | 2,444 | +6.82% | 1,725 | +5.76% | 0 |  | 25,292 | -0.43% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 4 | -60.00% |
| Render/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 60 | +7.14% | 44 | +7.32% | 0 |  | 1,408 | -2.49% |
| Render/prompt_budget | 4,762 | -0.06% | 541 | +0.19% | 0 |  | 956 | -5.35% |
| Nested/shared_globals | 320 | +24.51% | 99 | +2.06% | 0 |  | 9,887 | +2.01% |
| Load/strings | 143 | +5.15% | 77 | -8.33% | 0 |  | 2,828 | -2.85% |
| Render/strings | 438 | +2.34% | 480 | -0.83% | 0 |  | 1,624 | -34.60% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 147 | +5.00% |
| Render/substitute | 0 | -100.00% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 0 | -100.00% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |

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
