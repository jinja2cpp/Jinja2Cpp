# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (295 so far, latest [1572dde](https://github.com/jinja2cpp/Jinja2Cpp/commit/1572ddeadce9203179902d7246f881d5aaa95470) on 2026-12-22). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,023 | -1.20% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,204 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,861 | -0.84% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,590 | -0.18% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 386,622 | -0.93% |  | 52 | 0% |  | 20,992 | -0.08% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 482,521 | -0.03% |  | 356 | 0% |  | 9,928 | -0.16% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 260,964 | -1.13% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,530 | -0.19% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,569 | -1.44% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,244,238 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 31,520 | -2.01% | -78.67% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,200 | 0% | -57.99% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,673 | -1.75% | -78.81% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,797 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,176 | +0.11% | -75.52% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,951 | 0% | -71.86% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,049 | -2.71% | -79.28% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,514 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,888 | -1.84% | -79.03% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,964 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,626 | -0.57% | -77.73% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,267 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 385,634 | -0.72% |  | 54 | 0% |  | 21,936 | -0.07% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,767 | -0.06% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,527,835 | -0.80% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 167,998 | -0.30% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 591,146 | -0.91% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 139,747 | +0.03% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,984 | -0.86% |  | 81 | 0% |  | 25,680 | -0.19% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,482 | -0.14% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,979 | -1.62% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,058 | +0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,228 | -1.70% | -81.40% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,594 | 0% | -82.67% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 64,662 | -1.43% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 755,157 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,156 | -1.16% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,198 | -0.29% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,511 | +0.03% | -83.35% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,196 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,575 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,473 | -2.44% | -76.54% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,522 | 0% | -75.05% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,803,352 | +0.06% | -80.07% | 950 | 0% | -97.23% | 438,184 | +0.01% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 725,573 | 0% | -65.17% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,293 | -1.41% | -81.36% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,009,506 | 0% | -59.46% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,937,515 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,009,043 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,786 | -1.19% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,355,641 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,179,610 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,355,168 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 451,166 | -1.31% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | +0.03% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 940 | 0% | -86.16% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 642 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 741 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,143 | -0.72% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,019 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 162,490 | +0.03% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,577 | -0.71% | -76.50% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 545,955 | 0% | -73.97% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,692 | +0.01% | -77.59% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,607 | 0% | -81.77% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,312 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,412 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 100 | +5.26% | 57 | -5.00% | 0 |  | 2,017 | -2.98% |
| Render/big_int_radix | 364,035 | 0% | 350,932 | 0% | 0 |  | 3,808 | -19.54% |
| Load/chat_llama | 801 | -0.37% | 786 | +1.29% | 0 |  | 8,406 | +4.16% |
| Render/chat_llama | 1,211 | 0% | 544 | 0% | 0 |  | 4,374 | -6.08% |
| Load/chat_mistral | 1,171 | +0.26% | 1,125 | +0.72% | 0 |  | 9,818 | +4.32% |
| Render/chat_mistral | 1,967 | -1.06% | 613 | -2.08% | 0 |  | 10,429 | -9.30% |
| Load/chat_qwen | 568 | -0.35% | 660 | +0.30% | 0 |  | 5,213 | +1.74% |
| Render/chat_qwen | 1,101 | 0% | 417 | 0% | 0 |  | 3,616 | -5.02% |
| Load/config_file | 220 | +0.46% | 193 | +1.58% | 0 |  | 2,890 | +0.91% |
| Render/config_file | 6,291 | +0.24% | 1,637 | +0.80% | 0 |  | 43,540 | -3.37% |
| Load/dict_ops | 44 | +4.76% | 27 | 0% | 0 |  | 1,390 | -2.32% |
| Render/dict_ops | 665 | 0% | 410 | 0% | 0 |  | 750 | -3.85% |
| Load/expressions | 35 | -5.41% | 31 | +3.33% | 0 |  | 1,369 | -3.05% |
| Render/expressions | 15 | 0% | 11 | 0% | 0 |  | 295 | -1.01% |
| Load/filters | 102 | +9.68% | 50 | -3.85% | 0 |  | 1,656 | -1.72% |
| Render/filters | 19 | 0% | 5 | 0% | 0 |  | 728 | +2.68% |
| Load/for_filter_if | 5 | 0% | 3 | 0% | 0 |  | 1,106 | +1.75% |
| Render/for_filter_if | 1,700 | 0% | 84 | +1.20% | 0 |  | 122 | -17.57% |
| Load/for_loop_vars | 18 | +5.88% | 13 | 0% | 0 |  | 1,166 | +1.57% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 103 | -6.36% |
| Load/for_range | 3 | +50.00% | 7 | +40.00% | 0 |  | 771 | -2.16% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 106 | -10.92% |
| Load/hf_deepseek_v31 | 971 | +0.41% | 976 | +0.21% | 0 |  | 7,474 | +6.86% |
| Render/hf_deepseek_v31 | 351 | +1.74% | 80 | -5.88% | 0 |  | 1,385 | -1.91% |
| Load/hf_gpt_oss | 4,831 | +0.23% | 3,441 | +0.23% | 0 |  | 26,731 | +4.55% |
| Render/hf_gpt_oss | 1,289 | +0.31% | 411 | +0.98% | 1 | 0% | 4,857 | -2.41% |
| Load/hf_mistral_small | 1,955 | +0.10% | 1,709 | +1.36% | 0 |  | 12,730 | +3.25% |
| Render/hf_mistral_small | 1,000 | +1.21% | 313 | +0.97% | 0 |  | 3,886 | +1.81% |
| Load/hf_qwen3 | 1,500 | -0.60% | 1,286 | +1.10% | 0 |  | 10,295 | +2.17% |
| Render/hf_qwen3 | 691 | 0% | 236 | +1.72% | 0 |  | 2,741 | -0.98% |
| Load/html_autoescape | 480 | +1.05% | 542 | -0.37% | 0 |  | 4,410 | +2.11% |
| Render/html_autoescape | 5,778 | +0.82% | 1,918 | -1.44% | 0 |  | 37,229 | +4.62% |
| Load/inheritance | 5 | -16.67% | 3 | -25.00% | 0 |  | 703 | -0.99% |
| Render/inheritance | 559 | 0% | 101 | +1.00% | 0 |  | 707 | +0.43% |
| Load/int_arith | 70 | +4.48% | 69 | +15.00% | 0 |  | 2,261 | -0.22% |
| Render/int_arith | 17 | 0% | 12 | 0% | 0 |  | 748 | -1.97% |
| Module/keep | 5 | +150.00% | 3 | 0% | 0 |  | 431 | -5.48% |
| Module/keep_written | 1,152 | -0.17% | 562 | -1.75% | 0 |  | 761 | -1.93% |
| Load/large_static | 1,918 | +0.16% | 905 | 0% | 0 |  | 237 | +15.05% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 676 | 0% | 570 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 61 | -3.17% | 55 | -5.17% | 0 |  | 1,840 | -0.65% |
| Render/macros | 757 | 0% | 245 | 0% | 0 |  | 926 | -44.55% |
| Load/many_tags | 29,903 | +2.22% | 23,053 | +0.60% | 0 |  | 269,218 | +3.82% |
| Render/many_tags | 6,132 | +0.05% | 785 | -1.01% | 0 |  | 66 | -31.25% |
| Load/mitsuhiko_table | 35 | +2.94% | 50 | -1.96% | 0 |  | 904 | +1.23% |
| Render/mitsuhiko_table | 10,033 | 0% | 6,342 | 0% | 0 |  | 292 | -2.34% |
| RenderSink/mitsuhiko_table | 9,988 | 0% | 1,199 | 0% | 0 |  | 286 | +24.35% |
| RenderTo/mitsuhiko_table | 10,070 | 0% | 6,284 | 0% | 0 |  | 280 | +2.94% |
| Load/mitsuhiko_table_wide | 84 | +3.70% | 83 | 0% | 0 |  | 1,024 | -1.16% |
| Render/mitsuhiko_table_wide | 10,192 | 0% | 22,564 | 0% | 0 |  | 312 | -1.27% |
| RenderSink/mitsuhiko_table_wide | 10,031 | 0% | 1,267 | 0% | 0 |  | 263 | +6.91% |
| RenderTo/mitsuhiko_table_wide | 10,181 | 0% | 22,661 | 0% | 0 |  | 300 | +6.01% |
| Nested/new_template | 2,374 | +1.02% | 1,604 | -0.62% | 0 |  | 24,856 | -0.49% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 9 | -25.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 61 | -3.17% | 45 | -4.26% | 0 |  | 1,425 | -0.70% |
| Render/prompt_budget | 4,783 | -0.02% | 543 | 0% | 0 |  | 823 | +1.11% |
| Nested/shared_globals | 307 | 0% | 90 | 0% | 0 |  | 9,560 | +2.05% |
| Load/strings | 137 | +3.79% | 77 | -4.94% | 0 |  | 2,943 | +3.30% |
| Render/strings | 413 | 0% | 489 | 0% | 0 |  | 1,592 | -0.69% |
| Load/substitute | 1 | 0% | 3 | -25.00% | 0 |  | 102 | -7.27% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 3 | -25.00% |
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
