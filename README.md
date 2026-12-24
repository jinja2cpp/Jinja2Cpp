# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (305 so far, latest [92ee5da](https://github.com/jinja2cpp/Jinja2Cpp/commit/92ee5dad6a860efd7b0d95883123be3fd7840551) on 2026-12-24). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,022 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,727 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,958 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,131 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 386,451 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,411 | +0.01% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 260,765 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,367 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,513 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,244,990 | +0.05% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 42,988 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,306 | +0.02% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,561 | 0% | -78.64% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,289 | 0% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,655 | 0% | -78.82% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,795 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,173 | 0% | -75.52% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,947 | 0% | -71.86% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,021 | 0% | -79.30% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,499 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,894 | 0% | -79.02% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,966 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,634 | 0% | -77.71% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,267 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 386,267 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,099 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,529,811 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,357 | +0.03% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 590,452 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,315 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 481,007 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,055 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,825 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,105 | +0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,235 | 0% | -81.39% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,736 | +0.05% | -82.65% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 64,818 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 756,308 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,263 | +0.53% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,300 | +0.13% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,474 | 0% | -83.35% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,196 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,449 | 0% | -76.55% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,522 | 0% | -75.05% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,809,681 | 0% | -80.05% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 725,569 | 0% | -65.17% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,275 | 0% | -81.36% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,009,799 | 0% | -59.46% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,937,610 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,009,180 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,878 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,355,712 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,179,537 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,355,095 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 451,886 | +0.09% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,983 | 0% | -69.17% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 940 | 0% | -86.16% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 642 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 741 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,113 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,386 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,310 | +0.20% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,632 | 0% | -76.48% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 546,377 | 0% | -73.95% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,721 | 0% | -77.49% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,607 | 0% | -81.77% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,312 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,412 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 105 | 0% | 63 | 0% | 0 |  | 1,995 | -0.99% |
| Render/big_int_radix | 364,119 | 0% | 351,063 | 0% | 0 |  | 4,545 | +2.41% |
| Load/chat_llama | 790 | 0% | 786 | 0% | 0 |  | 8,406 | +4.81% |
| Render/chat_llama | 1,217 | 0% | 541 | 0% | 0 |  | 4,781 | +4.71% |
| Load/chat_mistral | 1,154 | 0% | 1,108 | 0% | 0 |  | 9,769 | +5.35% |
| Render/chat_mistral | 2,041 | 0% | 629 | 0% | 0 |  | 11,477 | -3.34% |
| Load/chat_qwen | 571 | 0% | 656 | 0% | 0 |  | 5,251 | +9.19% |
| Render/chat_qwen | 1,074 | 0% | 432 | 0% | 0 |  | 3,889 | +2.56% |
| Load/config_file | 228 | 0% | 206 | 0% | 0 |  | 2,924 | +4.92% |
| Render/config_file | 6,621 | 0% | 1,777 | 0% | 0 |  | 48,894 | +4.60% |
| Load/cycler_methods | 43 | 0% | 44 | 0% | 0 |  | 1,336 | +1.83% |
| Render/cycler_methods | 68 | 0% | 33 | 0% | 0 |  | 4,714 | +1.81% |
| Load/dict_ops | 45 | 0% | 21 | 0% | 0 |  | 1,399 | +2.12% |
| Render/dict_ops | 690 | 0% | 398 | 0% | 0 |  | 790 | -2.83% |
| Load/expressions | 36 | 0% | 30 | 0% | 0 |  | 1,399 | +1.23% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 278 | -14.20% |
| Load/filters | 91 | 0% | 56 | 0% | 0 |  | 1,573 | -10.88% |
| Render/filters | 15 | 0% | 5 | 0% | 0 |  | 707 | -1.12% |
| Load/for_filter_if | 13 | 0% | 10 | 0% | 0 |  | 1,116 | +4.40% |
| Render/for_filter_if | 1,707 | 0% | 80 | 0% | 0 |  | 91 | -41.67% |
| Load/for_loop_vars | 27 | 0% | 21 | 0% | 0 |  | 1,158 | +3.86% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 87 | -41.22% |
| Load/for_range | 5 | 0% | 6 | 0% | 0 |  | 806 | -0.12% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 132 | -18.01% |
| Load/hf_deepseek_v31 | 992 | 0% | 988 | 0% | 0 |  | 7,942 | +14.26% |
| Render/hf_deepseek_v31 | 355 | 0% | 83 | 0% | 0 |  | 1,453 | -5.40% |
| Load/hf_gpt_oss | 4,808 | 0% | 3,432 | 0% | 0 |  | 26,370 | +11.55% |
| Render/hf_gpt_oss | 1,290 | 0% | 409 | -0.24% | 0 |  | 5,146 | +2.06% |
| Load/hf_mistral_small | 1,951 | 0% | 1,676 | 0% | 0 |  | 12,570 | +6.15% |
| Render/hf_mistral_small | 1,014 | 0% | 320 | 0% | 0 |  | 3,863 | -1.60% |
| Load/hf_qwen3 | 1,532 | 0% | 1,274 | 0% | 0 |  | 10,568 | +9.57% |
| Render/hf_qwen3 | 693 | 0% | 221 | 0% | 0 |  | 2,827 | +0.35% |
| Load/html_autoescape | 482 | 0% | 537 | 0% | 0 |  | 4,192 | +3.46% |
| Render/html_autoescape | 4,403 | 0% | 1,435 | 0% | 0 |  | 38,582 | +3.79% |
| Load/inheritance | 6 | 0% | 3 | 0% | 0 |  | 687 | 0% |
| Render/inheritance | 570 | -0.18% | 103 | -1.90% | 0 |  | 731 | +2.09% |
| Load/int_arith | 93 | 0% | 82 | 0% | 0 |  | 2,252 | +2.04% |
| Render/int_arith | 20 | 0% | 12 | 0% | 0 |  | 727 | -8.21% |
| Module/keep | 2 | 0% | 3 | 0% | 0 |  | 503 | -0.20% |
| Module/keep_written | 1,142 | 0% | 572 | 0% | 0 |  | 807 | 0% |
| Load/large_static | 1,917 | 0% | 909 | 0% | 0 |  | 285 | +10.04% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/large_static | 676 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 73 | 0% | 56 | 0% | 0 |  | 1,798 | +0.39% |
| Render/macros | 744 | -0.13% | 234 | -0.43% | 0 |  | 1,889 | -15.71% |
| Load/many_tags | 29,201 | 0% | 22,980 | 0% | 0 |  | 268,511 | +3.65% |
| Render/many_tags | 6,122 | 0% | 801 | 0% | 0 |  | 36 | -55.56% |
| Load/mitsuhiko_table | 32 | 0% | 43 | 0% | 0 |  | 877 | +0.34% |
| Render/mitsuhiko_table | 10,086 | 0% | 6,154 | 0% | 0 |  | 275 | -11.00% |
| RenderSink/mitsuhiko_table | 10,005 | 0% | 1,184 | 0% | 0 |  | 248 | -5.70% |
| RenderTo/mitsuhiko_table | 10,078 | 0% | 6,250 | 0% | 0 |  | 254 | -14.77% |
| Load/mitsuhiko_table_wide | 83 | 0% | 74 | 0% | 0 |  | 974 | -2.79% |
| Render/mitsuhiko_table_wide | 10,267 | 0% | 22,603 | 0% | 0 |  | 301 | +2.03% |
| RenderSink/mitsuhiko_table_wide | 10,050 | 0% | 1,262 | 0% | 0 |  | 263 | +0.38% |
| RenderTo/mitsuhiko_table_wide | 10,170 | 0% | 22,661 | 0% | 0 |  | 288 | -4.00% |
| Nested/new_template | 2,442 | -0.16% | 1,933 | +1.68% | 0 |  | 24,901 | +0.64% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 10 | +25.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | -16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 55 | 0% | 43 | 0% | 0 |  | 1,448 | -0.62% |
| Render/prompt_budget | 4,822 | 0% | 541 | 0% | 0 |  | 1,024 | -3.76% |
| Nested/shared_globals | 287 | -4.65% | 120 | -1.64% | 0 |  | 9,838 | +2.92% |
| Load/strings | 156 | 0% | 84 | 0% | 0 |  | 3,023 | +1.82% |
| Render/strings | 433 | 0% | 482 | 0% | 0 |  | 1,613 | 0% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 155 | +11.51% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 4 | -33.33% |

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
