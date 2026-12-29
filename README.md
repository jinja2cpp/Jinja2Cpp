# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (331 so far, latest [5fa1e88](https://github.com/jinja2cpp/Jinja2Cpp/commit/5fa1e88338d369d8f380516cfb3cbbd4d663b61d) on 2026-12-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,277 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,904,431 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,109 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 290,440 | -0.02% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 388,134 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 467,992 | +0.10% |  | 335 | 0% |  | 9,928 | -0.16% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 261,896 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,539 | +0.13% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 94,058 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,257,835 | +0.57% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Load/cycler_methods](#loadcycler_methods) | 43,327 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 617,774 | +0.19% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,827 | 0% | -78.46% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,833 | 0% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,907 | 0% | -78.70% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 407,286 | 0% | -55.05% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,366 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,931 | +0.03% | -71.88% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,226 | 0% | -79.15% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,539 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,141 | 0% | -78.89% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,998 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,751 | 0% | -77.50% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,107 | +0.02% | -60.84% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,140 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,349 | +0.03% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,134 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,822 | +0.05% |  | 146 | 0% |  | 6,088 | +0.53% | +23.34% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,763 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,741 | -0.06% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,411 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,591 | +0.14% |  | 105 | 0% |  | 4,144 | +0.39% | 0% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 593,024 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,104 | +0.02% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,469 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,144 | +0.01% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,240 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,594 | -0.04% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,905 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,383 | -0.01% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,871 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,142,567 | +0.33% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Load/inheritance](#loadinheritance) | 21,453 | 0% | -81.20% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,816 | +0.47% | -82.64% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,093 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 806,240 | -0.01% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,150 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 748,530 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,374 | +0.44% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,405 | +0.11% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,522 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | +0.03% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,199 | +0.06% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | +0.04% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,905 | 0% | -76.35% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 645,284 | +0.19% | -74.82% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,839,182 | 0% | -79.99% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,366 | 0% | -65.08% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,584 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,118 | +0.01% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,647 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,974 | +0.08% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,921 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,200 | +0.09% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,963 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,756,077 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,728 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,496 | +0.02% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,454 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 453,603 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,612 | 0% | -81.22% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,998,478 | -0.02% | -59.55% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,926,083 | -0.02% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,998,007 | -0.02% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,202 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,344,055 | -0.02% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,167,865 | -0.02% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,343,419 | -0.02% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 456,383 | +0.09% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,021 | 0% | -68.78% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 942 | +0.75% | -86.13% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 645 | +1.10% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 743 | +0.95% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,328 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,677 | +0.03% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 165,309 | +0.30% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,908 | 0% | -76.39% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 543,674 | 0% | -74.08% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,793 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,606 | +0.44% | -81.78% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,315 | +0.54% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,411 | +0.50% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,596 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,954,308 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,723 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,677 | +0.32% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Load/tera_teams](#loadtera_teams) | 28,250 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,547 | +0.06% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 99 | 0% | 64 | 0% | 0 |  | 2,103 | +4.16% |
| Render/big_int_radix | 364,063 | -0.02% | 350,819 | -0.01% | 0 |  | 3,683 | -6.14% |
| Load/chat_llama | 774 | 0% | 771 | +0.13% | 0 |  | 8,313 | +3.09% |
| Render/chat_llama | 1,238 | +2.15% | 543 | +0.56% | 0 |  | 4,241 | -5.78% |
| Load/chat_mistral | 1,168 | +0.09% | 1,127 | 0% | 0 |  | 9,507 | +4.69% |
| Render/chat_mistral | 2,070 | +2.27% | 635 | +3.59% | 0 |  | 10,501 | -1.50% |
| Load/chat_qwen | 550 | +0.18% | 665 | 0% | 0 |  | 5,172 | +8.18% |
| Render/chat_qwen | 1,089 | +2.54% | 426 | -0.47% | 0 |  | 3,567 | -7.52% |
| Load/config_file | 183 | 0% | 205 | 0% | 0 |  | 3,089 | +12.12% |
| Render/config_file | 6,047 | +2.70% | 1,594 | +0.95% | 0 |  | 46,231 | -5.34% |
| Load/cycler_methods | 24 | 0% | 31 | 0% | 0 |  | 1,509 | +18.54% |
| Render/cycler_methods | 43 | -23.21% | 21 | -8.70% | 0 |  | 4,693 | -12.08% |
| Load/dict_ops | 31 | 0% | 21 | 0% | 0 |  | 1,433 | +1.56% |
| Render/dict_ops | 686 | +0.29% | 399 | +1.79% | 0 |  | 782 | -1.76% |
| Load/expressions | 22 | 0% | 18 | 0% | 0 |  | 1,344 | -1.75% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 342 | +2.40% |
| Load/filters | 92 | 0% | 52 | 0% | 0 |  | 1,577 | -8.21% |
| Render/filters | 10 | -41.18% | 3 | -40.00% | 0 |  | 741 | +2.35% |
| Load/for_filter_if | 12 | 0% | 14 | 0% | 0 |  | 1,184 | +13.85% |
| Render/for_filter_if | 1,711 | 0% | 82 | +3.80% | 0 |  | 189 | +25.17% |
| Load/for_loop_vars | 24 | 0% | 15 | 0% | 0 |  | 1,305 | +20.39% |
| Render/for_loop_vars | 3 | -25.00% | 1 | 0% | 0 |  | 124 | +19.23% |
| Load/for_range | 2 | 0% | 4 | 0% | 0 |  | 808 | +3.59% |
| Render/for_range | 2 | +100.00% | 0 |  | 0 |  | 110 | -29.03% |
| Load/hf_deepseek_v31 | 1,038 | 0% | 1,000 | 0% | 0 |  | 7,323 | +7.19% |
| Render/hf_deepseek_v31 | 357 | +2.88% | 80 | -2.44% | 0 |  | 1,305 | -2.90% |
| Load/hf_gpt_oss | 4,742 | +0.04% | 3,430 | -0.03% | 0 |  | 26,020 | +12.89% |
| Render/hf_gpt_oss | 1,272 | +1.84% | 418 | +1.21% | 0 |  | 4,755 | -3.33% |
| Load/hf_hermes2pro | 1,807 | -0.28% | 1,490 | +0.07% | 0 |  | 12,932 | +13.74% |
| Render/hf_hermes2pro | 780 | +0.78% | 219 | +3.79% | 0 |  | 4,321 | -2.08% |
| Load/hf_mistral_nemo | 1,435 | -0.07% | 1,319 | 0% | 0 |  | 10,656 | +4.32% |
| Render/hf_mistral_nemo | 848 | -0.12% | 239 | -1.65% | 0 |  | 3,698 | -0.40% |
| Load/hf_mistral_small | 1,937 | 0% | 1,677 | +0.06% | 0 |  | 12,135 | +3.07% |
| Render/hf_mistral_small | 1,024 | +0.39% | 318 | 0% | 0 |  | 3,680 | -1.89% |
| Load/hf_qwen25 | 516 | +0.19% | 626 | -0.16% | 0 |  | 5,231 | +8.15% |
| Render/hf_qwen25 | 381 | +0.26% | 143 | +0.70% | 0 |  | 1,349 | -2.60% |
| Load/hf_qwen3 | 1,486 | -0.20% | 1,287 | 0% | 0 |  | 10,281 | +8.92% |
| Render/hf_qwen3 | 702 | +2.03% | 222 | 0% | 0 |  | 2,736 | -1.69% |
| Load/hf_smollm3 | 517 | +0.19% | 613 | 0% | 0 |  | 4,929 | +13.60% |
| Render/hf_smollm3 | 169 | +1.81% | 24 | -4.00% | 0 |  | 1,138 | -6.03% |
| Load/html_autoescape | 473 | -0.42% | 543 | 0% | 0 |  | 4,816 | +22.79% |
| Render/html_autoescape | 4,024 | +8.06% | 1,217 | -4.92% | 0 |  | 35,355 | +1.91% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 743 | +5.09% |
| Render/inheritance | 589 | +1.90% | 117 | 0% | 0 |  | 794 | -3.99% |
| Load/inja_medium_template | 34 | 0% | 20 | 0% | 0 |  | 931 | +6.28% |
| Render/inja_medium_template | 111 | -0.89% | 319 | -2.45% | 0 |  | 163 | +3.16% |
| Load/int_arith | 70 | 0% | 59 | 0% | 0 |  | 2,198 | +1.76% |
| Render/int_arith | 29 | -12.12% | 19 | -5.00% | 0 |  | 751 | -3.96% |
| Module/keep | 3 | 0% | 3 | +50.00% | 0 |  | 503 | +4.57% |
| Module/keep_written | 1,149 | -0.09% | 561 | -0.53% | 0 |  | 772 | -3.38% |
| Load/large_static | 1,919 | 0% | 909 | 0% | 0 |  | 259 | -5.82% |
| Render/large_static | 697 | 0% | 570 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 4 | 0% |
| Load/macros | 75 | +1.35% | 67 | +3.08% | 0 |  | 1,866 | +5.36% |
| Render/macros | 759 | +1.07% | 218 | -8.40% | 0 |  | 622 | -84.68% |
| Load/many_tags | 27,818 | 0% | 22,734 | 0% | 0 |  | 273,856 | +9.93% |
| Render/many_tags | 6,116 | +0.07% | 786 | 0% | 0 |  | 70 | -17.65% |
| Load/minijinja_all_elements | 113 | 0% | 100 | 0% | 0 |  | 2,416 | +7.14% |
| Render/minijinja_all_elements | 388 | 0% | 215 | -1.83% | 0 |  | 986 | -0.60% |
| Load/minijinja_comparison | 67 | 0% | 47 | 0% | 0 |  | 1,763 | +10.46% |
| Render/minijinja_comparison | 46 | +6.98% | 9 | +12.50% | 0 |  | 570 | -2.40% |
| Load/minijinja_macro_heavy | 713 | 0% | 736 | +0.14% | 0 |  | 6,853 | +19.70% |
| Render/minijinja_macro_heavy | 836 | +3.34% | 229 | -2.97% | 0 |  | 3,602 | -4.46% |
| Load/minijinja_map_items | 6 | 0% | 6 | 0% | 0 |  | 847 | +1.93% |
| Render/minijinja_map_items | 57,657 | +0.01% | 12,545 | -0.01% | 0 |  | 258 | +13.66% |
| Load/minijinja_string_heavy | 268 | -0.74% | 244 | -0.41% | 0 |  | 3,309 | +15.66% |
| Render/minijinja_string_heavy | 253 | -1.94% | 95 | -2.06% | 0 |  | 907 | +3.42% |
| Load/minijinja_tuple_ops | 3 | 0% | 4 | 0% | 0 |  | 1,111 | +4.81% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 326 | -9.70% |
| Load/mitsuhiko_table | 28 | 0% | 41 | 0% | 0 |  | 926 | +8.30% |
| Render/mitsuhiko_table | 10,085 | -0.07% | 6,313 | +0.02% | 0 |  | 228 | -9.88% |
| RenderSink/mitsuhiko_table | 9,982 | -0.18% | 1,194 | +1.10% | 0 |  | 182 | -15.35% |
| RenderTo/mitsuhiko_table | 10,085 | -0.08% | 6,256 | +0.08% | 0 |  | 208 | -6.73% |
| Load/mitsuhiko_table_wide | 86 | +1.18% | 79 | 0% | 0 |  | 1,050 | -2.87% |
| Render/mitsuhiko_table_wide | 10,195 | +0.09% | 22,584 | 0% | 0 |  | 213 | -20.82% |
| RenderSink/mitsuhiko_table_wide | 10,030 | -0.08% | 1,250 | -0.24% | 0 |  | 162 | -28.95% |
| RenderTo/mitsuhiko_table_wide | 10,179 | +0.07% | 22,660 | 0% | 0 |  | 193 | -23.41% |
| Nested/new_template | 2,400 | +1.65% | 1,918 | -2.64% | 0 |  | 25,452 | -0.84% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 22 | -18.52% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 57 | 0% | 37 | 0% | 0 |  | 1,483 | +3.56% |
| Render/prompt_budget | 4,833 | +0.12% | 544 | +0.37% | 0 |  | 806 | -10.64% |
| Nested/shared_globals | 288 | +32.72% | 70 | -27.08% | 0 |  | 9,887 | -3.28% |
| Load/strings | 133 | 0% | 82 | 0% | 0 |  | 2,969 | -0.03% |
| Render/strings | 420 | +0.24% | 478 | +1.06% | 0 |  | 1,608 | -1.59% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 133 | +10.83% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| Load/tera_big_table | 1 | 0% | 2 | 0% | 0 |  | 587 | +2.44% |
| Render/tera_big_table | 6,686 | +0.01% | 1,650 | +0.18% | 0 |  | 67 | -30.21% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 551 | +5.35% |
| Render/tera_realistic | 225 | -5.46% | 85 | -4.49% | 0 |  | 1,190 | -2.30% |
| Load/tera_teams | 11 | 0% | 6 | 0% | 0 |  | 1,135 | +9.56% |
| Render/tera_teams | 3 | -25.00% | 1 | 0% | 0 |  | 122 | +6.09% |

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
