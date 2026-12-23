# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (301 so far, latest [c06ece2](https://github.com/jinja2cpp/Jinja2Cpp/commit/c06ece213d4ad543c6a4b856f8c6c23ed4d911e4) on 2026-12-23). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,018 | +0.04% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,731 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 336,001 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,131 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 386,455 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,399 | +0.01% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 260,763 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,362 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,494 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,244,209 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 42,978 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 615,776 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,551 | 0% | -78.65% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,289 | 0% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,645 | 0% | -78.83% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,795 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,122 | 0% | -75.54% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,947 | 0% | -71.86% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,013 | 0% | -79.31% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,499 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,884 | 0% | -79.03% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,966 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,627 | 0% | -77.72% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,267 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 386,263 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,103 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,529,698 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,293 | 0% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 590,504 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,322 | +0.04% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,961 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,060 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,826 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,196,963 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,229 | 0% | -81.40% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,665 | 0% | -82.66% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 64,819 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 756,312 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,225 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,262 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,418 | 0% | -83.36% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,196 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,437 | 0% | -76.56% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,512 | 0% | -75.05% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,808,475 | 0% | -80.06% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 725,569 | 0% | -65.17% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,264 | 0% | -81.37% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,009,787 | 0% | -59.46% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,937,598 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,009,168 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,766 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,355,700 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,179,525 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,355,083 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 451,391 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,977 | 0% | -69.23% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 940 | 0% | -86.16% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 642 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 741 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,105 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,386 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 162,970 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,602 | 0% | -76.49% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 546,375 | +0.03% | -73.95% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,713 | 0% | -77.52% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,607 | 0% | -81.77% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,312 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,412 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 103 | 0% | 63 | -1.56% | 0 |  | 2,029 | +0.30% |
| Render/big_int_radix | 364,139 | 0% | 351,063 | 0% | 0 |  | 4,509 | -1.10% |
| Load/chat_llama | 790 | -0.13% | 784 | 0% | 0 |  | 8,218 | -0.57% |
| Render/chat_llama | 1,217 | 0% | 541 | 0% | 0 |  | 4,218 | -1.03% |
| Load/chat_mistral | 1,149 | -0.26% | 1,110 | 0% | 0 |  | 9,372 | -0.93% |
| Render/chat_mistral | 2,032 | 0% | 625 | 0% | 0 |  | 10,729 | +6.24% |
| Load/chat_qwen | 568 | +0.18% | 655 | 0% | 0 |  | 4,840 | -4.16% |
| Render/chat_qwen | 1,072 | 0% | 430 | 0% | 0 |  | 3,659 | +1.50% |
| Load/config_file | 225 | 0% | 202 | 0% | 0 |  | 2,847 | +0.60% |
| Render/config_file | 6,614 | 0% | 1,771 | 0% | 0 |  | 47,892 | -0.48% |
| Load/cycler_methods | 41 | 0% | 44 | 0% | 0 |  | 1,379 | -1.78% |
| Render/cycler_methods | 68 | 0% | 33 | 0% | 0 |  | 6,066 | +1.18% |
| Load/dict_ops | 47 | 0% | 24 | 0% | 0 |  | 1,395 | -0.21% |
| Render/dict_ops | 690 | 0% | 398 | 0% | 0 |  | 806 | -0.12% |
| Load/expressions | 40 | 0% | 29 | 0% | 0 |  | 1,362 | +1.87% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 300 | -13.54% |
| Load/filters | 94 | 0% | 58 | 0% | 0 |  | 1,516 | -12.92% |
| Render/filters | 15 | 0% | 5 | 0% | 0 |  | 705 | -1.67% |
| Load/for_filter_if | 13 | 0% | 10 | 0% | 0 |  | 1,094 | +2.63% |
| Render/for_filter_if | 1,707 | 0% | 80 | 0% | 0 |  | 131 | -1.50% |
| Load/for_loop_vars | 24 | 0% | 18 | 0% | 0 |  | 1,126 | +2.74% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 127 | -5.22% |
| Load/for_range | 5 | 0% | 7 | 0% | 0 |  | 775 | -0.51% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 85 | -27.35% |
| Load/hf_deepseek_v31 | 990 | -0.20% | 990 | 0% | 0 |  | 7,098 | -2.93% |
| Render/hf_deepseek_v31 | 356 | 0% | 83 | 0% | 0 |  | 1,389 | +2.21% |
| Load/hf_gpt_oss | 4,790 | 0% | 3,433 | 0% | 0 |  | 24,772 | -0.06% |
| Render/hf_gpt_oss | 1,288 | 0% | 409 | 0% | 0 |  | 4,957 | -2.38% |
| Load/hf_mistral_small | 1,957 | 0% | 1,676 | 0% | 0 |  | 12,082 | +0.25% |
| Render/hf_mistral_small | 1,015 | 0% | 318 | +0.32% | 0 |  | 3,767 | +1.70% |
| Load/hf_qwen3 | 1,511 | -0.07% | 1,272 | 0% | 0 |  | 9,945 | -0.86% |
| Render/hf_qwen3 | 692 | 0% | 222 | 0% | 0 |  | 2,766 | -1.21% |
| Load/html_autoescape | 479 | 0% | 540 | 0% | 0 |  | 4,162 | +0.80% |
| Render/html_autoescape | 4,143 | 0% | 1,401 | 0% | 0 |  | 35,568 | +3.20% |
| Load/inheritance | 6 | 0% | 3 | 0% | 0 |  | 687 | -0.58% |
| Render/inheritance | 571 | 0% | 104 | 0% | 0 |  | 728 | -5.08% |
| Load/int_arith | 94 | 0% | 81 | 0% | 0 |  | 2,202 | +1.19% |
| Render/int_arith | 20 | 0% | 12 | 0% | 0 |  | 744 | -2.36% |
| Module/keep | 2 | 0% | 3 | 0% | 0 |  | 476 | -6.11% |
| Module/keep_written | 1,142 | 0% | 571 | 0% | 0 |  | 772 | -3.26% |
| Load/large_static | 1,916 | 0% | 910 | 0% | 0 |  | 261 | -3.69% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 676 | 0% | 577 | 0% | 0 |  | 4 | -20.00% |
| Load/macros | 69 | 0% | 58 | 0% | 0 |  | 1,839 | +1.21% |
| Render/macros | 743 | 0% | 235 | 0% | 0 |  | 3,350 | +55.02% |
| Load/many_tags | 29,204 | 0% | 23,003 | 0% | 0 |  | 255,124 | -0.98% |
| Render/many_tags | 6,123 | 0% | 800 | 0% | 0 |  | 127 | -66.31% |
| Load/mitsuhiko_table | 31 | 0% | 42 | 0% | 0 |  | 879 | -2.12% |
| Render/mitsuhiko_table | 10,086 | 0% | 6,154 | 0% | 0 |  | 308 | -6.38% |
| RenderSink/mitsuhiko_table | 10,005 | 0% | 1,184 | 0% | 0 |  | 273 | -3.87% |
| RenderTo/mitsuhiko_table | 10,078 | 0% | 6,250 | 0% | 0 |  | 277 | -12.06% |
| Load/mitsuhiko_table_wide | 80 | 0% | 73 | 0% | 0 |  | 1,018 | +0.20% |
| Render/mitsuhiko_table_wide | 10,267 | 0% | 22,603 | 0% | 0 |  | 331 | -0.90% |
| RenderSink/mitsuhiko_table_wide | 10,050 | 0% | 1,262 | 0% | 0 |  | 265 | +0.76% |
| RenderTo/mitsuhiko_table_wide | 10,170 | 0% | 22,661 | 0% | 0 |  | 306 | -4.67% |
| Nested/new_template | 2,425 | 0% | 1,786 | 0% | 0 |  | 25,089 | -0.47% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 3 | -85.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | -37.50% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 5 | -28.57% |
| Load/prompt_budget | 53 | 0% | 40 | 0% | 0 |  | 1,454 | +1.18% |
| Render/prompt_budget | 4,822 | 0% | 541 | 0% | 0 |  | 930 | +11.64% |
| Nested/shared_globals | 268 | 0% | 131 | 0% | 0 |  | 9,575 | -2.77% |
| Load/strings | 148 | 0% | 81 | 0% | 0 |  | 2,966 | -1.10% |
| Render/strings | 432 | 0% | 482 | +0.21% | 0 |  | 1,640 | +3.93% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 144 | +0.70% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 4 | -20.00% |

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
