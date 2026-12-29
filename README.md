# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (334 so far, latest [3accc39](https://github.com/jinja2cpp/Jinja2Cpp/commit/3accc3971fd83910fb443ce075f0ceb3d7f4e493) on 2026-12-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,277 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,904,114 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,121 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 290,446 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 501,212 | +0.08% |  | 550 | 0% |  | 16,664 | 0% | 0% |
| [Load/chat_mistral](#loadchat_mistral) | 388,146 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,153 | +0.05% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 754,792 | +0.08% |  | 773 | 0% |  | 15,496 | +0.31% | +0.31% |
| [Load/chat_qwen](#loadchat_qwen) | 261,896 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,517 | -0.01% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 505,101 | +0.07% |  | 595 | 0% |  | 9,808 | +0.49% | +0.49% |
| [Load/config_file](#loadconfig_file) | 94,058 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,257,752 | -0.01% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,894,332 | +0.14% |  | 2,025 | 0% |  | 26,376 | +0.37% | +0.37% |
| [Load/cycler_methods](#loadcycler_methods) | 43,327 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 617,562 | -0.02% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,827 | 0% | -78.46% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,288 | -0.19% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 762,268 | -0.30% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 43,907 | 0% | -78.70% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 407,489 | +0.05% | -55.03% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,366 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,931 | 0% | -71.88% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,354 | +0.22% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,226 | 0% | -79.15% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,680 | +0.05% | -69.30% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 593,472 | +0.03% |  | 604 | 0% |  | 3,304 | +1.47% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,141 | 0% | -78.89% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 168,101 | +0.06% | -84.33% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 198,013 | +0.07% |  | 4 | 0% |  | 1,776 | +2.78% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,751 | 0% | -77.50% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,210 | +0.29% | -60.73% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,140 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,403 | +0.06% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 131,047 | +0.13% |  | 119 | 0% |  | 4,064 | +2.42% | +2.42% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,146 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,854 | +0.03% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 251,969 | -0.17% |  | 287 | 0% |  | 9,856 | +1.15% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,763 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,273 | +0.02% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 237,646 | +0.11% |  | 292 | 0% |  | 6,496 | +1.50% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,423 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,649 | +0.05% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 211,367 | +0.11% |  | 209 | 0% |  | 6,824 | +1.43% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 593,030 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,122 | +0.02% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 217,456 | +0.09% |  | 196 | 0% |  | 8,688 | +1.12% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,469 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,176 | +0.04% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 140,320 | +0.16% |  | 156 | 0% |  | 5,032 | +1.94% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,246 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,624 | +0.03% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 187,409 | +0.19% |  | 213 | 0% |  | 5,048 | +1.61% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,905 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,384 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 87,897 | +0.06% |  | 95 | 0% |  | 2,360 | +2.08% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,871 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,142,751 | +0.02% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,599,859 | -0.07% |  | 1,413 | 0% |  | 41,928 | +0.11% | +0.11% |
| [Load/inheritance](#loadinheritance) | 21,453 | 0% | -81.20% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,869 | +0.04% | -82.63% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 224,259 | +0.10% |  | 162 | 0% |  | 4,376 | +1.11% | +1.11% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,093 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 807,683 | +0.18% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,278,466 | +0.42% |  | 226 | 0% |  | 23,040 | +0.63% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,150 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 749,133 | +0.08% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,374 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,405 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,522 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,199 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,905 | 0% | -76.35% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 645,386 | +0.02% | -74.82% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 866,893 | +0.02% |  | 608 | 0% |  | 14,224 | +0.34% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,839,182 | 0% | -79.99% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,366 | 0% | -65.08% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,081,396 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,584 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,324 | +0.06% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 365,961 | +0.07% |  | 30 | 0% |  | 9,256 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,647 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,990 | +0.06% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 40,938 | +0.23% |  | 30 | 0% |  | 2,400 | +2.04% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,921 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,244 | +0.03% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 248,071 | +0.14% |  | 274 | 0% |  | 7,712 | +1.26% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,963 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,746,092 | -0.15% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 1,599,751,442 | 0% |  | 5 | 0% |  | 1,127,960 | 0% | 0% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,728 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,523 | +0.03% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 140,895 | +0.12% |  | 136 | 0% |  | 6,352 | +0.76% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,454 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 453,806 | +0.04% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,612 | 0% | -81.22% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,012,483 | +0.28% | -59.43% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,940,088 | +0.28% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,012,012 | +0.28% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,840,871 | +0.56% |  | 5,017 | 0% |  | 345,528 | +0.03% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,202 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,358,060 | +0.26% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,181,870 | +0.27% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,357,424 | +0.26% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 456,443 | +0.02% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,021 | 0% | -68.78% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 942 | 0% | -86.13% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 645 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 743 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,328 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,704 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,904,457 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 165,369 | +0.06% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,908 | 0% | -76.39% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 544,112 | +0.08% | -74.06% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 686,650 | +0.09% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,793 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,606 | 0% | -81.78% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,315 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,411 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,596 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,964,711 | +0.26% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,770,200 | +0.24% |  | 504 | 0% |  | 111,176 | +0.08% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,723 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,743 | +0.17% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,795 | +0.56% |  | 24 | 0% |  | 7,864 | +0.61% | +0.61% |
| [Load/tera_teams](#loadtera_teams) | 28,250 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,554 | +0.07% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 16,779 | +0.25% |  | 16 | 0% |  | 1,472 | +3.37% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 99 | -1.98% | 61 | -4.69% | 0 |  | 2,154 | -1.37% |
| Render/big_int_radix | 363,930 | -0.04% | 350,899 | +0.02% | 0 |  | 4,049 | +14.09% |
| Load/chat_llama | 774 | +1.84% | 779 | +1.43% | 0 |  | 8,518 | -3.04% |
| Render/chat_llama | 1,217 | -0.41% | 544 | +0.55% | 0 |  | 4,470 | -2.06% |
| Render/chat_llama@reflect | 1,829 | -0.49% | 765 | +1.19% | 0 |  | 7,862 | -5.05% |
| Load/chat_mistral | 1,167 | +0.17% | 1,121 | -0.36% | 0 |  | 9,812 | -2.92% |
| Render/chat_mistral | 2,102 | +1.45% | 645 | +1.42% | 0 |  | 10,478 | -0.08% |
| Render/chat_mistral@reflect | 3,001 | -0.63% | 871 | +0.46% | 0 |  | 15,626 | -1.79% |
| Load/chat_qwen | 548 | -0.90% | 668 | +0.30% | 0 |  | 5,291 | -5.31% |
| Render/chat_qwen | 1,119 | +1.45% | 431 | 0% | 0 |  | 3,541 | -3.59% |
| Render/chat_qwen@reflect | 1,486 | -2.43% | 554 | -2.29% | 0 |  | 6,662 | -2.27% |
| Load/config_file | 178 | -2.73% | 198 | -3.88% | 0 |  | 3,031 | -1.14% |
| Render/config_file | 6,618 | +10.02% | 1,710 | +6.28% | 0 |  | 46,105 | +2.07% |
| Render/config_file@reflect | 9,564 | +4.65% | 2,452 | +2.34% | 0 |  | 72,258 | +2.54% |
| Load/cycler_methods | 25 | +8.70% | 36 | +20.00% | 0 |  | 1,486 | -4.62% |
| Render/cycler_methods | 58 | +23.40% | 33 | +50.00% | 0 |  | 6,376 | -5.51% |
| Load/dict_ops | 26 | -16.13% | 19 | -9.52% | 0 |  | 1,437 | +0.28% |
| Render/dict_ops | 690 | +0.44% | 396 | -0.75% | 0 |  | 815 | +2.52% |
| Render/dict_ops@reflect | 457 | +4.10% | 386 | -0.52% | 0 |  | 906 | +1.34% |
| Load/expressions | 26 | +18.18% | 22 | +29.41% | 0 |  | 1,402 | -3.71% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 327 | +15.14% |
| Load/filters | 93 | -2.11% | 58 | +13.73% | 0 |  | 1,702 | -6.59% |
| Render/filters | 8 | -27.27% | 2 | -33.33% | 0 |  | 717 | +1.41% |
| Render/filters@reflect | 29 | -21.62% | 9 | -18.18% | 0 |  | 863 | +3.48% |
| Load/for_filter_if | 12 | 0% | 14 | 0% | 0 |  | 1,145 | +0.62% |
| Render/for_filter_if | 1,710 | +0.06% | 84 | +2.44% | 0 |  | 136 | -8.11% |
| Render/for_filter_if@reflect | 981 | +0.51% | 50 | +2.04% | 0 |  | 305 | -8.41% |
| Load/for_loop_vars | 28 | +12.00% | 15 | 0% | 0 |  | 1,241 | -2.82% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 113 | +26.97% |
| Render/for_loop_vars@reflect | 30 | -11.76% | 3 | 0% | 0 |  | 222 | +4.23% |
| Load/for_range | 2 | 0% | 4 | 0% | 0 |  | 839 | +4.09% |
| Render/for_range | 1 | -50.00% | 0 |  | 0 |  | 160 | +24.03% |
| Load/hf_deepseek_v31 | 1,029 | -0.58% | 1,002 | +0.30% | 0 |  | 7,507 | -4.24% |
| Render/hf_deepseek_v31 | 368 | +0.55% | 79 | -3.66% | 0 |  | 1,308 | -2.32% |
| Render/hf_deepseek_v31@reflect | 478 | -4.40% | 98 | +3.16% | 0 |  | 2,237 | -1.89% |
| Load/hf_gpt_oss | 4,721 | -0.38% | 3,426 | +0.09% | 0 |  | 26,878 | -5.07% |
| Render/hf_gpt_oss | 1,273 | -0.08% | 410 | -0.97% | 1 | 0% | 4,848 | -1.42% |
| Render/hf_gpt_oss@reflect | 1,659 | -2.70% | 532 | -1.85% | 1 | 0% | 6,655 | -2.49% |
| Load/hf_hermes2pro | 1,784 | -0.11% | 1,489 | +0.07% | 0 |  | 12,824 | -3.34% |
| Render/hf_hermes2pro | 778 | -1.14% | 210 | -3.67% | 0 |  | 4,259 | -3.51% |
| Render/hf_hermes2pro@reflect | 939 | +0.11% | 266 | +0.76% | 0 |  | 5,869 | -1.53% |
| Load/hf_mistral_nemo | 1,440 | +0.70% | 1,322 | 0% | 0 |  | 11,143 | -2.60% |
| Render/hf_mistral_nemo | 859 | +1.30% | 234 | -1.68% | 0 |  | 3,731 | +0.65% |
| Render/hf_mistral_nemo@reflect | 1,095 | -1.79% | 300 | -0.99% | 0 |  | 5,158 | -0.71% |
| Load/hf_mistral_small | 1,908 | -0.47% | 1,675 | +0.18% | 0 |  | 12,662 | -2.46% |
| Render/hf_mistral_small | 1,030 | -0.19% | 314 | -0.95% | 0 |  | 3,722 | -1.69% |
| Render/hf_mistral_small@reflect | 1,215 | +1.84% | 362 | -1.90% | 0 |  | 5,079 | -2.68% |
| Load/hf_qwen25 | 523 | +1.75% | 636 | +1.92% | 0 |  | 5,340 | -4.95% |
| Render/hf_qwen25 | 389 | +1.04% | 144 | +0.70% | 0 |  | 1,343 | -3.17% |
| Render/hf_qwen25@reflect | 522 | +0.19% | 172 | -3.37% | 0 |  | 2,326 | -0.17% |
| Load/hf_qwen3 | 1,468 | -0.54% | 1,285 | -0.08% | 0 |  | 10,517 | -4.17% |
| Render/hf_qwen3 | 697 | -1.41% | 221 | 0% | 0 |  | 2,728 | -1.34% |
| Render/hf_qwen3@reflect | 845 | -4.09% | 263 | 0% | 0 |  | 3,937 | -1.43% |
| Load/hf_smollm3 | 515 | -0.19% | 618 | +0.65% | 0 |  | 5,073 | -2.37% |
| Render/hf_smollm3 | 189 | +11.83% | 30 | +15.38% | 0 |  | 1,166 | -2.75% |
| Render/hf_smollm3@reflect | 240 | -0.41% | 42 | -4.55% | 0 |  | 1,673 | +0.48% |
| Load/html_autoescape | 478 | +1.70% | 539 | -0.55% | 0 |  | 4,638 | -6.13% |
| Render/html_autoescape | 3,524 | -12.45% | 1,172 | -0.59% | 0 |  | 36,214 | +3.08% |
| Render/html_autoescape@reflect | 5,947 | +5.37% | 1,725 | +10.22% | 0 |  | 44,226 | -1.14% |
| Load/inheritance | 2 | 0% | 2 | -33.33% | 0 |  | 758 | +0.93% |
| Render/inheritance | 582 | -0.85% | 122 | +3.39% | 0 |  | 814 | +4.76% |
| Render/inheritance@reflect | 457 | +11.19% | 101 | +1.00% | 0 |  | 1,528 | -20.62% |
| Load/inja_medium_template | 32 | -5.88% | 21 | -4.55% | 0 |  | 982 | -4.01% |
| Render/inja_medium_template | 110 | -1.79% | 306 | -4.08% | 0 |  | 148 | +6.47% |
| Render/inja_medium_template@reflect | 122 | +0.83% | 328 | 0% | 0 |  | 1,249 | +128.34% |
| Load/int_arith | 73 | +12.31% | 68 | +21.43% | 0 |  | 2,339 | -1.14% |
| Render/int_arith | 34 | +47.83% | 19 | +18.75% | 0 |  | 745 | -2.36% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 478 | -8.25% |
| Module/keep_written | 1,151 | 0% | 563 | +0.36% | 0 |  | 826 | +1.98% |
| Load/large_static | 1,922 | +0.10% | 909 | 0% | 0 |  | 292 | -58.76% |
| Render/large_static | 697 | 0% | 570 | 0% | 0 |  | 11 | +120.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 5 | +66.67% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 78 | +8.33% | 81 | +15.71% | 0 |  | 1,911 | -0.73% |
| Render/macros | 752 | -0.92% | 219 | +0.46% | 0 |  | 754 | +18.18% |
| Render/macros@reflect | 750 | -27.47% | 307 | -0.65% | 0 |  | 6,496 | +46.77% |
| Load/many_tags | 27,925 | +0.36% | 22,763 | +0.09% | 0 |  | 264,573 | -3.18% |
| Render/many_tags | 6,095 | +0.07% | 781 | -0.64% | 0 |  | 87 | -13.00% |
| Render/many_tags@reflect | 6,137 | +0.05% | 813 | -1.22% | 0 |  | 3,981 | +54.96% |
| Load/minijinja_all_elements | 106 | -8.62% | 97 | -5.83% | 0 |  | 2,374 | -1.37% |
| Render/minijinja_all_elements | 397 | +2.58% | 211 | -1.86% | 0 |  | 984 | +3.25% |
| Render/minijinja_all_elements@reflect | 384 | -1.29% | 216 | +1.41% | 0 |  | 1,347 | +1.58% |
| Load/minijinja_comparison | 72 | +2.86% | 51 | +4.08% | 0 |  | 1,688 | -2.71% |
| Render/minijinja_comparison | 65 | +30.00% | 11 | +22.22% | 0 |  | 582 | +3.37% |
| Render/minijinja_comparison@reflect | 124 | +22.77% | 20 | +11.11% | 0 |  | 956 | +2.58% |
| Load/minijinja_macro_heavy | 736 | +3.23% | 746 | +0.67% | 0 |  | 6,784 | -2.44% |
| Render/minijinja_macro_heavy | 875 | +2.34% | 225 | -1.75% | 0 |  | 3,411 | -5.22% |
| Render/minijinja_macro_heavy@reflect | 1,104 | -5.24% | 320 | -5.04% | 0 |  | 6,162 | -0.52% |
| Load/minijinja_map_items | 4 | -33.33% | 5 | -16.67% | 0 |  | 852 | -0.58% |
| Render/minijinja_map_items | 57,658 | 0% | 12,550 | +0.04% | 0 |  | 236 | +10.28% |
| Render/minijinja_map_items@reflect | 37,614,480 | 0% | 116,583 | -7.60% | 0 |  | 382 | -3.54% |
| Load/minijinja_string_heavy | 267 | -0.37% | 250 | +2.88% | 0 |  | 3,194 | -3.04% |
| Render/minijinja_string_heavy | 248 | -3.50% | 93 | -5.10% | 0 |  | 826 | +0.73% |
| Render/minijinja_string_heavy@reflect | 332 | +0.91% | 139 | +4.51% | 0 |  | 1,526 | +8.07% |
| Load/minijinja_tuple_ops | 8 | +300.00% | 9 | +125.00% | 0 |  | 1,147 | -0.78% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 355 | -1.39% |
| Load/mitsuhiko_table | 36 | +12.50% | 51 | +18.60% | 0 |  | 936 | -2.40% |
| Render/mitsuhiko_table | 10,090 | -0.01% | 6,314 | +0.02% | 0 |  | 246 | +7.89% |
| RenderSink/mitsuhiko_table | 9,978 | -0.15% | 1,182 | -1.01% | 0 |  | 177 | -2.21% |
| RenderTo/mitsuhiko_table | 10,092 | +0.08% | 6,252 | -0.06% | 0 |  | 218 | +5.83% |
| Render/mitsuhiko_table@reflect | 4,371 | +5.76% | 5,250 | +2.80% | 0 |  | 34,126 | +4511.62% |
| Load/mitsuhiko_table_wide | 79 | -2.47% | 79 | -2.47% | 0 |  | 1,059 | -4.16% |
| Render/mitsuhiko_table_wide | 10,237 | +0.40% | 22,587 | +0.01% | 0 |  | 219 | -6.41% |
| RenderSink/mitsuhiko_table_wide | 10,042 | +0.11% | 1,246 | -0.32% | 0 |  | 152 | -19.58% |
| RenderTo/mitsuhiko_table_wide | 10,204 | +0.24% | 22,656 | -0.02% | 0 |  | 190 | -15.18% |
| Nested/new_template | 2,392 | 0% | 1,924 | -0.21% | 0 |  | 25,547 | -0.91% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 26 | -16.13% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 7 | +16.67% |
| Load/prompt_budget | 53 | -8.62% | 33 | -8.33% | 0 |  | 1,477 | +0.41% |
| Render/prompt_budget | 4,842 | +0.23% | 549 | +0.92% | 0 |  | 819 | -19.94% |
| Render/prompt_budget@reflect | 6,891 | +0.22% | 1,513 | +0.53% | 0 |  | 1,248 | -30.12% |
| Nested/shared_globals | 256 | -23.81% | 88 | -10.20% | 0 |  | 9,697 | -0.76% |
| Load/strings | 137 | +2.24% | 82 | +2.50% | 0 |  | 3,056 | -0.33% |
| Render/strings | 442 | +4.25% | 482 | +1.26% | 0 |  | 2,268 | +38.63% |
| Render/strings@reflect | 621 | -0.64% | 502 | +1.62% | 0 |  | 3,248 | +77.29% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 161 | -4.17% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | -50.00% | 2 | 0% | 0 |  | 648 | +7.82% |
| Render/tera_big_table | 6,686 | 0% | 1,649 | -0.06% | 0 |  | 86 | +30.30% |
| Render/tera_big_table@reflect | 2,744 | +0.11% | 1,630 | 0% | 0 |  | 4,043 | +2508.39% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 569 | +2.52% |
| Render/tera_realistic | 248 | +5.98% | 91 | +9.64% | 0 |  | 1,186 | +1.37% |
| Render/tera_realistic@reflect | 275 | -2.14% | 110 | +12.24% | 0 |  | 1,320 | +0.92% |
| Load/tera_teams | 12 | +9.09% | 6 | 0% | 0 |  | 1,112 | -0.09% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 122 | +40.23% |
| Render/tera_teams@reflect | 7 | 0% | 2 | +100.00% | 0 |  | 284 | +23.48% |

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
