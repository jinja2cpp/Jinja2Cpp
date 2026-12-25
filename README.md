# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (315 so far, latest [3eea492](https://github.com/jinja2cpp/Jinja2Cpp/commit/3eea492021df618f071e678c4b25da9796f95e3f) on 2026-12-26). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,208 | +0.17% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,577 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,035 | -0.01% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,154 | -0.02% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,676 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,322 | -3.20% |  | 335 | -5.90% |  | 9,944 | +0.16% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,689 | -0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,402 | -0.01% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,901 | +0.06% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,246,739 | -0.08% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,267 | +0.16% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,508 | +0.02% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,767 | +0.22% | -78.50% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,899 | +0.20% | -57.89% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,821 | -0.02% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,422 | -0.10% | -54.93% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,374 | +0.02% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,901 | -0.18% | -71.92% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,165 | +0.02% | -79.20% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,801 | +0.11% | -69.29% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,038 | -0.03% | -78.94% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,990 | +0.06% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,722 | +0.17% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,094 | -0.54% | -60.86% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,833 | +0.06% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,474 | -0.04% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,537,763 | +0.13% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 166,199 | -1.41% |  | 146 | -2.01% |  | 6,056 | -0.13% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,167 | +0.03% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 153,050 | -2.76% |  | 150 | -2.60% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,885 | -0.01% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,636 | -3.48% |  | 105 | -6.25% |  | 4,128 | -0.39% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,442 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,411 | -0.04% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,218 | -0.01% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,183 | -0.02% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,736 | -0.01% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,175 | -0.01% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,796 | +0.01% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,917 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,640 | -0.03% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,141,033 | -4.74% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,351 | +0.17% | -81.29% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 128,960 | -0.75% | -82.76% | 12 | -33.33% | -98.07% | 7,032 | +4.39% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,990 | +0.26% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 805,525 | -0.21% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,054 | +0.07% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,313 | -0.06% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,337 | +0.01% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,394 | -0.08% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,673 | +0.13% | -83.22% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,822 | +0.18% | -76.39% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 640,954 | -0.03% | -74.99% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,843,180 | +0.02% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,400 | +0.03% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 338,646 | -21.14% |  | 14 | -33.33% |  | 9,240 | +1.85% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,590 | -0.01% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,898 | -9.89% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,544 | +0.22% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,607 | -7.43% |  | 107 | -13.01% |  | 6,744 | -1.52% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,937 | +0.16% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 16,426,665 | -49.78% |  | 30,004 | -25.00% |  | 807,920 | -72.78% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,612 | +0.02% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,674 | +0.01% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,407 | +0.04% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 453,584 | -1.18% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,542 | +0.08% | -81.25% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,992,471 | -0.41% | -59.60% | 24 | -11.11% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,920,072 | -0.42% |  | 23 | -11.54% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,992,000 | -0.40% |  | 23 | -11.54% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,127 | +0.07% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,338,048 | -0.39% |  | 24 | -11.11% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,161,854 | -0.40% |  | 23 | -11.54% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,337,412 | -0.39% |  | 23 | -11.54% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 454,982 | +0.10% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,018 | +0.43% | -68.81% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,228 | +0.04% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,340 | -0.01% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,439 | +0.02% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,819 | +0.07% | -76.42% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,293 | -0.09% | -73.86% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,792 | +0.19% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,561 | +0.19% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,953,700 | -0.50% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,665 | +0.09% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,293 | -19.60% |  | 22 | -31.25% |  | 7,624 | +3.36% | +3.36% |
| [Load/tera_teams](#loadtera_teams) | 28,211 | +0.02% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,544 | -0.03% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 103 | 0% | 69 | +4.55% | 0 |  | 2,159 | +2.81% |
| Render/big_int_radix | 364,206 | 0% | 350,984 | -0.02% | 0 |  | 4,010 | +12.89% |
| Load/chat_llama | 790 | +1.80% | 781 | -0.38% | 0 |  | 8,899 | +6.59% |
| Render/chat_llama | 1,178 | -0.42% | 548 | -0.18% | 0 |  | 4,795 | +6.18% |
| Load/chat_mistral | 1,154 | -2.53% | 1,113 | -0.62% | 0 |  | 10,150 | +6.92% |
| Render/chat_mistral | 2,015 | -0.40% | 622 | -1.11% | 0 |  | 11,646 | +8.09% |
| Load/chat_qwen | 550 | -0.90% | 660 | -0.75% | 0 |  | 5,483 | +5.97% |
| Render/chat_qwen | 1,078 | +1.99% | 449 | +0.67% | 0 |  | 3,705 | -4.24% |
| Load/config_file | 225 | +4.17% | 200 | +2.04% | 0 |  | 3,032 | +3.30% |
| Render/config_file | 6,376 | -3.04% | 1,678 | -6.10% | 0 |  | 48,318 | +0.31% |
| Load/cycler_methods | 38 | 0% | 43 | +4.88% | 0 |  | 1,456 | +2.54% |
| Render/cycler_methods | 68 | +3.03% | 38 | -5.00% | 0 |  | 4,520 | -26.77% |
| Load/dict_ops | 34 | 0% | 24 | +14.29% | 0 |  | 1,475 | +4.54% |
| Render/dict_ops | 691 | 0% | 399 | 0% | 0 |  | 764 | -6.14% |
| Load/expressions | 31 | -8.82% | 34 | +3.03% | 0 |  | 1,514 | +10.75% |
| Render/expressions | 3 | 0% | 4 | 0% | 0 |  | 335 | +6.35% |
| Load/filters | 100 | +4.17% | 58 | +7.41% | 0 |  | 2,070 | +16.75% |
| Render/filters | 19 | 0% | 7 | 0% | 0 |  | 712 | 0% |
| Load/for_filter_if | 20 | +17.65% | 17 | +6.25% | 0 |  | 1,200 | +1.95% |
| Render/for_filter_if | 1,707 | +0.12% | 82 | +2.50% | 0 |  | 143 | -13.33% |
| Load/for_loop_vars | 23 | -11.54% | 16 | +6.67% | 0 |  | 1,210 | +0.58% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 160 | +42.86% |
| Load/for_range | 6 | 0% | 9 | +12.50% | 0 |  | 845 | +5.62% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 165 | -17.91% |
| Load/hf_deepseek_v31 | 1,010 | -1.37% | 996 | -0.60% | 0 |  | 7,588 | +6.35% |
| Render/hf_deepseek_v31 | 358 | 0% | 91 | 0% | 0 |  | 1,477 | +5.05% |
| Load/hf_gpt_oss | 4,803 | -0.12% | 3,437 | -0.03% | 0 |  | 27,327 | +9.71% |
| Render/hf_gpt_oss | 1,295 | +0.15% | 414 | -1.66% | 0 |  | 4,958 | -2.56% |
| Load/hf_hermes2pro | 1,811 | -0.82% | 1,504 | +0.47% | 0 |  | 12,983 | +4.58% |
| Render/hf_hermes2pro | 813 | +1.12% | 217 | +0.46% | 0 |  | 4,416 | -6.78% |
| Load/hf_mistral_nemo | 1,423 | -2.40% | 1,321 | +0.08% | 0 |  | 11,443 | +6.46% |
| Render/hf_mistral_nemo | 850 | +0.59% | 248 | -0.80% | 0 |  | 3,911 | +2.11% |
| Load/hf_mistral_small | 1,950 | -1.66% | 1,689 | +0.30% | 0 |  | 12,869 | +5.51% |
| Render/hf_mistral_small | 1,004 | +0.10% | 323 | +0.31% | 0 |  | 3,952 | +2.22% |
| Load/hf_qwen25 | 539 | +0.19% | 637 | 0% | 0 |  | 5,520 | +5.77% |
| Render/hf_qwen25 | 391 | +0.26% | 135 | -3.57% | 0 |  | 1,413 | -1.53% |
| Load/hf_qwen3 | 1,501 | -1.25% | 1,286 | -0.77% | 0 |  | 10,528 | +4.38% |
| Render/hf_qwen3 | 683 | -0.29% | 217 | -2.25% | 0 |  | 2,751 | -5.14% |
| Load/hf_smollm3 | 521 | +0.97% | 615 | +0.65% | 0 |  | 5,114 | +10.74% |
| Render/hf_smollm3 | 166 | -1.78% | 27 | -6.90% | 0 |  | 1,232 | +3.88% |
| Load/html_autoescape | 482 | +0.42% | 542 | 0% | 0 |  | 4,834 | +4.50% |
| Render/html_autoescape | 4,172 | -13.03% | 1,318 | -6.06% | 0 |  | 34,166 | -11.84% |
| Load/inheritance | 1 | 0% | 4 | +33.33% | 0 |  | 720 | -3.10% |
| Render/inheritance | 572 | +1.60% | 113 | +8.65% | 0 |  | 780 | +5.98% |
| Load/inja_medium_template | 31 | +6.90% | 21 | -4.55% | 0 |  | 982 | +4.58% |
| Render/inja_medium_template | 110 | +1.85% | 317 | +0.96% | 0 |  | 160 | +5.96% |
| Load/int_arith | 83 | -3.49% | 80 | +5.26% | 0 |  | 2,452 | +7.59% |
| Render/int_arith | 26 | +23.81% | 18 | +28.57% | 0 |  | 767 | -2.42% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 512 | +1.79% |
| Module/keep_written | 1,148 | 0% | 571 | -0.17% | 0 |  | 798 | -2.80% |
| Load/large_static | 1,921 | -0.21% | 912 | +0.33% | 0 |  | 292 | -7.89% |
| Render/large_static | 697 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 71 | +12.70% | 67 | +17.54% | 0 |  | 1,894 | +2.54% |
| Render/macros | 751 | +0.13% | 236 | +0.85% | 0 |  | 4,054 | -54.44% |
| Load/many_tags | 28,258 | -4.54% | 22,794 | -1.77% | 0 |  | 289,999 | +11.28% |
| Render/many_tags | 6,123 | -0.02% | 799 | -0.12% | 0 |  | 95 | -28.03% |
| Load/minijinja_all_elements | 116 | +2.65% | 103 | -1.90% | 0 |  | 2,407 | +2.03% |
| Render/minijinja_all_elements | 410 | +5.40% | 217 | +2.84% | 0 |  | 963 | -7.14% |
| Load/minijinja_comparison | 60 | -4.76% | 45 | -2.17% | 0 |  | 1,726 | +0.06% |
| Render/minijinja_comparison | 54 | -10.00% | 11 | +10.00% | 0 |  | 547 | -18.11% |
| Load/minijinja_macro_heavy | 707 | -0.70% | 730 | -0.68% | 0 |  | 6,732 | +2.14% |
| Render/minijinja_macro_heavy | 865 | -0.23% | 257 | -1.15% | 0 |  | 3,789 | -9.22% |
| Load/minijinja_map_items | 4 | 0% | 5 | +25.00% | 0 |  | 858 | -0.12% |
| Render/minijinja_map_items | 57,692 | -68.82% | 12,557 | -76.45% | 0 |  | 295 | -30.26% |
| Load/minijinja_string_heavy | 279 | +1.82% | 243 | +0.41% | 0 |  | 3,338 | +2.83% |
| Render/minijinja_string_heavy | 255 | 0% | 94 | -4.08% | 0 |  | 797 | -13.65% |
| Load/minijinja_tuple_ops | 6 | -14.29% | 7 | +16.67% | 0 |  | 1,176 | +5.19% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 369 | +23.83% |
| Load/mitsuhiko_table | 38 | -5.00% | 49 | +13.95% | 0 |  | 936 | +0.97% |
| Render/mitsuhiko_table | 10,080 | +0.24% | 6,317 | +2.68% | 0 |  | 214 | -50.92% |
| RenderSink/mitsuhiko_table | 9,969 | -0.08% | 1,180 | -0.59% | 0 |  | 176 | -54.17% |
| RenderTo/mitsuhiko_table | 10,064 | +0.04% | 6,247 | -0.10% | 0 |  | 199 | -53.61% |
| Load/mitsuhiko_table_wide | 83 | +6.41% | 83 | +16.90% | 0 |  | 1,185 | +10.13% |
| Render/mitsuhiko_table_wide | 10,174 | -0.18% | 22,580 | -0.05% | 0 |  | 231 | -32.46% |
| RenderSink/mitsuhiko_table_wide | 10,022 | -0.23% | 1,244 | -1.43% | 0 |  | 181 | -39.87% |
| RenderTo/mitsuhiko_table_wide | 10,172 | -0.11% | 22,646 | -0.05% | 0 |  | 221 | -33.63% |
| Nested/new_template | 2,437 | +1.67% | 1,899 | +4.51% | 0 |  | 25,549 | +2.30% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 10 | -9.09% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 52 | -10.34% | 34 | -5.56% | 0 |  | 1,530 | +3.03% |
| Render/prompt_budget | 4,826 | +0.02% | 545 | +0.18% | 0 |  | 809 | -30.80% |
| Nested/shared_globals | 275 | -5.82% | 84 | -16.83% | 0 |  | 9,906 | +2.82% |
| Load/strings | 151 | 0% | 81 | -1.22% | 0 |  | 3,091 | +3.79% |
| Render/strings | 432 | -0.92% | 480 | -0.21% | 0 |  | 1,626 | +2.46% |
| Load/substitute | 1 | 0% | 5 | +25.00% | 0 |  | 148 | +2.07% |
| Render/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | 0% | 3 | +50.00% | 0 |  | 636 | +1.27% |
| Render/tera_big_table | 6,686 | +0.01% | 1,651 | +0.06% | 0 |  | 74 | -21.28% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 575 | -6.81% |
| Render/tera_realistic | 228 | -8.43% | 89 | -7.29% | 0 |  | 1,149 | -2.63% |
| Load/tera_teams | 26 | +62.50% | 10 | +66.67% | 0 |  | 1,158 | +2.84% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 101 | -17.21% |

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
