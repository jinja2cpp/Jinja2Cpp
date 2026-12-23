# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (298 so far, latest [38e2c57](https://github.com/jinja2cpp/Jinja2Cpp/commit/38e2c57507b1eb157d17867b38ea03e963a61e9a) on 2026-12-23). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,022 | -0.01% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,656 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,761 | +0.01% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,131 | -0.16% |  | 224 | 0% |  | 11,640 | +0.14% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 385,974 | +0.02% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,338 | +0.16% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 260,605 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,362 | -0.06% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,432 | +0.01% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,244,209 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,036 |  |  | 12 |  |  | 2,664 |  | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 615,776 |  |  | 343 |  |  | 8,232 |  | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,527 | +0.01% | -78.67% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,289 | +0.03% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,593 | +0.05% | -78.85% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,795 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,269 | +0.02% | -75.49% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,947 | -0.02% | -71.86% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,957 | +0.02% | -79.35% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,499 | -0.01% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,823 | +0.03% | -79.06% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,966 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,614 | +0.03% | -77.75% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,267 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 386,262 | +0.03% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,797 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,530,193 | +0.02% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 167,748 | -0.15% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 590,419 | +0.02% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 139,751 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,542 | +0.04% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,590 | +0.09% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,671 | +0.03% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,196,871 | -0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,254 | +0.02% | -81.38% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,665 | +0.05% | -82.66% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 64,780 | +0.11% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 756,312 | +0.10% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,166 | +0.14% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,203 | +0.02% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,401 | -0.03% | -83.36% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,196 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | -0.25% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,430 | 0% | -76.56% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,512 | 0% | -75.05% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,811,563 | -0.01% | -80.05% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 725,569 | 0% | -65.17% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,215 | -0.01% | -81.39% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,009,787 | +0.01% | -59.46% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,937,598 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,009,168 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,712 | -0.01% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,355,700 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,179,525 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,355,083 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 450,921 | -0.03% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,968 | +0.20% | -69.33% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 940 | 0% | -86.16% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 642 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 741 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,096 | +0.01% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,386 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 162,440 | -0.04% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,646 | -0.01% | -76.48% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 546,185 | 0% | -73.96% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,704 | +0.06% | -77.55% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,607 | 0% | -81.77% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,312 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,412 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 107 | +11.46% | 64 | -1.54% | 0 |  | 2,087 | +2.96% |
| Render/big_int_radix | 364,041 | 0% | 351,062 | +0.04% | 0 |  | 4,801 | +25.61% |
| Load/chat_llama | 777 | +0.52% | 772 | -0.26% | 0 |  | 8,184 | -1.71% |
| Render/chat_llama | 1,210 | -0.33% | 542 | +0.74% | 0 |  | 4,553 | +1.07% |
| Load/chat_mistral | 1,131 | -0.96% | 1,102 | +0.55% | 0 |  | 9,404 | -2.84% |
| Render/chat_mistral | 2,014 | +2.18% | 634 | +5.49% | 0 |  | 11,357 | +7.90% |
| Load/chat_qwen | 546 | -1.09% | 658 | -0.45% | 0 |  | 5,037 | +1.39% |
| Render/chat_qwen | 1,038 | -4.42% | 435 | +5.84% | 0 |  | 3,814 | +1.57% |
| Load/config_file | 217 | +3.83% | 203 | -0.49% | 0 |  | 2,790 | -0.53% |
| Render/config_file | 6,444 | +3.39% | 1,766 | +6.77% | 0 |  | 46,354 | +3.86% |
| Load/cycler_methods | 41 |  | 44 |  | 0 |  | 1,415 |  |
| Render/cycler_methods | 65 |  | 32 |  | 0 |  | 3,966 |  |
| Load/dict_ops | 44 | +25.71% | 23 | -17.86% | 0 |  | 1,390 | +2.06% |
| Render/dict_ops | 688 | +3.46% | 396 | -3.65% | 0 |  | 808 | +0.37% |
| Load/expressions | 41 | +28.12% | 30 | 0% | 0 |  | 1,326 | -2.43% |
| Render/expressions | 3 | -75.00% | 2 | -80.00% | 0 |  | 303 | -0.98% |
| Load/filters | 87 | -8.42% | 57 | +1.79% | 0 |  | 1,940 | +12.53% |
| Render/filters | 9 | -43.75% | 4 | 0% | 0 |  | 706 | +1.88% |
| Load/for_filter_if | 9 | -43.75% | 8 | -42.86% | 0 |  | 1,070 | -0.09% |
| Render/for_filter_if | 1,709 | +0.35% | 79 | -3.66% | 0 |  | 124 | -1.59% |
| Load/for_loop_vars | 17 | -22.73% | 14 | -22.22% | 0 |  | 1,110 | -5.93% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 154 | +21.26% |
| Load/for_range | 4 | +100.00% | 6 | +20.00% | 0 |  | 791 | +3.53% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 140 | +11.11% |
| Load/hf_deepseek_v31 | 978 | -2.00% | 982 | -1.11% | 0 |  | 7,304 | -5.89% |
| Render/hf_deepseek_v31 | 357 | -0.83% | 86 | +3.61% | 0 |  | 1,697 | +20.01% |
| Load/hf_gpt_oss | 4,828 | +1.30% | 3,431 | 0% | 0 |  | 24,851 | -3.66% |
| Render/hf_gpt_oss | 1,275 | -0.70% | 411 | -0.24% | 1 | 0% | 5,145 | +4.47% |
| Load/hf_mistral_small | 1,962 | -0.25% | 1,663 | -0.54% | 0 |  | 11,931 | -4.71% |
| Render/hf_mistral_small | 1,015 | +1.70% | 322 | +2.55% | 0 |  | 4,075 | +8.18% |
| Load/hf_qwen3 | 1,490 | +0.81% | 1,258 | -1.18% | 0 |  | 10,202 | +0.73% |
| Render/hf_qwen3 | 709 | +1.00% | 224 | -4.27% | 0 |  | 2,876 | +5.12% |
| Load/html_autoescape | 467 | -1.89% | 534 | +0.56% | 0 |  | 4,294 | -1.15% |
| Render/html_autoescape | 4,642 | -21.07% | 1,371 | -29.48% | 0 |  | 36,875 | -3.72% |
| Load/inheritance | 5 | -16.67% | 4 | +33.33% | 0 |  | 702 | +5.41% |
| Render/inheritance | 583 | +3.74% | 105 | +5.00% | 0 |  | 721 | 0% |
| Load/int_arith | 95 | +28.38% | 80 | +12.68% | 0 |  | 2,253 | -2.89% |
| Render/int_arith | 20 | +33.33% | 11 | +57.14% | 0 |  | 756 | -1.56% |
| Module/keep | 2 | -33.33% | 3 | 0% | 0 |  | 481 | -0.21% |
| Module/keep_written | 1,143 | -0.78% | 570 | +1.42% | 0 |  | 790 | +3.13% |
| Load/large_static | 1,917 | -0.10% | 910 | +0.22% | 0 |  | 297 | +8.39% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 2 | +100.00% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 676 | 0% | 577 | +1.23% | 0 |  | 3 | -25.00% |
| Load/macros | 60 | +3.45% | 59 | -1.67% | 0 |  | 1,812 | -0.11% |
| Render/macros | 745 | -1.72% | 238 | -1.65% | 0 |  | 2,352 | +5.28% |
| Load/many_tags | 28,809 | +0.15% | 22,861 | +0.20% | 0 |  | 262,575 | +3.16% |
| Render/many_tags | 6,112 | -0.29% | 796 | +0.63% | 0 |  | 83 | +10.67% |
| Load/mitsuhiko_table | 28 | +3.70% | 40 | -2.44% | 0 |  | 872 | +3.81% |
| Render/mitsuhiko_table | 10,074 | +0.45% | 6,153 | -3.04% | 0 |  | 311 | -2.51% |
| RenderSink/mitsuhiko_table | 10,003 | +0.21% | 1,183 | -1.50% | 0 |  | 272 | -1.81% |
| RenderTo/mitsuhiko_table | 10,072 | +0.11% | 6,250 | -0.57% | 0 |  | 293 | -3.93% |
| Load/mitsuhiko_table_wide | 80 | +5.26% | 85 | +19.72% | 0 |  | 1,046 | +5.76% |
| Render/mitsuhiko_table_wide | 10,263 | +0.70% | 22,600 | +0.13% | 0 |  | 337 | -7.42% |
| RenderSink/mitsuhiko_table_wide | 10,043 | +0.11% | 1,263 | -0.86% | 0 |  | 287 | +2.50% |
| RenderTo/mitsuhiko_table_wide | 10,165 | -0.21% | 22,662 | -0.02% | 0 |  | 334 | -0.89% |
| Nested/new_template | 2,357 | -0.80% | 1,789 | +9.02% | 0 |  | 25,121 | +1.27% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 18 | +800.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | -16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -33.33% |
| Load/prompt_budget | 62 | +8.77% | 37 | 0% | 0 |  | 1,451 | +2.18% |
| Render/prompt_budget | 4,822 | -0.19% | 542 | +0.56% | 0 |  | 1,044 | +26.85% |
| Nested/shared_globals | 255 | -4.49% | 94 | -6.93% | 0 |  | 9,754 | +1.84% |
| Load/strings | 139 | +3.73% | 79 | -5.95% | 0 |  | 3,012 | +2.62% |
| Render/strings | 431 | +2.62% | 480 | -1.84% | 0 |  | 1,603 | +0.56% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 123 | -12.14% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/substitute | 2 | +100.00% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | +100.00% | 0 |  | 0 |  | 3 | -25.00% |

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
