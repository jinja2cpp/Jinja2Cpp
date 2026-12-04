# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (282 so far, latest [193df2c](https://github.com/jinja2cpp/Jinja2Cpp/commit/193df2c8381dba6f2126044bee00777fbef7bcd4) on 2026-12-04). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,614 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,755 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,904 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,822 | +0.17% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,153 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 496,902 | +0.11% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,065 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 274,053 | +0.07% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,113 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,254,342 | +0.19% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,231 | 0% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,749 | +0.15% | -57.62% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,468 | 0% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 414,619 | +0.09% | -54.24% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,285 | 0% | -75.48% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,036 | -0.05% | -71.76% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,871 | 0% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,665 | +0.18% | -69.19% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,656 | 0% | -78.60% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 170,794 | -0.01% | -84.08% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,201 | +0.50% | -59.66% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,059 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,699 | +0.32% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,937 | 0% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,616 | +0.17% |  | 153 | 0% |  | 6,128 | 0% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,922 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,348 | +0.17% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,476 | 0% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 118,101 | +0.44% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,325 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,198,472 | +0.14% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,565 | 0% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,781 | +0.26% | -82.51% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,645 | 0% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,898 | +0.12% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,253 | +0.33% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,298 | +0.08% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,718 | 0% | -83.33% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,309 | -0.06% | -72.97% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,595 | -0.10% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,812 | -0.31% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,837 | 0% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 648,288 | +0.53% | -74.71% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,816,979 | 0% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 731,223 | +0.12% | -64.90% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,018 | 0% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,129,981 | +0.33% | -58.48% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,059,860 | +0.34% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,129,535 | +0.33% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,500 | +0.01% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,476,116 | +0.31% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,301,892 | +0.32% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,475,384 | +0.31% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 458,332 | +0.03% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | -1.37% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 641 | -2.14% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | -1.73% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,478 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,478 | +0.09% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,542 | +0.15% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,311 | 0% | -76.25% | 29 | 0% | -87.05% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,639 | +0.09% | -72.03% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,698 | 0% | -77.57% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,620 | -0.74% | -81.62% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,326 | -0.90% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,425 | -0.84% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 94 | -6.00% | 61 | 0% | 0 |  | 2,035 | -1.55% |
| Render/big_int_radix | 364,058 | +0.03% | 350,909 | -0.02% | 0 |  | 3,359 | -34.79% |
| Load/chat_llama | 803 | +0.50% | 779 | 0% | 0 |  | 8,060 | +2.56% |
| Render/chat_llama | 1,186 | -3.73% | 534 | 0% | 0 |  | 4,246 | -11.62% |
| Load/chat_mistral | 1,158 | -0.69% | 1,115 | 0% | 0 |  | 9,268 | +2.10% |
| Render/chat_mistral | 2,055 | +2.34% | 646 | +1.41% | 0 |  | 11,385 | -5.70% |
| Load/chat_qwen | 552 | +0.18% | 646 | -0.62% | 0 |  | 5,061 | +3.50% |
| Render/chat_qwen | 1,079 | -4.17% | 431 | -1.37% | 0 |  | 3,775 | -1.38% |
| Load/config_file | 212 | +0.95% | 190 | +2.70% | 0 |  | 2,839 | -3.76% |
| Render/config_file | 6,807 | +3.39% | 1,782 | -1.33% | 0 |  | 46,994 | +4.31% |
| Load/dict_ops | 35 | +6.06% | 24 | 0% | 0 |  | 1,448 | +0.77% |
| Render/dict_ops | 687 | -2.28% | 395 | +0.51% | 0 |  | 777 | -0.26% |
| Load/expressions | 34 | -2.86% | 31 | +6.90% | 0 |  | 1,388 | +0.80% |
| Render/expressions | 2 | -71.43% | 1 | -80.00% | 0 |  | 339 | +3.04% |
| Load/filters | 95 | +2.15% | 55 | 0% | 0 |  | 1,722 | +0.23% |
| Render/filters | 32 | +52.38% | 9 | +50.00% | 0 |  | 720 | +3.75% |
| Load/for_filter_if | 13 | +8.33% | 6 | +50.00% | 0 |  | 1,116 | +0.90% |
| Render/for_filter_if | 1,700 | -0.58% | 85 | +1.19% | 0 |  | 146 | -14.12% |
| Load/for_loop_vars | 17 | -15.00% | 15 | 0% | 0 |  | 1,164 | -0.43% |
| Render/for_loop_vars | 7 | -30.00% | 1 | 0% | 0 |  | 94 | -40.13% |
| Load/for_range | 5 | 0% | 5 | -37.50% | 0 |  | 771 | -0.64% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 135 | -8.16% |
| Load/hf_deepseek_v31 | 968 | -1.73% | 979 | -0.71% | 0 |  | 6,982 | +3.76% |
| Render/hf_deepseek_v31 | 389 | +4.29% | 83 | -4.60% | 0 |  | 1,518 | -4.23% |
| Load/hf_gpt_oss | 4,753 | -0.77% | 3,388 | -0.24% | 0 |  | 24,782 | +0.32% |
| Render/hf_gpt_oss | 1,310 | +0.46% | 417 | +2.21% | 0 |  | 5,061 | -1.52% |
| Load/hf_mistral_small | 1,962 | -0.76% | 1,671 | -0.54% | 0 |  | 12,236 | +4.03% |
| Render/hf_mistral_small | 1,017 | -0.68% | 318 | -1.24% | 0 |  | 3,851 | -2.53% |
| Load/hf_qwen3 | 1,531 | +0.26% | 1,319 | +0.30% | 0 |  | 9,854 | +0.39% |
| Render/hf_qwen3 | 694 | -3.74% | 227 | -2.58% | 0 |  | 2,814 | +0.07% |
| Load/html_autoescape | 476 | -0.42% | 550 | +0.73% | 0 |  | 4,367 | -1.02% |
| Render/html_autoescape | 4,303 | +1.18% | 1,641 | -2.90% | 0 |  | 37,228 | +2.02% |
| Load/inheritance | 5 | 0% | 4 | 0% | 0 |  | 688 | -5.10% |
| Render/inheritance | 561 | +1.26% | 107 | 0% | 0 |  | 723 | +6.95% |
| Load/int_arith | 75 | -5.06% | 61 | -1.61% | 0 |  | 2,181 | +0.28% |
| Render/int_arith | 22 | +10.00% | 8 | -33.33% | 0 |  | 749 | -3.10% |
| Module/keep | 3 | +200.00% | 3 | +50.00% | 0 |  | 490 | -1.80% |
| Module/keep_written | 1,159 | +0.35% | 570 | -0.18% | 0 |  | 773 | -3.13% |
| Load/large_static | 1,919 | -0.05% | 905 | 0% | 0 |  | 265 | -6.03% |
| Render/large_static | 695 | -0.57% | 572 | +0.18% | 0 |  | 3 | -40.00% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/large_static | 675 | -0.59% | 582 | +1.57% | 0 |  | 3 | -25.00% |
| Load/macros | 63 | -7.35% | 50 | -9.09% | 0 |  | 1,819 | +0.06% |
| Render/macros | 758 | -32.02% | 262 | -31.95% | 0 |  | 750 | +5.04% |
| Load/many_tags | 29,035 | -0.90% | 23,017 | +0.01% | 0 |  | 254,471 | +0.60% |
| Render/many_tags | 6,117 | +0.36% | 802 | -0.12% | 0 |  | 104 | -18.11% |
| Load/mitsuhiko_table | 44 | +7.32% | 54 | +3.85% | 0 |  | 925 | -0.86% |
| Render/mitsuhiko_table | 10,062 | +0.01% | 6,352 | +3.47% | 0 |  | 327 | -9.92% |
| RenderSink/mitsuhiko_table | 9,954 | -0.11% | 1,186 | +0.42% | 0 |  | 283 | -4.07% |
| RenderTo/mitsuhiko_table | 10,059 | -0.19% | 6,287 | +0.62% | 0 |  | 299 | -11.01% |
| Load/mitsuhiko_table_wide | 90 | -1.10% | 86 | +4.88% | 0 |  | 1,106 | +6.65% |
| Render/mitsuhiko_table_wide | 10,170 | +0.03% | 22,408 | +0.03% | 0 |  | 323 | -8.24% |
| RenderSink/mitsuhiko_table_wide | 10,040 | +0.09% | 1,246 | +1.05% | 0 |  | 278 | +9.88% |
| RenderTo/mitsuhiko_table_wide | 10,175 | +0.10% | 22,662 | +0.08% | 0 |  | 298 | -8.31% |
| Nested/new_template | 2,287 | -6.42% | 1,698 | -1.57% | 0 |  | 25,273 | -0.08% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 11 | +175.00% |
| Render/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| Load/prompt_budget | 66 | +10.00% | 47 | +6.82% | 0 |  | 1,438 | +2.13% |
| Render/prompt_budget | 4,760 | -0.04% | 538 | -0.55% | 0 |  | 812 | -15.06% |
| Nested/shared_globals | 319 | -0.31% | 139 | +40.40% | 0 |  | 9,712 | -1.77% |
| Load/strings | 139 | -2.80% | 81 | +5.19% | 0 |  | 2,881 | +1.87% |
| Render/strings | 431 | -1.60% | 485 | +1.04% | 0 |  | 1,597 | -1.66% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 147 | 0% |
| Render/substitute | 1 |  | 0 |  | 0 |  | 3 | -25.00% |
| RenderSink/substitute | 1 |  | 0 |  | 0 |  | 3 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 3 | -25.00% |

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
