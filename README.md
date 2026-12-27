# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (323 so far, latest [ff53fd8](https://github.com/jinja2cpp/Jinja2Cpp/commit/ff53fd85cdcd180449268fd734e39b35134ea45a) on 2026-12-27). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,206 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,581 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 336,963 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,558 | +0.13% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,689 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 469,141 | +0.08% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,650 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,873 | +0.14% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,906 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,251,434 | +0.09% |  | 882 | 0% |  | 26,104 | 0% | +9.64% |
| [Load/cycler_methods](#loadcycler_methods) | 43,265 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,554 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,774 | 0% | -78.50% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,848 | +0.01% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,836 | 0% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,432 | 0% | -54.93% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,354 | 0% | -75.46% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,894 | 0% | -71.92% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,166 | 0% | -79.20% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,672 | 0% | -69.30% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,037 | 0% | -78.95% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,998 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,724 | 0% | -77.55% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,104 | 0% | -60.85% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,834 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,518 | +0.02% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,537,647 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 166,318 | +0.01% |  | 146 | 0% |  | 6,056 | 0% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,133 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 153,209 | +0.07% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,895 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,853 | +0.06% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,451 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,507 | +0.07% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,195 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,310 | +0.14% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,718 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,336 | +0.09% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,783 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,942 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,630 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,141,952 | +0.01% |  | 674 | 0% |  | 46,368 | 0% | +14.82% |
| [Load/inheritance](#loadinheritance) | 21,363 | 0% | -81.28% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,132 | 0% | -82.73% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,000 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 806,287 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,051 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,313 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,373 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,424 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,618 | 0% | -83.23% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,011 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,198 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,526 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,812 | 0% | -76.39% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 643,358 | 0% | -74.90% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,841,975 | 0% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,065 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,404 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 338,856 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,596 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,925 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,532 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 154,072 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,938 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 7,006,092 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,617 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,693 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,408 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 452,600 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,556 | 0% | -81.24% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,999,479 | 0% | -59.54% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,927,084 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,999,008 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,146 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,345,056 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,168,866 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,344,420 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 455,608 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,013 | 0% | -68.86% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 941 | 0% | -86.15% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 644 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 742 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,229 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,294 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 165,031 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,827 | 0% | -76.42% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,235 | 0% | -73.86% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,785 | 0% | -77.27% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,314 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,571 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,954,408 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,668 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,570 | +0.10% |  | 22 | 0% |  | 7,640 | 0% | +3.58% |
| [Load/tera_teams](#loadtera_teams) | 28,210 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,551 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 102 | +2.00% | 70 | -2.78% | 0 |  | 2,102 | +0.19% |
| Render/big_int_radix | 364,348 | 0% | 351,049 | 0% | 0 |  | 4,629 | +28.65% |
| Load/chat_llama | 785 | +0.64% | 775 | -0.39% | 0 |  | 8,394 | +0.79% |
| Render/chat_llama | 1,210 | +4.31% | 553 | +2.60% | 0 |  | 4,544 | +1.36% |
| Load/chat_mistral | 1,133 | +0.09% | 1,102 | 0% | 0 |  | 9,710 | +1.39% |
| Render/chat_mistral | 2,106 | +2.93% | 648 | +1.25% | 0 |  | 10,604 | -1.37% |
| Load/chat_qwen | 555 | -0.54% | 662 | -0.15% | 0 |  | 5,211 | +2.60% |
| Render/chat_qwen | 1,103 | +2.41% | 449 | +1.58% | 0 |  | 3,607 | -2.36% |
| Load/config_file | 218 | -1.80% | 198 | -2.94% | 0 |  | 3,045 | +3.78% |
| Render/config_file | 6,637 | +5.48% | 1,813 | +8.24% | 0 |  | 47,183 | +5.19% |
| Load/cycler_methods | 31 | 0% | 39 | 0% | 0 |  | 1,538 | +2.88% |
| Render/cycler_methods | 63 | +1.61% | 42 | +10.53% | 0 |  | 4,672 | +22.46% |
| Load/dict_ops | 38 | +11.76% | 27 | +8.00% | 0 |  | 1,464 | +2.38% |
| Render/dict_ops | 692 | -1.70% | 399 | +0.25% | 0 |  | 795 | +0.89% |
| Load/expressions | 26 | -18.75% | 31 | -6.06% | 0 |  | 1,413 | +0.21% |
| Render/expressions | 3 | 0% | 1 | -50.00% | 0 |  | 331 | +7.47% |
| Load/filters | 98 | +2.08% | 60 | +1.69% | 0 |  | 1,820 | -5.80% |
| Render/filters | 20 | +150.00% | 6 | +200.00% | 0 |  | 733 | +0.55% |
| Load/for_filter_if | 17 | -15.00% | 14 | -17.65% | 0 |  | 1,172 | +4.09% |
| Render/for_filter_if | 1,713 | +0.35% | 85 | +1.19% | 0 |  | 144 | +25.22% |
| Load/for_loop_vars | 21 | -34.38% | 12 | -33.33% | 0 |  | 1,227 | +3.81% |
| Render/for_loop_vars | 8 | +166.67% | 1 | 0% | 0 |  | 95 | -5.94% |
| Load/for_range | 4 | 0% | 8 | 0% | 0 |  | 820 | +0.37% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 146 | +10.61% |
| Load/hf_deepseek_v31 | 1,015 | -0.78% | 992 | -0.80% | 0 |  | 7,512 | +4.67% |
| Render/hf_deepseek_v31 | 356 | +0.28% | 85 | -7.61% | 0 |  | 1,463 | +8.53% |
| Load/hf_gpt_oss | 4,811 | -0.15% | 3,423 | -0.23% | 0 |  | 26,051 | +2.90% |
| Render/hf_gpt_oss | 1,282 | +0.87% | 417 | +0.48% | 0 |  | 4,971 | +3.11% |
| Load/hf_hermes2pro | 1,823 | +1.11% | 1,501 | +0.07% | 0 |  | 12,498 | +2.07% |
| Render/hf_hermes2pro | 787 | -0.38% | 220 | +1.38% | 0 |  | 4,446 | +2.47% |
| Load/hf_mistral_nemo | 1,420 | +0.42% | 1,301 | -0.69% | 0 |  | 10,930 | +1.74% |
| Render/hf_mistral_nemo | 843 | +0.72% | 251 | +0.40% | 0 |  | 3,764 | +3.61% |
| Load/hf_mistral_small | 1,952 | +0.10% | 1,689 | -0.12% | 0 |  | 12,625 | +1.91% |
| Render/hf_mistral_small | 1,025 | +1.59% | 332 | +2.15% | 0 |  | 3,860 | +2.25% |
| Load/hf_qwen25 | 541 | -0.55% | 634 | -0.94% | 0 |  | 5,225 | +2.49% |
| Render/hf_qwen25 | 390 | +0.52% | 137 | -1.44% | 0 |  | 1,367 | -1.37% |
| Load/hf_qwen3 | 1,505 | -0.46% | 1,287 | +0.31% | 0 |  | 10,205 | +2.04% |
| Render/hf_qwen3 | 702 | +2.93% | 224 | 0% | 0 |  | 2,807 | +1.48% |
| Load/hf_smollm3 | 524 | -0.38% | 613 | +0.16% | 0 |  | 4,875 | +2.52% |
| Render/hf_smollm3 | 190 | +7.34% | 31 | -8.82% | 0 |  | 1,174 | +8.60% |
| Load/html_autoescape | 470 | +0.21% | 543 | 0% | 0 |  | 4,676 | +2.45% |
| Render/html_autoescape | 4,588 | -11.33% | 1,558 | -11.43% | 0 |  | 34,257 | +1.40% |
| Load/inheritance | 2 | +100.00% | 3 | 0% | 0 |  | 746 | +4.19% |
| Render/inheritance | 572 | -1.21% | 118 | +0.85% | 0 |  | 811 | -1.58% |
| Load/inja_medium_template | 33 | +13.79% | 20 | +5.26% | 0 |  | 961 | +1.26% |
| Render/inja_medium_template | 112 | +2.75% | 316 | -1.25% | 0 |  | 142 | +0.71% |
| Load/int_arith | 76 | -10.59% | 67 | -14.10% | 0 |  | 2,258 | -0.75% |
| Render/int_arith | 29 | +26.09% | 20 | +100.00% | 0 |  | 806 | +6.61% |
| Module/keep | 3 | +50.00% | 2 | 0% | 0 |  | 496 | -7.12% |
| Module/keep_written | 1,153 | +0.09% | 564 | 0% | 0 |  | 787 | -7.30% |
| Load/large_static | 1,918 | -0.16% | 912 | 0% | 0 |  | 499 | -28.82% |
| Render/large_static | 696 | 0% | 572 | 0% | 0 |  | 4 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 2 | -50.00% |
| RenderTo/large_static | 676 | 0% | 578 | 0% | 0 |  | 4 | 0% |
| Load/macros | 68 | -2.86% | 59 | -6.35% | 0 |  | 1,887 | +1.89% |
| Render/macros | 756 | +1.20% | 238 | +1.71% | 0 |  | 3,790 | +110.79% |
| Load/many_tags | 28,486 | +0.48% | 22,857 | +0.02% | 0 |  | 259,782 | -1.64% |
| Render/many_tags | 6,127 | -0.07% | 797 | 0% | 0 |  | 66 | -40.00% |
| Load/minijinja_all_elements | 117 | -4.88% | 95 | -9.52% | 0 |  | 2,355 | +2.26% |
| Render/minijinja_all_elements | 402 | +0.50% | 218 | 0% | 0 |  | 990 | +1.64% |
| Load/minijinja_comparison | 54 | -1.82% | 42 | -6.67% | 0 |  | 1,682 | +1.02% |
| Render/minijinja_comparison | 58 | +11.54% | 8 | 0% | 0 |  | 597 | +8.35% |
| Load/minijinja_macro_heavy | 700 | -2.10% | 726 | -0.68% | 0 |  | 6,712 | +3.69% |
| Render/minijinja_macro_heavy | 879 | +3.29% | 265 | -0.38% | 0 |  | 3,774 | +0.45% |
| Load/minijinja_map_items | 4 | 0% | 5 | 0% | 0 |  | 880 | +4.02% |
| Render/minijinja_map_items | 57,654 | 0% | 12,550 | 0% | 0 |  | 223 | -0.89% |
| Load/minijinja_string_heavy | 279 | -0.36% | 238 | -2.06% | 0 |  | 3,160 | -0.38% |
| Render/minijinja_string_heavy | 258 | -4.44% | 96 | -1.03% | 0 |  | 963 | +11.46% |
| Load/minijinja_tuple_ops | 2 | -33.33% | 5 | 0% | 0 |  | 1,140 | +0.80% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 368 | +10.84% |
| Load/mitsuhiko_table | 28 | +7.69% | 42 | +5.00% | 0 |  | 942 | +2.28% |
| Render/mitsuhiko_table | 10,187 | +0.86% | 6,354 | +0.49% | 0 |  | 239 | +12.21% |
| RenderSink/mitsuhiko_table | 9,991 | +0.14% | 1,181 | +0.25% | 0 |  | 197 | +19.39% |
| RenderTo/mitsuhiko_table | 10,101 | +0.21% | 6,254 | +0.05% | 0 |  | 225 | +16.58% |
| Load/mitsuhiko_table_wide | 74 | -11.90% | 78 | -3.70% | 0 |  | 965 | -7.21% |
| Render/mitsuhiko_table_wide | 10,235 | +0.60% | 22,601 | +0.05% | 0 |  | 252 | +10.53% |
| RenderSink/mitsuhiko_table_wide | 10,055 | +0.28% | 1,252 | +0.32% | 0 |  | 196 | +19.51% |
| RenderTo/mitsuhiko_table_wide | 10,192 | +0.26% | 22,656 | 0% | 0 |  | 229 | +16.84% |
| Nested/new_template | 2,439 | +3.48% | 1,971 | +2.39% | 0 |  | 25,399 | -0.08% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 28 | +1300.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +50.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| Load/prompt_budget | 52 | -3.70% | 36 | -2.70% | 0 |  | 1,470 | -0.81% |
| Render/prompt_budget | 4,824 | -0.19% | 545 | 0% | 0 |  | 880 | +5.77% |
| Nested/shared_globals | 298 | -17.91% | 116 | -26.58% | 0 |  | 9,813 | +1.38% |
| Load/strings | 127 | -9.29% | 81 | -2.41% | 0 |  | 3,007 | -0.07% |
| Render/strings | 431 | +0.70% | 482 | +0.63% | 0 |  | 1,619 | +0.50% |
| Load/substitute | 1 | 0% | 4 | -20.00% | 0 |  | 163 | 0% |
| Render/substitute | 2 | +100.00% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 3 | -40.00% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| Load/tera_big_table | 1 | 0% | 3 | 0% | 0 |  | 640 | +9.22% |
| Render/tera_big_table | 6,687 | -0.80% | 1,653 | +0.06% | 0 |  | 52 | -7.14% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 565 | +1.99% |
| Render/tera_realistic | 262 | +16.44% | 93 | -1.06% | 0 |  | 1,218 | +1.84% |
| Load/tera_teams | 18 | -25.00% | 7 | -36.36% | 0 |  | 1,154 | +5.39% |
| Render/tera_teams | 10 | +150.00% | 1 | 0% | 0 |  | 91 | -2.15% |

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
