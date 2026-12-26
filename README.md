# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (318 so far, latest [db80756](https://github.com/jinja2cpp/Jinja2Cpp/commit/db807568d9a29e56333c8828f526d84923084aea) on 2026-12-26). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,216 | +0.02% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,578 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,067 | +0.01% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,123 | -0.01% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,716 | +0.01% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,659 | +0.07% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,713 | +0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,402 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,925 | +0.03% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,247,625 | +0.07% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,275 | +0.02% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,591 | +0.01% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,783 | +0.05% | -78.49% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,816 | -0.03% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,829 | +0.02% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,423 | 0% | -54.93% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,374 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,894 | -0.11% | -71.92% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,173 | +0.03% | -79.19% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,664 | -0.05% | -69.30% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,046 | +0.02% | -78.94% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,991 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,730 | +0.06% | -77.54% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,095 | 0% | -60.86% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,857 | +0.01% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,494 | +0.02% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,537,803 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 166,230 | +0.02% |  | 146 | 0% |  | 6,056 | 0% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,209 | +0.01% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,985 | -0.04% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,925 | +0.01% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,722 | +0.06% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,482 | +0.01% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,385 | -0.02% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,242 | +0.01% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,189 | +0.01% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,768 | +0.01% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,195 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,804 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,928 | +0.02% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,664 | +0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,141,039 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,359 | +0.04% | -81.28% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 128,961 | 0% | -82.76% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,014 | +0.06% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 805,636 | +0.01% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,062 | +0.01% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,308 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,337 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,388 | -0.02% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,673 | 0% | -83.22% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,824 | 0% | -76.39% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 640,955 | 0% | -74.99% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,843,180 | 0% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,416 | +0.02% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 338,667 | +0.01% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,606 | +0.03% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,902 | +0.02% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,572 | +0.01% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,901 | +0.19% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,945 | +0.05% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 7,006,086 | -57.35% |  | 4 | -99.99% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,636 | +0.02% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,674 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,415 | +0.04% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 452,585 | -0.22% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,566 | +0.05% | -81.24% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,993,467 | +0.02% | -59.59% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,921,068 | +0.02% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,992,996 | +0.02% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,151 | +0.05% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,339,044 | +0.02% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,162,850 | +0.02% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,338,408 | +0.02% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 454,973 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,018 | 0% | -68.81% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,236 | +0.02% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,335 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,400 | -0.02% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,835 | +0.02% | -76.41% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,247 | -0.01% | -73.86% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,792 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,577 | +0.09% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,953,801 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,665 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,294 | 0% |  | 22 | 0% |  | 7,624 | 0% | +3.36% |
| [Load/tera_teams](#loadtera_teams) | 28,219 | +0.03% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,545 | +0.01% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 100 | +2.04% | 68 | +4.62% | 0 |  | 2,164 | +5.00% |
| Render/big_int_radix | 364,325 | +0.03% | 351,023 | +0.01% | 0 |  | 4,638 | +15.32% |
| Load/chat_llama | 774 | -0.90% | 775 | -0.77% | 0 |  | 9,107 | +10.08% |
| Render/chat_llama | 1,183 | +0.17% | 539 | -1.82% | 0 |  | 4,599 | +4.59% |
| Load/chat_mistral | 1,147 | 0% | 1,106 | -0.54% | 0 |  | 10,222 | +5.26% |
| Render/chat_mistral | 2,006 | -0.74% | 631 | +2.10% | 0 |  | 11,245 | +11.88% |
| Load/chat_qwen | 555 | +0.91% | 660 | -0.30% | 0 |  | 5,701 | +13.16% |
| Render/chat_qwen | 1,072 | +0.85% | 440 | -1.35% | 0 |  | 3,814 | +3.33% |
| Load/config_file | 215 | -3.15% | 198 | 0% | 0 |  | 2,936 | +1.14% |
| Render/config_file | 6,667 | +3.48% | 1,704 | +1.07% | 0 |  | 46,456 | +3.40% |
| Load/cycler_methods | 39 | +8.33% | 46 | +9.52% | 0 |  | 1,430 | +1.56% |
| Render/cycler_methods | 71 | +4.41% | 37 | -2.63% | 0 |  | 4,790 | +30.16% |
| Load/dict_ops | 39 | +11.43% | 24 | 0% | 0 |  | 1,468 | +2.23% |
| Render/dict_ops | 692 | +0.14% | 399 | 0% | 0 |  | 820 | +3.02% |
| Load/expressions | 32 | +3.23% | 34 | 0% | 0 |  | 1,504 | +4.30% |
| Render/expressions | 2 | -33.33% | 1 | -75.00% | 0 |  | 294 | -4.55% |
| Load/filters | 93 | -7.92% | 52 | -10.34% | 0 |  | 2,116 | +2.52% |
| Render/filters | 9 | -52.63% | 3 | -57.14% | 0 |  | 716 | +0.70% |
| Load/for_filter_if | 20 | 0% | 16 | -5.88% | 0 |  | 1,134 | +1.25% |
| Render/for_filter_if | 1,714 | +0.23% | 82 | 0% | 0 |  | 143 | +1.42% |
| Load/for_loop_vars | 30 | +30.43% | 17 | +6.25% | 0 |  | 1,175 | +2.62% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 104 | +35.06% |
| Load/for_range | 6 | 0% | 9 | 0% | 0 |  | 809 | -2.06% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 163 | +6.54% |
| Load/hf_deepseek_v31 | 1,012 | +0.60% | 991 | -0.50% | 0 |  | 7,571 | +0.60% |
| Render/hf_deepseek_v31 | 356 | -0.28% | 87 | -5.43% | 0 |  | 1,542 | +14.99% |
| Load/hf_gpt_oss | 4,790 | +0.02% | 3,431 | -0.03% | 0 |  | 28,286 | +11.47% |
| Render/hf_gpt_oss | 1,269 | -1.86% | 416 | +0.97% | 0 |  | 5,001 | +6.36% |
| Load/hf_hermes2pro | 1,810 | +0.50% | 1,497 | -0.33% | 0 |  | 13,140 | +8.74% |
| Render/hf_hermes2pro | 793 | -2.70% | 220 | +1.85% | 0 |  | 4,500 | +4.41% |
| Load/hf_mistral_nemo | 1,417 | -0.35% | 1,310 | -0.76% | 0 |  | 11,443 | +5.30% |
| Render/hf_mistral_nemo | 839 | -1.41% | 251 | +1.62% | 0 |  | 3,881 | +7.57% |
| Load/hf_mistral_small | 1,942 | +0.10% | 1,689 | +0.06% | 0 |  | 13,083 | +3.28% |
| Render/hf_mistral_small | 1,000 | -0.20% | 323 | +0.31% | 0 |  | 3,879 | +2.40% |
| Load/hf_qwen25 | 542 | +1.69% | 640 | +0.63% | 0 |  | 5,727 | +13.00% |
| Render/hf_qwen25 | 384 | -0.78% | 138 | 0% | 0 |  | 1,417 | +5.04% |
| Load/hf_qwen3 | 1,498 | +0.33% | 1,281 | -0.08% | 0 |  | 10,772 | +6.95% |
| Render/hf_qwen3 | 681 | -0.87% | 217 | -0.46% | 0 |  | 2,854 | +4.81% |
| Load/hf_smollm3 | 519 | +0.58% | 614 | 0% | 0 |  | 5,280 | +9.68% |
| Render/hf_smollm3 | 169 | +3.68% | 27 | 0% | 0 |  | 1,251 | +10.22% |
| Load/html_autoescape | 478 | -0.21% | 546 | +0.37% | 0 |  | 4,769 | +4.33% |
| Render/html_autoescape | 4,761 | +10.77% | 1,628 | +21.58% | 0 |  | 35,421 | +3.90% |
| Load/inheritance | 1 | 0% | 3 | -25.00% | 0 |  | 705 | -2.08% |
| Render/inheritance | 573 | +0.17% | 113 | 0% | 0 |  | 798 | -1.12% |
| Load/inja_medium_template | 36 | +16.13% | 22 | +4.76% | 0 |  | 1,052 | +6.80% |
| Render/inja_medium_template | 110 | 0% | 320 | +0.95% | 0 |  | 148 | -14.94% |
| Load/int_arith | 84 | +1.20% | 77 | 0% | 0 |  | 2,414 | -0.25% |
| Render/int_arith | 21 | 0% | 13 | -7.14% | 0 |  | 782 | +4.83% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 501 | -2.34% |
| Module/keep_written | 1,147 | -0.09% | 571 | 0% | 0 |  | 797 | -0.25% |
| Load/large_static | 1,919 | -0.05% | 912 | 0% | 0 |  | 845 | +27.26% |
| Render/large_static | 697 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 75 | +4.17% | 63 | -8.70% | 0 |  | 1,871 | +2.02% |
| Render/macros | 748 | -0.27% | 235 | -0.42% | 0 |  | 4,124 | -9.18% |
| Load/many_tags | 28,243 | -0.07% | 22,794 | -0.01% | 0 |  | 274,157 | +3.84% |
| Render/many_tags | 6,133 | +0.15% | 797 | -0.50% | 0 |  | 71 | -21.98% |
| Load/minijinja_all_elements | 117 | +1.74% | 100 | -1.96% | 0 |  | 2,377 | +0.30% |
| Render/minijinja_all_elements | 413 | +0.73% | 211 | -2.76% | 0 |  | 995 | -0.10% |
| Load/minijinja_comparison | 62 | +8.77% | 43 | -4.44% | 0 |  | 1,732 | +2.97% |
| Render/minijinja_comparison | 52 | -3.70% | 9 | -18.18% | 0 |  | 570 | -2.56% |
| Load/minijinja_macro_heavy | 707 | +0.14% | 727 | -0.41% | 0 |  | 6,541 | +2.25% |
| Render/minijinja_macro_heavy | 886 | +2.31% | 263 | +2.33% | 0 |  | 3,885 | +5.51% |
| Load/minijinja_map_items | 4 | 0% | 5 | 0% | 0 |  | 837 | -0.12% |
| Render/minijinja_map_items | 57,655 | -0.06% | 12,549 | -0.06% | 0 |  | 261 | -5.78% |
| Load/minijinja_string_heavy | 283 | +1.07% | 248 | +1.64% | 0 |  | 3,236 | +2.76% |
| Render/minijinja_string_heavy | 261 | +1.56% | 100 | +6.38% | 0 |  | 887 | +4.72% |
| Load/minijinja_tuple_ops | 4 | -33.33% | 6 | -14.29% | 0 |  | 1,143 | +0.70% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 390 | +4.00% |
| Load/mitsuhiko_table | 31 | -13.89% | 45 | -6.25% | 0 |  | 965 | +1.37% |
| Render/mitsuhiko_table | 10,121 | +0.41% | 6,317 | 0% | 0 |  | 280 | +8.11% |
| RenderSink/mitsuhiko_table | 9,986 | +0.17% | 1,179 | -0.08% | 0 |  | 220 | -2.65% |
| RenderTo/mitsuhiko_table | 10,100 | +0.36% | 6,249 | +0.03% | 0 |  | 267 | +11.25% |
| Load/mitsuhiko_table_wide | 79 | -9.20% | 78 | -8.24% | 0 |  | 1,225 | +2.68% |
| Render/mitsuhiko_table_wide | 10,181 | +0.07% | 22,585 | +0.02% | 0 |  | 294 | +5.76% |
| RenderSink/mitsuhiko_table_wide | 10,022 | 0% | 1,250 | +0.48% | 0 |  | 215 | -0.46% |
| RenderTo/mitsuhiko_table_wide | 10,173 | +0.01% | 22,656 | +0.04% | 0 |  | 272 | +1.87% |
| Nested/new_template | 2,389 | -1.28% | 1,878 | -1.11% | 0 |  | 25,803 | +2.10% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 3 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +50.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| Load/prompt_budget | 61 | +19.61% | 38 | +11.76% | 0 |  | 1,494 | +2.54% |
| Render/prompt_budget | 4,827 | +0.02% | 541 | -0.73% | 0 |  | 872 | +5.57% |
| Nested/shared_globals | 359 | +17.32% | 114 | +22.58% | 0 |  | 9,813 | +1.55% |
| Load/strings | 145 | -3.97% | 79 | -2.47% | 0 |  | 3,037 | +1.71% |
| Render/strings | 438 | +1.15% | 483 | +0.21% | 0 |  | 1,595 | -45.00% |
| Load/substitute | 1 | 0% | 4 | -20.00% | 0 |  | 132 | 0% |
| Render/substitute | 1 | -50.00% | 1 |  | 0 |  | 5 | -16.67% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | 0% | 3 | 0% | 0 |  | 644 | +1.58% |
| Render/tera_big_table | 6,686 | 0% | 1,654 | +0.18% | 0 |  | 70 | +6.06% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 568 | -4.05% |
| Render/tera_realistic | 246 | +7.42% | 94 | +3.30% | 0 |  | 1,163 | -0.43% |
| Load/tera_teams | 21 | -8.70% | 11 | +22.22% | 0 |  | 1,120 | 0% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 106 | -6.19% |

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
