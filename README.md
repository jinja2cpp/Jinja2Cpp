# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (332 so far, latest [c88e792](https://github.com/jinja2cpp/Jinja2Cpp/commit/c88e7928a9a54bb50ee6f42a1e32ba556df86b4d) on 2026-12-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,277 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,904,091 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,121 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 290,440 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 388,146 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 467,908 | -0.02% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 261,896 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,539 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 94,058 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,257,823 | 0% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Load/cycler_methods](#loadcycler_methods) | 43,327 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 617,667 | -0.02% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,827 | 0% | -78.46% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,833 | 0% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,907 | 0% | -78.70% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 407,286 | 0% | -55.05% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,366 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,931 | 0% | -71.88% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,226 | 0% | -79.15% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,539 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,141 | 0% | -78.89% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,998 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,751 | 0% | -77.50% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,107 | 0% | -60.84% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,140 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,349 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,146 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,810 | -0.01% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,763 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,250 | -0.32% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,423 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,577 | -0.01% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 593,030 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,090 | -0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,469 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,144 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,246 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,594 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,905 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,383 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,871 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,142,561 | 0% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Load/inheritance](#loadinheritance) | 21,453 | 0% | -81.20% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,816 | 0% | -82.64% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,093 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 806,240 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,150 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 748,530 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,374 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,405 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,522 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,199 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,905 | 0% | -76.35% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 645,281 | 0% | -74.82% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,839,182 | 0% | -79.99% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,366 | 0% | -65.08% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,584 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,118 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,647 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,974 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,921 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,194 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,963 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,756,077 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,728 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,496 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,454 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 453,603 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,612 | 0% | -81.22% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,998,478 | 0% | -59.55% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,926,083 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,998,007 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,202 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,344,055 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,167,865 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,343,419 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 456,350 | -0.01% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,021 | 0% | -68.78% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 942 | 0% | -86.13% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 645 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 743 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,328 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,677 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 165,276 | -0.02% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,908 | 0% | -76.39% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 543,674 | 0% | -74.08% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,793 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,606 | 0% | -81.78% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,315 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,411 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,596 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,954,308 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,723 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,671 | -0.01% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Load/tera_teams](#loadtera_teams) | 28,250 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,547 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 101 | +2.02% | 64 | 0% | 0 |  | 2,184 | +3.85% |
| Render/big_int_radix | 364,064 | 0% | 350,839 | +0.01% | 0 |  | 3,549 | -3.64% |
| Load/chat_llama | 760 | -1.81% | 768 | -0.39% | 0 |  | 8,785 | +5.68% |
| Render/chat_llama | 1,222 | -1.29% | 541 | -0.37% | 0 |  | 4,564 | +7.62% |
| Load/chat_mistral | 1,165 | -0.26% | 1,125 | -0.18% | 0 |  | 10,107 | +6.31% |
| Render/chat_mistral | 2,072 | +0.10% | 636 | +0.16% | 0 |  | 10,486 | -0.14% |
| Load/chat_qwen | 553 | +0.55% | 666 | +0.15% | 0 |  | 5,588 | +8.04% |
| Render/chat_qwen | 1,103 | +1.29% | 431 | +1.17% | 0 |  | 3,673 | +2.97% |
| Load/config_file | 183 | 0% | 206 | +0.49% | 0 |  | 3,066 | -0.74% |
| Render/config_file | 6,015 | -0.53% | 1,609 | +0.94% | 0 |  | 45,172 | -2.29% |
| Load/cycler_methods | 23 | -4.17% | 30 | -3.23% | 0 |  | 1,558 | +3.25% |
| Render/cycler_methods | 47 | +9.30% | 22 | +4.76% | 0 |  | 6,748 | +43.79% |
| Load/dict_ops | 31 | 0% | 21 | 0% | 0 |  | 1,433 | 0% |
| Render/dict_ops | 687 | +0.15% | 399 | 0% | 0 |  | 795 | +1.66% |
| Load/expressions | 22 | 0% | 17 | -5.56% | 0 |  | 1,456 | +8.33% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 284 | -16.96% |
| Load/filters | 95 | +3.26% | 51 | -1.92% | 0 |  | 1,822 | +15.54% |
| Render/filters | 11 | +10.00% | 3 | 0% | 0 |  | 707 | -4.59% |
| Load/for_filter_if | 12 | 0% | 14 | 0% | 0 |  | 1,138 | -3.89% |
| Render/for_filter_if | 1,709 | -0.12% | 82 | 0% | 0 |  | 148 | -21.69% |
| Load/for_loop_vars | 25 | +4.17% | 15 | 0% | 0 |  | 1,277 | -2.15% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 89 | -28.23% |
| Load/for_range | 2 | 0% | 4 | 0% | 0 |  | 806 | -0.25% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 129 | +17.27% |
| Load/hf_deepseek_v31 | 1,035 | -0.29% | 999 | -0.10% | 0 |  | 7,839 | +7.05% |
| Render/hf_deepseek_v31 | 366 | +2.52% | 82 | +2.50% | 0 |  | 1,339 | +2.61% |
| Load/hf_gpt_oss | 4,739 | -0.06% | 3,423 | -0.20% | 0 |  | 28,314 | +8.82% |
| Render/hf_gpt_oss | 1,274 | +0.16% | 414 | -0.96% | 1 |  | 4,918 | +3.43% |
| Load/hf_hermes2pro | 1,786 | -1.16% | 1,488 | -0.13% | 0 |  | 13,267 | +2.59% |
| Render/hf_hermes2pro | 787 | +0.90% | 218 | -0.46% | 0 |  | 4,414 | +2.15% |
| Load/hf_mistral_nemo | 1,430 | -0.35% | 1,322 | +0.23% | 0 |  | 11,440 | +7.36% |
| Render/hf_mistral_nemo | 848 | 0% | 238 | -0.42% | 0 |  | 3,707 | +0.24% |
| Load/hf_mistral_small | 1,917 | -1.03% | 1,672 | -0.30% | 0 |  | 12,981 | +6.97% |
| Render/hf_mistral_small | 1,032 | +0.78% | 317 | -0.31% | 0 |  | 3,786 | +2.88% |
| Load/hf_qwen25 | 514 | -0.39% | 624 | -0.32% | 0 |  | 5,618 | +7.40% |
| Render/hf_qwen25 | 385 | +1.05% | 143 | 0% | 0 |  | 1,387 | +2.82% |
| Load/hf_qwen3 | 1,476 | -0.67% | 1,286 | -0.08% | 0 |  | 10,975 | +6.75% |
| Render/hf_qwen3 | 707 | +0.71% | 221 | -0.45% | 0 |  | 2,765 | +1.06% |
| Load/hf_smollm3 | 516 | -0.19% | 614 | +0.16% | 0 |  | 5,196 | +5.42% |
| Render/hf_smollm3 | 169 | 0% | 26 | +8.33% | 0 |  | 1,199 | +5.36% |
| Load/html_autoescape | 470 | -0.63% | 542 | -0.18% | 0 |  | 4,941 | +2.60% |
| Render/html_autoescape | 4,025 | +0.02% | 1,179 | -3.12% | 0 |  | 35,131 | -0.63% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 751 | +1.08% |
| Render/inheritance | 587 | -0.34% | 118 | +0.85% | 0 |  | 777 | -2.14% |
| Load/inja_medium_template | 34 | 0% | 22 | +10.00% | 0 |  | 1,023 | +9.88% |
| Render/inja_medium_template | 112 | +0.90% | 319 | 0% | 0 |  | 139 | -14.72% |
| Load/int_arith | 65 | -7.14% | 56 | -5.08% | 0 |  | 2,366 | +7.64% |
| Render/int_arith | 23 | -20.69% | 16 | -15.79% | 0 |  | 763 | +1.60% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 521 | +3.58% |
| Module/keep_written | 1,151 | +0.17% | 561 | 0% | 0 |  | 810 | +4.92% |
| Load/large_static | 1,920 | +0.05% | 909 | 0% | 0 |  | 708 | +173.36% |
| Render/large_static | 697 | 0% | 570 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 72 | -4.00% | 70 | +4.48% | 0 |  | 1,925 | +3.16% |
| Render/macros | 759 | 0% | 218 | 0% | 0 |  | 638 | +2.57% |
| Load/many_tags | 27,825 | +0.03% | 22,742 | +0.04% | 0 |  | 273,264 | -0.22% |
| Render/many_tags | 6,091 | -0.41% | 786 | 0% | 0 |  | 100 | +42.86% |
| Load/minijinja_all_elements | 116 | +2.65% | 103 | +3.00% | 0 |  | 2,407 | -0.37% |
| Render/minijinja_all_elements | 387 | -0.26% | 215 | 0% | 0 |  | 953 | -3.35% |
| Load/minijinja_comparison | 70 | +4.48% | 49 | +4.26% | 0 |  | 1,735 | -1.59% |
| Render/minijinja_comparison | 50 | +8.70% | 9 | 0% | 0 |  | 563 | -1.23% |
| Load/minijinja_macro_heavy | 713 | 0% | 741 | +0.68% | 0 |  | 6,954 | +1.47% |
| Render/minijinja_macro_heavy | 855 | +2.27% | 229 | 0% | 0 |  | 3,599 | -0.08% |
| Load/minijinja_map_items | 6 | 0% | 6 | 0% | 0 |  | 857 | +1.18% |
| Render/minijinja_map_items | 57,657 | 0% | 12,545 | 0% | 0 |  | 214 | -17.05% |
| Load/minijinja_string_heavy | 268 | 0% | 243 | -0.41% | 0 |  | 3,294 | -0.45% |
| Render/minijinja_string_heavy | 257 | +1.58% | 98 | +3.16% | 0 |  | 820 | -9.59% |
| Load/minijinja_tuple_ops | 2 | -33.33% | 4 | 0% | 0 |  | 1,156 | +4.05% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 360 | +10.43% |
| Load/mitsuhiko_table | 32 | +14.29% | 43 | +4.88% | 0 |  | 959 | +3.56% |
| Render/mitsuhiko_table | 10,091 | +0.06% | 6,313 | 0% | 0 |  | 228 | 0% |
| RenderSink/mitsuhiko_table | 9,993 | +0.11% | 1,194 | 0% | 0 |  | 181 | -0.55% |
| RenderTo/mitsuhiko_table | 10,084 | -0.01% | 6,256 | 0% | 0 |  | 206 | -0.96% |
| Load/mitsuhiko_table_wide | 81 | -5.81% | 81 | +2.53% | 0 |  | 1,105 | +5.24% |
| Render/mitsuhiko_table_wide | 10,196 | +0.01% | 22,584 | 0% | 0 |  | 234 | +9.86% |
| RenderSink/mitsuhiko_table_wide | 10,031 | +0.01% | 1,250 | 0% | 0 |  | 189 | +16.67% |
| RenderTo/mitsuhiko_table_wide | 10,180 | +0.01% | 22,660 | 0% | 0 |  | 224 | +16.06% |
| Nested/new_template | 2,392 | -0.33% | 1,928 | +0.52% | 0 |  | 25,782 | +1.30% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 31 | +40.91% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 58 | +1.75% | 36 | -2.70% | 0 |  | 1,471 | -0.81% |
| Render/prompt_budget | 4,831 | -0.04% | 544 | 0% | 0 |  | 1,023 | +26.92% |
| Nested/shared_globals | 336 | +16.67% | 98 | +40.00% | 0 |  | 9,771 | -1.17% |
| Load/strings | 134 | +0.75% | 80 | -2.44% | 0 |  | 3,066 | +3.27% |
| Render/strings | 424 | +0.95% | 476 | -0.42% | 0 |  | 1,636 | +1.74% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 168 | +26.32% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| Load/tera_big_table | 2 | +100.00% | 2 | 0% | 0 |  | 601 | +2.39% |
| Render/tera_big_table | 6,686 | 0% | 1,650 | 0% | 0 |  | 66 | -1.49% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 555 | +0.73% |
| Render/tera_realistic | 234 | +4.00% | 83 | -2.35% | 0 |  | 1,170 | -1.68% |
| Load/tera_teams | 11 | 0% | 6 | 0% | 0 |  | 1,113 | -1.94% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 87 | -28.69% |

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
