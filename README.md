# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (326 so far, latest [71cb583](https://github.com/jinja2cpp/Jinja2Cpp/commit/71cb583eb45655625334f0f23dcd0f9c8537354a) on 2026-12-28). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,231 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,905,153 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,030 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 290,472 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,688 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,145 | 0% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 261,676 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,116 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,976 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,250,400 | 0% |  | 882 | 0% |  | 26,104 | 0% | +9.64% |
| [Load/cycler_methods](#loadcycler_methods) | 43,258 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,418 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,774 | 0% | -78.50% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,844 | 0% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,857 | 0% | -78.73% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 407,283 | 0% | -55.05% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,359 | 0% | -75.46% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,939 | 0% | -71.87% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,166 | 0% | -79.20% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,533 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,037 | 0% | -78.95% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,998 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,724 | 0% | -77.55% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,104 | 0% | -60.85% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,822 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,315 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,537,665 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,917 | 0% |  | 146 | 0% |  | 6,056 | 0% | +22.69% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,159 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,760 | 0% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,891 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,540 | 0% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,540 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,236 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,205 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,123 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,752 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,911 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,797 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,375 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,702 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,138,713 | +0.01% |  | 674 | 0% |  | 46,368 | 0% | +14.82% |
| [Load/inheritance](#loadinheritance) | 21,363 | 0% | -81.28% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,132 | 0% | -82.73% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,000 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 806,288 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,051 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 762,315 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,373 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,424 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,618 | 0% | -83.23% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,011 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,198 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,526 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,854 | 0% | -76.37% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 643,358 | 0% | -74.90% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,844,075 | 0% | -79.97% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,365 | 0% | -65.08% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,418 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,062 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,610 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,964 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,541 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,095 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,938 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 7,006,084 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,594 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,531 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,408 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 452,400 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,556 | 0% | -81.24% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,999,479 | 0% | -59.54% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,927,084 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,999,008 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,146 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,345,056 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,168,866 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,344,420 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 455,548 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,013 | 0% | -68.86% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 941 | 0% | -86.15% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 644 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 742 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,228 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,294 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,971 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,841 | 0% | -76.41% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,297 | 0% | -73.86% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,785 | 0% | -77.27% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,314 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,571 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,954,408 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,668 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,570 | +0.10% |  | 22 | 0% |  | 7,640 | 0% | +3.58% |
| [Load/tera_teams](#loadtera_teams) | 28,210 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,547 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 108 | 0% | 68 | 0% | 0 |  | 2,057 | 0% |
| Render/big_int_radix | 364,004 | 0% | 350,889 | 0% | 0 |  | 4,388 | 0% |
| Load/chat_llama | 791 | 0% | 781 | 0% | 0 |  | 8,615 | 0% |
| Render/chat_llama | 1,222 | 0% | 547 | 0% | 0 |  | 4,358 | 0% |
| Load/chat_mistral | 1,155 | +0.17% | 1,115 | 0% | 0 |  | 9,982 | 0% |
| Render/chat_mistral | 2,064 | 0% | 641 | 0% | 0 |  | 10,521 | 0% |
| Load/chat_qwen | 544 | 0% | 659 | 0% | 0 |  | 5,341 | 0% |
| Render/chat_qwen | 1,057 | 0% | 429 | 0% | 0 |  | 3,611 | 0% |
| Load/config_file | 194 | -0.51% | 201 | 0% | 0 |  | 2,999 | 0% |
| Render/config_file | 6,327 | +0.91% | 1,698 | +0.77% | 0 |  | 48,259 | 0% |
| Load/cycler_methods | 28 | 0% | 41 | 0% | 0 |  | 1,455 | 0% |
| Render/cycler_methods | 55 | 0% | 27 | 0% | 0 |  | 4,330 | 0% |
| Load/dict_ops | 37 | 0% | 22 | 0% | 0 |  | 1,426 | 0% |
| Render/dict_ops | 683 | 0% | 393 | 0% | 0 |  | 815 | 0% |
| Load/expressions | 27 | 0% | 31 | 0% | 0 |  | 1,377 | 0% |
| Render/expressions | 3 | 0% | 2 | 0% | 0 |  | 328 | 0% |
| Load/filters | 101 | 0% | 57 | 0% | 0 |  | 1,649 | 0% |
| Render/filters | 24 | 0% | 8 | 0% | 0 |  | 742 | 0% |
| Load/for_filter_if | 6 | 0% | 7 | 0% | 0 |  | 1,205 | 0% |
| Render/for_filter_if | 1,704 | -0.06% | 84 | +1.20% | 0 |  | 130 | 0% |
| Load/for_loop_vars | 16 | 0% | 12 | 0% | 0 |  | 1,208 | 0% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 117 | 0% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 823 | 0% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 162 | 0% |
| Load/hf_deepseek_v31 | 1,002 | 0% | 993 | 0% | 0 |  | 7,276 | 0% |
| Render/hf_deepseek_v31 | 351 | 0% | 84 | 0% | 0 |  | 1,378 | 0% |
| Load/hf_gpt_oss | 4,808 | 0% | 3,425 | 0% | 0 |  | 25,412 | 0% |
| Render/hf_gpt_oss | 1,272 | 0% | 413 | 0% | 0 |  | 4,887 | 0% |
| Load/hf_hermes2pro | 1,789 | +0.17% | 1,493 | 0% | 0 |  | 12,810 | 0% |
| Render/hf_hermes2pro | 782 | 0% | 210 | 0% | 0 |  | 4,371 | 0% |
| Load/hf_mistral_nemo | 1,443 | 0% | 1,313 | 0% | 0 |  | 11,105 | 0% |
| Render/hf_mistral_nemo | 845 | 0% | 244 | 0% | 0 |  | 3,669 | 0% |
| Load/hf_mistral_small | 1,951 | 0% | 1,699 | 0% | 0 |  | 12,647 | 0% |
| Render/hf_mistral_small | 1,020 | 0% | 320 | 0% | 0 |  | 3,725 | 0% |
| Load/hf_qwen25 | 546 | 0% | 635 | 0% | 0 |  | 5,380 | 0% |
| Render/hf_qwen25 | 385 | 0% | 135 | 0% | 0 |  | 1,403 | 0% |
| Load/hf_qwen3 | 1,510 | 0% | 1,277 | 0% | 0 |  | 10,588 | 0% |
| Render/hf_qwen3 | 686 | 0% | 222 | 0% | 0 |  | 2,750 | 0% |
| Load/hf_smollm3 | 522 | 0% | 614 | 0% | 0 |  | 4,921 | 0% |
| Render/hf_smollm3 | 173 | 0% | 29 | 0% | 0 |  | 1,074 | 0% |
| Load/html_autoescape | 453 | +0.22% | 540 | +0.19% | 0 |  | 4,400 | 0% |
| Render/html_autoescape | 3,833 | -1.39% | 1,252 | -3.02% | 0 |  | 34,861 | +0.02% |
| Load/inheritance | 2 | 0% | 4 | 0% | 0 |  | 741 | 0% |
| Render/inheritance | 576 | 0% | 114 | 0% | 0 |  | 830 | 0% |
| Load/inja_medium_template | 26 | 0% | 21 | 0% | 0 |  | 955 | 0% |
| Render/inja_medium_template | 108 | 0% | 312 | 0% | 0 |  | 135 | 0% |
| Load/int_arith | 71 | 0% | 71 | 0% | 0 |  | 2,297 | 0% |
| Render/int_arith | 24 | 0% | 21 | 0% | 0 |  | 765 | 0% |
| Module/keep | 3 | 0% | 2 | 0% | 0 |  | 507 | 0% |
| Module/keep_written | 1,152 | 0% | 564 | 0% | 0 |  | 796 | 0% |
| Load/large_static | 1,915 | 0% | 912 | 0% | 0 |  | 246 | 0% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 4 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 676 | 0% | 577 | 0% | 0 |  | 3 | 0% |
| Load/macros | 68 | 0% | 62 | 0% | 0 |  | 1,820 | 0% |
| Render/macros | 760 | 0% | 238 | 0% | 0 |  | 2,564 | 0% |
| Load/many_tags | 28,060 | 0% | 22,808 | 0% | 0 |  | 259,490 | 0% |
| Render/many_tags | 6,104 | 0% | 800 | 0% | 0 |  | 81 | 0% |
| Load/minijinja_all_elements | 109 | 0% | 99 | 0% | 0 |  | 2,333 | 0% |
| Render/minijinja_all_elements | 404 | 0% | 224 | 0% | 0 |  | 1,009 | 0% |
| Load/minijinja_comparison | 53 | 0% | 42 | 0% | 0 |  | 1,721 | 0% |
| Render/minijinja_comparison | 40 | 0% | 6 | 0% | 0 |  | 602 | 0% |
| Load/minijinja_macro_heavy | 701 | 0% | 730 | 0% | 0 |  | 6,232 | 0% |
| Render/minijinja_macro_heavy | 854 | 0% | 249 | 0% | 0 |  | 3,771 | 0% |
| Load/minijinja_map_items | 7 | 0% | 6 | 0% | 0 |  | 878 | 0% |
| Render/minijinja_map_items | 57,653 | 0% | 12,552 | 0% | 0 |  | 255 | 0% |
| Load/minijinja_string_heavy | 269 | 0% | 239 | 0% | 0 |  | 3,158 | 0% |
| Render/minijinja_string_heavy | 250 | 0% | 96 | 0% | 0 |  | 919 | 0% |
| Load/minijinja_tuple_ops | 4 | 0% | 6 | 0% | 0 |  | 1,135 | 0% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 365 | 0% |
| Load/mitsuhiko_table | 29 | 0% | 42 | 0% | 0 |  | 1,003 | 0% |
| Render/mitsuhiko_table | 10,105 | 0% | 6,314 | 0% | 0 |  | 248 | 0% |
| RenderSink/mitsuhiko_table | 9,985 | 0% | 1,177 | 0% | 0 |  | 218 | 0% |
| RenderTo/mitsuhiko_table | 10,093 | 0% | 6,250 | 0% | 0 |  | 237 | 0% |
| Load/mitsuhiko_table_wide | 72 | 0% | 71 | 0% | 0 |  | 1,097 | 0% |
| Render/mitsuhiko_table_wide | 10,188 | 0% | 22,583 | 0% | 0 |  | 249 | 0% |
| RenderSink/mitsuhiko_table_wide | 10,029 | 0% | 1,249 | 0% | 0 |  | 213 | 0% |
| RenderTo/mitsuhiko_table_wide | 10,169 | 0% | 22,657 | 0% | 0 |  | 237 | 0% |
| Nested/new_template | 2,230 | 0% | 1,938 | 0% | 0 |  | 25,672 | 0% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 57 | 0% | 36 | 0% | 0 |  | 1,465 | 0% |
| Render/prompt_budget | 4,818 | +0.02% | 545 | 0% | 0 |  | 817 | 0% |
| Nested/shared_globals | 264 | 0% | 123 | 0% | 0 |  | 10,190 | 0% |
| Load/strings | 135 | 0% | 89 | 0% | 0 |  | 2,978 | 0% |
| Render/strings | 433 | 0% | 477 | 0% | 0 |  | 1,643 | 0% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 164 | 0% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| Load/tera_big_table | 2 | 0% | 3 | 0% | 0 |  | 633 | 0% |
| Render/tera_big_table | 6,680 | 0% | 1,648 | 0% | 0 |  | 74 | 0% |
| Load/tera_realistic | 2 | -66.67% | 3 | -25.00% | 0 |  | 584 | 0% |
| Render/tera_realistic | 235 | +11.90% | 92 | +6.98% | 0 |  | 1,207 | +0.08% |
| Load/tera_teams | 14 | 0% | 6 | 0% | 0 |  | 1,149 | 0% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 102 | 0% |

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
