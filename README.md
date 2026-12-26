# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (321 so far, latest [9c10bb5](https://github.com/jinja2cpp/Jinja2Cpp/commit/9c10bb51375ffcefa9e8bc48dbf71e3008e156aa) on 2026-12-27). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,216 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,578 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,067 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,123 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,716 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,659 | 0% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,713 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,402 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,925 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,247,625 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,275 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,591 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,783 | 0% | -78.49% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,816 | 0% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,829 | 0% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,423 | 0% | -54.93% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,374 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,894 | 0% | -71.92% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,173 | 0% | -79.19% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,664 | 0% | -69.30% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,046 | 0% | -78.94% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,991 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,730 | 0% | -77.54% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,095 | 0% | -60.86% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,857 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,494 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,537,803 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 166,230 | 0% |  | 146 | 0% |  | 6,056 | 0% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,209 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,985 | 0% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,925 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,722 | 0% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,482 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,385 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,242 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,189 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,768 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,195 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,804 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,928 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,664 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,140,945 | -0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,359 | 0% | -81.28% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 128,961 | 0% | -82.76% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,014 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 805,636 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,062 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,308 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,337 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,388 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,673 | 0% | -83.22% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,824 | 0% | -76.39% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 640,955 | 0% | -74.99% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,843,180 | 0% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,416 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 338,667 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,606 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,902 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,572 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,901 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,945 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 7,006,086 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,636 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,674 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,415 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 452,585 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,566 | 0% | -81.24% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,993,467 | 0% | -59.59% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,921,068 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,992,996 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,151 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,339,044 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,162,850 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,338,408 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 454,973 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,018 | 0% | -68.81% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,236 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,335 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,400 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,835 | 0% | -76.41% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,247 | 0% | -73.86% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,792 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,577 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,953,801 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,665 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,249 | -0.10% |  | 22 | 0% |  | 7,624 | 0% | +3.36% |
| [Load/tera_teams](#loadtera_teams) | 28,219 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,545 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 100 | 0% | 68 | 0% | 0 |  | 2,164 | 0% |
| Render/big_int_radix | 364,325 | 0% | 351,023 | 0% | 0 |  | 4,638 | 0% |
| Load/chat_llama | 774 | 0% | 775 | 0% | 0 |  | 9,107 | 0% |
| Render/chat_llama | 1,183 | 0% | 539 | 0% | 0 |  | 4,599 | 0% |
| Load/chat_mistral | 1,145 | -0.17% | 1,106 | 0% | 0 |  | 10,222 | 0% |
| Render/chat_mistral | 2,007 | +0.05% | 630 | -0.16% | 0 |  | 11,245 | 0% |
| Load/chat_qwen | 555 | 0% | 660 | 0% | 0 |  | 5,701 | 0% |
| Render/chat_qwen | 1,072 | 0% | 440 | 0% | 0 |  | 3,814 | 0% |
| Load/config_file | 216 | +0.47% | 198 | 0% | 0 |  | 2,936 | 0% |
| Render/config_file | 6,624 | -0.64% | 1,689 | -0.88% | 0 |  | 46,456 | 0% |
| Load/cycler_methods | 39 | 0% | 46 | 0% | 0 |  | 1,430 | 0% |
| Render/cycler_methods | 71 | 0% | 37 | 0% | 0 |  | 4,790 | 0% |
| Load/dict_ops | 39 | 0% | 24 | 0% | 0 |  | 1,468 | 0% |
| Render/dict_ops | 692 | 0% | 399 | 0% | 0 |  | 820 | 0% |
| Load/expressions | 32 | 0% | 34 | 0% | 0 |  | 1,504 | 0% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 294 | 0% |
| Load/filters | 93 | 0% | 52 | 0% | 0 |  | 2,116 | 0% |
| Render/filters | 9 | 0% | 3 | 0% | 0 |  | 716 | 0% |
| Load/for_filter_if | 20 | 0% | 16 | 0% | 0 |  | 1,134 | 0% |
| Render/for_filter_if | 1,714 | 0% | 81 | -1.22% | 0 |  | 143 | 0% |
| Load/for_loop_vars | 30 | 0% | 17 | 0% | 0 |  | 1,175 | 0% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 104 | 0% |
| Load/for_range | 6 | 0% | 9 | 0% | 0 |  | 809 | 0% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 163 | 0% |
| Load/hf_deepseek_v31 | 1,012 | 0% | 991 | 0% | 0 |  | 7,571 | 0% |
| Render/hf_deepseek_v31 | 356 | 0% | 87 | 0% | 0 |  | 1,542 | 0% |
| Load/hf_gpt_oss | 4,790 | 0% | 3,431 | 0% | 0 |  | 28,286 | 0% |
| Render/hf_gpt_oss | 1,269 | 0% | 416 | 0% | 0 |  | 5,001 | 0% |
| Load/hf_hermes2pro | 1,808 | -0.11% | 1,497 | 0% | 0 |  | 13,140 | 0% |
| Render/hf_hermes2pro | 793 | 0% | 220 | 0% | 0 |  | 4,500 | 0% |
| Load/hf_mistral_nemo | 1,417 | 0% | 1,310 | 0% | 0 |  | 11,443 | 0% |
| Render/hf_mistral_nemo | 839 | 0% | 251 | 0% | 0 |  | 3,881 | 0% |
| Load/hf_mistral_small | 1,942 | 0% | 1,689 | 0% | 0 |  | 13,083 | 0% |
| Render/hf_mistral_small | 1,000 | 0% | 323 | 0% | 0 |  | 3,879 | 0% |
| Load/hf_qwen25 | 542 | 0% | 640 | 0% | 0 |  | 5,727 | 0% |
| Render/hf_qwen25 | 384 | 0% | 138 | 0% | 0 |  | 1,417 | 0% |
| Load/hf_qwen3 | 1,498 | 0% | 1,281 | 0% | 0 |  | 10,772 | 0% |
| Render/hf_qwen3 | 681 | 0% | 217 | 0% | 0 |  | 2,854 | 0% |
| Load/hf_smollm3 | 519 | 0% | 614 | 0% | 0 |  | 5,280 | 0% |
| Render/hf_smollm3 | 169 | 0% | 27 | 0% | 0 |  | 1,251 | 0% |
| Load/html_autoescape | 476 | -0.42% | 545 | -0.18% | 0 |  | 4,769 | 0% |
| Render/html_autoescape | 5,398 | +13.38% | 1,723 | +5.84% | 0 |  | 35,417 | -0.01% |
| Load/inheritance | 1 | 0% | 3 | 0% | 0 |  | 705 | 0% |
| Render/inheritance | 576 | +0.52% | 113 | 0% | 0 |  | 798 | 0% |
| Load/inja_medium_template | 36 | 0% | 22 | 0% | 0 |  | 1,052 | 0% |
| Render/inja_medium_template | 110 | 0% | 320 | 0% | 0 |  | 148 | 0% |
| Load/int_arith | 84 | 0% | 77 | 0% | 0 |  | 2,414 | 0% |
| Render/int_arith | 21 | 0% | 13 | 0% | 0 |  | 782 | 0% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 501 | 0% |
| Module/keep_written | 1,147 | 0% | 571 | 0% | 0 |  | 797 | 0% |
| Load/large_static | 1,919 | 0% | 912 | 0% | 0 |  | 845 | 0% |
| Render/large_static | 697 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 2 | 0% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 75 | 0% | 63 | 0% | 0 |  | 1,871 | 0% |
| Render/macros | 748 | 0% | 235 | 0% | 0 |  | 4,124 | 0% |
| Load/many_tags | 28,243 | 0% | 22,794 | 0% | 0 |  | 274,157 | 0% |
| Render/many_tags | 6,133 | 0% | 797 | 0% | 0 |  | 71 | 0% |
| Load/minijinja_all_elements | 117 | 0% | 100 | 0% | 0 |  | 2,377 | 0% |
| Render/minijinja_all_elements | 413 | 0% | 211 | 0% | 0 |  | 995 | 0% |
| Load/minijinja_comparison | 62 | 0% | 43 | 0% | 0 |  | 1,732 | 0% |
| Render/minijinja_comparison | 52 | 0% | 9 | 0% | 0 |  | 570 | 0% |
| Load/minijinja_macro_heavy | 707 | 0% | 727 | 0% | 0 |  | 6,541 | 0% |
| Render/minijinja_macro_heavy | 886 | 0% | 263 | 0% | 0 |  | 3,885 | 0% |
| Load/minijinja_map_items | 4 | 0% | 5 | 0% | 0 |  | 837 | 0% |
| Render/minijinja_map_items | 57,655 | 0% | 12,549 | 0% | 0 |  | 261 | 0% |
| Load/minijinja_string_heavy | 283 | 0% | 248 | 0% | 0 |  | 3,236 | 0% |
| Render/minijinja_string_heavy | 261 | 0% | 100 | 0% | 0 |  | 887 | 0% |
| Load/minijinja_tuple_ops | 4 | 0% | 6 | 0% | 0 |  | 1,143 | 0% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 390 | 0% |
| Load/mitsuhiko_table | 31 | 0% | 45 | 0% | 0 |  | 965 | 0% |
| Render/mitsuhiko_table | 10,121 | 0% | 6,317 | 0% | 0 |  | 280 | 0% |
| RenderSink/mitsuhiko_table | 9,986 | 0% | 1,179 | 0% | 0 |  | 220 | 0% |
| RenderTo/mitsuhiko_table | 10,100 | 0% | 6,249 | 0% | 0 |  | 267 | 0% |
| Load/mitsuhiko_table_wide | 79 | 0% | 78 | 0% | 0 |  | 1,225 | 0% |
| Render/mitsuhiko_table_wide | 10,181 | 0% | 22,585 | 0% | 0 |  | 294 | 0% |
| RenderSink/mitsuhiko_table_wide | 10,022 | 0% | 1,250 | 0% | 0 |  | 215 | 0% |
| RenderTo/mitsuhiko_table_wide | 10,173 | 0% | 22,656 | 0% | 0 |  | 272 | 0% |
| Nested/new_template | 2,389 | 0% | 1,878 | 0% | 0 |  | 25,803 | 0% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 3 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 61 | 0% | 38 | 0% | 0 |  | 1,494 | 0% |
| Render/prompt_budget | 4,827 | 0% | 541 | 0% | 0 |  | 872 | 0% |
| Nested/shared_globals | 359 | 0% | 114 | 0% | 0 |  | 9,813 | 0% |
| Load/strings | 145 | 0% | 79 | 0% | 0 |  | 3,037 | 0% |
| Render/strings | 438 | 0% | 483 | 0% | 0 |  | 1,595 | 0% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 132 | 0% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 5 | 0% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 2 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | 0% | 3 | 0% | 0 |  | 644 | 0% |
| Render/tera_big_table | 6,686 | 0% | 1,654 | 0% | 0 |  | 70 | 0% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 568 | 0% |
| Render/tera_realistic | 219 | -10.98% | 91 | -3.19% | 0 |  | 1,163 | 0% |
| Load/tera_teams | 21 | 0% | 11 | 0% | 0 |  | 1,120 | 0% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 106 | 0% |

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
