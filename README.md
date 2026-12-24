# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (307 so far, latest [b157ada](https://github.com/jinja2cpp/Jinja2Cpp/commit/b157ada38a28570f127f30667bbdb67b8f3dc62c) on 2026-12-24). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,061 | +0.09% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,752 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,876 | -0.02% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,211 | +0.03% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 386,551 | +0.03% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,824 | +0.09% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 260,769 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,419 | +0.02% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,554 | +0.04% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,247,667 | +0.22% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,019 | +0.07% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,778 | +0.08% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,581 | +0.06% | -78.63% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,312 | +0.01% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,695 | +0.09% | -78.80% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,817 | +0.01% | -54.88% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,233 | +0.09% | -75.50% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,945 | -0.01% | -71.87% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,023 | +0.01% | -79.30% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,521 | +0.01% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,908 | +0.04% | -79.02% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,888 | -0.05% | -84.35% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,642 | +0.06% | -77.70% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,289 | +0.06% | -60.65% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 386,128 | -0.04% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,506 | +0.48% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,530,150 | +0.02% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,553 | +0.12% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 590,424 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,445 | +0.09% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 481,205 | +0.04% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,182 | +0.11% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,937 | +0.06% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,366 | +0.02% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,237 | +0.01% | -81.39% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,925 | +0.15% | -82.63% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 64,876 | +0.09% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,733 | +0.59% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,312 | +0.67% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,376 | +0.26% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,515 | +0.03% | -83.35% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | -0.01% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | -0.02% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | -0.01% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,529 | +0.15% | -76.52% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,943 | +0.07% | -75.03% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,809,685 | 0% | -80.05% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | +0.21% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,302 | +0.06% | -81.35% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,012,822 | +0.06% | -59.43% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,940,633 | +0.06% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,012,203 | +0.06% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,905 | +0.05% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,358,735 | +0.06% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,182,560 | +0.06% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,358,118 | +0.06% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 452,969 | +0.24% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,990 | +0.23% | -69.10% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | -0.21% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | -0.31% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | -0.27% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,123 | +0.03% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,408 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,214 | +0.55% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,675 | +0.06% | -76.47% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,778 | +0.44% | -73.84% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,730 | +0.13% | -77.46% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | -0.12% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | -0.15% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | -0.14% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 103 | 0% | 61 | 0% | 0 |  | 2,045 | +0.49% |
| Render/big_int_radix | 364,040 | 0% | 351,063 | 0% | 0 |  | 4,336 | +5.76% |
| Load/chat_llama | 773 | -0.26% | 780 | -0.51% | 0 |  | 8,456 | +1.54% |
| Render/chat_llama | 1,215 | 0% | 536 | 0% | 0 |  | 4,286 | -7.77% |
| Load/chat_mistral | 1,132 | -1.14% | 1,112 | +0.36% | 0 |  | 9,519 | -2.24% |
| Render/chat_mistral | 2,040 | -0.05% | 624 | 0% | 0 |  | 10,504 | -4.79% |
| Load/chat_qwen | 555 | -0.18% | 652 | -1.06% | 0 |  | 5,181 | +0.72% |
| Render/chat_qwen | 1,077 | 0% | 436 | 0% | 0 |  | 3,761 | -4.45% |
| Load/config_file | 209 | -7.11% | 204 | +0.99% | 0 |  | 2,893 | -0.75% |
| Render/config_file | 6,670 | +0.54% | 1,793 | +1.64% | 0 |  | 50,161 | +4.00% |
| Load/cycler_methods | 36 | +2.86% | 47 | +6.82% | 0 |  | 1,458 | +7.92% |
| Render/cycler_methods | 63 | 0% | 33 | 0% | 0 |  | 7,537 | +37.36% |
| Load/dict_ops | 52 | +20.93% | 29 | +26.09% | 0 |  | 1,441 | +2.93% |
| Render/dict_ops | 685 | -0.15% | 397 | 0% | 0 |  | 799 | +1.52% |
| Load/expressions | 37 | +2.78% | 33 | +3.12% | 0 |  | 1,395 | +1.31% |
| Render/expressions | 3 | 0% | 1 | 0% | 0 |  | 354 | +14.56% |
| Load/filters | 89 | -3.26% | 53 | -5.36% | 0 |  | 1,924 | +27.84% |
| Render/filters | 20 | 0% | 6 | 0% | 0 |  | 701 | -0.43% |
| Load/for_filter_if | 11 | -8.33% | 11 | -15.38% | 0 |  | 1,093 | -5.94% |
| Render/for_filter_if | 1,707 | 0% | 81 | -1.22% | 0 |  | 160 | +24.03% |
| Load/for_loop_vars | 21 | 0% | 18 | +5.88% | 0 |  | 1,156 | -2.12% |
| Render/for_loop_vars | 8 | 0% | 2 | 0% | 0 |  | 102 | +10.87% |
| Load/for_range | 6 | 0% | 7 | +16.67% | 0 |  | 793 | +1.67% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 149 | +28.45% |
| Load/hf_deepseek_v31 | 982 | +0.10% | 981 | -0.51% | 0 |  | 7,463 | -1.49% |
| Render/hf_deepseek_v31 | 352 | 0% | 85 | 0% | 0 |  | 1,387 | -3.41% |
| Load/hf_gpt_oss | 4,755 | -0.42% | 3,428 | +0.03% | 0 |  | 25,923 | +1.74% |
| Render/hf_gpt_oss | 1,288 | +0.23% | 415 | +0.97% | 1 | 0% | 4,994 | -0.89% |
| Load/hf_mistral_small | 1,921 | -0.31% | 1,671 | 0% | 0 |  | 12,341 | +0.82% |
| Render/hf_mistral_small | 1,013 | 0% | 319 | 0% | 0 |  | 3,786 | -2.25% |
| Load/hf_qwen3 | 1,494 | -0.93% | 1,275 | +0.16% | 0 |  | 10,106 | -2.03% |
| Render/hf_qwen3 | 698 | 0% | 219 | 0% | 0 |  | 2,774 | -2.53% |
| Load/html_autoescape | 465 | -1.27% | 541 | +0.74% | 0 |  | 4,404 | +2.75% |
| Render/html_autoescape | 4,256 | +2.06% | 1,267 | -6.15% | 0 |  | 38,156 | +0.86% |
| Load/inheritance | 2 | 0% | 4 | +33.33% | 0 |  | 679 | -2.86% |
| Render/inheritance | 569 | +0.18% | 105 | +1.94% | 0 |  | 741 | -2.37% |
| Load/int_arith | 83 | 0% | 77 | +2.67% | 0 |  | 2,269 | -0.35% |
| Render/int_arith | 17 | 0% | 10 | 0% | 0 |  | 763 | +2.55% |
| Module/keep | 2 | 0% | 3 | 0% | 0 |  | 486 | +5.65% |
| Module/keep_written | 1,144 | +0.09% | 574 | +0.35% | 0 |  | 794 | +3.39% |
| Load/large_static | 1,918 | +0.05% | 910 | +0.11% | 0 |  | 303 | +12.64% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 676 | 0% | 577 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 77 | +8.45% | 71 | +12.70% | 0 |  | 1,792 | -1.70% |
| Render/macros | 744 | +0.13% | 236 | +0.43% | 0 |  | 7,341 | +31.07% |
| Load/many_tags | 28,572 | -0.47% | 22,943 | +0.29% | 0 |  | 256,820 | +2.91% |
| Render/many_tags | 6,108 | 0% | 801 | 0% | 0 |  | 70 | -24.73% |
| Load/mitsuhiko_table | 31 | -8.82% | 39 | -9.30% | 0 |  | 921 | +0.22% |
| Render/mitsuhiko_table | 10,078 | 0% | 6,152 | 0% | 0 |  | 318 | +5.30% |
| RenderSink/mitsuhiko_table | 10,001 | 0% | 1,185 | 0% | 0 |  | 270 | +5.06% |
| RenderTo/mitsuhiko_table | 10,072 | 0% | 6,251 | 0% | 0 |  | 292 | +3.91% |
| Load/mitsuhiko_table_wide | 77 | -4.94% | 74 | -2.63% | 0 |  | 981 | -0.91% |
| Render/mitsuhiko_table_wide | 10,189 | 0% | 22,597 | 0% | 0 |  | 336 | +3.70% |
| RenderSink/mitsuhiko_table_wide | 10,052 | 0% | 1,263 | 0% | 0 |  | 271 | +5.86% |
| RenderTo/mitsuhiko_table_wide | 10,173 | 0% | 22,660 | 0% | 0 |  | 304 | +0.66% |
| Nested/new_template | 2,439 | +0.16% | 1,856 | -3.08% | 0 |  | 25,682 | +1.84% |
| Load/plain_text | 0 |  | 3 | +50.00% | 0 |  | 10 | -50.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| Load/prompt_budget | 51 | 0% | 34 | -5.56% | 0 |  | 1,462 | +1.74% |
| Render/prompt_budget | 4,822 | -0.02% | 541 | 0% | 0 |  | 1,042 | +0.19% |
| Nested/shared_globals | 333 | +0.30% | 115 | -1.71% | 0 |  | 10,315 | +2.37% |
| Load/strings | 143 | -7.14% | 81 | -3.57% | 0 |  | 2,997 | +2.99% |
| Render/strings | 439 | 0% | 482 | 0% | 0 |  | 1,613 | +0.06% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 178 | +33.83% |
| Render/substitute | 2 | 0% | 1 | 0% | 0 |  | 4 | 0% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | +25.00% |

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
