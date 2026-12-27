# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (322 so far, latest [e2058ae](https://github.com/jinja2cpp/Jinja2Cpp/commit/e2058ae8a82bf8590c3fc8d42a759233dff03a24) on 2026-12-27). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,206 | -0.02% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,581 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 336,963 | -0.03% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,168 | +0.02% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,689 | -0.01% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,766 | +0.02% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,650 | -0.02% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,483 | +0.03% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,906 | -0.02% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,250,369 | +0.22% |  | 882 | 0% |  | 26,104 | +0.06% | +9.64% |
| [Load/cycler_methods](#loadcycler_methods) | 43,265 | -0.02% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,554 | -0.01% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,774 | -0.03% | -78.50% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,833 | +0.01% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,836 | +0.02% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,432 | 0% | -54.93% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,354 | -0.03% | -75.46% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,894 | 0% | -71.92% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,166 | -0.02% | -79.20% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,672 | 0% | -69.30% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,037 | -0.02% | -78.95% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,998 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,724 | -0.05% | -77.55% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,104 | +0.02% | -60.85% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,834 | -0.01% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,503 | +0.01% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,537,647 | -0.01% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 166,303 | +0.04% |  | 146 | 0% |  | 6,056 | 0% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,133 | -0.01% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 153,104 | +0.08% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,895 | -0.01% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,763 | +0.03% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,451 | -0.01% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,402 | +0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,195 | -0.02% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,205 | +0.02% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,718 | -0.01% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,231 | +0.03% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,783 | -0.01% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,942 | +0.02% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,630 | -0.02% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,141,860 | +0.08% |  | 674 | 0% |  | 46,368 | +0.03% | +14.82% |
| [Load/inheritance](#loadinheritance) | 21,363 | +0.02% | -81.28% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,132 | +0.13% | -82.73% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,000 | -0.03% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 806,287 | +0.08% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,051 | -0.02% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,313 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,373 | +0.49% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,424 | +0.12% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,618 | -0.04% | -83.23% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,011 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,198 | +0.03% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,526 | +0.01% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,812 | -0.02% | -76.39% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 643,358 | +0.37% | -74.90% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,841,975 | -0.01% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,065 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,404 | -0.02% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 338,856 | +0.06% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,596 | -0.02% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,925 | +0.09% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,532 | -0.01% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 154,072 | +0.11% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,938 | -0.04% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 7,006,092 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,617 | -0.02% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,693 | +0.02% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,408 | -0.03% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 452,600 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,556 | -0.02% | -81.24% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,999,479 | +0.12% | -59.54% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,927,084 | +0.12% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,999,008 | +0.12% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,146 | -0.01% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,345,056 | +0.11% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,168,866 | +0.12% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,344,420 | +0.11% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 455,608 | +0.14% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,013 | -0.17% | -68.86% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 941 | +0.32% | -86.15% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 644 | +0.63% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 742 | +0.41% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,229 | -0.02% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,294 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 165,031 | +0.38% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,827 | -0.01% | -76.42% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,235 | 0% | -73.86% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,785 | -0.10% | -77.27% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,314 | +0.31% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,571 | -0.03% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,954,408 | +0.02% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,668 | +0.01% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,525 | +0.64% |  | 22 | 0% |  | 7,640 | +0.21% | +3.58% |
| [Load/tera_teams](#loadtera_teams) | 28,210 | -0.03% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,551 | +0.06% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 100 | 0% | 72 | +5.88% | 0 |  | 2,098 | -3.05% |
| Render/big_int_radix | 364,332 | 0% | 351,049 | +0.01% | 0 |  | 3,598 | -22.42% |
| Load/chat_llama | 780 | +0.78% | 778 | +0.39% | 0 |  | 8,328 | -8.55% |
| Render/chat_llama | 1,160 | -1.94% | 539 | 0% | 0 |  | 4,483 | -2.52% |
| Load/chat_mistral | 1,132 | -1.14% | 1,102 | -0.36% | 0 |  | 9,577 | -6.31% |
| Render/chat_mistral | 2,046 | +1.94% | 640 | +1.59% | 0 |  | 10,751 | -4.39% |
| Load/chat_qwen | 558 | +0.54% | 663 | +0.45% | 0 |  | 5,079 | -10.91% |
| Render/chat_qwen | 1,077 | +0.47% | 442 | +0.45% | 0 |  | 3,694 | -3.15% |
| Load/config_file | 222 | +2.78% | 204 | +3.03% | 0 |  | 2,934 | -0.07% |
| Render/config_file | 6,292 | -5.01% | 1,675 | -0.83% | 0 |  | 44,856 | -3.44% |
| Load/cycler_methods | 31 | -20.51% | 39 | -15.22% | 0 |  | 1,495 | +4.55% |
| Render/cycler_methods | 62 | -12.68% | 38 | +2.70% | 0 |  | 3,815 | -20.35% |
| Load/dict_ops | 34 | -12.82% | 25 | +4.17% | 0 |  | 1,430 | -2.59% |
| Render/dict_ops | 704 | +1.73% | 398 | -0.25% | 0 |  | 788 | -3.90% |
| Load/expressions | 32 | 0% | 33 | -2.94% | 0 |  | 1,410 | -6.25% |
| Render/expressions | 3 | +50.00% | 2 | +100.00% | 0 |  | 308 | +4.76% |
| Load/filters | 96 | +3.23% | 59 | +13.46% | 0 |  | 1,932 | -8.70% |
| Render/filters | 8 | -11.11% | 2 | -33.33% | 0 |  | 729 | +1.82% |
| Load/for_filter_if | 20 | 0% | 17 | +6.25% | 0 |  | 1,126 | -0.71% |
| Render/for_filter_if | 1,707 | -0.41% | 84 | +3.70% | 0 |  | 115 | -19.58% |
| Load/for_loop_vars | 32 | +6.67% | 18 | +5.88% | 0 |  | 1,182 | +0.60% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 101 | -2.88% |
| Load/for_range | 4 | -33.33% | 8 | -11.11% | 0 |  | 817 | +0.99% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 132 | -19.02% |
| Load/hf_deepseek_v31 | 1,023 | +1.09% | 1,000 | +0.91% | 0 |  | 7,177 | -5.20% |
| Render/hf_deepseek_v31 | 355 | -0.28% | 92 | +5.75% | 0 |  | 1,348 | -12.58% |
| Load/hf_gpt_oss | 4,818 | +0.58% | 3,431 | 0% | 0 |  | 25,318 | -10.49% |
| Render/hf_gpt_oss | 1,271 | +0.16% | 415 | -0.24% | 0 |  | 4,821 | -3.60% |
| Load/hf_hermes2pro | 1,803 | -0.28% | 1,500 | +0.20% | 0 |  | 12,244 | -6.82% |
| Render/hf_hermes2pro | 790 | -0.38% | 217 | -1.36% | 0 |  | 4,339 | -3.58% |
| Load/hf_mistral_nemo | 1,414 | -0.21% | 1,310 | 0% | 0 |  | 10,743 | -6.12% |
| Render/hf_mistral_nemo | 837 | -0.24% | 250 | -0.40% | 0 |  | 3,633 | -6.39% |
| Load/hf_mistral_small | 1,950 | +0.41% | 1,691 | +0.12% | 0 |  | 12,388 | -5.31% |
| Render/hf_mistral_small | 1,009 | +0.90% | 325 | +0.62% | 0 |  | 3,775 | -2.68% |
| Load/hf_qwen25 | 544 | +0.37% | 640 | 0% | 0 |  | 5,098 | -10.98% |
| Render/hf_qwen25 | 388 | +1.04% | 139 | +0.72% | 0 |  | 1,386 | -2.19% |
| Load/hf_qwen3 | 1,512 | +0.93% | 1,283 | +0.16% | 0 |  | 10,001 | -7.16% |
| Render/hf_qwen3 | 682 | +0.15% | 224 | +3.23% | 0 |  | 2,766 | -3.08% |
| Load/hf_smollm3 | 526 | +1.35% | 612 | -0.33% | 0 |  | 4,755 | -9.94% |
| Render/hf_smollm3 | 177 | +4.73% | 34 | +25.93% | 0 |  | 1,081 | -13.59% |
| Load/html_autoescape | 469 | -1.47% | 543 | -0.37% | 0 |  | 4,564 | -4.30% |
| Render/html_autoescape | 5,174 | -4.15% | 1,759 | +2.09% | 0 |  | 33,783 | -4.61% |
| Load/inheritance | 1 | 0% | 3 | 0% | 0 |  | 716 | +1.56% |
| Render/inheritance | 579 | +0.52% | 117 | +3.54% | 0 |  | 824 | +3.26% |
| Load/inja_medium_template | 29 | -19.44% | 19 | -13.64% | 0 |  | 949 | -9.79% |
| Render/inja_medium_template | 109 | -0.91% | 320 | 0% | 0 |  | 141 | -4.73% |
| Load/int_arith | 85 | +1.19% | 78 | +1.30% | 0 |  | 2,275 | -5.76% |
| Render/int_arith | 23 | +9.52% | 10 | -23.08% | 0 |  | 756 | -3.32% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 534 | +6.59% |
| Module/keep_written | 1,152 | +0.44% | 564 | -1.23% | 0 |  | 849 | +6.52% |
| Load/large_static | 1,921 | +0.10% | 912 | 0% | 0 |  | 701 | -17.04% |
| Render/large_static | 696 | -0.14% | 572 | +0.18% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | +100.00% |
| RenderTo/large_static | 676 | -0.15% | 578 | +0.17% | 0 |  | 4 | -20.00% |
| Load/macros | 70 | -6.67% | 63 | 0% | 0 |  | 1,852 | -1.02% |
| Render/macros | 747 | -0.13% | 234 | -0.43% | 0 |  | 1,798 | -56.40% |
| Load/many_tags | 28,349 | +0.38% | 22,852 | +0.25% | 0 |  | 264,125 | -3.66% |
| Render/many_tags | 6,131 | -0.03% | 797 | 0% | 0 |  | 110 | +54.93% |
| Load/minijinja_all_elements | 123 | +5.13% | 105 | +5.00% | 0 |  | 2,303 | -3.11% |
| Render/minijinja_all_elements | 400 | -3.15% | 218 | +3.32% | 0 |  | 974 | -2.11% |
| Load/minijinja_comparison | 55 | -11.29% | 45 | +4.65% | 0 |  | 1,665 | -3.87% |
| Render/minijinja_comparison | 52 | 0% | 8 | -11.11% | 0 |  | 551 | -3.33% |
| Load/minijinja_macro_heavy | 715 | +1.13% | 731 | +0.55% | 0 |  | 6,473 | -1.04% |
| Render/minijinja_macro_heavy | 851 | -3.95% | 266 | +1.14% | 0 |  | 3,757 | -3.29% |
| Load/minijinja_map_items | 4 | 0% | 5 | 0% | 0 |  | 846 | +1.08% |
| Render/minijinja_map_items | 57,652 | -0.01% | 12,550 | +0.01% | 0 |  | 225 | -13.79% |
| Load/minijinja_string_heavy | 280 | -1.06% | 243 | -2.02% | 0 |  | 3,172 | -1.98% |
| Render/minijinja_string_heavy | 270 | +3.45% | 97 | -3.00% | 0 |  | 864 | -2.59% |
| Load/minijinja_tuple_ops | 3 | -25.00% | 5 | -16.67% | 0 |  | 1,131 | -1.05% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 332 | -14.87% |
| Load/mitsuhiko_table | 26 | -16.13% | 40 | -11.11% | 0 |  | 921 | -4.56% |
| Render/mitsuhiko_table | 10,100 | -0.21% | 6,323 | +0.09% | 0 |  | 213 | -23.93% |
| RenderSink/mitsuhiko_table | 9,977 | -0.09% | 1,178 | -0.08% | 0 |  | 165 | -25.00% |
| RenderTo/mitsuhiko_table | 10,080 | -0.20% | 6,251 | +0.03% | 0 |  | 193 | -27.72% |
| Load/mitsuhiko_table_wide | 84 | +6.33% | 81 | +3.85% | 0 |  | 1,040 | -15.10% |
| Render/mitsuhiko_table_wide | 10,174 | -0.07% | 22,589 | +0.02% | 0 |  | 228 | -22.45% |
| RenderSink/mitsuhiko_table_wide | 10,027 | +0.05% | 1,248 | -0.16% | 0 |  | 164 | -23.72% |
| RenderTo/mitsuhiko_table_wide | 10,166 | -0.07% | 22,657 | 0% | 0 |  | 196 | -27.94% |
| Nested/new_template | 2,357 | -1.34% | 1,925 | +2.50% | 0 |  | 25,419 | -1.49% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | -33.33% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -33.33% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 54 | -11.48% | 37 | -2.63% | 0 |  | 1,482 | -0.80% |
| Render/prompt_budget | 4,833 | +0.12% | 545 | +0.74% | 0 |  | 832 | -4.59% |
| Nested/shared_globals | 363 | +1.11% | 158 | +38.60% | 0 |  | 9,679 | -1.37% |
| Load/strings | 140 | -3.45% | 83 | +5.06% | 0 |  | 3,009 | -0.92% |
| Render/strings | 428 | -2.28% | 479 | -0.83% | 0 |  | 1,611 | +1.00% |
| Load/substitute | 1 | 0% | 5 | +25.00% | 0 |  | 163 | +23.48% |
| Render/substitute | 1 | 0% | 0 | -100.00% | 0 |  | 4 | -20.00% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 5 | +150.00% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| Load/tera_big_table | 1 | 0% | 3 | 0% | 0 |  | 586 | -9.01% |
| Render/tera_big_table | 6,741 | +0.82% | 1,652 | -0.12% | 0 |  | 56 | -20.00% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 554 | -2.46% |
| Render/tera_realistic | 225 | +2.74% | 94 | +3.30% | 0 |  | 1,196 | +2.84% |
| Load/tera_teams | 24 | +14.29% | 11 | 0% | 0 |  | 1,095 | -2.23% |
| Render/tera_teams | 4 | +33.33% | 1 | 0% | 0 |  | 93 | -12.26% |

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

### Load/hf_hermes2pro

![Load/hf_hermes2pro](charts/Load_hf_hermes2pro.svg)

### Render/hf_hermes2pro

![Render/hf_hermes2pro](charts/Render_hf_hermes2pro.svg)

### Load/hf_mistral_nemo

![Load/hf_mistral_nemo](charts/Load_hf_mistral_nemo.svg)

### Render/hf_mistral_nemo

![Render/hf_mistral_nemo](charts/Render_hf_mistral_nemo.svg)

### Load/hf_mistral_small

![Load/hf_mistral_small](charts/Load_hf_mistral_small.svg)

### Render/hf_mistral_small

![Render/hf_mistral_small](charts/Render_hf_mistral_small.svg)

### Load/hf_qwen25

![Load/hf_qwen25](charts/Load_hf_qwen25.svg)

### Render/hf_qwen25

![Render/hf_qwen25](charts/Render_hf_qwen25.svg)

### Load/hf_qwen3

![Load/hf_qwen3](charts/Load_hf_qwen3.svg)

### Render/hf_qwen3

![Render/hf_qwen3](charts/Render_hf_qwen3.svg)

### Load/hf_smollm3

![Load/hf_smollm3](charts/Load_hf_smollm3.svg)

### Render/hf_smollm3

![Render/hf_smollm3](charts/Render_hf_smollm3.svg)

### Load/html_autoescape

![Load/html_autoescape](charts/Load_html_autoescape.svg)

### Render/html_autoescape

![Render/html_autoescape](charts/Render_html_autoescape.svg)

### Load/inheritance

![Load/inheritance](charts/Load_inheritance.svg)

### Render/inheritance

![Render/inheritance](charts/Render_inheritance.svg)

### Load/inja_medium_template

![Load/inja_medium_template](charts/Load_inja_medium_template.svg)

### Render/inja_medium_template

![Render/inja_medium_template](charts/Render_inja_medium_template.svg)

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

### Load/minijinja_all_elements

![Load/minijinja_all_elements](charts/Load_minijinja_all_elements.svg)

### Render/minijinja_all_elements

![Render/minijinja_all_elements](charts/Render_minijinja_all_elements.svg)

### Load/minijinja_comparison

![Load/minijinja_comparison](charts/Load_minijinja_comparison.svg)

### Render/minijinja_comparison

![Render/minijinja_comparison](charts/Render_minijinja_comparison.svg)

### Load/minijinja_macro_heavy

![Load/minijinja_macro_heavy](charts/Load_minijinja_macro_heavy.svg)

### Render/minijinja_macro_heavy

![Render/minijinja_macro_heavy](charts/Render_minijinja_macro_heavy.svg)

### Load/minijinja_map_items

![Load/minijinja_map_items](charts/Load_minijinja_map_items.svg)

### Render/minijinja_map_items

![Render/minijinja_map_items](charts/Render_minijinja_map_items.svg)

### Load/minijinja_string_heavy

![Load/minijinja_string_heavy](charts/Load_minijinja_string_heavy.svg)

### Render/minijinja_string_heavy

![Render/minijinja_string_heavy](charts/Render_minijinja_string_heavy.svg)

### Load/minijinja_tuple_ops

![Load/minijinja_tuple_ops](charts/Load_minijinja_tuple_ops.svg)

### Render/minijinja_tuple_ops

![Render/minijinja_tuple_ops](charts/Render_minijinja_tuple_ops.svg)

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

### Load/tera_big_table

![Load/tera_big_table](charts/Load_tera_big_table.svg)

### Render/tera_big_table

![Render/tera_big_table](charts/Render_tera_big_table.svg)

### Load/tera_realistic

![Load/tera_realistic](charts/Load_tera_realistic.svg)

### Render/tera_realistic

![Render/tera_realistic](charts/Render_tera_realistic.svg)

### Load/tera_teams

![Load/tera_teams](charts/Load_tera_teams.svg)

### Render/tera_teams

![Render/tera_teams](charts/Render_tera_teams.svg)
