# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (349 so far, latest [623bce3](https://github.com/jinja2cpp/Jinja2Cpp/commit/623bce34ff8713511669cb978ed148f00da46bbc) on 2027-01-01). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,897 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,581,433 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 333,100 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,480 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,549 | 0% |  | 550 | 0% |  | 16,760 | 0% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 383,040 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,056 | 0% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 726,792 | 0% |  | 773 | 0% |  | 15,624 | 0% | +1.14% |
| [Load/chat_qwen](#loadchat_qwen) | 259,148 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 263,064 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,095 | 0% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 92,818 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,222,471 | 0% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,828,728 | 0% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,677 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 598,197 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,395 | 0% | -78.76% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,952 | 0% | -58.75% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 419,010 | 0% |  | 113 | 0% |  | 24,472 | 0% | 0% |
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
| [Render/for_range](#renderfor_range) | 35,275 | 0% | -61.74% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,520 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,366 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,627 | 0% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,521,774 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,631 | 0% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,471 | 0% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 544,126 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,305 | 0% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,376 | 0% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,850 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,273 | 0% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,213 | 0% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,786 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,246 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 206,075 | 0% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,803 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,840 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,660 | 0% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 478,049 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,826 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 174,832 | 0% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 279,176 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,202 | 0% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,290 | 0% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,173 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,098,034 | +0.01% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,522,895 | +0.04% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 20,915 | 0% | -81.67% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,046 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 210,256 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,137 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,265 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,388 | 0% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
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
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,247 | 0% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,378 | 0% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 270,241 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,024 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,100 | 0% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,717 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,042 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,792 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,518 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,347 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,759 | 0% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,191 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,765 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 43,960 | 0% | -81.50% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,934,238 | 0% | -60.07% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,861,840 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,933,767 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,691,629 | 0% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,484 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,279,813 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,103,614 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,279,171 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 450,835 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,265 | 0% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,854,482 | 0% |  | 2,012 | 0% |  | 519,784 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,135,935 | 0% |  | 2,014 | 0% |  | 519,816 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,685 | 0% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,750 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,804,518 | 0% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,951 | 0% | -69.50% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,038 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,400 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,853,240 | 0% |  | 1,124 | 0% |  | 62,224 | 0% | +0.03% |
| [Nested/shared_globals](#nestedshared_globals) | 164,075 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,338 | 0% | -76.58% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,428 | 0% | -74.62% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 673,180 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,637 | 0% | -77.77% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,236 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,873 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,638,252 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,102 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,158 | +0.10% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,911 | +0.05% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 27,811 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,791 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,682 | 0% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 72 | +1.41% | 50 | +4.17% | 0 |  | 2,008 | +0.35% |
| Render/big_int_radix | 364,133 | 0% | 350,943 | 0% | 0 |  | 3,883 | +4.80% |
| Load/chat_llama | 758 | +0.66% | 779 | 0% | 0 |  | 8,066 | -0.37% |
| Render/chat_llama | 1,221 | +0.16% | 527 | 0% | 0 |  | 4,639 | -2.83% |
| Render/chat_llama@reflect | 1,901 | +0.37% | 764 | +0.26% | 0 |  | 7,999 | +0.05% |
| Load/chat_mistral | 1,195 | +1.36% | 1,122 | +0.36% | 0 |  | 9,440 | +0.25% |
| Render/chat_mistral | 2,090 | +0.29% | 610 | +0.16% | 0 |  | 10,881 | -0.29% |
| Render/chat_mistral@reflect | 3,101 | +0.26% | 873 | +0.11% | 0 |  | 16,212 | +3.23% |
| Load/chat_qwen | 547 | +0.37% | 657 | -0.15% | 0 |  | 4,928 | -3.33% |
| Render/chat_qwen | 1,108 | 0% | 410 | 0% | 0 |  | 4,119 | +3.49% |
| Render/chat_qwen@reflect | 1,601 | 0% | 605 | 0% | 0 |  | 7,029 | +1.38% |
| Load/config_file | 178 | +0.56% | 190 | +0.53% | 0 |  | 2,808 | -0.21% |
| Render/config_file | 7,129 | +0.28% | 1,528 | -1.80% | 0 |  | 46,326 | +0.68% |
| Render/config_file@reflect | 9,344 | -1.79% | 2,638 | -2.04% | 0 |  | 70,315 | +1.96% |
| Load/cycler_methods | 34 | +3.03% | 37 | 0% | 0 |  | 1,457 | +2.17% |
| Render/cycler_methods | 60 | 0% | 39 | 0% | 0 |  | 8,094 | +151.29% |
| Load/dict_ops | 32 | 0% | 19 | 0% | 0 |  | 1,375 | +2.84% |
| Render/dict_ops | 688 | 0% | 397 | 0% | 0 |  | 774 | -3.97% |
| Render/dict_ops@reflect | 440 | 0% | 439 | 0% | 0 |  | 899 | -1.21% |
| Load/expressions | 32 | 0% | 23 | 0% | 0 |  | 1,336 | -1.33% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 325 | +3.83% |
| Load/filters | 91 | +2.25% | 60 | 0% | 0 |  | 1,684 | -1.86% |
| Render/filters | 6 | 0% | 1 | 0% | 0 |  | 744 | +2.90% |
| Render/filters@reflect | 36 | 0% | 9 | 0% | 0 |  | 896 | +1.93% |
| Load/for_filter_if | 13 | 0% | 10 | 0% | 0 |  | 1,077 | +3.56% |
| Render/for_filter_if | 1,703 | 0% | 80 | 0% | 0 |  | 137 | -3.52% |
| Render/for_filter_if@reflect | 983 | -0.20% | 50 | +2.04% | 0 |  | 1,399 | +284.34% |
| Load/for_loop_vars | 20 | 0% | 16 | 0% | 0 |  | 1,115 | -1.76% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 66 | -8.33% |
| Render/for_loop_vars@reflect | 51 | -8.93% | 9 | -25.00% | 0 |  | 201 | -17.96% |
| Load/for_range | 8 | 0% | 9 | 0% | 0 |  | 777 | +2.64% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 133 | -6.34% |
| Load/hf_deepseek_v31 | 1,050 | +0.57% | 1,001 | 0% | 0 |  | 7,178 | -0.58% |
| Render/hf_deepseek_v31 | 373 | 0% | 73 | 0% | 0 |  | 1,459 | +1.81% |
| Render/hf_deepseek_v31@reflect | 506 | 0% | 97 | 0% | 0 |  | 2,404 | +3.67% |
| Load/hf_gpt_oss | 4,727 | +0.34% | 3,420 | +0.06% | 0 |  | 24,713 | -2.58% |
| Render/hf_gpt_oss | 1,317 | 0% | 397 | 0% | 1 | 0% | 4,967 | +1.66% |
| Render/hf_gpt_oss@reflect | 1,676 | 0% | 532 | 0% | 1 | 0% | 6,828 | +0.09% |
| Load/hf_hermes2pro | 1,757 | +0.23% | 1,494 | +0.07% | 0 |  | 12,055 | -1.79% |
| Render/hf_hermes2pro | 792 | 0% | 214 | 0% | 0 |  | 4,522 | -0.18% |
| Render/hf_hermes2pro@reflect | 989 | 0% | 277 | 0% | 0 |  | 6,091 | -0.86% |
| Load/hf_mistral_nemo | 1,421 | +1.14% | 1,293 | +0.08% | 0 |  | 10,552 | -0.53% |
| Render/hf_mistral_nemo | 850 | +0.12% | 223 | 0% | 0 |  | 3,859 | +1.37% |
| Render/hf_mistral_nemo@reflect | 1,132 | +0.09% | 298 | 0% | 0 |  | 5,358 | +3.98% |
| Load/hf_mistral_small | 1,903 | +0.63% | 1,668 | +0.12% | 0 |  | 12,117 | +0.41% |
| Render/hf_mistral_small | 998 | +0.10% | 290 | 0% | 0 |  | 3,889 | +0.44% |
| Render/hf_mistral_small@reflect | 1,215 | +0.08% | 352 | 0% | 0 |  | 5,314 | +4.24% |
| Load/hf_qwen25 | 538 | +0.56% | 637 | +0.95% | 0 |  | 4,976 | -3.04% |
| Render/hf_qwen25 | 372 | 0% | 121 | 0% | 0 |  | 1,460 | +3.25% |
| Render/hf_qwen25@reflect | 513 | 0% | 181 | 0% | 0 |  | 2,408 | +1.82% |
| Load/hf_qwen3 | 1,524 | +0.13% | 1,307 | +0.23% | 0 |  | 9,817 | -3.11% |
| Render/hf_qwen3 | 697 | 0% | 198 | 0% | 0 |  | 2,869 | -0.10% |
| Render/hf_qwen3@reflect | 894 | 0% | 242 | 0% | 0 |  | 4,050 | +0.42% |
| Load/hf_smollm3 | 519 | +0.78% | 603 | +0.17% | 0 |  | 4,661 | -5.23% |
| Render/hf_smollm3 | 179 | 0% | 26 | 0% | 0 |  | 1,263 | +2.27% |
| Render/hf_smollm3@reflect | 239 | 0% | 44 | 0% | 0 |  | 1,773 | +0.57% |
| Load/html_autoescape | 488 | +0.83% | 547 | 0% | 0 |  | 4,237 | -2.60% |
| Render/html_autoescape | 3,250 | -13.38% | 1,270 | -13.72% | 0 |  | 36,849 | +4.12% |
| Render/html_autoescape@reflect | 5,204 | +1.94% | 1,749 | +21.88% | 0 |  | 42,687 | +0.17% |
| Load/inheritance | 6 | 0% | 4 | 0% | 0 |  | 703 | -0.42% |
| Render/inheritance | 576 | -0.35% | 111 | -0.89% | 0 |  | 1,518 | +90.70% |
| Render/inheritance@reflect | 419 | -0.48% | 91 | -1.09% | 0 |  | 2,466 | +40.11% |
| Load/inja_medium_template | 25 | 0% | 18 | 0% | 0 |  | 920 | +4.19% |
| Render/inja_medium_template | 109 | 0% | 326 | 0% | 0 |  | 113 | -33.53% |
| Render/inja_medium_template@reflect | 129 | 0% | 309 | 0% | 0 |  | 246 | -16.61% |
| Load/int_arith | 67 | 0% | 60 | +1.69% | 0 |  | 2,243 | +1.91% |
| Render/int_arith | 29 | 0% | 12 | 0% | 0 |  | 785 | +2.21% |
| Module/keep | 4 | 0% | 2 | 0% | 0 |  | 524 | +1.55% |
| Module/keep_written | 1,157 | 0% | 568 | 0% | 0 |  | 835 | +1.71% |
| Load/large_static | 1,919 | +0.10% | 906 | 0% | 0 |  | 247 | +6.47% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 75 | -1.32% | 68 | +3.03% | 0 |  | 1,747 | -2.02% |
| Render/macros | 753 | 0% | 238 | 0% | 0 |  | 4,639 | +310.53% |
| Render/macros@reflect | 525 | 0% | 208 | 0% | 0 |  | 9,977 | +155.69% |
| Load/many_tags | 28,178 | +0.11% | 22,951 | 0% | 0 |  | 253,399 | +5.02% |
| Render/many_tags | 6,094 | 0% | 768 | 0% | 0 |  | 106 | +2.91% |
| Render/many_tags@reflect | 6,154 | 0% | 781 | 0% | 0 |  | 149 | -10.78% |
| Load/minijinja_all_elements | 105 | 0% | 97 | +2.11% | 0 |  | 2,219 | +1.84% |
| Render/minijinja_all_elements | 397 | 0% | 208 | 0% | 0 |  | 1,003 | -0.69% |
| Render/minijinja_all_elements@reflect | 385 | 0% | 221 | 0% | 0 |  | 1,363 | -1.02% |
| Load/minijinja_comparison | 56 | +3.70% | 40 | +2.56% | 0 |  | 1,579 | +1.41% |
| Render/minijinja_comparison | 68 | +1.49% | 11 | 0% | 0 |  | 588 | +5.00% |
| Render/minijinja_comparison@reflect | 148 | 0% | 22 | 0% | 0 |  | 984 | +5.13% |
| Load/minijinja_macro_heavy | 710 | -0.42% | 738 | +0.14% | 0 |  | 6,012 | -2.43% |
| Render/minijinja_macro_heavy | 893 | 0% | 246 | 0% | 0 |  | 3,861 | +0.81% |
| Render/minijinja_macro_heavy@reflect | 1,108 | 0% | 296 | 0% | 0 |  | 6,201 | -1.81% |
| Load/minijinja_map_items | 4 | 0% | 4 | 0% | 0 |  | 821 | +1.36% |
| Render/minijinja_map_items | 57,657 | 0% | 12,552 | 0% | 0 |  | 212 | 0% |
| Render/minijinja_map_items@reflect | 70,290 | 0% | 25,063 | 0% | 0 |  | 354 | +6.63% |
| Load/minijinja_string_heavy | 260 | +1.96% | 242 | +0.83% | 0 |  | 2,947 | +0.37% |
| Render/minijinja_string_heavy | 263 | 0% | 97 | 0% | 0 |  | 862 | +1.89% |
| Render/minijinja_string_heavy@reflect | 335 | 0% | 136 | 0% | 0 |  | 1,603 | +12.49% |
| Load/minijinja_tuple_ops | 10 | 0% | 9 | 0% | 0 |  | 1,099 | +2.23% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 383 | +6.39% |
| Load/mitsuhiko_table | 28 | -6.67% | 37 | 0% | 0 |  | 867 | +0.81% |
| Render/mitsuhiko_table | 10,060 | 0% | 6,321 | 0% | 0 |  | 236 | +1.72% |
| RenderSink/mitsuhiko_table | 9,959 | 0% | 1,185 | 0% | 0 |  | 200 | +1.01% |
| RenderTo/mitsuhiko_table | 10,056 | 0% | 6,250 | 0% | 0 |  | 225 | +1.81% |
| Render/mitsuhiko_table@reflect | 4,142 | 0% | 5,112 | 0% | 0 |  | 8,347 | +2034.78% |
| Load/mitsuhiko_table_wide | 66 | 0% | 75 | 0% | 0 |  | 997 | -0.10% |
| Render/mitsuhiko_table_wide | 10,199 | 0% | 22,580 | 0% | 0 |  | 253 | -1.56% |
| RenderSink/mitsuhiko_table_wide | 10,032 | 0% | 1,243 | 0% | 0 |  | 204 | +0.49% |
| RenderTo/mitsuhiko_table_wide | 10,165 | 0% | 22,652 | 0% | 0 |  | 241 | -2.03% |
| Nested/new_template | 2,386 | +0.25% | 1,947 | +0.05% | 0 |  | 25,075 | -0.23% |
| Load/pair_filters | 15 | 0% | 11 | 0% | 0 |  | 1,153 | +3.22% |
| Render/pair_filters | 48,961 | 0% | 11,899 | 0% | 0 |  | 561 | -5.40% |
| Render/pair_filters@reflect | 52,489 | 0% | 17,163 | 0% | 0 |  | 685 | -1.86% |
| Load/pair_list | 7 | 0% | 5 | 0% | 0 |  | 589 | +1.20% |
| Render/pair_list | 9,361 | 0% | 2,886 | 0% | 0 |  | 177 | +1.72% |
| Render/pair_list@reflect | 6,093 | 0% | 559 | 0% | 0 |  | 325 | -6.88% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 54 | 0% | 33 | 0% | 0 |  | 1,418 | +1.21% |
| Render/prompt_budget | 4,840 | +0.04% | 553 | 0% | 0 |  | 825 | +2.23% |
| Render/prompt_budget@reflect | 6,972 | +0.03% | 1,520 | 0% | 0 |  | 1,024 | -22.78% |
| Nested/shared_globals | 299 | 0% | 149 | 0% | 0 |  | 9,944 | +0.59% |
| Load/strings | 146 | +2.10% | 76 | +1.33% | 0 |  | 2,920 | +0.21% |
| Render/strings | 426 | 0% | 471 | +0.21% | 0 |  | 1,600 | -0.37% |
| Render/strings@reflect | 635 | 0% | 491 | 0% | 0 |  | 1,842 | +0.93% |
| Load/substitute | 2 | 0% | 4 | 0% | 0 |  | 130 | -2.26% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 6 | 0% | 5 | 0% | 0 |  | 571 | +3.44% |
| Render/tera_big_table | 6,690 | 0% | 1,647 | 0% | 0 |  | 42 | -51.72% |
| Render/tera_big_table@reflect | 2,778 | 0% | 1,641 | 0% | 0 |  | 940 | +400.00% |
| Load/tera_realistic | 2 | 0% | 3 | 0% | 0 |  | 562 | +4.85% |
| Render/tera_realistic | 234 | +9.86% | 79 | -1.25% | 0 |  | 1,214 | +1.25% |
| Render/tera_realistic@reflect | 311 | +6.14% | 100 | +12.36% | 0 |  | 1,338 | +0.60% |
| Load/tera_teams | 19 | 0% | 12 | 0% | 0 |  | 1,031 | -0.10% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 118 | +10.28% |
| Render/tera_teams@reflect | 18 | 0% | 2 | 0% | 0 |  | 229 | -15.50% |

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
