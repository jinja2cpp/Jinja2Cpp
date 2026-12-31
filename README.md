# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (346 so far, latest [e014551](https://github.com/jinja2cpp/Jinja2Cpp/commit/e01455133efa60a15a2e9ed300284ff9699a720d) on 2026-12-31). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,897 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,991 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 333,100 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,143 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,672 | 0% |  | 550 | 0% |  | 16,760 | 0% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 383,040 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,130 | -0.03% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 726,721 | -0.02% |  | 773 | 0% |  | 15,592 | 0% | +0.93% |
| [Load/chat_qwen](#loadchat_qwen) | 259,148 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 262,732 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,083 | 0% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 92,818 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,222,304 | 0% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,828,524 | 0% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,677 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 598,195 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,395 | 0% | -78.76% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,927 | 0% | -58.76% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 419,118 | 0% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 43,874 | 0% | -78.72% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,724 | 0% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 66,985 | 0% | -75.59% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,691 | 0% | -72.15% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 31,986 | 0% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,789 | 0% | -79.47% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,992 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 542,041 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,532 | 0% | -79.22% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 157,061 | +0.06% | -85.36% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,760 | +0.05% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,543 | 0% | -77.87% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,273 | 0% | -61.75% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,520 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,360 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,621 | 0% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,521,774 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,631 | -0.02% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,783 | -0.01% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 544,126 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,436 | -0.04% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,368 | -0.03% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,866 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,310 | -0.03% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,203 | -0.02% |  | 209 | 0% |  | 6,792 | 0% | +0.95% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,786 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,240 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 206,078 | 0% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,803 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,834 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,654 | 0% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 478,042 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,788 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 174,824 | 0% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 279,176 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,200 | 0% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,288 | 0% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,173 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,098,028 | +0.01% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,522,889 | +0.04% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 20,915 | 0% | -81.67% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,037 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 210,009 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,137 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,043 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,166 | 0% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,155 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 637,409 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,435 | +0.47% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,501 | +0.12% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 145,978 | 0% | -83.52% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,381 | 0% | -76.58% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 623,030 | 0% | -75.69% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 831,887 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,712,945 | 0% | -80.27% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,107 | 0% | -67.69% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 993,239 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,057 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,240 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,069 | 0% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,014 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,243 | 0% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,343 | 0% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 270,241 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,003 | -0.11% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,078 | -0.07% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,717 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,040 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,790 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,518 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,341 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,755 | 0% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,191 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,763 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 43,960 | 0% | -81.50% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,932,234 | 0% | -60.08% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,859,836 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,931,763 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,689,625 | 0% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,484 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,277,809 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,101,616 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,277,173 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 450,686 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,265 | 0% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,850,778 | 0% |  | 2,012 | 0% |  | 519,784 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,136,058 | 0% |  | 2,014 | 0% |  | 519,800 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,685 | 0% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,746 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,804,516 | 0% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,951 | 0% | -69.50% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,038 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,782 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,853,341 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 163,936 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,338 | 0% | -76.58% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,424 | 0% | -74.62% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 673,176 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,637 | 0% | -77.77% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,236 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,671 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,638,050 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,102 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,159 | +0.15% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,909 | +0.05% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 27,811 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,789 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,680 | 0% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 75 | -7.41% | 52 | -3.70% | 0 |  | 2,062 | +2.08% |
| Render/big_int_radix | 364,065 | -0.01% | 350,908 | 0% | 0 |  | 4,137 | -1.64% |
| Load/chat_llama | 751 | -2.09% | 778 | -0.38% | 0 |  | 8,317 | +3.56% |
| Render/chat_llama | 1,218 | +1.42% | 544 | +0.93% | 0 |  | 4,464 | +1.29% |
| Render/chat_llama@reflect | 1,862 | +0.05% | 767 | -0.65% | 0 |  | 7,985 | +3.10% |
| Load/chat_mistral | 1,190 | -0.25% | 1,123 | +0.18% | 0 |  | 9,569 | +2.55% |
| Render/chat_mistral | 2,034 | -2.26% | 617 | +1.65% | 0 |  | 10,896 | +1.04% |
| Render/chat_mistral@reflect | 3,062 | +0.16% | 891 | +1.95% | 0 |  | 16,135 | +3.60% |
| Load/chat_qwen | 549 | +1.86% | 656 | -1.06% | 0 |  | 5,257 | +5.99% |
| Render/chat_qwen | 1,115 | -0.18% | 439 | +6.04% | 0 |  | 4,028 | +7.10% |
| Render/chat_qwen@reflect | 1,620 | -3.11% | 600 | -3.38% | 0 |  | 7,560 | +5.84% |
| Load/config_file | 185 | -3.14% | 191 | -0.52% | 0 |  | 2,867 | +2.61% |
| Render/config_file | 6,778 | +7.95% | 1,605 | -2.43% | 0 |  | 46,144 | -0.14% |
| Render/config_file@reflect | 9,483 | -0.68% | 2,611 | -2.54% | 0 |  | 69,050 | +1.10% |
| Load/cycler_methods | 33 | +3.12% | 38 | 0% | 0 |  | 1,510 | +4.57% |
| Render/cycler_methods | 59 | +37.21% | 38 | +40.74% | 0 |  | 5,478 | +46.90% |
| Load/dict_ops | 35 | -10.26% | 20 | -4.76% | 0 |  | 1,411 | +1.80% |
| Render/dict_ops | 687 | -0.72% | 400 | +1.01% | 0 |  | 757 | -2.70% |
| Render/dict_ops@reflect | 438 | -2.01% | 376 | +1.62% | 0 |  | 866 | -4.52% |
| Load/expressions | 34 | -24.44% | 24 | -25.00% | 0 |  | 1,346 | -3.10% |
| Render/expressions | 3 | -50.00% | 3 | +50.00% | 0 |  | 334 | +9.15% |
| Load/filters | 87 | +2.35% | 58 | 0% | 0 |  | 1,980 | +10.49% |
| Render/filters | 7 | -12.50% | 2 | 0% | 0 |  | 719 | +2.86% |
| Render/filters@reflect | 23 | -39.47% | 7 | -36.36% | 0 |  | 868 | +2.84% |
| Load/for_filter_if | 20 | -16.67% | 13 | +18.18% | 0 |  | 1,129 | +3.01% |
| Render/for_filter_if | 1,704 | -0.06% | 83 | +3.75% | 0 |  | 152 | +32.17% |
| Render/for_filter_if@reflect | 980 | -0.71% | 54 | 0% | 0 |  | 1,375 | +361.41% |
| Load/for_loop_vars | 24 | -17.24% | 17 | -10.53% | 0 |  | 1,208 | +7.66% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 93 | -31.11% |
| Render/for_loop_vars@reflect | 52 | -10.34% | 9 | -10.00% | 0 |  | 202 | -14.77% |
| Load/for_range | 8 | -46.67% | 9 | -30.77% | 0 |  | 776 | -1.65% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 128 | -9.86% |
| Load/hf_deepseek_v31 | 1,049 | +2.54% | 1,004 | +0.90% | 0 |  | 7,829 | +11.35% |
| Render/hf_deepseek_v31 | 369 | -7.05% | 80 | +6.67% | 0 |  | 1,441 | +3.82% |
| Render/hf_deepseek_v31@reflect | 489 | -3.93% | 99 | -2.94% | 0 |  | 2,384 | +7.58% |
| Load/hf_gpt_oss | 4,706 | -0.17% | 3,421 | -0.12% | 0 |  | 26,790 | +8.04% |
| Render/hf_gpt_oss | 1,302 | -1.81% | 390 | -2.01% | 1 | 0% | 4,913 | +0.90% |
| Render/hf_gpt_oss@reflect | 1,650 | -2.94% | 526 | -0.75% | 1 | 0% | 6,884 | +2.21% |
| Load/hf_hermes2pro | 1,753 | -0.96% | 1,496 | +0.07% | 0 |  | 12,713 | +7.03% |
| Render/hf_hermes2pro | 811 | +4.78% | 204 | +0.99% | 0 |  | 4,607 | +3.67% |
| Render/hf_hermes2pro@reflect | 1,004 | -0.79% | 293 | 0% | 0 |  | 6,210 | +4.05% |
| Load/hf_mistral_nemo | 1,409 | -0.98% | 1,290 | -0.62% | 0 |  | 10,811 | +2.93% |
| Render/hf_mistral_nemo | 843 | -0.47% | 218 | -5.63% | 0 |  | 3,855 | +2.66% |
| Render/hf_mistral_nemo@reflect | 1,091 | 0% | 292 | -1.02% | 0 |  | 5,304 | +4.80% |
| Load/hf_mistral_small | 1,887 | -0.79% | 1,667 | -0.12% | 0 |  | 12,395 | +2.52% |
| Render/hf_mistral_small | 1,003 | -0.79% | 290 | -1.36% | 0 |  | 3,919 | +2.67% |
| Render/hf_mistral_small@reflect | 1,227 | +0.25% | 356 | +0.56% | 0 |  | 5,261 | +2.59% |
| Load/hf_qwen25 | 535 | -0.74% | 629 | -0.16% | 0 |  | 5,307 | +5.61% |
| Render/hf_qwen25 | 376 | -0.53% | 123 | +7.89% | 0 |  | 1,453 | +4.76% |
| Render/hf_qwen25@reflect | 505 | -6.83% | 174 | +1.16% | 0 |  | 2,492 | +5.59% |
| Load/hf_qwen3 | 1,520 | +0.33% | 1,301 | -0.15% | 0 |  | 10,400 | +6.30% |
| Render/hf_qwen3 | 690 | -1.43% | 198 | 0% | 0 |  | 2,905 | +3.90% |
| Render/hf_qwen3@reflect | 872 | -3.86% | 250 | -1.96% | 0 |  | 4,131 | +3.74% |
| Load/hf_smollm3 | 518 | -0.19% | 603 | -0.17% | 0 |  | 5,081 | +10.26% |
| Render/hf_smollm3 | 185 | +11.45% | 27 | +3.85% | 0 |  | 1,238 | +0.73% |
| Render/hf_smollm3@reflect | 228 | -8.06% | 42 | -6.67% | 0 |  | 1,780 | +2.71% |
| Load/html_autoescape | 495 | +1.64% | 547 | +0.74% | 0 |  | 4,675 | +7.92% |
| Render/html_autoescape | 3,218 | -13.26% | 1,176 | -16.48% | 0 |  | 35,373 | -0.08% |
| Render/html_autoescape@reflect | 4,974 | -6.68% | 1,492 | +1.08% | 0 |  | 43,608 | +3.30% |
| Load/inheritance | 6 | -25.00% | 4 | -20.00% | 0 |  | 689 | +1.17% |
| Render/inheritance | 576 | -0.35% | 112 | -8.20% | 0 |  | 1,141 | +42.09% |
| Render/inheritance@reflect | 405 | +1.00% | 89 | -2.20% | 0 |  | 2,308 | +74.45% |
| Load/inja_medium_template | 27 | +3.85% | 17 | -26.09% | 0 |  | 882 | -2.76% |
| Render/inja_medium_template | 112 | +0.90% | 318 | +2.25% | 0 |  | 146 | +14.06% |
| Render/inja_medium_template@reflect | 128 | +10.34% | 335 | 0% | 0 |  | 855 | +31.13% |
| Load/int_arith | 80 | -2.44% | 66 | -4.35% | 0 |  | 2,252 | +1.44% |
| Render/int_arith | 19 | -32.14% | 7 | -41.67% | 0 |  | 802 | +1.26% |
| Module/keep | 3 | 0% | 2 | 0% | 0 |  | 484 | -8.85% |
| Module/keep_written | 1,154 | -0.17% | 568 | +0.71% | 0 |  | 797 | +0.50% |
| Load/large_static | 1,916 | -0.10% | 906 | 0% | 0 |  | 228 | +1.33% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 5 | 0% |
| Load/macros | 69 | -11.54% | 67 | -8.22% | 0 |  | 1,813 | +3.90% |
| Render/macros | 755 | +0.53% | 215 | -0.92% | 0 |  | 600 | -69.79% |
| Render/macros@reflect | 521 | -0.19% | 234 | +0.43% | 0 |  | 5,634 | -30.50% |
| Load/many_tags | 28,147 | -0.05% | 22,949 | -0.01% | 0 |  | 258,760 | +3.91% |
| Render/many_tags | 6,086 | -0.18% | 768 | -0.26% | 0 |  | 94 | +28.77% |
| Render/many_tags@reflect | 6,146 | -0.10% | 784 | +0.64% | 0 |  | 157 | +33.05% |
| Load/minijinja_all_elements | 110 | +0.92% | 98 | -1.01% | 0 |  | 2,313 | +5.18% |
| Render/minijinja_all_elements | 401 | +0.50% | 213 | +1.43% | 0 |  | 1,009 | +0.30% |
| Render/minijinja_all_elements@reflect | 385 | +0.79% | 221 | -1.34% | 0 |  | 1,375 | +2.08% |
| Load/minijinja_comparison | 62 | -6.06% | 40 | -6.98% | 0 |  | 1,659 | +5.47% |
| Render/minijinja_comparison | 63 | +6.78% | 11 | +10.00% | 0 |  | 592 | +0.51% |
| Render/minijinja_comparison@reflect | 145 | +3.57% | 24 | -4.00% | 0 |  | 989 | +8.21% |
| Load/minijinja_macro_heavy | 714 | +0.42% | 737 | +0.41% | 0 |  | 6,696 | +10.59% |
| Render/minijinja_macro_heavy | 868 | 0% | 241 | -2.43% | 0 |  | 3,785 | +5.40% |
| Render/minijinja_macro_heavy@reflect | 1,111 | -2.88% | 302 | +1.68% | 0 |  | 6,360 | +7.03% |
| Load/minijinja_map_items | 4 | -42.86% | 4 | -20.00% | 0 |  | 818 | -0.73% |
| Render/minijinja_map_items | 57,658 | 0% | 12,550 | 0% | 0 |  | 197 | -15.09% |
| Render/minijinja_map_items@reflect | 70,288 | 0% | 25,063 | 0% | 0 |  | 329 | +0.92% |
| Load/minijinja_string_heavy | 255 | +1.59% | 234 | -2.09% | 0 |  | 3,113 | +2.47% |
| Render/minijinja_string_heavy | 258 | +3.20% | 99 | 0% | 0 |  | 857 | +7.39% |
| Render/minijinja_string_heavy@reflect | 321 | -5.03% | 127 | -3.05% | 0 |  | 1,511 | +7.16% |
| Load/minijinja_tuple_ops | 12 | -25.00% | 11 | 0% | 0 |  | 1,103 | -0.09% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 356 | +13.74% |
| Load/mitsuhiko_table | 30 | -14.29% | 35 | -16.67% | 0 |  | 865 | +0.93% |
| Render/mitsuhiko_table | 10,059 | -0.05% | 6,316 | +0.11% | 0 |  | 232 | -1.28% |
| RenderSink/mitsuhiko_table | 9,971 | +0.13% | 1,186 | +0.42% | 0 |  | 193 | 0% |
| RenderTo/mitsuhiko_table | 10,045 | -0.07% | 6,247 | +0.02% | 0 |  | 229 | +3.62% |
| Render/mitsuhiko_table@reflect | 4,162 | -0.95% | 5,120 | 0% | 0 |  | 5,392 | -81.41% |
| Load/mitsuhiko_table_wide | 68 | +1.49% | 75 | +7.14% | 0 |  | 1,090 | +7.07% |
| Render/mitsuhiko_table_wide | 10,188 | +0.02% | 22,582 | -0.01% | 0 |  | 245 | +2.08% |
| RenderSink/mitsuhiko_table_wide | 10,041 | +0.22% | 1,246 | +0.48% | 0 |  | 184 | -8.00% |
| RenderTo/mitsuhiko_table_wide | 10,163 | +0.05% | 22,652 | +0.01% | 0 |  | 227 | -2.16% |
| Nested/new_template | 2,374 | -5.12% | 2,011 | -2.09% | 0 |  | 24,894 | +0.10% |
| Load/pair_filters | 17 | -19.05% | 12 | 0% | 0 |  | 1,179 | +1.73% |
| Render/pair_filters | 48,930 | 0% | 11,939 | 0% | 0 |  | 570 | +1.60% |
| Render/pair_filters@reflect | 52,489 | 0% | 17,166 | 0% | 0 |  | 693 | +4.21% |
| Load/pair_list | 7 | 0% | 5 | 0% | 0 |  | 591 | +3.14% |
| Render/pair_list | 9,372 | +0.03% | 2,907 | +0.38% | 0 |  | 180 | +46.34% |
| Render/pair_list@reflect | 6,093 | +0.05% | 559 | 0% | 0 |  | 309 | -61.71% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 54 | -3.57% | 34 | +17.24% | 0 |  | 1,437 | -0.07% |
| Render/prompt_budget | 4,842 | +0.12% | 557 | 0% | 0 |  | 832 | +1.71% |
| Render/prompt_budget@reflect | 6,914 | -0.23% | 1,533 | +0.59% | 0 |  | 1,272 | +3.84% |
| Nested/shared_globals | 317 | +34.89% | 127 | +11.40% | 0 |  | 9,824 | +0.20% |
| Load/strings | 141 | -2.08% | 69 | -12.66% | 0 |  | 2,978 | +3.12% |
| Render/strings | 426 | -0.70% | 477 | -0.62% | 0 |  | 1,619 | +0.68% |
| Render/strings@reflect | 630 | -2.33% | 496 | +1.02% | 0 |  | 1,915 | +4.30% |
| Load/substitute | 2 | 0% | 4 | 0% | 0 |  | 90 | -17.43% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 6 | -25.00% | 5 | -16.67% | 0 |  | 557 | +1.83% |
| Render/tera_big_table | 6,687 | +0.01% | 1,647 | -0.12% | 0 |  | 95 | +31.94% |
| Render/tera_big_table@reflect | 2,760 | -0.58% | 1,644 | -0.24% | 0 |  | 663 | -72.74% |
| Load/tera_realistic | 1 | -66.67% | 3 | -25.00% | 0 |  | 538 | 0% |
| Render/tera_realistic | 228 | +4.59% | 76 | -11.63% | 0 |  | 1,222 | +0.83% |
| Render/tera_realistic@reflect | 293 | +0.69% | 96 | 0% | 0 |  | 1,331 | -1.41% |
| Load/tera_teams | 21 | -32.26% | 12 | -20.00% | 0 |  | 1,098 | +4.87% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 127 | +44.32% |
| Render/tera_teams@reflect | 8 | -38.46% | 1 | -50.00% | 0 |  | 265 | +5.58% |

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
