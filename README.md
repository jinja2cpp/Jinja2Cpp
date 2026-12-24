# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (309 so far, latest [5604ccd](https://github.com/jinja2cpp/Jinja2Cpp/commit/5604ccd2f4e9d0aa7cf795723d084762d0954a08) on 2026-12-25). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,058 | -0.01% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,731 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 336,120 | +0.07% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,190 | -0.01% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 386,866 | +0.08% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,803 | 0% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 261,037 | +0.10% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,398 | -0.01% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,630 | +0.08% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,245,925 | -0.14% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,068 | +0.11% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,357 | -0.07% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,590 | +0.03% | -78.62% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,291 | -0.01% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,748 | +0.12% | -78.78% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,796 | -0.01% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,231 | 0% | -75.50% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,945 | 0% | -71.87% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,065 | +0.15% | -79.27% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,500 | -0.01% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,917 | +0.02% | -79.01% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,867 | -0.01% | -84.35% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,650 | +0.06% | -77.68% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,268 | -0.06% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 386,726 | +0.15% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,485 | -0.02% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,532,169 | +0.13% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,548 | 0% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 548,419 |  |  | 74 |  |  | 30,144 |  | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 157,364 |  |  | 154 |  |  | 4,584 |  | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,010 |  |  | 57 |  |  | 23,856 |  | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 146,720 |  |  | 112 |  |  | 4,144 |  | 0% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 591,513 | +0.18% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,440 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 262,590 |  |  | 43 |  |  | 14,600 |  | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,175 |  |  | 60 |  |  | 3,224 |  | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 481,886 | +0.14% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,161 | -0.02% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,175 |  |  | 42 |  |  | 15,240 |  | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,895 |  |  | 55 |  |  | 1,952 |  | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,123 | +0.10% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,439 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,235 | -0.01% | -81.39% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,929 | 0% | -82.63% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,637 |  |  | 9 |  |  | 3,520 |  | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 807,169 |  |  | 4 |  |  | 22,416 |  | 0% |
| [Load/int_arith](#loadint_arith) | 64,913 | +0.06% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,712 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,328 | +0.22% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,392 | +0.05% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,513 | 0% | -83.35% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,561 | +0.06% | -76.50% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,922 | 0% | -75.03% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,809,083 | -0.01% | -80.05% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,085 |  |  | 11 |  |  | 5,104 |  | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 429,408 |  |  | 21 |  |  | 9,072 |  | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,411 |  |  | 9 |  |  | 3,584 |  | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 28,721 |  |  | 10 |  |  | 1,672 |  | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 271,998 |  |  | 69 |  |  | 18,568 |  | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 165,876 |  |  | 123 |  |  | 6,848 |  | 0% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,835 |  |  | 7 |  |  | 1,552 |  | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 32,708,770 |  |  | 40,005 |  |  | 2,967,944 |  | 0% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,235 |  |  | 25 |  |  | 7,768 |  | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,641 |  |  | 27 |  |  | 5,288 |  | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,341 |  |  | 10 |  |  | 1,568 |  | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 458,958 |  |  | 603 |  |  | 760 |  | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,333 | +0.07% | -81.34% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,012,801 | 0% | -59.43% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,940,612 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,012,182 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,936 | +0.06% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,358,714 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,182,539 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,358,097 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 452,956 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,988 | -0.07% | -69.12% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,143 | +0.06% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,387 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,073 | -0.09% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,690 | +0.02% | -76.46% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,757 | 0% | -73.84% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,728 | -0.03% | -77.47% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,451 |  |  | 6 |  |  | 1,560 |  | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,973,374 |  |  | 4 |  |  | 117,456 |  | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,561 |  |  | 6 |  |  | 1,432 |  | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 53,842 |  |  | 32 |  |  | 7,376 |  | 0% |
| [Load/tera_teams](#loadtera_teams) | 28,078 |  |  | 6 |  |  | 2,360 |  | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,526 |  |  | 4 |  |  | 816 |  | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 105 | +1.94% | 72 | +18.03% | 0 |  | 2,148 | +5.04% |
| Render/big_int_radix | 364,207 | +0.05% | 351,063 | 0% | 0 |  | 4,298 | -0.88% |
| Load/chat_llama | 788 | +1.94% | 781 | +0.13% | 0 |  | 8,704 | +2.93% |
| Render/chat_llama | 1,195 | -1.65% | 538 | +0.37% | 0 |  | 4,684 | +9.29% |
| Load/chat_mistral | 1,140 | +0.53% | 1,117 | +0.45% | 0 |  | 9,707 | +1.97% |
| Render/chat_mistral | 2,048 | +0.34% | 629 | +0.80% | 0 |  | 10,676 | +1.64% |
| Load/chat_qwen | 565 | +1.80% | 662 | +1.53% | 0 |  | 5,182 | +0.02% |
| Render/chat_qwen | 1,069 | -0.74% | 435 | -0.23% | 0 |  | 3,720 | -1.09% |
| Load/config_file | 204 | -2.39% | 206 | +1.48% | 0 |  | 2,955 | +2.14% |
| Render/config_file | 6,492 | -2.57% | 1,770 | -1.23% | 0 |  | 48,534 | -3.24% |
| Load/cycler_methods | 38 | +5.56% | 50 | +6.38% | 0 |  | 1,532 | +5.08% |
| Render/cycler_methods | 59 | -6.35% | 36 | +9.09% | 0 |  | 3,972 | -47.30% |
| Load/dict_ops | 46 | -11.54% | 32 | +10.34% | 0 |  | 1,503 | +4.30% |
| Render/dict_ops | 695 | +1.46% | 397 | 0% | 0 |  | 791 | -1.00% |
| Load/expressions | 33 | -10.81% | 39 | +18.18% | 0 |  | 1,407 | +0.86% |
| Render/expressions | 3 | 0% | 1 | 0% | 0 |  | 316 | -10.73% |
| Load/filters | 93 | +4.49% | 61 | +15.09% | 0 |  | 1,988 | +3.33% |
| Render/filters | 20 | 0% | 6 | 0% | 0 |  | 689 | -1.71% |
| Load/for_filter_if | 15 | +36.36% | 14 | +27.27% | 0 |  | 1,168 | +6.86% |
| Render/for_filter_if | 1,704 | -0.18% | 80 | -2.44% | 0 |  | 99 | -38.12% |
| Load/for_loop_vars | 16 | -23.81% | 14 | -22.22% | 0 |  | 1,179 | +1.99% |
| Render/for_loop_vars | 4 | -50.00% | 1 | -50.00% | 0 |  | 75 | -26.47% |
| Load/for_range | 7 | +16.67% | 9 | +28.57% | 0 |  | 822 | +3.66% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 114 | -23.49% |
| Load/hf_deepseek_v31 | 1,009 | +2.75% | 993 | +1.22% | 0 |  | 7,748 | +3.82% |
| Render/hf_deepseek_v31 | 365 | +3.69% | 90 | +5.88% | 0 |  | 1,444 | +4.11% |
| Load/hf_gpt_oss | 4,788 | +0.69% | 3,438 | +0.29% | 0 |  | 26,561 | +2.46% |
| Render/hf_gpt_oss | 1,270 | -1.40% | 420 | +1.20% | 0 | -100.00% | 5,042 | +0.96% |
| Load/hf_hermes2pro | 1,774 |  | 1,483 |  | 0 |  | 12,403 |  |
| Render/hf_hermes2pro | 808 |  | 221 |  | 0 |  | 4,719 |  |
| Load/hf_mistral_nemo | 1,443 |  | 1,318 |  | 0 |  | 10,941 |  |
| Render/hf_mistral_nemo | 846 |  | 250 |  | 0 |  | 3,723 |  |
| Load/hf_mistral_small | 1,934 | +0.68% | 1,678 | +0.42% | 0 |  | 12,581 | +1.94% |
| Render/hf_mistral_small | 1,005 | -0.79% | 322 | +0.94% | 0 |  | 3,845 | +1.56% |
| Load/hf_qwen25 | 550 |  | 636 |  | 0 |  | 5,241 |  |
| Render/hf_qwen25 | 384 |  | 143 |  | 0 |  | 1,416 |  |
| Load/hf_qwen3 | 1,510 | +1.07% | 1,286 | +0.86% | 0 |  | 10,252 | +1.44% |
| Render/hf_qwen3 | 698 | 0% | 219 | 0% | 0 |  | 2,798 | +0.87% |
| Load/hf_smollm3 | 527 |  | 614 |  | 0 |  | 4,936 |  |
| Render/hf_smollm3 | 180 |  | 29 |  | 0 |  | 1,260 |  |
| Load/html_autoescape | 474 | +1.72% | 546 | +0.92% | 0 |  | 4,522 | +2.68% |
| Render/html_autoescape | 4,048 | -2.93% | 1,343 | -1.25% | 0 |  | 39,561 | +3.68% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 697 | +2.65% |
| Render/inheritance | 562 | -1.06% | 107 | +0.94% | 0 |  | 771 | +4.05% |
| Load/inja_medium_template | 28 |  | 17 |  | 0 |  | 956 |  |
| Render/inja_medium_template | 108 |  | 312 |  | 0 |  | 115 |  |
| Load/int_arith | 71 | -14.46% | 69 | -10.39% | 0 |  | 2,365 | +4.23% |
| Render/int_arith | 18 | +5.88% | 10 | 0% | 0 |  | 780 | +2.23% |
| Module/keep | 3 | +50.00% | 3 | 0% | 0 |  | 495 | +1.85% |
| Module/keep_written | 1,146 | +0.17% | 574 | 0% | 0 |  | 808 | +1.76% |
| Load/large_static | 1,923 | +0.26% | 910 | 0% | 0 |  | 312 | +2.97% |
| Render/large_static | 697 | +0.29% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/large_static | 677 | +0.15% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 73 | -5.19% | 79 | +11.27% | 0 |  | 1,852 | +3.35% |
| Render/macros | 746 | +0.27% | 236 | 0% | 0 |  | 4,568 | -37.77% |
| Load/many_tags | 28,648 | +0.27% | 22,971 | +0.12% | 0 |  | 275,724 | +7.36% |
| Render/many_tags | 6,129 | +0.34% | 803 | +0.25% | 0 |  | 104 | +48.57% |
| Load/minijinja_all_elements | 111 |  | 105 |  | 0 |  | 2,302 |  |
| Render/minijinja_all_elements | 390 |  | 216 |  | 0 |  | 1,038 |  |
| Load/minijinja_comparison | 61 |  | 40 |  | 0 |  | 1,672 |  |
| Render/minijinja_comparison | 59 |  | 12 |  | 0 |  | 661 |  |
| Load/minijinja_macro_heavy | 721 |  | 735 |  | 0 |  | 6,472 |  |
| Render/minijinja_macro_heavy | 923 |  | 257 |  | 0 |  | 4,131 |  |
| Load/minijinja_map_items | 5 |  | 5 |  | 0 |  | 866 |  |
| Render/minijinja_map_items | 185,010 |  | 53,316 |  | 0 |  | 430 |  |
| Load/minijinja_string_heavy | 271 |  | 244 |  | 0 |  | 3,169 |  |
| Render/minijinja_string_heavy | 248 |  | 93 |  | 0 |  | 877 |  |
| Load/minijinja_tuple_ops | 13 |  | 9 |  | 0 |  | 1,192 |  |
| Render/minijinja_tuple_ops | 2 |  | 1 |  | 0 |  | 354 |  |
| Load/mitsuhiko_table | 30 | -3.23% | 40 | +2.56% | 0 |  | 956 | +3.80% |
| Render/mitsuhiko_table | 10,061 | -0.17% | 6,153 | +0.02% | 0 |  | 281 | -11.64% |
| RenderSink/mitsuhiko_table | 9,992 | -0.09% | 1,184 | -0.08% | 0 |  | 236 | -12.59% |
| RenderTo/mitsuhiko_table | 10,059 | -0.13% | 6,254 | +0.05% | 0 |  | 268 | -8.22% |
| Load/mitsuhiko_table_wide | 81 | +5.19% | 73 | -1.35% | 0 |  | 1,018 | +3.77% |
| Render/mitsuhiko_table_wide | 10,276 | +0.85% | 22,603 | +0.03% | 0 |  | 290 | -13.69% |
| RenderSink/mitsuhiko_table_wide | 10,054 | +0.02% | 1,265 | +0.16% | 0 |  | 239 | -11.81% |
| RenderTo/mitsuhiko_table_wide | 10,186 | +0.13% | 22,661 | 0% | 0 |  | 274 | -9.87% |
| Nested/new_template | 2,434 | -0.21% | 1,827 | -1.56% | 0 |  | 25,648 | -0.13% |
| Load/plain_text | 0 |  | 3 | 0% | 0 |  | 10 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | -50.00% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 59 | +15.69% | 35 | +2.94% | 0 |  | 1,482 | +1.37% |
| Render/prompt_budget | 4,833 | +0.21% | 544 | +0.55% | 0 |  | 841 | -19.29% |
| Nested/shared_globals | 380 | +14.11% | 126 | +9.57% | 0 |  | 10,099 | -2.09% |
| Load/strings | 140 | -2.10% | 87 | +7.41% | 0 |  | 3,016 | +0.63% |
| Render/strings | 434 | -1.14% | 482 | 0% | 0 |  | 1,605 | -0.50% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 174 | -2.25% |
| Render/substitute | 2 | 0% | 0 | -100.00% | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 |  | 2 |  | 0 |  | 579 |  |
| Render/tera_big_table | 6,686 |  | 1,649 |  | 0 |  | 29 |  |
| Load/tera_realistic | 1 |  | 2 |  | 0 |  | 571 |  |
| Render/tera_realistic | 252 |  | 94 |  | 0 |  | 1,210 |  |
| Load/tera_teams | 12 |  | 8 |  | 0 |  | 1,119 |  |
| Render/tera_teams | 4 |  | 1 |  | 0 |  | 96 |  |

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
