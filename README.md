# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (312 so far, latest [5237ed5](https://github.com/jinja2cpp/Jinja2Cpp/commit/5237ed530cb23ccecbf31634e23214c4c6995937) on 2026-12-25). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,058 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,731 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 336,120 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,190 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 386,866 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,803 | 0% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 261,037 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,398 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,630 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,245,925 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,068 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,357 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,590 | 0% | -78.62% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,291 | 0% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,748 | 0% | -78.78% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,796 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,231 | 0% | -75.50% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,945 | 0% | -71.87% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,065 | 0% | -79.27% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,500 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,917 | 0% | -79.01% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,867 | 0% | -84.35% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,650 | 0% | -77.68% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,268 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 386,726 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,485 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,532,257 | +0.01% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,548 | 0% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 548,441 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 157,364 | 0% |  | 154 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,010 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 146,720 | 0% |  | 112 | 0% |  | 4,144 | 0% | 0% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 591,513 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,440 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 262,590 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,175 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 481,886 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,161 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,175 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,895 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,123 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,439 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,235 | 0% | -81.39% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,931 | 0% | -82.63% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,637 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 807,169 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 64,913 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,712 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,328 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,392 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,513 | 0% | -83.35% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,583 | +0.04% | -76.49% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,922 | 0% | -75.03% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,809,083 | 0% | -80.05% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,085 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 429,412 | 0% |  | 21 | 0% |  | 9,072 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,411 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 28,721 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 272,042 | +0.02% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 165,876 | 0% |  | 123 | 0% |  | 6,848 | 0% | 0% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,835 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 32,708,770 | 0% |  | 40,005 | 0% |  | 2,967,944 | 0% | 0% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,235 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,641 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,341 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 458,958 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,333 | 0% | -81.34% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,012,801 | 0% | -59.43% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,940,612 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,012,182 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,936 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,358,714 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,182,539 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,358,097 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 453,176 | +0.05% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,988 | 0% | -69.12% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,143 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,387 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,073 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,690 | 0% | -76.46% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,757 | 0% | -73.84% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,728 | 0% | -77.47% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,451 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,973,374 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,561 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 53,842 | 0% |  | 32 | 0% |  | 7,376 | 0% | 0% |
| [Load/tera_teams](#loadtera_teams) | 28,078 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,526 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 105 | 0% | 72 | 0% | 0 |  | 2,072 | -3.54% |
| Render/big_int_radix | 364,207 | 0% | 351,063 | 0% | 0 |  | 4,284 | -0.33% |
| Load/chat_llama | 788 | 0% | 781 | 0% | 0 |  | 8,375 | -3.78% |
| Render/chat_llama | 1,195 | 0% | 538 | 0% | 0 |  | 4,670 | -0.30% |
| Load/chat_mistral | 1,140 | 0% | 1,117 | 0% | 0 |  | 9,586 | -1.25% |
| Render/chat_mistral | 2,048 | 0% | 629 | 0% | 0 |  | 10,277 | -3.74% |
| Load/chat_qwen | 565 | 0% | 662 | 0% | 0 |  | 5,152 | -0.58% |
| Render/chat_qwen | 1,069 | 0% | 435 | 0% | 0 |  | 3,632 | -2.37% |
| Load/config_file | 204 | 0% | 206 | 0% | 0 |  | 2,918 | -1.25% |
| Render/config_file | 6,492 | 0% | 1,770 | 0% | 0 |  | 46,932 | -3.30% |
| Load/cycler_methods | 38 | 0% | 50 | 0% | 0 |  | 1,522 | -0.65% |
| Render/cycler_methods | 59 | 0% | 36 | 0% | 0 |  | 3,883 | -2.24% |
| Load/dict_ops | 46 | 0% | 32 | 0% | 0 |  | 1,447 | -3.73% |
| Render/dict_ops | 695 | 0% | 397 | 0% | 0 |  | 815 | +3.03% |
| Load/expressions | 33 | 0% | 39 | 0% | 0 |  | 1,396 | -0.78% |
| Render/expressions | 3 | 0% | 1 | 0% | 0 |  | 299 | -5.38% |
| Load/filters | 93 | 0% | 61 | 0% | 0 |  | 1,867 | -6.09% |
| Render/filters | 20 | 0% | 6 | 0% | 0 |  | 701 | +1.74% |
| Load/for_filter_if | 15 | 0% | 14 | 0% | 0 |  | 1,147 | -1.80% |
| Render/for_filter_if | 1,704 | 0% | 80 | 0% | 0 |  | 122 | +23.23% |
| Load/for_loop_vars | 16 | 0% | 14 | 0% | 0 |  | 1,147 | -2.71% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 56 | -25.33% |
| Load/for_range | 7 | 0% | 9 | 0% | 0 |  | 807 | -1.82% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 123 | +7.89% |
| Load/hf_deepseek_v31 | 1,009 | 0% | 993 | 0% | 0 |  | 7,403 | -4.45% |
| Render/hf_deepseek_v31 | 365 | 0% | 90 | 0% | 0 |  | 1,365 | -5.47% |
| Load/hf_gpt_oss | 4,788 | 0% | 3,438 | 0% | 0 |  | 25,968 | -2.23% |
| Render/hf_gpt_oss | 1,270 | 0% | 420 | 0% | 0 |  | 4,995 | -0.93% |
| Load/hf_hermes2pro | 1,774 | 0% | 1,483 | 0% | 0 |  | 12,165 | -1.92% |
| Render/hf_hermes2pro | 808 | 0% | 221 | 0% | 0 |  | 4,685 | -0.72% |
| Load/hf_mistral_nemo | 1,443 | 0% | 1,318 | 0% | 0 |  | 10,748 | -1.76% |
| Render/hf_mistral_nemo | 846 | 0% | 250 | 0% | 0 |  | 3,632 | -2.44% |
| Load/hf_mistral_small | 1,934 | 0% | 1,678 | 0% | 0 |  | 12,235 | -2.75% |
| Render/hf_mistral_small | 1,005 | 0% | 322 | 0% | 0 |  | 3,752 | -2.42% |
| Load/hf_qwen25 | 550 | 0% | 636 | 0% | 0 |  | 5,199 | -0.80% |
| Render/hf_qwen25 | 384 | 0% | 143 | 0% | 0 |  | 1,361 | -3.88% |
| Load/hf_qwen3 | 1,510 | 0% | 1,286 | 0% | 0 |  | 10,064 | -1.83% |
| Render/hf_qwen3 | 698 | 0% | 219 | 0% | 0 |  | 2,740 | -2.07% |
| Load/hf_smollm3 | 527 | 0% | 614 | 0% | 0 |  | 4,874 | -1.26% |
| Render/hf_smollm3 | 180 | 0% | 29 | 0% | 0 |  | 1,211 | -3.89% |
| Load/html_autoescape | 474 | 0% | 546 | 0% | 0 |  | 4,390 | -2.92% |
| Render/html_autoescape | 4,048 | 0% | 1,343 | 0% | 0 |  | 35,859 | -9.36% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 709 | +1.72% |
| Render/inheritance | 562 | 0% | 107 | 0% | 0 |  | 762 | -1.17% |
| Load/inja_medium_template | 28 | 0% | 17 | 0% | 0 |  | 952 | -0.42% |
| Render/inja_medium_template | 108 | 0% | 312 | 0% | 0 |  | 107 | -6.96% |
| Load/int_arith | 71 | 0% | 69 | 0% | 0 |  | 2,339 | -1.10% |
| Render/int_arith | 18 | 0% | 10 | 0% | 0 |  | 769 | -1.41% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 515 | +4.04% |
| Module/keep_written | 1,146 | 0% | 574 | 0% | 0 |  | 802 | -0.74% |
| Load/large_static | 1,923 | 0% | 910 | 0% | 0 |  | 264 | -15.38% |
| Render/large_static | 697 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | +50.00% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 73 | 0% | 79 | 0% | 0 |  | 1,849 | -0.16% |
| Render/macros | 746 | 0% | 236 | 0% | 0 |  | 2,099 | -54.05% |
| Load/many_tags | 28,648 | 0% | 22,971 | 0% | 0 |  | 259,707 | -5.81% |
| Render/many_tags | 6,129 | 0% | 803 | 0% | 0 |  | 80 | -23.08% |
| Load/minijinja_all_elements | 111 | 0% | 105 | 0% | 0 |  | 2,265 | -1.61% |
| Render/minijinja_all_elements | 390 | 0% | 216 | 0% | 0 |  | 1,032 | -0.58% |
| Load/minijinja_comparison | 61 | 0% | 40 | 0% | 0 |  | 1,620 | -3.11% |
| Render/minijinja_comparison | 59 | 0% | 12 | 0% | 0 |  | 659 | -0.30% |
| Load/minijinja_macro_heavy | 721 | 0% | 735 | 0% | 0 |  | 6,336 | -2.10% |
| Render/minijinja_macro_heavy | 923 | 0% | 257 | 0% | 0 |  | 4,154 | +0.56% |
| Load/minijinja_map_items | 5 | 0% | 5 | 0% | 0 |  | 847 | -2.19% |
| Render/minijinja_map_items | 185,010 | 0% | 53,316 | 0% | 0 |  | 442 | +2.79% |
| Load/minijinja_string_heavy | 271 | 0% | 244 | 0% | 0 |  | 3,050 | -3.76% |
| Render/minijinja_string_heavy | 248 | 0% | 93 | 0% | 0 |  | 852 | -2.85% |
| Load/minijinja_tuple_ops | 13 | 0% | 9 | 0% | 0 |  | 1,161 | -2.60% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 357 | +0.85% |
| Load/mitsuhiko_table | 30 | 0% | 40 | 0% | 0 |  | 937 | -1.99% |
| Render/mitsuhiko_table | 10,061 | 0% | 6,153 | 0% | 0 |  | 309 | +9.96% |
| RenderSink/mitsuhiko_table | 9,992 | 0% | 1,184 | 0% | 0 |  | 265 | +12.29% |
| RenderTo/mitsuhiko_table | 10,059 | 0% | 6,254 | 0% | 0 |  | 282 | +5.22% |
| Load/mitsuhiko_table_wide | 81 | 0% | 73 | 0% | 0 |  | 1,093 | +7.37% |
| Render/mitsuhiko_table_wide | 10,276 | 0% | 22,603 | 0% | 0 |  | 304 | +4.83% |
| RenderSink/mitsuhiko_table_wide | 10,054 | 0% | 1,265 | 0% | 0 |  | 257 | +7.53% |
| RenderTo/mitsuhiko_table_wide | 10,186 | 0% | 22,661 | 0% | 0 |  | 285 | +4.01% |
| Nested/new_template | 2,434 | 0% | 1,830 | +0.16% | 0 |  | 25,217 | -1.68% |
| Load/plain_text | 0 |  | 3 | 0% | 0 |  | 3 | -70.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| Load/prompt_budget | 59 | 0% | 35 | 0% | 0 |  | 1,469 | -0.88% |
| Render/prompt_budget | 4,833 | 0% | 544 | 0% | 0 |  | 918 | +9.16% |
| Nested/shared_globals | 380 | 0% | 126 | 0% | 0 |  | 9,745 | -3.51% |
| Load/strings | 140 | 0% | 87 | 0% | 0 |  | 2,944 | -2.39% |
| Render/strings | 434 | 0% | 482 | 0% | 0 |  | 1,634 | +1.81% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 169 | -2.87% |
| Render/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | 0% | 2 | 0% | 0 |  | 600 | +3.63% |
| Render/tera_big_table | 6,686 | 0% | 1,649 | 0% | 0 |  | 51 | +75.86% |
| Load/tera_realistic | 1 | 0% | 2 | 0% | 0 |  | 553 | -3.15% |
| Render/tera_realistic | 252 | 0% | 94 | 0% | 0 |  | 1,211 | +0.08% |
| Load/tera_teams | 12 | 0% | 8 | 0% | 0 |  | 1,107 | -1.07% |
| Render/tera_teams | 4 | 0% | 1 | 0% | 0 |  | 55 | -42.71% |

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
