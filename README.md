# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (299 so far, latest [634afec](https://github.com/jinja2cpp/Jinja2Cpp/commit/634afecc25338da9a6c4be8ab152689b02d5a6b4) on 2026-12-23). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,022 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,656 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,761 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,131 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 385,974 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,338 | 0% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 260,605 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,362 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,432 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,244,209 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,036 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 615,776 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,527 | 0% | -78.67% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,289 | 0% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,593 | 0% | -78.85% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,795 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,269 | 0% | -75.49% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,947 | 0% | -71.86% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,957 | 0% | -79.35% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,499 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,823 | 0% | -79.06% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,966 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,614 | 0% | -77.75% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,267 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 386,262 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,103 | +0.36% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,530,193 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,293 | +0.32% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 590,419 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,262 | +0.37% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,542 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,060 | +0.40% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,671 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,196,871 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,254 | 0% | -81.38% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,665 | 0% | -82.66% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 64,780 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 756,312 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,225 | +0.82% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,262 | +0.20% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,401 | 0% | -83.36% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,196 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,430 | 0% | -76.56% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,512 | 0% | -75.05% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,811,563 | 0% | -80.05% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 725,569 | 0% | -65.17% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,215 | 0% | -81.39% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,009,787 | 0% | -59.46% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,937,598 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,009,168 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,712 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,355,700 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,179,525 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,355,083 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 451,501 | +0.13% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,968 | 0% | -69.33% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 940 | 0% | -86.16% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 642 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 741 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,096 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,386 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,020 | +0.36% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,646 | 0% | -76.48% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 546,185 | 0% | -73.96% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,704 | 0% | -77.55% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,607 | 0% | -81.77% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,312 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,412 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 104 | -2.80% | 60 | -6.25% | 0 |  | 2,033 | -2.59% |
| Render/big_int_radix | 364,120 | +0.02% | 351,062 | 0% | 0 |  | 4,046 | -15.73% |
| Load/chat_llama | 780 | +0.39% | 774 | +0.26% | 0 |  | 8,321 | +1.67% |
| Render/chat_llama | 1,221 | +0.91% | 544 | +0.37% | 0 |  | 4,246 | -6.74% |
| Load/chat_mistral | 1,142 | +0.97% | 1,104 | +0.18% | 0 |  | 9,591 | +1.99% |
| Render/chat_mistral | 2,011 | -0.15% | 635 | +0.16% | 0 |  | 10,496 | -7.58% |
| Load/chat_qwen | 555 | +1.65% | 660 | +0.30% | 0 |  | 4,992 | -0.89% |
| Render/chat_qwen | 1,058 | +1.93% | 435 | 0% | 0 |  | 3,678 | -3.57% |
| Load/config_file | 221 | +1.84% | 204 | +0.49% | 0 |  | 2,906 | +4.16% |
| Render/config_file | 6,448 | +0.06% | 1,772 | +0.34% | 0 |  | 45,460 | -1.93% |
| Load/cycler_methods | 42 | +2.44% | 45 | +2.27% | 0 |  | 1,408 | -0.49% |
| Render/cycler_methods | 67 | +3.08% | 32 | 0% | 0 |  | 10,546 | +165.91% |
| Load/dict_ops | 40 | -9.09% | 23 | 0% | 0 |  | 1,384 | -0.43% |
| Render/dict_ops | 688 | 0% | 396 | 0% | 0 |  | 805 | -0.37% |
| Load/expressions | 42 | +2.44% | 29 | -3.33% | 0 |  | 1,313 | -0.98% |
| Render/expressions | 3 | 0% | 2 | 0% | 0 |  | 307 | +1.32% |
| Load/filters | 82 | -5.75% | 55 | -3.51% | 0 |  | 1,572 | -18.97% |
| Render/filters | 9 | 0% | 4 | 0% | 0 |  | 734 | +3.97% |
| Load/for_filter_if | 13 | +44.44% | 9 | +12.50% | 0 |  | 1,106 | +3.36% |
| Render/for_filter_if | 1,707 | -0.12% | 79 | 0% | 0 |  | 145 | +16.94% |
| Load/for_loop_vars | 24 | +41.18% | 19 | +35.71% | 0 |  | 1,137 | +2.43% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 153 | -0.65% |
| Load/for_range | 5 | +25.00% | 7 | +16.67% | 0 |  | 770 | -2.65% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 129 | -7.86% |
| Load/hf_deepseek_v31 | 987 | +0.92% | 980 | -0.20% | 0 |  | 7,781 | +6.53% |
| Render/hf_deepseek_v31 | 360 | +0.84% | 84 | -2.33% | 0 |  | 1,376 | -18.92% |
| Load/hf_gpt_oss | 4,850 | +0.46% | 3,437 | +0.17% | 0 |  | 26,108 | +5.06% |
| Render/hf_gpt_oss | 1,277 | +0.16% | 410 | -0.24% | 0 | -100.00% | 4,949 | -3.81% |
| Load/hf_mistral_small | 1,973 | +0.56% | 1,662 | -0.06% | 0 |  | 12,200 | +2.25% |
| Render/hf_mistral_small | 1,018 | +0.30% | 318 | -1.24% | 0 |  | 3,724 | -8.61% |
| Load/hf_qwen3 | 1,511 | +1.41% | 1,261 | +0.24% | 0 |  | 10,358 | +1.53% |
| Render/hf_qwen3 | 713 | +0.56% | 223 | -0.45% | 0 |  | 2,794 | -2.85% |
| Load/html_autoescape | 475 | +1.71% | 532 | -0.37% | 0 |  | 4,223 | -1.65% |
| Render/html_autoescape | 4,461 | -3.90% | 1,364 | -0.51% | 0 |  | 35,637 | -3.36% |
| Load/inheritance | 6 | +20.00% | 3 | -25.00% | 0 |  | 686 | -2.28% |
| Render/inheritance | 584 | +0.17% | 106 | +0.95% | 0 |  | 734 | +1.80% |
| Load/int_arith | 95 | 0% | 79 | -1.25% | 0 |  | 2,233 | -0.89% |
| Render/int_arith | 19 | -5.00% | 11 | 0% | 0 |  | 726 | -3.97% |
| Module/keep | 2 | 0% | 3 | 0% | 0 |  | 502 | +4.37% |
| Module/keep_written | 1,142 | -0.09% | 571 | +0.18% | 0 |  | 809 | +2.41% |
| Load/large_static | 1,917 | 0% | 910 | 0% | 0 |  | 244 | -17.85% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 676 | 0% | 577 | 0% | 0 |  | 5 | +66.67% |
| Load/macros | 65 | +8.33% | 57 | -3.39% | 0 |  | 1,822 | +0.55% |
| Render/macros | 743 | -0.27% | 237 | -0.42% | 0 |  | 2,534 | +7.74% |
| Load/many_tags | 28,578 | -0.80% | 22,861 | 0% | 0 |  | 266,974 | +1.68% |
| Render/many_tags | 6,121 | +0.15% | 797 | +0.13% | 0 |  | 131 | +57.83% |
| Load/mitsuhiko_table | 29 | +3.57% | 39 | -2.50% | 0 |  | 861 | -1.26% |
| Render/mitsuhiko_table | 10,075 | +0.01% | 6,153 | 0% | 0 |  | 325 | +4.50% |
| RenderSink/mitsuhiko_table | 10,002 | -0.01% | 1,183 | 0% | 0 |  | 251 | -7.72% |
| RenderTo/mitsuhiko_table | 10,070 | -0.02% | 6,250 | 0% | 0 |  | 313 | +6.83% |
| Load/mitsuhiko_table_wide | 85 | +6.25% | 84 | -1.18% | 0 |  | 975 | -6.79% |
| Render/mitsuhiko_table_wide | 10,261 | -0.02% | 22,601 | 0% | 0 |  | 320 | -5.04% |
| RenderSink/mitsuhiko_table_wide | 10,042 | -0.01% | 1,261 | -0.16% | 0 |  | 256 | -10.80% |
| RenderTo/mitsuhiko_table_wide | 10,162 | -0.03% | 22,662 | 0% | 0 |  | 300 | -10.18% |
| Nested/new_template | 2,372 | +0.64% | 1,776 | -0.73% | 0 |  | 25,176 | +0.22% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 3 | -83.33% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +40.00% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 2 | +100.00% | 0 |  | 0 |  | 6 | +50.00% |
| Load/prompt_budget | 57 | -8.06% | 40 | +8.11% | 0 |  | 1,448 | -0.21% |
| Render/prompt_budget | 4,822 | 0% | 541 | -0.18% | 0 |  | 832 | -20.31% |
| Nested/shared_globals | 258 | +1.18% | 101 | +7.45% | 0 |  | 10,046 | +2.99% |
| Load/strings | 142 | +2.16% | 75 | -5.06% | 0 |  | 2,968 | -1.46% |
| Render/strings | 430 | -0.23% | 480 | 0% | 0 |  | 1,618 | +0.94% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 139 | +13.01% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 1 | -50.00% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | +66.67% |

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

### Load/cycler_methods

![Load/cycler_methods](charts/Load_cycler_methods.svg)

### Render/cycler_methods

![Render/cycler_methods](charts/Render_cycler_methods.svg)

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
