# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (288 so far, latest [41ac4eb](https://github.com/jinja2cpp/Jinja2Cpp/commit/41ac4ebc376d80ee85236d94a2b0b0f9779b1607) on 2026-12-18). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,557 | -0.08% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,983 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,766 | -0.04% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,457 | -0.17% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,112 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 497,257 | +0.04% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 263,957 | -0.06% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 274,339 | +0.07% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 94,969 | -0.13% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,253,641 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,196 | -0.10% | -78.21% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 293,061 | 0% | -57.58% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,458 | -0.02% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 416,039 | 0% | -54.09% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,104 | -0.13% | -75.55% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,068 | 0% | -71.73% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,840 | -0.11% | -78.70% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,825 | 0% | -69.17% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,610 | -0.14% | -78.63% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 171,408 | 0% | -84.02% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,707 | -0.08% | -77.58% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,205 | 0% | -59.65% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,645 | -0.10% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,694 | -0.01% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,869 | -0.01% |  | 282 | 0% |  | 75,240 | +0.02% | +1.37% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,317 | -0.14% |  | 153 | 0% |  | 6,096 | -0.52% | +23.50% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,580 | -0.05% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,063 | -0.21% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,076 | -0.10% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,922 | -0.16% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,109 | -0.11% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,198,130 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,553 | -0.06% | -81.11% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 131,107 | 0% | -82.47% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,588 | -0.09% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 825,930 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,239 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,286 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,467 | -0.17% | -83.36% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,515 | 0% | -72.70% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,650 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 20,018 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,778 | -0.11% | -75.97% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 646,287 | 0% | -74.78% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,799,582 | -0.16% | -80.08% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 733,076 | 0% | -64.81% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,968 | -0.11% | -81.07% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,135,710 | 0% | -58.44% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,062,836 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,135,266 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,450 | -0.10% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,481,823 | 0% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,304,862 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,481,107 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 457,838 | -0.06% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,953 | -0.03% | -69.48% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,401 | -0.07% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,452 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,368 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,999 | -0.02% | -76.36% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,701 | 0% | -72.03% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,691 | -0.10% | -77.59% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,629 | 0% | -81.52% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,334 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,434 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 92 | 0% | 62 | +1.64% | 0 |  | 2,050 | -0.49% |
| Render/big_int_radix | 363,939 | 0% | 350,971 | 0% | 0 |  | 4,737 | +10.03% |
| Load/chat_llama | 788 | -0.76% | 776 | +0.13% | 0 |  | 8,173 | -1.72% |
| Render/chat_llama | 1,209 | +1.68% | 533 | +0.19% | 0 |  | 4,235 | -0.17% |
| Load/chat_mistral | 1,173 | +1.30% | 1,125 | +1.44% | 0 |  | 9,237 | -3.07% |
| Render/chat_mistral | 2,014 | -0.59% | 642 | +1.26% | 0 |  | 11,494 | -0.60% |
| Load/chat_qwen | 559 | +1.08% | 653 | +0.93% | 0 |  | 5,054 | -4.62% |
| Render/chat_qwen | 1,130 | +2.91% | 445 | +1.83% | 0 |  | 3,726 | +2.33% |
| Load/config_file | 210 | -0.47% | 194 | +2.65% | 0 |  | 2,915 | -2.21% |
| Render/config_file | 6,639 | -0.15% | 1,802 | +0.11% | 0 |  | 47,458 | +3.07% |
| Load/dict_ops | 40 | 0% | 25 | -7.41% | 0 |  | 1,392 | -3.93% |
| Render/dict_ops | 692 | 0% | 396 | 0% | 0 |  | 810 | +0.37% |
| Load/expressions | 30 | 0% | 28 | -6.67% | 0 |  | 1,375 | -2.41% |
| Render/expressions | 6 | 0% | 5 | 0% | 0 |  | 313 | +20.38% |
| Load/filters | 87 | -6.45% | 48 | -7.69% | 0 |  | 1,879 | +5.62% |
| Render/filters | 30 | 0% | 8 | 0% | 0 |  | 723 | -1.23% |
| Load/for_filter_if | 5 | 0% | 3 | 0% | 0 |  | 1,140 | -4.36% |
| Render/for_filter_if | 1,705 | 0% | 81 | 0% | 0 |  | 163 | +23.48% |
| Load/for_loop_vars | 16 | 0% | 13 | 0% | 0 |  | 1,167 | -4.97% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 136 | +36.00% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 759 | -2.19% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 124 | +3.33% |
| Load/hf_deepseek_v31 | 985 | +2.50% | 979 | +0.20% | 0 |  | 6,608 | -5.18% |
| Render/hf_deepseek_v31 | 367 | -6.62% | 79 | -5.95% | 0 |  | 1,566 | -1.69% |
| Load/hf_gpt_oss | 4,777 | +0.57% | 3,431 | +1.75% | 0 |  | 24,265 | -5.87% |
| Render/hf_gpt_oss | 1,336 | +0.75% | 417 | +0.97% | 0 |  | 5,168 | -0.40% |
| Load/hf_mistral_small | 1,957 | +1.19% | 1,668 | +0.91% | 0 |  | 11,903 | -3.13% |
| Render/hf_mistral_small | 996 | -1.78% | 312 | -2.50% | 0 |  | 3,864 | -3.25% |
| Load/hf_qwen3 | 1,518 | -0.59% | 1,274 | -2.90% | 0 |  | 9,900 | -4.24% |
| Render/hf_qwen3 | 698 | +0.43% | 227 | -2.16% | 0 |  | 2,813 | -1.19% |
| Load/html_autoescape | 469 | +1.08% | 546 | -0.18% | 0 |  | 4,538 | -4.12% |
| Render/html_autoescape | 4,156 | +0.70% | 1,676 | +1.51% | 0 |  | 37,842 | -2.20% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 711 | -3.40% |
| Render/inheritance | 564 | +0.18% | 102 | +0.99% | 0 |  | 738 | -0.54% |
| Load/int_arith | 73 | 0% | 67 | +3.08% | 0 |  | 2,179 | -6.68% |
| Render/int_arith | 18 | 0% | 9 | 0% | 0 |  | 761 | -4.40% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 469 | -2.09% |
| Module/keep_written | 1,157 | 0% | 572 | 0% | 0 |  | 761 | +0.53% |
| Load/large_static | 1,916 | -0.05% | 905 | 0% | 0 |  | 237 | -17.99% |
| Render/large_static | 696 | 0% | 571 | 0% | 0 |  | 4 | +33.33% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 2 | 0% |
| RenderTo/large_static | 676 | 0% | 581 | 0% | 0 |  | 4 | +33.33% |
| Load/macros | 62 | +5.08% | 50 | -1.96% | 0 |  | 1,819 | -4.61% |
| Render/macros | 760 | 0% | 283 | 0% | 0 |  | 598 | -46.32% |
| Load/many_tags | 28,425 | -0.18% | 22,891 | -0.02% | 0 |  | 259,949 | -3.41% |
| Render/many_tags | 6,103 | 0% | 802 | 0% | 0 |  | 101 | +9.78% |
| Load/mitsuhiko_table | 36 | 0% | 52 | -1.89% | 0 |  | 936 | -1.16% |
| Render/mitsuhiko_table | 10,066 | 0% | 6,346 | 0% | 0 |  | 350 | +10.06% |
| RenderSink/mitsuhiko_table | 9,952 | 0% | 1,182 | 0% | 0 |  | 297 | +2.77% |
| RenderTo/mitsuhiko_table | 10,064 | 0% | 6,285 | 0% | 0 |  | 332 | +6.07% |
| Load/mitsuhiko_table_wide | 84 | 0% | 87 | +8.75% | 0 |  | 1,037 | -7.82% |
| Render/mitsuhiko_table_wide | 10,178 | 0% | 22,413 | 0% | 0 |  | 337 | +5.64% |
| RenderSink/mitsuhiko_table_wide | 10,048 | 0% | 1,247 | 0% | 0 |  | 304 | +7.04% |
| RenderTo/mitsuhiko_table_wide | 10,187 | 0% | 22,660 | 0% | 0 |  | 333 | +7.07% |
| Nested/new_template | 2,292 | -0.52% | 1,674 | -0.06% | 0 |  | 25,003 | -2.65% |
| Load/plain_text | 0 |  | 2 | +100.00% | 0 |  | 3 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 64 | -3.03% | 38 | -9.52% | 0 |  | 1,412 | -1.26% |
| Render/prompt_budget | 4,788 | -0.02% | 540 | 0% | 0 |  | 800 | -0.12% |
| Nested/shared_globals | 380 | 0% | 143 | 0% | 0 |  | 9,711 | -1.50% |
| Load/strings | 127 | -0.78% | 75 | +4.17% | 0 |  | 2,892 | -0.79% |
| Render/strings | 433 | 0% | 486 | 0% | 0 |  | 1,604 | -1.84% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 125 | -18.30% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 4 | +33.33% |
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
