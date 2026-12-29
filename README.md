# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (336 so far, latest [56b17a8](https://github.com/jinja2cpp/Jinja2Cpp/commit/56b17a85284de26a3f19e52ffd11db883207a013) on 2026-12-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,304 | +0.02% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,908,247 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,240 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 289,847 | -0.21% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 496,602 | -0.90% |  | 550 | 0% |  | 16,664 | 0% | 0% |
| [Load/chat_mistral](#loadchat_mistral) | 388,215 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 465,992 | -0.46% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 746,389 | -1.10% |  | 773 | 0% |  | 15,496 | 0% | +0.31% |
| [Load/chat_qwen](#loadchat_qwen) | 262,029 | +0.04% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,479 | -0.01% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 500,047 | -0.98% |  | 595 | 0% |  | 9,808 | 0% | +0.49% |
| [Load/config_file](#loadconfig_file) | 94,051 | -0.01% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,251,048 | -0.53% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,873,009 | -1.11% |  | 2,025 | 0% |  | 26,376 | 0% | +0.37% |
| [Load/cycler_methods](#loadcycler_methods) | 43,327 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 607,777 | -1.63% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,834 | 0% | -78.46% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 289,223 | -0.37% | -58.13% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 759,755 | -0.33% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 43,893 | 0% | -78.71% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,796 | +0.32% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,409 | -0.03% | -75.44% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,713 | -0.87% | -72.13% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,088 | -0.81% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,226 | 0% | -79.15% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,733 | +0.40% | -69.18% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 584,944 | -1.44% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,162 | +0.06% | -78.88% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 168,060 | -0.02% | -84.33% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 197,951 | -0.03% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,751 | 0% | -77.50% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,168 | -0.12% | -60.78% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,184 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 83,694 | -0.85% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 129,277 | -1.34% |  | 119 | 0% |  | 4,064 | 0% | +2.42% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,099 | -0.01% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,354 | -0.31% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 249,758 | -0.86% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,887 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 151,969 | -0.22% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 235,480 | -0.90% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,514 | -0.01% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 140,933 | -0.51% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 209,092 | -1.06% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 593,104 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 139,698 | -0.30% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 215,332 | -0.96% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,602 | +0.04% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,104 | -0.09% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 138,958 | -0.95% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,369 | +0.01% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,250 | -0.32% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 185,662 | -0.91% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,919 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,639 | +0.40% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 87,576 | -0.36% |  | 95 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,878 | +0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,143,606 | +0.07% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,587,128 | -0.80% |  | 1,413 | 0% |  | 41,928 | 0% | +0.11% |
| [Load/inheritance](#loadinheritance) | 21,453 | 0% | -81.20% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,290 | +0.32% | -82.58% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 221,657 | -1.16% |  | 162 | 0% |  | 4,376 | 0% | +1.11% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,106 | +0.01% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 805,072 | -0.32% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,273,416 | -0.38% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,163 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 741,243 | -1.05% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,275 | -1.37% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,338 | -0.23% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,522 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,014 | +0.01% | -73.36% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,201 | +0.02% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,529 | +0.01% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,861 | -0.08% | -76.37% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 643,536 | -0.27% | -74.89% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 859,022 | -0.90% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,839,182 | -0.02% | -79.99% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 729,168 | +0.25% | -64.99% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,068,800 | -1.16% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,633 | +0.05% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,220 | -0.03% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 365,594 | -0.10% |  | 30 | 0% |  | 9,256 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,696 | +0.08% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,944 | -0.18% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 40,542 | -0.94% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,839 | -0.03% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 152,659 | -0.38% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 245,391 | -1.05% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,963 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,716,053 | -0.45% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 1,599,561,405 | -0.01% |  | 5 | 0% |  | 1,127,960 | 0% | 0% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,769 | +0.02% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,498 | -0.03% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 139,657 | -0.86% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,454 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 451,358 | -0.54% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,612 | 0% | -81.22% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,989,341 | -0.46% | -59.62% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,916,946 | -0.47% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,988,870 | -0.46% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,794,708 | -0.50% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,202 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,334,918 | -0.43% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,158,728 | -0.45% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,334,282 | -0.43% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 454,863 | -0.36% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,021 | 0% | -68.78% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | +0.21% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 647 | +0.31% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | +0.27% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,294 | -0.13% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,328,175 | -0.11% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,894,043 | -0.55% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 164,149 | -0.79% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,915 | -0.01% | -76.39% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 539,226 | -0.90% | -74.29% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 681,677 | -0.72% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,793 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,608 | +0.12% | -81.76% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,317 | +0.15% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,413 | +0.14% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,596 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,962,369 | -0.06% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,765,537 | -0.08% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,723 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,689 | -0.13% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,559 | -0.46% |  | 24 | 0% |  | 7,864 | 0% | +0.61% |
| [Load/tera_teams](#loadtera_teams) | 28,250 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,532 | -0.23% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 16,576 | -1.20% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 106 | +11.58% | 59 | +1.72% | 0 |  | 2,132 | +2.80% |
| Render/big_int_radix | 364,073 | +0.03% | 350,829 | -0.02% | 0 |  | 3,747 | +9.59% |
| Load/chat_llama | 773 | -0.39% | 777 | -0.26% | 0 |  | 9,099 | +5.94% |
| Render/chat_llama | 1,211 | -0.41% | 540 | -0.18% | 0 |  | 4,455 | +2.23% |
| Render/chat_llama@reflect | 1,825 | +0.83% | 773 | +1.98% | 0 |  | 7,780 | -3.32% |
| Load/chat_mistral | 1,182 | +1.20% | 1,118 | -0.27% | 0 |  | 10,027 | +1.71% |
| Render/chat_mistral | 2,071 | -0.81% | 635 | -2.01% | 0 |  | 10,562 | -7.14% |
| Render/chat_mistral@reflect | 2,972 | -0.57% | 868 | -0.12% | 0 |  | 15,550 | -5.83% |
| Load/chat_qwen | 547 | +0.74% | 668 | -0.15% | 0 |  | 5,524 | +3.16% |
| Render/chat_qwen | 1,112 | +1.92% | 430 | +0.47% | 0 |  | 3,703 | -1.46% |
| Render/chat_qwen@reflect | 1,496 | +3.17% | 566 | +2.72% | 0 |  | 6,875 | -8.71% |
| Load/config_file | 190 | +4.97% | 200 | 0% | 0 |  | 2,965 | -4.45% |
| Render/config_file | 6,619 | -0.23% | 1,711 | -0.41% | 0 |  | 45,879 | +2.68% |
| Render/config_file@reflect | 9,659 | +0.06% | 2,508 | +2.16% | 0 |  | 71,478 | +2.67% |
| Load/cycler_methods | 26 | -7.14% | 38 | 0% | 0 |  | 1,494 | -5.44% |
| Render/cycler_methods | 53 | -8.62% | 32 | -3.03% | 0 |  | 3,544 | -26.41% |
| Load/dict_ops | 30 | +15.38% | 20 | +5.26% | 0 |  | 1,446 | +0.42% |
| Render/dict_ops | 691 | +0.29% | 400 | +1.01% | 0 |  | 792 | +1.02% |
| Render/dict_ops@reflect | 457 | -0.22% | 387 | +0.26% | 0 |  | 877 | +1.50% |
| Load/expressions | 28 | +7.69% | 24 | +4.35% | 0 |  | 1,463 | +5.10% |
| Render/expressions | 2 | 0% | 1 | -50.00% | 0 |  | 311 | +5.07% |
| Load/filters | 85 | -7.61% | 57 | -3.39% | 0 |  | 1,836 | +9.61% |
| Render/filters | 14 | +75.00% | 4 | +100.00% | 0 |  | 730 | -0.14% |
| Render/filters@reflect | 32 | +6.67% | 10 | +25.00% | 0 |  | 874 | +2.34% |
| Load/for_filter_if | 12 | 0% | 14 | 0% | 0 |  | 1,130 | -3.67% |
| Render/for_filter_if | 1,711 | -0.06% | 82 | -2.38% | 0 |  | 126 | -30.39% |
| Render/for_filter_if@reflect | 981 | 0% | 48 | -4.00% | 0 |  | 319 | -78.21% |
| Load/for_loop_vars | 30 | +7.14% | 16 | 0% | 0 |  | 1,193 | -7.01% |
| Render/for_loop_vars | 3 | -50.00% | 1 | -50.00% | 0 |  | 100 | +8.70% |
| Render/for_loop_vars@reflect | 23 | -30.30% | 3 | -25.00% | 0 |  | 234 | +5.41% |
| Load/for_range | 2 | 0% | 5 | +25.00% | 0 |  | 813 | +2.65% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 153 | +28.57% |
| Load/hf_deepseek_v31 | 1,039 | +0.68% | 1,002 | 0% | 0 |  | 7,699 | +2.71% |
| Render/hf_deepseek_v31 | 367 | +2.51% | 81 | +9.46% | 0 |  | 1,362 | -5.74% |
| Render/hf_deepseek_v31@reflect | 469 | +0.86% | 94 | -3.09% | 0 |  | 2,274 | -17.16% |
| Load/hf_gpt_oss | 4,733 | +0.23% | 3,422 | -0.15% | 0 |  | 28,599 | +6.15% |
| Render/hf_gpt_oss | 1,276 | +0.71% | 414 | +0.49% | 1 |  | 4,842 | -2.18% |
| Render/hf_gpt_oss@reflect | 1,650 | -0.24% | 546 | +2.06% | 1 |  | 6,783 | -2.68% |
| Load/hf_hermes2pro | 1,769 | -1.72% | 1,485 | -0.27% | 0 |  | 13,006 | -0.94% |
| Render/hf_hermes2pro | 777 | +0.26% | 211 | -0.94% | 0 |  | 4,420 | +0.64% |
| Render/hf_hermes2pro@reflect | 941 | +0.97% | 271 | +1.50% | 0 |  | 6,054 | +0.53% |
| Load/hf_mistral_nemo | 1,450 | +0.69% | 1,320 | -0.08% | 0 |  | 11,362 | +3.08% |
| Render/hf_mistral_nemo | 860 | +0.12% | 235 | 0% | 0 |  | 3,746 | -3.15% |
| Render/hf_mistral_nemo@reflect | 1,103 | +1.10% | 297 | -1.00% | 0 |  | 5,134 | -4.04% |
| Load/hf_mistral_small | 1,909 | -1.14% | 1,680 | +0.18% | 0 |  | 13,171 | +6.38% |
| Render/hf_mistral_small | 1,048 | +2.14% | 314 | +0.32% | 0 |  | 3,801 | -2.79% |
| Render/hf_mistral_small@reflect | 1,226 | +1.41% | 369 | +2.22% | 0 |  | 5,098 | -4.59% |
| Load/hf_qwen25 | 530 | +1.53% | 636 | -0.47% | 0 |  | 5,569 | +2.94% |
| Render/hf_qwen25 | 383 | +0.26% | 143 | -0.69% | 0 |  | 1,389 | -1.49% |
| Render/hf_qwen25@reflect | 531 | +3.31% | 176 | +2.92% | 0 |  | 2,385 | -5.92% |
| Load/hf_qwen3 | 1,452 | -1.89% | 1,279 | -0.54% | 0 |  | 10,615 | -1.07% |
| Render/hf_qwen3 | 701 | +1.74% | 225 | +1.35% | 0 |  | 2,785 | -0.32% |
| Render/hf_qwen3@reflect | 843 | -0.24% | 257 | -1.91% | 0 |  | 4,019 | -2.76% |
| Load/hf_smollm3 | 518 | +0.78% | 611 | -0.81% | 0 |  | 5,304 | +5.24% |
| Render/hf_smollm3 | 188 | -3.59% | 29 | +7.41% | 0 |  | 1,207 | +4.41% |
| Render/hf_smollm3@reflect | 241 | -2.03% | 42 | 0% | 0 |  | 1,753 | -1.24% |
| Load/html_autoescape | 489 | +1.24% | 542 | +0.56% | 0 |  | 4,703 | +0.97% |
| Render/html_autoescape | 3,708 | -1.04% | 1,268 | +2.01% | 0 |  | 32,983 | -5.84% |
| Render/html_autoescape@reflect | 6,094 | +5.43% | 1,913 | +10.32% | 0 |  | 42,615 | -4.61% |
| Load/inheritance | 2 | 0% | 3 | +50.00% | 0 |  | 758 | +1.34% |
| Render/inheritance | 581 | -0.68% | 120 | -0.83% | 0 |  | 814 | +3.04% |
| Render/inheritance@reflect | 462 | +0.43% | 103 | +0.98% | 0 |  | 1,928 | -21.47% |
| Load/inja_medium_template | 28 | -6.67% | 19 | 0% | 0 |  | 1,060 | +11.11% |
| Render/inja_medium_template | 109 | 0% | 306 | 0% | 0 |  | 159 | -2.45% |
| Render/inja_medium_template@reflect | 127 | +4.96% | 335 | +2.45% | 0 |  | 269 | -14.60% |
| Load/int_arith | 70 | -9.09% | 71 | 0% | 0 |  | 2,305 | +0.92% |
| Render/int_arith | 41 | 0% | 17 | -32.00% | 0 |  | 746 | +1.50% |
| Module/keep | 3 | 0% | 2 | 0% | 0 |  | 469 | -9.28% |
| Module/keep_written | 1,153 | +0.09% | 564 | -0.18% | 0 |  | 796 | -2.33% |
| Load/large_static | 1,920 | -0.05% | 909 | 0% | 0 |  | 732 | +180.46% |
| Render/large_static | 697 | 0% | 569 | -0.18% | 0 |  | 6 | +20.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/large_static | 677 | 0% | 576 | -0.17% | 0 |  | 5 | 0% |
| Load/macros | 75 | -1.32% | 75 | +2.74% | 0 |  | 1,879 | -2.19% |
| Render/macros | 750 | -0.27% | 218 | -0.46% | 0 |  | 2,113 | +248.68% |
| Render/macros@reflect | 543 | -27.60% | 236 | -23.13% | 0 |  | 8,414 | +17.32% |
| Load/many_tags | 27,883 | +0.13% | 22,745 | +0.06% | 0 |  | 272,050 | +0.87% |
| Render/many_tags | 6,094 | -0.36% | 781 | -0.13% | 0 |  | 134 | -93.11% |
| Render/many_tags@reflect | 6,135 | -0.26% | 813 | +0.25% | 0 |  | 2,980 | +49.15% |
| Load/minijinja_all_elements | 110 | +4.76% | 97 | +3.19% | 0 |  | 2,373 | -0.96% |
| Render/minijinja_all_elements | 401 | +0.25% | 214 | +1.42% | 0 |  | 1,003 | +1.62% |
| Render/minijinja_all_elements@reflect | 389 | +1.04% | 221 | +3.27% | 0 |  | 1,382 | +1.39% |
| Load/minijinja_comparison | 72 | +9.09% | 52 | +8.33% | 0 |  | 1,677 | -1.64% |
| Render/minijinja_comparison | 53 | -17.19% | 10 | -16.67% | 0 |  | 559 | -1.58% |
| Render/minijinja_comparison@reflect | 109 | -8.40% | 21 | 0% | 0 |  | 926 | -1.80% |
| Load/minijinja_macro_heavy | 726 | -1.49% | 750 | +0.67% | 0 |  | 6,605 | +0.59% |
| Render/minijinja_macro_heavy | 832 | -0.36% | 232 | +3.11% | 0 |  | 3,697 | +1.37% |
| Render/minijinja_macro_heavy@reflect | 1,078 | -1.82% | 319 | -1.85% | 0 |  | 6,345 | +0.17% |
| Load/minijinja_map_items | 4 | 0% | 4 | -20.00% | 0 |  | 867 | +2.60% |
| Render/minijinja_map_items | 57,659 | 0% | 12,549 | -0.01% | 0 |  | 240 | +8.60% |
| Render/minijinja_map_items@reflect | 37,604,379 | -0.03% | 116,656 | +0.06% | 0 |  | 373 | +1.63% |
| Load/minijinja_string_heavy | 265 | 0% | 248 | -0.80% | 0 |  | 3,178 | -0.84% |
| Render/minijinja_string_heavy | 244 | +0.83% | 90 | -1.10% | 0 |  | 845 | -0.35% |
| Render/minijinja_string_heavy@reflect | 317 | -3.65% | 134 | -2.90% | 0 |  | 1,455 | -10.07% |
| Load/minijinja_tuple_ops | 8 | 0% | 8 | 0% | 0 |  | 1,133 | +0.80% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 348 | -4.40% |
| Load/mitsuhiko_table | 31 | -3.12% | 49 | 0% | 0 |  | 955 | 0% |
| Render/mitsuhiko_table | 10,088 | -0.01% | 6,313 | +0.02% | 0 |  | 242 | -0.41% |
| RenderSink/mitsuhiko_table | 9,979 | -0.06% | 1,182 | 0% | 0 |  | 200 | +10.50% |
| RenderTo/mitsuhiko_table | 10,088 | -0.15% | 6,252 | 0% | 0 |  | 229 | -1.72% |
| Render/mitsuhiko_table@reflect | 4,394 | +0.53% | 5,251 | +0.02% | 0 |  | 16,743 | +50.55% |
| Load/mitsuhiko_table_wide | 80 | -5.88% | 78 | 0% | 0 |  | 1,036 | -10.54% |
| Render/mitsuhiko_table_wide | 10,233 | -0.03% | 22,588 | 0% | 0 |  | 257 | -94.46% |
| RenderSink/mitsuhiko_table_wide | 10,043 | +0.01% | 1,246 | 0% | 0 |  | 182 | -19.11% |
| RenderTo/mitsuhiko_table_wide | 10,189 | -0.13% | 22,651 | -0.02% | 0 |  | 226 | -95.11% |
| Nested/new_template | 2,398 | +0.59% | 1,904 | -1.60% | 0 |  | 25,651 | +0.03% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | -92.86% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 50 | -3.85% | 34 | 0% | 0 |  | 1,490 | +1.02% |
| Render/prompt_budget | 4,838 | -0.10% | 552 | +0.36% | 0 |  | 821 | -18.95% |
| Render/prompt_budget@reflect | 6,906 | +0.23% | 1,517 | +0.26% | 0 |  | 1,041 | -37.33% |
| Nested/shared_globals | 302 | -10.91% | 89 | -16.04% | 0 |  | 10,022 | -0.31% |
| Load/strings | 136 | +0.74% | 80 | 0% | 0 |  | 3,017 | -0.17% |
| Render/strings | 431 | -1.37% | 481 | 0% | 0 |  | 1,615 | -0.37% |
| Render/strings@reflect | 614 | -0.81% | 493 | -1.79% | 0 |  | 1,840 | -1.13% |
| Load/substitute | 2 | +100.00% | 3 | 0% | 0 |  | 177 | +23.78% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | 0% | 2 | 0% | 0 |  | 602 | +2.73% |
| Render/tera_big_table | 6,686 | -0.01% | 1,648 | -0.06% | 0 |  | 63 | -34.38% |
| Render/tera_big_table@reflect | 2,752 | +0.29% | 1,630 | 0% | 0 |  | 1,642 | +22.26% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 592 | +9.63% |
| Render/tera_realistic | 203 | -20.70% | 86 | -8.51% | 0 |  | 1,190 | -0.08% |
| Render/tera_realistic@reflect | 283 | +0.35% | 98 | -9.26% | 0 |  | 1,331 | -0.60% |
| Load/tera_teams | 14 | +16.67% | 8 | +33.33% | 0 |  | 1,128 | +0.80% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 97 | -24.22% |
| Render/tera_teams@reflect | 7 | 0% | 2 | 0% | 0 |  | 303 | -2.88% |

## Charts

### Load/big_int_radix

![Load/big_int_radix](charts/Load_big_int_radix.svg)

### Render/big_int_radix

![Render/big_int_radix](charts/Render_big_int_radix.svg)

### Load/chat_llama

![Load/chat_llama](charts/Load_chat_llama.svg)

### Render/chat_llama

![Render/chat_llama](charts/Render_chat_llama.svg)

### Render/chat_llama@reflect

![Render/chat_llama@reflect](charts/Render_chat_llama_reflect.svg)

### Load/chat_mistral

![Load/chat_mistral](charts/Load_chat_mistral.svg)

### Render/chat_mistral

![Render/chat_mistral](charts/Render_chat_mistral.svg)

### Render/chat_mistral@reflect

![Render/chat_mistral@reflect](charts/Render_chat_mistral_reflect.svg)

### Load/chat_qwen

![Load/chat_qwen](charts/Load_chat_qwen.svg)

### Render/chat_qwen

![Render/chat_qwen](charts/Render_chat_qwen.svg)

### Render/chat_qwen@reflect

![Render/chat_qwen@reflect](charts/Render_chat_qwen_reflect.svg)

### Load/config_file

![Load/config_file](charts/Load_config_file.svg)

### Render/config_file

![Render/config_file](charts/Render_config_file.svg)

### Render/config_file@reflect

![Render/config_file@reflect](charts/Render_config_file_reflect.svg)

### Load/cycler_methods

![Load/cycler_methods](charts/Load_cycler_methods.svg)

### Render/cycler_methods

![Render/cycler_methods](charts/Render_cycler_methods.svg)

### Load/dict_ops

![Load/dict_ops](charts/Load_dict_ops.svg)

### Render/dict_ops

![Render/dict_ops](charts/Render_dict_ops.svg)

### Render/dict_ops@reflect

![Render/dict_ops@reflect](charts/Render_dict_ops_reflect.svg)

### Load/expressions

![Load/expressions](charts/Load_expressions.svg)

### Render/expressions

![Render/expressions](charts/Render_expressions.svg)

### Load/filters

![Load/filters](charts/Load_filters.svg)

### Render/filters

![Render/filters](charts/Render_filters.svg)

### Render/filters@reflect

![Render/filters@reflect](charts/Render_filters_reflect.svg)

### Load/for_filter_if

![Load/for_filter_if](charts/Load_for_filter_if.svg)

### Render/for_filter_if

![Render/for_filter_if](charts/Render_for_filter_if.svg)

### Render/for_filter_if@reflect

![Render/for_filter_if@reflect](charts/Render_for_filter_if_reflect.svg)

### Load/for_loop_vars

![Load/for_loop_vars](charts/Load_for_loop_vars.svg)

### Render/for_loop_vars

![Render/for_loop_vars](charts/Render_for_loop_vars.svg)

### Render/for_loop_vars@reflect

![Render/for_loop_vars@reflect](charts/Render_for_loop_vars_reflect.svg)

### Load/for_range

![Load/for_range](charts/Load_for_range.svg)

### Render/for_range

![Render/for_range](charts/Render_for_range.svg)

### Load/hf_deepseek_v31

![Load/hf_deepseek_v31](charts/Load_hf_deepseek_v31.svg)

### Render/hf_deepseek_v31

![Render/hf_deepseek_v31](charts/Render_hf_deepseek_v31.svg)

### Render/hf_deepseek_v31@reflect

![Render/hf_deepseek_v31@reflect](charts/Render_hf_deepseek_v31_reflect.svg)

### Load/hf_gpt_oss

![Load/hf_gpt_oss](charts/Load_hf_gpt_oss.svg)

### Render/hf_gpt_oss

![Render/hf_gpt_oss](charts/Render_hf_gpt_oss.svg)

### Render/hf_gpt_oss@reflect

![Render/hf_gpt_oss@reflect](charts/Render_hf_gpt_oss_reflect.svg)

### Load/hf_hermes2pro

![Load/hf_hermes2pro](charts/Load_hf_hermes2pro.svg)

### Render/hf_hermes2pro

![Render/hf_hermes2pro](charts/Render_hf_hermes2pro.svg)

### Render/hf_hermes2pro@reflect

![Render/hf_hermes2pro@reflect](charts/Render_hf_hermes2pro_reflect.svg)

### Load/hf_mistral_nemo

![Load/hf_mistral_nemo](charts/Load_hf_mistral_nemo.svg)

### Render/hf_mistral_nemo

![Render/hf_mistral_nemo](charts/Render_hf_mistral_nemo.svg)

### Render/hf_mistral_nemo@reflect

![Render/hf_mistral_nemo@reflect](charts/Render_hf_mistral_nemo_reflect.svg)

### Load/hf_mistral_small

![Load/hf_mistral_small](charts/Load_hf_mistral_small.svg)

### Render/hf_mistral_small

![Render/hf_mistral_small](charts/Render_hf_mistral_small.svg)

### Render/hf_mistral_small@reflect

![Render/hf_mistral_small@reflect](charts/Render_hf_mistral_small_reflect.svg)

### Load/hf_qwen25

![Load/hf_qwen25](charts/Load_hf_qwen25.svg)

### Render/hf_qwen25

![Render/hf_qwen25](charts/Render_hf_qwen25.svg)

### Render/hf_qwen25@reflect

![Render/hf_qwen25@reflect](charts/Render_hf_qwen25_reflect.svg)

### Load/hf_qwen3

![Load/hf_qwen3](charts/Load_hf_qwen3.svg)

### Render/hf_qwen3

![Render/hf_qwen3](charts/Render_hf_qwen3.svg)

### Render/hf_qwen3@reflect

![Render/hf_qwen3@reflect](charts/Render_hf_qwen3_reflect.svg)

### Load/hf_smollm3

![Load/hf_smollm3](charts/Load_hf_smollm3.svg)

### Render/hf_smollm3

![Render/hf_smollm3](charts/Render_hf_smollm3.svg)

### Render/hf_smollm3@reflect

![Render/hf_smollm3@reflect](charts/Render_hf_smollm3_reflect.svg)

### Load/html_autoescape

![Load/html_autoescape](charts/Load_html_autoescape.svg)

### Render/html_autoescape

![Render/html_autoescape](charts/Render_html_autoescape.svg)

### Render/html_autoescape@reflect

![Render/html_autoescape@reflect](charts/Render_html_autoescape_reflect.svg)

### Load/inheritance

![Load/inheritance](charts/Load_inheritance.svg)

### Render/inheritance

![Render/inheritance](charts/Render_inheritance.svg)

### Render/inheritance@reflect

![Render/inheritance@reflect](charts/Render_inheritance_reflect.svg)

### Load/inja_medium_template

![Load/inja_medium_template](charts/Load_inja_medium_template.svg)

### Render/inja_medium_template

![Render/inja_medium_template](charts/Render_inja_medium_template.svg)

### Render/inja_medium_template@reflect

![Render/inja_medium_template@reflect](charts/Render_inja_medium_template_reflect.svg)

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

### Render/macros@reflect

![Render/macros@reflect](charts/Render_macros_reflect.svg)

### Load/many_tags

![Load/many_tags](charts/Load_many_tags.svg)

### Render/many_tags

![Render/many_tags](charts/Render_many_tags.svg)

### Render/many_tags@reflect

![Render/many_tags@reflect](charts/Render_many_tags_reflect.svg)

### Load/minijinja_all_elements

![Load/minijinja_all_elements](charts/Load_minijinja_all_elements.svg)

### Render/minijinja_all_elements

![Render/minijinja_all_elements](charts/Render_minijinja_all_elements.svg)

### Render/minijinja_all_elements@reflect

![Render/minijinja_all_elements@reflect](charts/Render_minijinja_all_elements_reflect.svg)

### Load/minijinja_comparison

![Load/minijinja_comparison](charts/Load_minijinja_comparison.svg)

### Render/minijinja_comparison

![Render/minijinja_comparison](charts/Render_minijinja_comparison.svg)

### Render/minijinja_comparison@reflect

![Render/minijinja_comparison@reflect](charts/Render_minijinja_comparison_reflect.svg)

### Load/minijinja_macro_heavy

![Load/minijinja_macro_heavy](charts/Load_minijinja_macro_heavy.svg)

### Render/minijinja_macro_heavy

![Render/minijinja_macro_heavy](charts/Render_minijinja_macro_heavy.svg)

### Render/minijinja_macro_heavy@reflect

![Render/minijinja_macro_heavy@reflect](charts/Render_minijinja_macro_heavy_reflect.svg)

### Load/minijinja_map_items

![Load/minijinja_map_items](charts/Load_minijinja_map_items.svg)

### Render/minijinja_map_items

![Render/minijinja_map_items](charts/Render_minijinja_map_items.svg)

### Render/minijinja_map_items@reflect

![Render/minijinja_map_items@reflect](charts/Render_minijinja_map_items_reflect.svg)

### Load/minijinja_string_heavy

![Load/minijinja_string_heavy](charts/Load_minijinja_string_heavy.svg)

### Render/minijinja_string_heavy

![Render/minijinja_string_heavy](charts/Render_minijinja_string_heavy.svg)

### Render/minijinja_string_heavy@reflect

![Render/minijinja_string_heavy@reflect](charts/Render_minijinja_string_heavy_reflect.svg)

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

### Render/mitsuhiko_table@reflect

![Render/mitsuhiko_table@reflect](charts/Render_mitsuhiko_table_reflect.svg)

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

### Render/prompt_budget@reflect

![Render/prompt_budget@reflect](charts/Render_prompt_budget_reflect.svg)

### Nested/shared_globals

![Nested/shared_globals](charts/Nested_shared_globals.svg)

### Load/strings

![Load/strings](charts/Load_strings.svg)

### Render/strings

![Render/strings](charts/Render_strings.svg)

### Render/strings@reflect

![Render/strings@reflect](charts/Render_strings_reflect.svg)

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

### Render/tera_big_table@reflect

![Render/tera_big_table@reflect](charts/Render_tera_big_table_reflect.svg)

### Load/tera_realistic

![Load/tera_realistic](charts/Load_tera_realistic.svg)

### Render/tera_realistic

![Render/tera_realistic](charts/Render_tera_realistic.svg)

### Render/tera_realistic@reflect

![Render/tera_realistic@reflect](charts/Render_tera_realistic_reflect.svg)

### Load/tera_teams

![Load/tera_teams](charts/Load_tera_teams.svg)

### Render/tera_teams

![Render/tera_teams](charts/Render_tera_teams.svg)

### Render/tera_teams@reflect

![Render/tera_teams@reflect](charts/Render_tera_teams_reflect.svg)
