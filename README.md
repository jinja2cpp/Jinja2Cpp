# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (325 so far, latest [4cd0466](https://github.com/jinja2cpp/Jinja2Cpp/commit/4cd0466acc7ac6849246e3d1607c8757f72cc0cc) on 2026-12-27). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,231 | +0.06% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,905,153 | +0.22% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,030 | +0.02% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 290,472 | -0.37% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,688 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,145 | -0.21% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,676 | +0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,116 | -0.28% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,976 | +0.07% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,250,400 | -0.08% |  | 882 | 0% |  | 26,104 | 0% | +9.64% |
| [Load/cycler_methods](#loadcycler_methods) | 43,258 | -0.02% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,418 | -0.02% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,774 | 0% | -78.50% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,844 | 0% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,857 | +0.05% | -78.73% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 407,283 | -0.28% | -55.05% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,359 | +0.01% | -75.46% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,939 | +0.18% | -71.87% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,166 | 0% | -79.20% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,533 | -0.05% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,037 | 0% | -78.95% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,998 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,724 | 0% | -77.55% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,104 | 0% | -60.85% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,822 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,315 | -0.24% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,537,665 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,917 | -0.24% |  | 146 | 0% |  | 6,056 | 0% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,159 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,760 | -0.29% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,891 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,540 | -0.22% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,540 | +0.02% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,236 | -0.19% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,205 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,123 | -0.24% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,752 | +0.01% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,911 | -0.36% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,797 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,375 | -0.89% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,702 | +0.04% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,138,621 | -0.28% |  | 674 | 0% |  | 46,368 | 0% | +14.82% |
| [Load/inheritance](#loadinheritance) | 21,363 | 0% | -81.28% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,132 | 0% | -82.73% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,000 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 806,288 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,051 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 762,315 | +0.26% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,373 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,424 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,618 | 0% | -83.23% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,011 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,198 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,526 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,854 | +0.08% | -76.37% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 643,358 | 0% | -74.90% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,844,075 | +0.02% | -79.97% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,365 | +0.04% | -65.08% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,418 | +0.02% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,062 | -4.37% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,610 | +0.03% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,964 | +0.15% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,541 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,095 | -0.63% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,938 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 7,006,084 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,594 | -0.02% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,531 | -0.19% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,408 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 452,400 | -0.04% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,556 | 0% | -81.24% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,999,479 | 0% | -59.54% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,927,084 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,999,008 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,146 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,345,056 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,168,866 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,344,420 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 455,548 | -0.01% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,013 | 0% | -68.86% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 941 | 0% | -86.15% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 644 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 742 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,228 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,294 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,971 | -0.04% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,841 | +0.02% | -76.41% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,297 | +0.01% | -73.86% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,785 | 0% | -77.27% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,314 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,571 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,954,408 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,668 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,525 | 0% |  | 22 | 0% |  | 7,640 | 0% | +3.58% |
| [Load/tera_teams](#loadtera_teams) | 28,210 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,547 | -0.04% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 108 | +5.88% | 68 | -2.86% | 0 |  | 2,057 | -2.14% |
| Render/big_int_radix | 364,004 | -0.09% | 350,889 | -0.05% | 0 |  | 4,388 | -5.21% |
| Load/chat_llama | 791 | +0.76% | 781 | +0.77% | 0 |  | 8,615 | +2.63% |
| Render/chat_llama | 1,222 | +0.99% | 547 | -1.08% | 0 |  | 4,358 | -4.09% |
| Load/chat_mistral | 1,153 | +1.95% | 1,115 | +1.27% | 0 |  | 9,982 | +2.80% |
| Render/chat_mistral | 2,064 | -2.13% | 641 | -0.77% | 0 |  | 10,521 | -0.78% |
| Load/chat_qwen | 544 | -1.98% | 659 | -0.45% | 0 |  | 5,341 | +2.49% |
| Render/chat_qwen | 1,057 | -4.17% | 429 | -4.45% | 0 |  | 3,611 | +0.11% |
| Load/config_file | 195 | -10.96% | 201 | +1.52% | 0 |  | 2,999 | -1.51% |
| Render/config_file | 6,270 | -4.68% | 1,685 | -6.13% | 0 |  | 48,259 | +2.28% |
| Load/cycler_methods | 28 | -9.68% | 41 | +5.13% | 0 |  | 1,455 | -5.40% |
| Render/cycler_methods | 55 | -12.70% | 27 | -35.71% | 0 |  | 4,330 | -7.32% |
| Load/dict_ops | 37 | -2.63% | 22 | -18.52% | 0 |  | 1,426 | -2.60% |
| Render/dict_ops | 683 | -1.30% | 393 | -1.50% | 0 |  | 815 | +2.52% |
| Load/expressions | 27 | +3.85% | 31 | 0% | 0 |  | 1,377 | -2.55% |
| Render/expressions | 3 | 0% | 2 | +100.00% | 0 |  | 328 | -0.91% |
| Load/filters | 101 | +3.06% | 57 | -5.00% | 0 |  | 1,649 | -9.40% |
| Render/filters | 24 | +20.00% | 8 | +33.33% | 0 |  | 742 | +1.23% |
| Load/for_filter_if | 6 | -64.71% | 7 | -50.00% | 0 |  | 1,205 | +2.82% |
| Render/for_filter_if | 1,705 | -0.47% | 83 | -2.35% | 0 |  | 130 | -9.72% |
| Load/for_loop_vars | 16 | -23.81% | 12 | 0% | 0 |  | 1,208 | -1.55% |
| Render/for_loop_vars | 3 | -62.50% | 1 | 0% | 0 |  | 117 | +23.16% |
| Load/for_range | 2 | -50.00% | 5 | -37.50% | 0 |  | 823 | +0.37% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 162 | +10.96% |
| Load/hf_deepseek_v31 | 1,002 | -1.28% | 993 | +0.10% | 0 |  | 7,276 | -3.14% |
| Render/hf_deepseek_v31 | 351 | -1.40% | 84 | -1.18% | 0 |  | 1,378 | -5.81% |
| Load/hf_gpt_oss | 4,808 | -0.06% | 3,425 | +0.06% | 0 |  | 25,412 | -2.45% |
| Render/hf_gpt_oss | 1,272 | -0.78% | 413 | -0.96% | 0 |  | 4,887 | -1.69% |
| Load/hf_hermes2pro | 1,786 | -1.92% | 1,493 | -0.60% | 0 |  | 12,810 | +2.50% |
| Render/hf_hermes2pro | 782 | -0.64% | 210 | -4.55% | 0 |  | 4,371 | -1.69% |
| Load/hf_mistral_nemo | 1,443 | +1.62% | 1,313 | +0.92% | 0 |  | 11,105 | +1.60% |
| Render/hf_mistral_nemo | 845 | +0.24% | 244 | -2.79% | 0 |  | 3,669 | -2.52% |
| Load/hf_mistral_small | 1,951 | -0.05% | 1,699 | +0.59% | 0 |  | 12,647 | +0.17% |
| Render/hf_mistral_small | 1,020 | -0.49% | 320 | -3.61% | 0 |  | 3,725 | -3.50% |
| Load/hf_qwen25 | 546 | +0.92% | 635 | +0.16% | 0 |  | 5,380 | +2.97% |
| Render/hf_qwen25 | 385 | -1.28% | 135 | -1.46% | 0 |  | 1,403 | +2.63% |
| Load/hf_qwen3 | 1,510 | +0.33% | 1,277 | -0.78% | 0 |  | 10,588 | +3.75% |
| Render/hf_qwen3 | 686 | -2.28% | 222 | -0.89% | 0 |  | 2,750 | -2.03% |
| Load/hf_smollm3 | 522 | -0.38% | 614 | +0.16% | 0 |  | 4,921 | +0.94% |
| Render/hf_smollm3 | 173 | -8.95% | 29 | -6.45% | 0 |  | 1,074 | -8.52% |
| Load/html_autoescape | 452 | -3.42% | 539 | -0.55% | 0 |  | 4,400 | -5.90% |
| Render/html_autoescape | 3,887 | -24.19% | 1,291 | -22.23% | 0 |  | 34,855 | +1.76% |
| Load/inheritance | 2 | 0% | 4 | +33.33% | 0 |  | 741 | -0.67% |
| Render/inheritance | 576 | +0.88% | 114 | -2.56% | 0 |  | 830 | +2.34% |
| Load/inja_medium_template | 26 | -21.21% | 21 | +5.00% | 0 |  | 955 | -0.62% |
| Render/inja_medium_template | 108 | -3.57% | 312 | -1.27% | 0 |  | 135 | -4.93% |
| Load/int_arith | 71 | -6.58% | 71 | +5.97% | 0 |  | 2,297 | +1.73% |
| Render/int_arith | 24 | -17.24% | 21 | +5.00% | 0 |  | 765 | -5.09% |
| Module/keep | 3 | 0% | 2 | 0% | 0 |  | 507 | +2.22% |
| Module/keep_written | 1,152 | -0.09% | 564 | 0% | 0 |  | 796 | +1.14% |
| Load/large_static | 1,915 | -0.16% | 912 | 0% | 0 |  | 246 | -50.70% |
| Render/large_static | 695 | -0.14% | 571 | -0.17% | 0 |  | 4 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | +50.00% |
| RenderTo/large_static | 676 | 0% | 577 | -0.17% | 0 |  | 3 | -25.00% |
| Load/macros | 68 | 0% | 62 | +5.08% | 0 |  | 1,820 | -3.55% |
| Render/macros | 760 | +0.53% | 238 | 0% | 0 |  | 2,564 | -32.35% |
| Load/many_tags | 28,060 | -1.50% | 22,808 | -0.21% | 0 |  | 259,490 | -0.11% |
| Render/many_tags | 6,104 | -0.38% | 800 | +0.38% | 0 |  | 81 | +22.73% |
| Load/minijinja_all_elements | 109 | -6.84% | 99 | +4.21% | 0 |  | 2,333 | -0.93% |
| Render/minijinja_all_elements | 404 | +0.50% | 224 | +2.75% | 0 |  | 1,009 | +1.92% |
| Load/minijinja_comparison | 53 | -1.85% | 42 | 0% | 0 |  | 1,721 | +2.32% |
| Render/minijinja_comparison | 40 | -31.03% | 6 | -25.00% | 0 |  | 602 | +0.84% |
| Load/minijinja_macro_heavy | 701 | +0.14% | 730 | +0.55% | 0 |  | 6,232 | -7.15% |
| Render/minijinja_macro_heavy | 854 | -2.84% | 249 | -6.04% | 0 |  | 3,771 | -0.08% |
| Load/minijinja_map_items | 7 | +75.00% | 6 | +20.00% | 0 |  | 878 | -0.23% |
| Render/minijinja_map_items | 57,653 | 0% | 12,552 | +0.02% | 0 |  | 255 | +14.35% |
| Load/minijinja_string_heavy | 269 | -3.58% | 239 | +0.42% | 0 |  | 3,158 | -0.06% |
| Render/minijinja_string_heavy | 250 | -3.10% | 96 | 0% | 0 |  | 919 | -4.57% |
| Load/minijinja_tuple_ops | 4 | +100.00% | 6 | +20.00% | 0 |  | 1,135 | -0.44% |
| Render/minijinja_tuple_ops | 1 | -50.00% | 1 | 0% | 0 |  | 365 | -0.82% |
| Load/mitsuhiko_table | 29 | +3.57% | 42 | 0% | 0 |  | 1,003 | +6.48% |
| Render/mitsuhiko_table | 10,105 | -0.80% | 6,314 | -0.63% | 0 |  | 248 | +3.77% |
| RenderSink/mitsuhiko_table | 9,985 | -0.06% | 1,177 | -0.34% | 0 |  | 218 | +10.66% |
| RenderTo/mitsuhiko_table | 10,093 | -0.08% | 6,250 | -0.06% | 0 |  | 237 | +5.33% |
| Load/mitsuhiko_table_wide | 72 | -2.70% | 71 | -8.97% | 0 |  | 1,097 | +13.68% |
| Render/mitsuhiko_table_wide | 10,188 | -0.46% | 22,583 | -0.08% | 0 |  | 249 | -1.19% |
| RenderSink/mitsuhiko_table_wide | 10,029 | -0.26% | 1,249 | -0.24% | 0 |  | 213 | +8.67% |
| RenderTo/mitsuhiko_table_wide | 10,169 | -0.23% | 22,657 | 0% | 0 |  | 237 | +3.49% |
| Nested/new_template | 2,230 | -8.57% | 1,938 | -1.67% | 0 |  | 25,672 | +1.07% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | -92.86% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -33.33% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 57 | +9.62% | 36 | 0% | 0 |  | 1,465 | -0.34% |
| Render/prompt_budget | 4,817 | -0.12% | 545 | 0% | 0 |  | 817 | -7.16% |
| Nested/shared_globals | 264 | -11.41% | 123 | +6.03% | 0 |  | 10,190 | +3.84% |
| Load/strings | 135 | +6.30% | 89 | +9.88% | 0 |  | 2,978 | -0.96% |
| Render/strings | 433 | +0.46% | 477 | -1.04% | 0 |  | 1,643 | +1.48% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 164 | +0.61% |
| Render/substitute | 1 | -50.00% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | -50.00% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/substitute | 1 | -50.00% | 0 |  | 0 |  | 4 | +33.33% |
| Load/tera_big_table | 2 | +100.00% | 3 | 0% | 0 |  | 633 | -1.09% |
| Render/tera_big_table | 6,680 | -0.10% | 1,648 | -0.30% | 0 |  | 74 | +42.31% |
| Load/tera_realistic | 6 | +500.00% | 4 | +33.33% | 0 |  | 584 | +3.36% |
| Render/tera_realistic | 210 | -5.83% | 86 | -1.15% | 0 |  | 1,206 | -0.99% |
| Load/tera_teams | 14 | -22.22% | 6 | -14.29% | 0 |  | 1,149 | -0.43% |
| Render/tera_teams | 3 | -70.00% | 1 | 0% | 0 |  | 102 | +12.09% |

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
