# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (316 so far, latest [66a0055](https://github.com/jinja2cpp/Jinja2Cpp/commit/66a0055401f0c237044987ca2d38d0f43b9a5e9b) on 2026-12-26). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,208 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,577 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,035 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,154 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,676 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,322 | 0% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,689 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,402 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,901 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,246,739 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,267 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,508 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,767 | 0% | -78.50% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,899 | 0% | -57.89% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,821 | 0% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,422 | 0% | -54.93% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,374 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,901 | 0% | -71.92% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,165 | 0% | -79.20% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,801 | 0% | -69.29% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,038 | 0% | -78.94% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,990 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,722 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,094 | 0% | -60.86% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,833 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,474 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,537,763 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 166,199 | 0% |  | 146 | 0% |  | 6,056 | 0% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,167 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 153,050 | 0% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,885 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,636 | 0% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,442 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,411 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,218 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,183 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,736 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,175 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,796 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,917 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,640 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,140,939 | -0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,351 | 0% | -81.29% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 128,960 | 0% | -82.76% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,990 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 805,525 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,054 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,313 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,337 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,394 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,673 | 0% | -83.22% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,822 | 0% | -76.39% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 640,954 | 0% | -74.99% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,843,180 | 0% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,400 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 338,646 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,590 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,898 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,544 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,607 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,937 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 16,426,665 | 0% |  | 30,004 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,612 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,674 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,407 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 453,584 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,542 | 0% | -81.25% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,992,471 | 0% | -59.60% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,920,072 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,992,000 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,127 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,338,048 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,161,854 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,337,412 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 454,982 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,018 | 0% | -68.81% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,228 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,340 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,439 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,819 | 0% | -76.42% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,293 | 0% | -73.86% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,792 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,561 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,953,700 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,665 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,248 | -0.10% |  | 22 | 0% |  | 7,624 | 0% | +3.36% |
| [Load/tera_teams](#loadtera_teams) | 28,211 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,544 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 98 | -4.85% | 65 | -5.80% | 0 |  | 2,087 | -3.33% |
| Render/big_int_radix | 364,206 | 0% | 350,984 | 0% | 0 |  | 4,622 | +15.26% |
| Load/chat_llama | 781 | -1.14% | 781 | 0% | 0 |  | 8,720 | -2.01% |
| Render/chat_llama | 1,181 | +0.25% | 549 | +0.18% | 0 |  | 4,710 | -1.77% |
| Load/chat_mistral | 1,145 | -0.78% | 1,111 | -0.18% | 0 |  | 10,228 | +0.77% |
| Render/chat_mistral | 2,015 | 0% | 617 | -0.80% | 0 |  | 10,890 | -6.49% |
| Load/chat_qwen | 550 | 0% | 662 | +0.30% | 0 |  | 5,470 | -0.24% |
| Render/chat_qwen | 1,058 | -1.86% | 446 | -0.67% | 0 |  | 3,830 | +3.37% |
| Load/config_file | 222 | -1.33% | 198 | -1.00% | 0 |  | 2,970 | -2.04% |
| Render/config_file | 6,415 | +0.61% | 1,667 | -0.66% | 0 |  | 47,372 | -1.96% |
| Load/cycler_methods | 36 | -5.26% | 42 | -2.33% | 0 |  | 1,395 | -4.19% |
| Render/cycler_methods | 68 | 0% | 38 | 0% | 0 |  | 3,795 | -16.04% |
| Load/dict_ops | 35 | +2.94% | 24 | 0% | 0 |  | 1,442 | -2.24% |
| Render/dict_ops | 691 | 0% | 399 | 0% | 0 |  | 758 | -0.79% |
| Load/expressions | 31 | 0% | 34 | 0% | 0 |  | 1,413 | -6.67% |
| Render/expressions | 3 | 0% | 4 | 0% | 0 |  | 320 | -4.48% |
| Load/filters | 101 | +1.00% | 58 | 0% | 0 |  | 2,176 | +5.12% |
| Render/filters | 19 | 0% | 7 | 0% | 0 |  | 702 | -1.40% |
| Load/for_filter_if | 20 | 0% | 17 | 0% | 0 |  | 1,085 | -9.58% |
| Render/for_filter_if | 1,710 | +0.18% | 82 | 0% | 0 |  | 116 | -18.88% |
| Load/for_loop_vars | 23 | 0% | 16 | 0% | 0 |  | 1,168 | -3.47% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 86 | -46.25% |
| Load/for_range | 6 | 0% | 9 | 0% | 0 |  | 802 | -5.09% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 160 | -3.03% |
| Load/hf_deepseek_v31 | 1,006 | -0.40% | 996 | 0% | 0 |  | 7,724 | +1.79% |
| Render/hf_deepseek_v31 | 357 | -0.28% | 92 | +1.10% | 0 |  | 1,523 | +3.11% |
| Load/hf_gpt_oss | 4,789 | -0.29% | 3,432 | -0.15% | 0 |  | 26,576 | -2.75% |
| Render/hf_gpt_oss | 1,291 | -0.31% | 412 | -0.48% | 0 |  | 4,958 | 0% |
| Load/hf_hermes2pro | 1,799 | -0.66% | 1,503 | -0.07% | 0 |  | 12,871 | -0.86% |
| Render/hf_hermes2pro | 815 | +0.25% | 216 | -0.46% | 0 |  | 4,440 | +0.54% |
| Load/hf_mistral_nemo | 1,422 | -0.07% | 1,320 | -0.08% | 0 |  | 11,417 | -0.23% |
| Render/hf_mistral_nemo | 850 | 0% | 247 | -0.40% | 0 |  | 3,820 | -2.33% |
| Load/hf_mistral_small | 1,940 | -0.51% | 1,688 | -0.06% | 0 |  | 12,978 | +0.85% |
| Render/hf_mistral_small | 1,002 | -0.20% | 322 | -0.31% | 0 |  | 3,923 | -0.73% |
| Load/hf_qwen25 | 533 | -1.11% | 636 | -0.16% | 0 |  | 5,512 | -0.14% |
| Render/hf_qwen25 | 387 | -1.02% | 138 | +2.22% | 0 |  | 1,429 | +1.13% |
| Load/hf_qwen3 | 1,493 | -0.53% | 1,282 | -0.31% | 0 |  | 10,434 | -0.89% |
| Render/hf_qwen3 | 685 | +0.29% | 218 | +0.46% | 0 |  | 2,844 | +3.38% |
| Load/hf_smollm3 | 516 | -0.96% | 614 | -0.16% | 0 |  | 5,197 | +1.62% |
| Render/hf_smollm3 | 163 | -1.81% | 27 | 0% | 0 |  | 1,257 | +2.03% |
| Load/html_autoescape | 478 | -0.83% | 543 | +0.18% | 0 |  | 4,539 | -6.10% |
| Render/html_autoescape | 4,688 | +12.37% | 1,440 | +9.26% | 0 |  | 33,670 | -1.45% |
| Load/inheritance | 1 | 0% | 4 | 0% | 0 |  | 715 | -0.69% |
| Render/inheritance | 575 | +0.52% | 113 | 0% | 0 |  | 784 | +0.51% |
| Load/inja_medium_template | 31 | 0% | 21 | 0% | 0 |  | 987 | +0.51% |
| Render/inja_medium_template | 110 | 0% | 317 | 0% | 0 |  | 137 | -14.38% |
| Load/int_arith | 83 | 0% | 77 | -3.75% | 0 |  | 2,309 | -5.83% |
| Render/int_arith | 21 | -19.23% | 14 | -22.22% | 0 |  | 745 | -2.87% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 473 | -7.62% |
| Module/keep_written | 1,148 | 0% | 571 | 0% | 0 |  | 782 | -2.01% |
| Load/large_static | 1,920 | -0.05% | 912 | 0% | 0 |  | 324 | +10.96% |
| Render/large_static | 697 | 0% | 571 | 0% | 0 |  | 6 | +20.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 72 | +1.41% | 69 | +2.99% | 0 |  | 1,853 | -2.16% |
| Render/macros | 750 | -0.13% | 236 | 0% | 0 |  | 3,520 | -13.17% |
| Load/many_tags | 28,263 | +0.02% | 22,796 | +0.01% | 0 |  | 273,600 | -5.65% |
| Render/many_tags | 6,124 | +0.02% | 801 | +0.25% | 0 |  | 42 | -55.79% |
| Load/minijinja_all_elements | 115 | -0.86% | 102 | -0.97% | 0 |  | 2,336 | -2.95% |
| Render/minijinja_all_elements | 410 | 0% | 217 | 0% | 0 |  | 990 | +2.80% |
| Load/minijinja_comparison | 57 | -5.00% | 45 | 0% | 0 |  | 1,637 | -5.16% |
| Render/minijinja_comparison | 54 | 0% | 11 | 0% | 0 |  | 538 | -1.65% |
| Load/minijinja_macro_heavy | 706 | -0.14% | 730 | 0% | 0 |  | 6,415 | -4.71% |
| Render/minijinja_macro_heavy | 866 | +0.12% | 257 | 0% | 0 |  | 3,761 | -0.74% |
| Load/minijinja_map_items | 4 | 0% | 5 | 0% | 0 |  | 811 | -5.48% |
| Render/minijinja_map_items | 57,692 | 0% | 12,557 | 0% | 0 |  | 336 | +13.90% |
| Load/minijinja_string_heavy | 280 | +0.36% | 244 | +0.41% | 0 |  | 3,098 | -7.19% |
| Render/minijinja_string_heavy | 257 | +0.78% | 94 | 0% | 0 |  | 865 | +8.53% |
| Load/minijinja_tuple_ops | 6 | 0% | 7 | 0% | 0 |  | 1,129 | -4.00% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 354 | -4.07% |
| Load/mitsuhiko_table | 36 | -5.26% | 48 | -2.04% | 0 |  | 937 | +0.11% |
| Render/mitsuhiko_table | 10,080 | 0% | 6,317 | 0% | 0 |  | 240 | +12.15% |
| RenderSink/mitsuhiko_table | 9,969 | 0% | 1,180 | 0% | 0 |  | 199 | +13.07% |
| RenderTo/mitsuhiko_table | 10,064 | 0% | 6,247 | 0% | 0 |  | 210 | +5.53% |
| Load/mitsuhiko_table_wide | 87 | +4.82% | 85 | +2.41% | 0 |  | 1,241 | +4.73% |
| Render/mitsuhiko_table_wide | 10,174 | 0% | 22,580 | 0% | 0 |  | 203 | -12.12% |
| RenderSink/mitsuhiko_table_wide | 10,022 | 0% | 1,244 | 0% | 0 |  | 189 | +4.42% |
| RenderTo/mitsuhiko_table_wide | 10,172 | 0% | 22,646 | 0% | 0 |  | 189 | -14.48% |
| Nested/new_template | 2,420 | -0.70% | 1,899 | 0% | 0 |  | 25,614 | +0.25% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 12 | +20.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | -16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 51 | -1.92% | 34 | 0% | 0 |  | 1,480 | -3.27% |
| Render/prompt_budget | 4,825 | -0.02% | 545 | 0% | 0 |  | 813 | +0.49% |
| Nested/shared_globals | 306 | +11.27% | 93 | +10.71% | 0 |  | 10,134 | +2.30% |
| Load/strings | 151 | 0% | 81 | 0% | 0 |  | 3,083 | -0.26% |
| Render/strings | 433 | +0.23% | 482 | +0.42% | 0 |  | 1,609 | -1.05% |
| Load/substitute | 1 | 0% | 5 | 0% | 0 |  | 116 | -21.62% |
| Render/substitute | 2 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| Load/tera_big_table | 1 | 0% | 3 | 0% | 0 |  | 617 | -2.99% |
| Render/tera_big_table | 6,686 | 0% | 1,651 | 0% | 0 |  | 52 | -29.73% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 544 | -5.39% |
| Render/tera_realistic | 223 | -2.19% | 90 | +1.12% | 0 |  | 1,165 | +1.39% |
| Load/tera_teams | 23 | -11.54% | 9 | -10.00% | 0 |  | 1,075 | -7.17% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 102 | +0.99% |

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
