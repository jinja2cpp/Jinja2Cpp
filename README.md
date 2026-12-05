# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (285 so far, latest [a41d5e1](https://github.com/jinja2cpp/Jinja2Cpp/commit/a41d5e18749270aa6643fc8e4b5d3447de388805) on 2026-12-05). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,605 | -0.02% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,793 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,853 | -0.02% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,854 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,112 | -0.01% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 496,951 | +0.01% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,056 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 274,058 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,107 | -0.01% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,252,614 | -0.14% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,228 | -0.01% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,740 | 0% | -57.63% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,465 | -0.01% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 414,217 | -0.10% | -54.29% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,248 | -0.05% | -75.50% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,048 | 0% | -71.75% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,871 | 0% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,665 | 0% | -69.19% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,656 | 0% | -78.60% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 170,794 | 0% | -84.08% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,999 | -0.54% | -59.88% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,038 | -0.01% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,697 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,879 | 0% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,531 | -0.05% |  | 153 | 0% |  | 6,128 | 0% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,863 | -0.01% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,338 | -0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,449 | -0.01% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 118,080 | -0.02% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,299 | -0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,693 | -0.07% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,565 | 0% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,824 | +0.03% | -82.51% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,639 | -0.01% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,492 | -0.05% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,235 | -0.25% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,282 | -0.06% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,718 | 0% | -83.33% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,309 | 0% | -72.97% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,595 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,812 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,837 | 0% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 645,181 | -0.48% | -74.83% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,815,479 | -0.02% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 732,123 | 0% | -64.85% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,018 | 0% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,112,946 | -0.33% | -58.62% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,042,825 | -0.34% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,112,500 | -0.33% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,500 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,459,081 | -0.31% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,284,857 | -0.32% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,458,349 | -0.31% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 457,972 | -0.08% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 641 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,448 | -0.01% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,385 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,212 | -0.20% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,049 | -0.38% | -76.34% | 28 | -3.45% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,552 | -0.07% | -72.04% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,698 | 0% | -77.57% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,620 | 0% | -81.62% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,326 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,425 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 93 | -1.06% | 62 | +5.08% | 0 |  | 2,078 | +4.63% |
| Render/big_int_radix | 363,979 | -0.02% | 350,929 | +0.01% | 0 |  | 4,562 | +14.28% |
| Load/chat_llama | 797 | -1.36% | 774 | -0.26% | 0 |  | 8,448 | +5.76% |
| Render/chat_llama | 1,187 | -0.59% | 536 | -0.56% | 0 |  | 4,824 | +5.30% |
| Load/chat_mistral | 1,164 | +0.52% | 1,110 | +0.09% | 0 |  | 9,706 | +5.34% |
| Render/chat_mistral | 2,029 | -1.22% | 641 | -0.93% | 0 |  | 12,269 | +7.27% |
| Load/chat_qwen | 557 | 0% | 647 | +0.31% | 0 |  | 5,312 | +9.05% |
| Render/chat_qwen | 1,077 | -0.92% | 431 | -0.92% | 0 |  | 3,817 | -2.25% |
| Load/config_file | 213 | -2.74% | 192 | +0.52% | 0 |  | 2,992 | +7.43% |
| Render/config_file | 6,693 | -1.18% | 1,773 | -1.23% | 0 |  | 46,140 | +2.87% |
| Load/dict_ops | 36 | -5.26% | 23 | -8.00% | 0 |  | 1,458 | +3.33% |
| Render/dict_ops | 690 | +0.29% | 398 | +0.25% | 0 |  | 799 | +2.57% |
| Load/expressions | 32 | -5.88% | 30 | -3.23% | 0 |  | 1,346 | -3.93% |
| Render/expressions | 6 | +100.00% | 4 | +300.00% | 0 |  | 301 | -8.51% |
| Load/filters | 94 | 0% | 55 | +1.85% | 0 |  | 1,895 | +19.94% |
| Render/filters | 30 | +11.11% | 9 | +12.50% | 0 |  | 718 | +4.82% |
| Load/for_filter_if | 9 | -10.00% | 3 | -40.00% | 0 |  | 1,128 | +3.20% |
| Render/for_filter_if | 1,702 | +0.06% | 84 | 0% | 0 |  | 107 | +28.92% |
| Load/for_loop_vars | 17 | 0% | 13 | -7.14% | 0 |  | 1,164 | +3.28% |
| Render/for_loop_vars | 3 | -25.00% | 1 | 0% | 0 |  | 112 | -11.11% |
| Load/for_range | 2 | -71.43% | 5 | 0% | 0 |  | 779 | +1.17% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 173 | +17.69% |
| Load/hf_deepseek_v31 | 966 | +0.63% | 978 | +0.41% | 0 |  | 7,186 | +4.91% |
| Render/hf_deepseek_v31 | 391 | -0.51% | 83 | -1.19% | 0 |  | 1,559 | +2.84% |
| Load/hf_gpt_oss | 4,752 | -0.27% | 3,375 | -0.18% | 0 |  | 25,836 | +8.15% |
| Render/hf_gpt_oss | 1,326 | +0.91% | 419 | 0% | 0 |  | 5,210 | +1.26% |
| Load/hf_mistral_small | 1,943 | -0.61% | 1,655 | -0.66% | 0 |  | 12,560 | +4.25% |
| Render/hf_mistral_small | 1,009 | -0.20% | 321 | +1.26% | 0 |  | 3,937 | +4.07% |
| Load/hf_qwen3 | 1,523 | -0.91% | 1,312 | -0.46% | 0 |  | 10,247 | +6.34% |
| Render/hf_qwen3 | 688 | -0.29% | 225 | +0.45% | 0 |  | 2,872 | -0.31% |
| Load/html_autoescape | 462 | -2.94% | 546 | -0.91% | 0 |  | 4,329 | +4.72% |
| Render/html_autoescape | 4,152 | -1.05% | 1,673 | +3.98% | 0 |  | 38,584 | +3.66% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 737 | +3.51% |
| Render/inheritance | 562 | -0.53% | 108 | +2.86% | 0 |  | 758 | +0.93% |
| Load/int_arith | 73 | +1.39% | 64 | +4.92% | 0 |  | 2,213 | -1.95% |
| Render/int_arith | 19 | -13.64% | 9 | +12.50% | 0 |  | 765 | +2.96% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 493 | +4.89% |
| Module/keep_written | 1,158 | -0.09% | 571 | +0.18% | 0 |  | 803 | +7.07% |
| Load/large_static | 1,917 | +0.05% | 905 | 0% | 0 |  | 315 | +15.81% |
| Render/large_static | 695 | 0% | 572 | 0% | 0 |  | 5 | +66.67% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 2 | 0% |
| RenderTo/large_static | 675 | 0% | 582 | 0% | 0 |  | 5 | +150.00% |
| Load/macros | 63 | -8.70% | 51 | -3.77% | 0 |  | 1,833 | +1.27% |
| Render/macros | 763 | +0.53% | 285 | +8.78% | 0 |  | 1,400 | +125.44% |
| Load/many_tags | 28,431 | +0.27% | 22,856 | -0.02% | 0 |  | 261,676 | +6.11% |
| Render/many_tags | 6,093 | -0.38% | 800 | 0% | 0 |  | 106 | -17.19% |
| Load/mitsuhiko_table | 36 | -2.70% | 53 | +6.00% | 0 |  | 949 | +0.85% |
| Render/mitsuhiko_table | 10,068 | +0.06% | 6,363 | -0.06% | 0 |  | 327 | +2.51% |
| RenderSink/mitsuhiko_table | 9,956 | +0.02% | 1,181 | -0.42% | 0 |  | 264 | +5.18% |
| RenderTo/mitsuhiko_table | 10,064 | +0.01% | 6,289 | +0.02% | 0 |  | 318 | +3.25% |
| Load/mitsuhiko_table_wide | 86 | +4.88% | 79 | -1.25% | 0 |  | 1,111 | +2.97% |
| Render/mitsuhiko_table_wide | 10,181 | +0.10% | 22,415 | 0% | 0 |  | 330 | +11.49% |
| RenderSink/mitsuhiko_table_wide | 10,050 | +0.08% | 1,244 | -0.16% | 0 |  | 261 | +7.85% |
| RenderTo/mitsuhiko_table_wide | 10,189 | +0.13% | 22,665 | 0% | 0 |  | 313 | +12.59% |
| Nested/new_template | 2,289 | -0.69% | 1,694 | -0.06% | 0 |  | 25,584 | -0.03% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 11 | -21.43% |
| Render/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 3 | -40.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 63 | +5.00% | 40 | 0% | 0 |  | 1,473 | +4.03% |
| Render/prompt_budget | 4,785 | -0.04% | 541 | 0% | 0 |  | 820 | +4.46% |
| Nested/shared_globals | 391 | +4.27% | 151 | -1.31% | 0 |  | 9,767 | -0.31% |
| Load/strings | 133 | +2.31% | 76 | -5.00% | 0 |  | 3,041 | +6.18% |
| Render/strings | 429 | +0.23% | 484 | -0.41% | 0 |  | 1,617 | +1.06% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 197 | +34.93% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 3 | +50.00% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |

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
