# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (347 so far, latest [680454f](https://github.com/jinja2cpp/Jinja2Cpp/commit/680454f7313648c3d335a770b76ae97beb118772) on 2026-12-31). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,897 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,581,433 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 333,100 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,480 | +0.12% |  | 224 | 0% |  | 11,640 | +0.14% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,549 | -0.03% |  | 550 | 0% |  | 16,760 | 0% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 383,040 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,056 | -0.02% |  | 335 | 0% |  | 9,928 | -0.16% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 726,792 | +0.01% |  | 773 | 0% |  | 15,624 | +0.21% | +1.14% |
| [Load/chat_qwen](#loadchat_qwen) | 259,148 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 263,064 | +0.13% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,095 | 0% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 92,818 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,222,471 | +0.01% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,828,728 | +0.01% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,677 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 598,197 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,395 | 0% | -78.76% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,952 | +0.01% | -58.75% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 419,010 | -0.03% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 43,874 | 0% | -78.72% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,726 | 0% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 66,985 | 0% | -75.59% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,691 | 0% | -72.15% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 31,986 | 0% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,789 | 0% | -79.47% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,994 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 542,043 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,532 | 0% | -79.22% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 157,063 | 0% | -85.36% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,762 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,543 | 0% | -77.87% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,275 | +0.01% | -61.74% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,520 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,366 | +0.01% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,627 | 0% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,521,774 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,631 | 0% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,471 | -0.13% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 544,126 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,305 | -0.09% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,376 | 0% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,866 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,273 | -0.03% |  | 105 | 0% |  | 4,128 | -0.39% | -0.39% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,213 | +0.01% |  | 209 | 0% |  | 6,824 | +0.47% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,786 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,246 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 206,075 | 0% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,803 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,840 | +0.01% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,660 | 0% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 478,042 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,826 | +0.04% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 174,832 | 0% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 279,176 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,202 | 0% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,290 | 0% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,173 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,098,034 | 0% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,522,895 | 0% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 20,915 | 0% | -81.67% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,046 | +0.01% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 210,256 | +0.12% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,137 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,265 | +0.03% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,388 | +0.02% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,155 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 637,411 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,435 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,501 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 145,978 | 0% | -83.52% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,381 | 0% | -76.58% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 623,032 | 0% | -75.69% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 831,889 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,712,945 | 0% | -80.27% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,107 | 0% | -67.69% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 993,239 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,057 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,248 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,077 | 0% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,014 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,247 | +0.02% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,378 | +0.09% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 270,241 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,024 | +0.01% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,100 | +0.01% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,717 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,042 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,792 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,518 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,347 | +0.01% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,759 | 0% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,191 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,765 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 43,960 | 0% | -81.50% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,934,238 | +0.04% | -60.07% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,861,840 | +0.04% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,933,767 | +0.04% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,691,629 | +0.02% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,484 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,279,813 | +0.04% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,103,614 | +0.04% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,279,171 | +0.04% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 450,835 | +0.03% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,265 | 0% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,854,482 | +0.08% |  | 2,012 | 0% |  | 519,784 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,135,935 | 0% |  | 2,014 | 0% |  | 519,816 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,685 | 0% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,750 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,804,518 | 0% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,951 | 0% | -69.50% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,038 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,400 | -0.03% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,853,240 | -0.01% |  | 1,124 | 0% |  | 62,224 | +0.03% | +0.03% |
| [Nested/shared_globals](#nestedshared_globals) | 164,075 | +0.08% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,338 | 0% | -76.58% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,428 | 0% | -74.62% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 673,180 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,637 | 0% | -77.77% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,236 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,873 | +0.01% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,638,252 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,102 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,158 | 0% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,911 | 0% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 27,811 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,791 | +0.02% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,682 | +0.01% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 71 | -5.33% | 48 | -7.69% | 0 |  | 2,001 | -2.96% |
| Render/big_int_radix | 364,133 | +0.02% | 350,943 | +0.01% | 0 |  | 3,705 | -10.44% |
| Load/chat_llama | 753 | +0.27% | 779 | +0.13% | 0 |  | 8,096 | -2.66% |
| Render/chat_llama | 1,219 | +0.08% | 527 | -3.12% | 0 |  | 4,774 | +6.94% |
| Render/chat_llama@reflect | 1,894 | +1.72% | 762 | -0.65% | 0 |  | 7,995 | +0.13% |
| Load/chat_mistral | 1,180 | -0.84% | 1,119 | -0.36% | 0 |  | 9,416 | -1.60% |
| Render/chat_mistral | 2,086 | +2.56% | 609 | -1.30% | 0 |  | 10,913 | +0.16% |
| Render/chat_mistral@reflect | 3,099 | +1.21% | 872 | -2.13% | 0 |  | 15,705 | -2.67% |
| Load/chat_qwen | 545 | -0.73% | 658 | +0.30% | 0 |  | 5,098 | -3.02% |
| Render/chat_qwen | 1,108 | -0.63% | 410 | -6.61% | 0 |  | 3,980 | -1.19% |
| Render/chat_qwen@reflect | 1,601 | -1.17% | 605 | +0.83% | 0 |  | 6,933 | -8.29% |
| Load/config_file | 177 | -4.32% | 189 | -1.05% | 0 |  | 2,814 | -1.85% |
| Render/config_file | 7,129 | +5.18% | 1,528 | -4.80% | 0 |  | 46,015 | -0.28% |
| Render/config_file@reflect | 9,344 | -1.47% | 2,638 | +1.03% | 0 |  | 68,966 | -0.12% |
| Load/cycler_methods | 33 | 0% | 37 | -2.63% | 0 |  | 1,426 | -5.56% |
| Render/cycler_methods | 60 | +1.69% | 39 | +2.63% | 0 |  | 3,221 | -41.20% |
| Load/dict_ops | 32 | -8.57% | 19 | -5.00% | 0 |  | 1,337 | -5.24% |
| Render/dict_ops | 688 | +0.15% | 397 | -0.75% | 0 |  | 806 | +6.47% |
| Render/dict_ops@reflect | 440 | +0.46% | 439 | +16.76% | 0 |  | 910 | +5.08% |
| Load/expressions | 32 | -5.88% | 23 | -4.17% | 0 |  | 1,354 | +0.59% |
| Render/expressions | 2 | -33.33% | 1 | -66.67% | 0 |  | 313 | -6.29% |
| Load/filters | 89 | +2.30% | 60 | +3.45% | 0 |  | 1,716 | -13.33% |
| Render/filters | 6 | -14.29% | 1 | -50.00% | 0 |  | 723 | +0.56% |
| Render/filters@reflect | 36 | +56.52% | 9 | +28.57% | 0 |  | 879 | +1.27% |
| Load/for_filter_if | 13 | -35.00% | 10 | -23.08% | 0 |  | 1,040 | -7.88% |
| Render/for_filter_if | 1,703 | -0.06% | 80 | -3.61% | 0 |  | 142 | -6.58% |
| Render/for_filter_if@reflect | 983 | +0.31% | 50 | -7.41% | 0 |  | 364 | -73.53% |
| Load/for_loop_vars | 20 | -16.67% | 16 | -5.88% | 0 |  | 1,135 | -6.04% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 72 | -22.58% |
| Render/for_loop_vars@reflect | 51 | -1.92% | 9 | 0% | 0 |  | 246 | +21.78% |
| Load/for_range | 8 | 0% | 9 | 0% | 0 |  | 757 | -2.45% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 142 | +10.94% |
| Load/hf_deepseek_v31 | 1,044 | -0.48% | 1,001 | -0.30% | 0 |  | 7,220 | -7.78% |
| Render/hf_deepseek_v31 | 373 | +1.08% | 73 | -8.75% | 0 |  | 1,433 | -0.56% |
| Render/hf_deepseek_v31@reflect | 506 | +3.48% | 97 | -2.02% | 0 |  | 2,319 | -2.73% |
| Load/hf_gpt_oss | 4,711 | +0.11% | 3,418 | -0.09% | 0 |  | 25,367 | -5.31% |
| Render/hf_gpt_oss | 1,317 | +1.15% | 397 | +1.79% | 1 | 0% | 4,886 | -0.55% |
| Render/hf_gpt_oss@reflect | 1,676 | +1.58% | 532 | +1.14% | 1 | 0% | 6,822 | -0.90% |
| Load/hf_hermes2pro | 1,754 | +0.06% | 1,493 | -0.20% | 0 |  | 12,275 | -3.45% |
| Render/hf_hermes2pro | 792 | -2.34% | 214 | +4.90% | 0 |  | 4,530 | -1.67% |
| Render/hf_hermes2pro@reflect | 989 | -1.49% | 277 | -5.46% | 0 |  | 6,144 | -1.06% |
| Load/hf_mistral_nemo | 1,405 | -0.28% | 1,292 | +0.16% | 0 |  | 10,608 | -1.88% |
| Render/hf_mistral_nemo | 849 | +0.71% | 223 | +2.29% | 0 |  | 3,807 | -1.25% |
| Render/hf_mistral_nemo@reflect | 1,131 | +3.67% | 298 | +2.05% | 0 |  | 5,153 | -2.85% |
| Load/hf_mistral_small | 1,891 | +0.21% | 1,666 | -0.06% | 0 |  | 12,067 | -2.65% |
| Render/hf_mistral_small | 997 | -0.60% | 290 | 0% | 0 |  | 3,872 | -1.20% |
| Render/hf_mistral_small@reflect | 1,214 | -1.06% | 352 | -1.12% | 0 |  | 5,098 | -3.10% |
| Load/hf_qwen25 | 535 | 0% | 631 | +0.32% | 0 |  | 5,132 | -3.30% |
| Render/hf_qwen25 | 372 | -1.06% | 121 | -1.63% | 0 |  | 1,414 | -2.68% |
| Render/hf_qwen25@reflect | 513 | +1.58% | 181 | +4.02% | 0 |  | 2,365 | -5.10% |
| Load/hf_qwen3 | 1,522 | +0.13% | 1,304 | +0.23% | 0 |  | 10,132 | -2.58% |
| Render/hf_qwen3 | 697 | +1.01% | 198 | 0% | 0 |  | 2,872 | -1.14% |
| Render/hf_qwen3@reflect | 894 | +2.52% | 242 | -3.20% | 0 |  | 4,033 | -2.37% |
| Load/hf_smollm3 | 515 | -0.58% | 602 | -0.17% | 0 |  | 4,918 | -3.21% |
| Render/hf_smollm3 | 179 | -3.24% | 26 | -3.70% | 0 |  | 1,235 | -0.24% |
| Render/hf_smollm3@reflect | 239 | +4.82% | 44 | +4.76% | 0 |  | 1,763 | -0.96% |
| Load/html_autoescape | 486 | -1.82% | 547 | 0% | 0 |  | 4,350 | -6.95% |
| Render/html_autoescape | 3,250 | +0.99% | 1,270 | +7.99% | 0 |  | 35,393 | +0.06% |
| Render/html_autoescape@reflect | 5,204 | +4.62% | 1,749 | +17.23% | 0 |  | 42,689 | -2.11% |
| Load/inheritance | 6 | 0% | 4 | 0% | 0 |  | 706 | +2.47% |
| Render/inheritance | 576 | 0% | 111 | -0.89% | 0 |  | 796 | -30.24% |
| Render/inheritance@reflect | 419 | +3.46% | 91 | +2.25% | 0 |  | 1,760 | -23.74% |
| Load/inja_medium_template | 25 | -7.41% | 18 | +5.88% | 0 |  | 883 | +0.11% |
| Render/inja_medium_template | 109 | -2.68% | 326 | +2.52% | 0 |  | 170 | +16.44% |
| Render/inja_medium_template@reflect | 129 | +0.78% | 309 | -7.76% | 0 |  | 295 | -65.50% |
| Load/int_arith | 67 | -16.25% | 59 | -10.61% | 0 |  | 2,201 | -2.26% |
| Render/int_arith | 29 | +52.63% | 12 | +71.43% | 0 |  | 768 | -4.24% |
| Module/keep | 4 | +33.33% | 2 | 0% | 0 |  | 516 | +6.61% |
| Module/keep_written | 1,157 | +0.26% | 568 | 0% | 0 |  | 821 | +3.01% |
| Load/large_static | 1,917 | +0.05% | 906 | 0% | 0 |  | 232 | +1.75% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 4 | -20.00% |
| Load/macros | 76 | +10.14% | 66 | -1.49% | 0 |  | 1,783 | -1.65% |
| Render/macros | 753 | -0.26% | 238 | +10.70% | 0 |  | 1,130 | +88.33% |
| Render/macros@reflect | 525 | +0.77% | 208 | -11.11% | 0 |  | 3,902 | -30.74% |
| Load/many_tags | 28,146 | 0% | 22,950 | 0% | 0 |  | 241,281 | -6.75% |
| Render/many_tags | 6,094 | +0.13% | 768 | 0% | 0 |  | 103 | +9.57% |
| Render/many_tags@reflect | 6,154 | +0.13% | 781 | -0.38% | 0 |  | 167 | +6.37% |
| Load/minijinja_all_elements | 105 | -4.55% | 95 | -3.06% | 0 |  | 2,179 | -5.79% |
| Render/minijinja_all_elements | 397 | -1.00% | 208 | -2.35% | 0 |  | 1,010 | +0.10% |
| Render/minijinja_all_elements@reflect | 385 | 0% | 221 | 0% | 0 |  | 1,377 | +0.15% |
| Load/minijinja_comparison | 54 | -12.90% | 39 | -2.50% | 0 |  | 1,557 | -6.15% |
| Render/minijinja_comparison | 67 | +6.35% | 11 | 0% | 0 |  | 560 | -5.41% |
| Render/minijinja_comparison@reflect | 148 | +2.07% | 22 | -8.33% | 0 |  | 936 | -5.36% |
| Load/minijinja_macro_heavy | 713 | -0.14% | 737 | 0% | 0 |  | 6,162 | -7.97% |
| Render/minijinja_macro_heavy | 893 | +2.88% | 246 | +2.07% | 0 |  | 3,830 | +1.19% |
| Render/minijinja_macro_heavy@reflect | 1,108 | -0.27% | 296 | -1.99% | 0 |  | 6,315 | -0.71% |
| Load/minijinja_map_items | 4 | 0% | 4 | 0% | 0 |  | 810 | -0.98% |
| Render/minijinja_map_items | 57,657 | 0% | 12,552 | +0.02% | 0 |  | 212 | +7.61% |
| Render/minijinja_map_items@reflect | 70,290 | 0% | 25,063 | 0% | 0 |  | 332 | +0.91% |
| Load/minijinja_string_heavy | 255 | 0% | 240 | +2.56% | 0 |  | 2,936 | -5.69% |
| Render/minijinja_string_heavy | 263 | +1.94% | 97 | -2.02% | 0 |  | 846 | -1.28% |
| Render/minijinja_string_heavy@reflect | 335 | +4.36% | 136 | +7.09% | 0 |  | 1,425 | -5.69% |
| Load/minijinja_tuple_ops | 10 | -16.67% | 9 | -18.18% | 0 |  | 1,075 | -2.54% |
| Render/minijinja_tuple_ops | 2 | +100.00% | 1 | 0% | 0 |  | 360 | +1.12% |
| Load/mitsuhiko_table | 30 | 0% | 37 | +5.71% | 0 |  | 860 | -0.58% |
| Render/mitsuhiko_table | 10,060 | +0.01% | 6,321 | +0.08% | 0 |  | 232 | 0% |
| RenderSink/mitsuhiko_table | 9,959 | -0.12% | 1,185 | -0.08% | 0 |  | 198 | +2.59% |
| RenderTo/mitsuhiko_table | 10,056 | +0.11% | 6,250 | +0.05% | 0 |  | 221 | -3.49% |
| Render/mitsuhiko_table@reflect | 4,142 | -0.48% | 5,112 | -0.16% | 0 |  | 391 | -92.75% |
| Load/mitsuhiko_table_wide | 66 | -2.94% | 75 | 0% | 0 |  | 998 | -8.44% |
| Render/mitsuhiko_table_wide | 10,199 | +0.11% | 22,580 | -0.01% | 0 |  | 257 | +4.90% |
| RenderSink/mitsuhiko_table_wide | 10,032 | -0.09% | 1,243 | -0.24% | 0 |  | 203 | +10.33% |
| RenderTo/mitsuhiko_table_wide | 10,165 | +0.02% | 22,652 | 0% | 0 |  | 246 | +8.37% |
| Nested/new_template | 2,380 | +0.25% | 1,946 | -3.23% | 0 |  | 25,134 | +0.96% |
| Load/pair_filters | 15 | -11.76% | 11 | -8.33% | 0 |  | 1,117 | -5.26% |
| Render/pair_filters | 48,961 | +0.06% | 11,899 | -0.34% | 0 |  | 593 | +4.04% |
| Render/pair_filters@reflect | 52,489 | 0% | 17,163 | -0.02% | 0 |  | 698 | +0.72% |
| Load/pair_list | 7 | 0% | 5 | 0% | 0 |  | 582 | -1.52% |
| Render/pair_list | 9,361 | -0.12% | 2,886 | -0.72% | 0 |  | 174 | -3.33% |
| Render/pair_list@reflect | 6,093 | 0% | 559 | 0% | 0 |  | 349 | +12.94% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 54 | 0% | 33 | -2.94% | 0 |  | 1,401 | -2.51% |
| Render/prompt_budget | 4,838 | -0.08% | 553 | -0.72% | 0 |  | 807 | -3.00% |
| Render/prompt_budget@reflect | 6,970 | +0.81% | 1,520 | -0.85% | 0 |  | 1,326 | +4.25% |
| Nested/shared_globals | 299 | -5.68% | 149 | +17.32% | 0 |  | 9,886 | +0.63% |
| Load/strings | 143 | +1.42% | 75 | +8.70% | 0 |  | 2,914 | -2.15% |
| Render/strings | 426 | 0% | 470 | -1.47% | 0 |  | 1,606 | -0.80% |
| Render/strings@reflect | 635 | +0.79% | 491 | -1.01% | 0 |  | 1,825 | -4.70% |
| Load/substitute | 2 | 0% | 4 | 0% | 0 |  | 133 | +47.78% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 6 | 0% | 5 | 0% | 0 |  | 552 | -0.90% |
| Render/tera_big_table | 6,690 | +0.04% | 1,647 | 0% | 0 |  | 87 | -8.42% |
| Render/tera_big_table@reflect | 2,778 | +0.65% | 1,641 | -0.18% | 0 |  | 188 | -71.64% |
| Load/tera_realistic | 2 | +100.00% | 3 | 0% | 0 |  | 536 | -0.37% |
| Render/tera_realistic | 234 | +2.63% | 79 | +3.95% | 0 |  | 1,196 | -2.13% |
| Render/tera_realistic@reflect | 311 | +6.14% | 100 | +4.17% | 0 |  | 1,332 | +0.08% |
| Load/tera_teams | 19 | -9.52% | 12 | 0% | 0 |  | 1,032 | -6.01% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 107 | -15.75% |
| Render/tera_teams@reflect | 18 | +125.00% | 2 | +100.00% | 0 |  | 271 | +2.26% |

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

### Load/pair_filters

![Load/pair_filters](charts/Load_pair_filters.svg)

### Render/pair_filters

![Render/pair_filters](charts/Render_pair_filters.svg)

### Render/pair_filters@reflect

![Render/pair_filters@reflect](charts/Render_pair_filters_reflect.svg)

### Load/pair_list

![Load/pair_list](charts/Load_pair_list.svg)

### Render/pair_list

![Render/pair_list](charts/Render_pair_list.svg)

### Render/pair_list@reflect

![Render/pair_list@reflect](charts/Render_pair_list_reflect.svg)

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
