# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (330 so far, latest [faeec09](https://github.com/jinja2cpp/Jinja2Cpp/commit/faeec09e92ebd82090be486ad534b78dc4e01aac) on 2026-12-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,277 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,905,013 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,121 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 290,496 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 388,146 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 467,535 | 0% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,896 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,198 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 94,058 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,250,760 | 0% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Load/cycler_methods](#loadcycler_methods) | 43,327 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,628 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,827 | 0% | -78.46% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,838 | 0% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,907 | 0% | -78.70% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 407,277 | 0% | -55.05% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,366 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,924 | 0% | -71.89% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,226 | 0% | -79.15% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,527 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,141 | 0% | -78.89% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,992 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,751 | 0% | -77.50% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,098 | 0% | -60.85% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,140 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,322 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,146 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,735 | 0% |  | 146 | 0% |  | 6,056 | 0% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,763 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,833 | 0% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,423 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,400 | 0% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 593,030 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,082 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,469 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,134 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,246 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,644 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,905 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,391 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,871 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,138,822 | +0.01% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Load/inheritance](#loadinheritance) | 21,453 | 0% | -81.20% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,208 | 0% | -82.72% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,093 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 806,344 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,150 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 748,515 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,342 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,373 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,522 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,005 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,192 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,520 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,905 | 0% | -76.35% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 644,061 | 0% | -74.87% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,839,182 | 0% | -79.99% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,359 | 0% | -65.08% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,584 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,099 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,647 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,952 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,921 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,067 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,963 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,756,070 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,728 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,480 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,454 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 453,594 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,612 | 0% | -81.22% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,999,473 | 0% | -59.54% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,927,078 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,999,002 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,202 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,345,050 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,168,860 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,344,414 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 455,962 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,021 | 0% | -68.78% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 935 | 0% | -86.24% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 638 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 736 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,328 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,288 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,815 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,908 | 0% | -76.39% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 543,654 | 0% | -74.08% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,793 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,599 | 0% | -81.86% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,308 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,404 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,596 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,954,402 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,723 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,539 | +0.10% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Load/tera_teams](#loadtera_teams) | 28,250 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,541 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 99 | 0% | 64 | 0% | 0 |  | 2,019 | +0.75% |
| Render/big_int_radix | 364,134 | 0% | 350,863 | 0% | 0 |  | 3,924 | -1.23% |
| Load/chat_llama | 774 | 0% | 770 | 0% | 0 |  | 8,064 | +1.88% |
| Render/chat_llama | 1,212 | 0% | 540 | 0% | 0 |  | 4,501 | -0.51% |
| Load/chat_mistral | 1,167 | 0% | 1,127 | 0% | 0 |  | 9,081 | -0.19% |
| Render/chat_mistral | 2,024 | +0.05% | 613 | 0% | 0 |  | 10,661 | -1.13% |
| Load/chat_qwen | 549 | 0% | 665 | 0% | 0 |  | 4,781 | -0.19% |
| Render/chat_qwen | 1,062 | 0% | 428 | 0% | 0 |  | 3,857 | -0.98% |
| Load/config_file | 183 | 0% | 205 | 0% | 0 |  | 2,755 | -0.72% |
| Render/config_file | 5,888 | +0.44% | 1,579 | +0.64% | 0 |  | 48,838 | -1.20% |
| Load/cycler_methods | 24 | 0% | 31 | 0% | 0 |  | 1,273 | -1.39% |
| Render/cycler_methods | 56 | 0% | 23 | 0% | 0 |  | 5,338 | -13.06% |
| Load/dict_ops | 31 | 0% | 21 | 0% | 0 |  | 1,411 | +1.80% |
| Render/dict_ops | 684 | 0% | 392 | 0% | 0 |  | 796 | -0.75% |
| Load/expressions | 22 | 0% | 18 | 0% | 0 |  | 1,368 | +0.15% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 334 | +2.45% |
| Load/filters | 92 | 0% | 52 | 0% | 0 |  | 1,718 | +0.76% |
| Render/filters | 17 | 0% | 5 | 0% | 0 |  | 724 | -1.09% |
| Load/for_filter_if | 12 | 0% | 14 | 0% | 0 |  | 1,040 | -1.52% |
| Render/for_filter_if | 1,711 | 0% | 79 | 0% | 0 |  | 151 | +9.42% |
| Load/for_loop_vars | 24 | 0% | 15 | 0% | 0 |  | 1,084 | -0.18% |
| Render/for_loop_vars | 4 | +33.33% | 1 | 0% | 0 |  | 104 | -1.89% |
| Load/for_range | 2 | 0% | 4 | 0% | 0 |  | 780 | +1.30% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 155 | +6.90% |
| Load/hf_deepseek_v31 | 1,038 | 0% | 1,000 | 0% | 0 |  | 6,832 | -1.00% |
| Render/hf_deepseek_v31 | 347 | 0% | 82 | 0% | 0 |  | 1,344 | -2.33% |
| Load/hf_gpt_oss | 4,740 | 0% | 3,431 | 0% | 0 |  | 23,050 | -1.24% |
| Render/hf_gpt_oss | 1,249 | 0% | 413 | 0% | 0 |  | 4,919 | -0.61% |
| Load/hf_hermes2pro | 1,812 | +0.06% | 1,489 | 0% | 0 |  | 11,370 | -0.17% |
| Render/hf_hermes2pro | 774 | 0% | 211 | 0% | 0 |  | 4,413 | -1.39% |
| Load/hf_mistral_nemo | 1,436 | 0% | 1,319 | 0% | 0 |  | 10,215 | -0.85% |
| Render/hf_mistral_nemo | 849 | 0% | 243 | 0% | 0 |  | 3,713 | -1.07% |
| Load/hf_mistral_small | 1,937 | 0% | 1,676 | 0% | 0 |  | 11,773 | +0.54% |
| Render/hf_mistral_small | 1,020 | 0% | 318 | 0% | 0 |  | 3,751 | -0.37% |
| Load/hf_qwen25 | 515 | 0% | 627 | 0% | 0 |  | 4,837 | -0.17% |
| Render/hf_qwen25 | 380 | 0% | 142 | 0% | 0 |  | 1,385 | -0.43% |
| Load/hf_qwen3 | 1,489 | 0% | 1,287 | 0% | 0 |  | 9,439 | -1.04% |
| Render/hf_qwen3 | 688 | 0% | 222 | 0% | 0 |  | 2,783 | -1.83% |
| Load/hf_smollm3 | 516 | 0% | 613 | 0% | 0 |  | 4,339 | -2.97% |
| Render/hf_smollm3 | 166 | 0% | 25 | 0% | 0 |  | 1,211 | -2.73% |
| Load/html_autoescape | 475 | +0.42% | 543 | 0% | 0 |  | 3,922 | +0.20% |
| Render/html_autoescape | 3,724 | -9.90% | 1,280 | +6.49% | 0 |  | 34,691 | -0.86% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 707 | -1.12% |
| Render/inheritance | 578 | -0.34% | 117 | -0.85% | 0 |  | 827 | +0.61% |
| Load/inja_medium_template | 34 | 0% | 20 | 0% | 0 |  | 876 | +2.22% |
| Render/inja_medium_template | 112 | 0% | 327 | 0% | 0 |  | 158 | +3.27% |
| Load/int_arith | 70 | 0% | 59 | 0% | 0 |  | 2,160 | -1.82% |
| Render/int_arith | 33 | 0% | 20 | 0% | 0 |  | 782 | +1.30% |
| Module/keep | 3 | 0% | 2 | 0% | 0 |  | 481 | -1.64% |
| Module/keep_written | 1,150 | 0% | 564 | 0% | 0 |  | 799 | +1.01% |
| Load/large_static | 1,919 | 0% | 909 | 0% | 0 |  | 275 | -1.79% |
| Render/large_static | 697 | 0% | 570 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 4 | 0% |
| Load/macros | 74 | 0% | 65 | 0% | 0 |  | 1,771 | +0.23% |
| Render/macros | 751 | 0% | 238 | 0% | 0 |  | 4,059 | +31.32% |
| Load/many_tags | 27,818 | 0% | 22,734 | 0% | 0 |  | 249,110 | +1.36% |
| Render/many_tags | 6,112 | 0% | 786 | 0% | 0 |  | 85 | +23.19% |
| Load/minijinja_all_elements | 113 | 0% | 100 | 0% | 0 |  | 2,255 | -0.88% |
| Render/minijinja_all_elements | 388 | 0% | 219 | 0% | 0 |  | 992 | -0.90% |
| Load/minijinja_comparison | 67 | 0% | 47 | 0% | 0 |  | 1,596 | +1.66% |
| Render/minijinja_comparison | 43 | 0% | 8 | 0% | 0 |  | 584 | +0.52% |
| Load/minijinja_macro_heavy | 713 | 0% | 735 | 0% | 0 |  | 5,725 | +0.25% |
| Render/minijinja_macro_heavy | 809 | 0% | 236 | 0% | 0 |  | 3,770 | +1.67% |
| Load/minijinja_map_items | 6 | 0% | 6 | 0% | 0 |  | 831 | +0.48% |
| Render/minijinja_map_items | 57,654 | 0% | 12,546 | 0% | 0 |  | 227 | +6.07% |
| Load/minijinja_string_heavy | 270 | 0% | 245 | 0% | 0 |  | 2,861 | +0.03% |
| Render/minijinja_string_heavy | 258 | 0% | 97 | 0% | 0 |  | 877 | +0.23% |
| Load/minijinja_tuple_ops | 3 | 0% | 4 | 0% | 0 |  | 1,060 | -0.38% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 361 | -1.37% |
| Load/mitsuhiko_table | 28 | 0% | 41 | 0% | 0 |  | 855 | +0.23% |
| Render/mitsuhiko_table | 10,092 | 0% | 6,312 | 0% | 0 |  | 253 | +1.20% |
| RenderSink/mitsuhiko_table | 10,000 | 0% | 1,181 | 0% | 0 |  | 215 | -1.83% |
| RenderTo/mitsuhiko_table | 10,093 | 0% | 6,251 | 0% | 0 |  | 223 | -2.19% |
| Load/mitsuhiko_table_wide | 85 | 0% | 79 | 0% | 0 |  | 1,081 | +2.37% |
| Render/mitsuhiko_table_wide | 10,186 | 0% | 22,584 | 0% | 0 |  | 269 | 0% |
| RenderSink/mitsuhiko_table_wide | 10,038 | 0% | 1,253 | 0% | 0 |  | 228 | -0.87% |
| RenderTo/mitsuhiko_table_wide | 10,172 | 0% | 22,661 | 0% | 0 |  | 252 | -1.18% |
| Nested/new_template | 2,361 | 0% | 1,970 | 0% | 0 |  | 25,667 | +0.82% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 27 | +3.85% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 57 | 0% | 37 | 0% | 0 |  | 1,432 | 0% |
| Render/prompt_budget | 4,827 | 0% | 542 | 0% | 0 |  | 902 | +15.20% |
| Nested/shared_globals | 217 | 0% | 96 | 0% | 0 |  | 10,222 | +0.26% |
| Load/strings | 133 | 0% | 82 | 0% | 0 |  | 2,970 | +0.75% |
| Render/strings | 419 | 0% | 473 | 0% | 0 |  | 1,634 | -0.79% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 120 | +15.38% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| Load/tera_big_table | 1 | 0% | 2 | 0% | 0 |  | 573 | +1.24% |
| Render/tera_big_table | 6,685 | 0% | 1,647 | 0% | 0 |  | 96 | +17.07% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 523 | -2.24% |
| Render/tera_realistic | 238 | +11.74% | 89 | +3.49% | 0 |  | 1,218 | +0.83% |
| Load/tera_teams | 11 | 0% | 6 | 0% | 0 |  | 1,036 | -0.10% |
| Render/tera_teams | 4 | 0% | 1 | 0% | 0 |  | 115 | 0% |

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
