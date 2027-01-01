# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (351 so far, latest [e90f280](https://github.com/jinja2cpp/Jinja2Cpp/commit/e90f280d15ab9a626e84225129749be1e5bff526) on 2027-01-01). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,171 | +0.64% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,581,433 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,262 | +0.65% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,504 | +0.01% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,979 | +0.09% |  | 550 | 0% |  | 16,760 | 0% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 384,957 | +0.50% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,123 | +0.01% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 727,258 | +0.06% |  | 773 | 0% |  | 15,624 | 0% | +1.14% |
| [Load/chat_qwen](#loadchat_qwen) | 260,579 | +0.55% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 263,064 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,553 | +0.09% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 93,373 | +0.60% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,222,471 | 0% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,829,870 | +0.06% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,941 | +0.62% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 598,197 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,599 | +0.65% | -78.62% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,952 | 0% | -58.75% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 419,010 | 0% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 44,113 | +0.54% | -78.60% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,726 | 0% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,703 | +1.07% | -75.33% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,691 | 0% | -72.15% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 31,994 | +0.03% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,945 | +0.56% | -79.36% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,994 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 542,047 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,764 | +0.62% | -79.10% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 157,063 | 0% | -85.36% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,766 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,610 | +0.53% | -77.75% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,275 | 0% | -61.74% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 384,482 | +0.51% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,366 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,683 | +0.05% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,529,092 | +0.48% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,655 | +0.02% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,694 | +0.09% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 547,387 | +0.60% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,305 | 0% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,627 | +0.11% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 438,972 | +0.49% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,295 | +0.02% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,339 | +0.06% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 588,062 | +0.39% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,258 | +0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 206,202 | +0.06% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 262,234 | +0.55% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,840 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,779 | +0.09% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,127 | +0.43% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,838 | +0.01% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 174,981 | +0.09% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 280,470 | +0.46% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,202 | 0% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,294 | 0% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,548 | +0.74% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,098,034 | 0% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,522,907 | 0% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 21,002 | +0.42% | -81.60% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,046 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 210,260 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,582 | +1.06% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,265 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,832 | +0.04% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,481 | +0.50% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 637,411 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,435 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,501 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,778 | +1.23% | -83.32% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,721 | +0.64% | -76.43% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 623,032 | 0% | -75.69% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 831,893 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,794,545 | +0.94% | -80.09% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,107 | 0% | -67.69% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 993,239 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,474 | +0.56% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,248 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,118 | +0.01% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,374 | +0.78% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,247 | 0% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,430 | +0.13% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 272,040 | +0.67% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,024 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,326 | +0.09% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,817 | +0.60% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,042 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,792 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,337 | +0.75% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,347 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,863 | +0.08% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,296 | +0.47% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,765 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,254 | +0.67% | -81.37% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,934,238 | 0% | -60.07% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,861,840 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,933,767 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,695,640 | +0.05% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,778 | +0.57% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,279,813 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,103,614 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,279,171 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 452,565 | +0.38% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,465 | +0.66% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,854,482 | 0% |  | 2,012 | 0% |  | 519,784 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,135,935 | 0% |  | 2,014 | 0% |  | 519,816 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,786 | +0.74% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,750 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,812,522 | +0.09% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,951 | 0% | -69.50% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,186 | +0.43% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,400 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,853,244 | 0% |  | 1,124 | 0% |  | 62,224 | 0% | +0.03% |
| [Nested/shared_globals](#nestedshared_globals) | 164,075 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,754 | +0.61% | -76.44% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,428 | 0% | -74.62% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 673,196 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,709 | +1.08% | -77.53% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,330 | +0.55% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,873 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,638,656 | +0.01% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,196 | +0.47% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,158 | 0% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,915 | +0.01% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 28,011 | +0.72% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,791 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,686 | +0.03% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 78 | +8.33% | 50 | 0% | 0 |  | 2,072 | +3.19% |
| Render/big_int_radix | 364,151 | 0% | 350,943 | 0% | 0 |  | 4,701 | +21.07% |
| Load/chat_llama | 759 | +0.13% | 781 | +0.26% | 0 |  | 8,643 | +7.15% |
| Render/chat_llama | 1,229 | +0.66% | 527 | 0% | 0 |  | 4,430 | -4.51% |
| Render/chat_llama@reflect | 1,868 | -1.74% | 766 | +0.26% | 0 |  | 7,486 | -6.41% |
| Load/chat_mistral | 1,195 | 0% | 1,114 | -0.71% | 0 |  | 9,875 | +4.61% |
| Render/chat_mistral | 2,057 | -1.58% | 609 | -0.16% | 0 |  | 10,672 | -1.92% |
| Render/chat_mistral@reflect | 3,066 | -1.13% | 869 | -0.46% | 0 |  | 15,426 | -4.85% |
| Load/chat_qwen | 545 | -0.37% | 661 | +0.61% | 0 |  | 5,349 | +8.54% |
| Render/chat_qwen | 1,101 | -0.63% | 404 | -1.46% | 0 |  | 3,870 | -6.05% |
| Render/chat_qwen@reflect | 1,590 | -0.69% | 602 | -0.50% | 0 |  | 6,562 | -6.64% |
| Load/config_file | 184 | +3.37% | 194 | +2.11% | 0 |  | 2,878 | +2.49% |
| Render/config_file | 6,964 | -2.31% | 1,558 | +1.96% | 0 |  | 48,514 | +4.72% |
| Render/config_file@reflect | 9,793 | +4.81% | 2,646 | +0.30% | 0 |  | 71,119 | +1.14% |
| Load/cycler_methods | 33 | -2.94% | 37 | 0% | 0 |  | 1,431 | -1.78% |
| Render/cycler_methods | 62 | +3.33% | 34 | -12.82% | 0 |  | 3,292 | -59.33% |
| Load/dict_ops | 37 | +15.62% | 26 | +36.84% | 0 |  | 1,434 | +4.29% |
| Render/dict_ops | 689 | +0.15% | 398 | +0.25% | 0 |  | 775 | +0.13% |
| Render/dict_ops@reflect | 434 | -1.36% | 439 | 0% | 0 |  | 897 | -0.22% |
| Load/expressions | 37 | +15.62% | 25 | +8.70% | 0 |  | 1,423 | +6.51% |
| Render/expressions | 4 | +100.00% | 3 | +200.00% | 0 |  | 307 | -5.54% |
| Load/filters | 98 | +7.69% | 69 | +15.00% | 0 |  | 1,875 | +11.34% |
| Render/filters | 9 | +50.00% | 3 | +200.00% | 0 |  | 735 | -1.21% |
| Render/filters@reflect | 38 | +5.56% | 10 | +11.11% | 0 |  | 876 | -2.23% |
| Load/for_filter_if | 17 | +30.77% | 11 | +10.00% | 0 |  | 1,100 | +2.14% |
| Render/for_filter_if | 1,701 | -0.12% | 79 | -1.25% | 0 |  | 111 | -18.98% |
| Render/for_filter_if@reflect | 981 | -0.20% | 48 | -4.00% | 0 |  | 260 | -81.42% |
| Load/for_loop_vars | 23 | +15.00% | 19 | +18.75% | 0 |  | 1,112 | -0.27% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 129 | +95.45% |
| Render/for_loop_vars@reflect | 49 | -3.92% | 8 | -11.11% | 0 |  | 236 | +17.41% |
| Load/for_range | 8 | 0% | 12 | +33.33% | 0 |  | 814 | +4.76% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 86 | -35.34% |
| Load/hf_deepseek_v31 | 1,045 | -0.48% | 998 | -0.30% | 0 |  | 7,685 | +7.06% |
| Render/hf_deepseek_v31 | 373 | 0% | 72 | -1.37% | 0 |  | 1,466 | +0.48% |
| Render/hf_deepseek_v31@reflect | 507 | +0.20% | 94 | -3.09% | 0 |  | 2,203 | -8.36% |
| Load/hf_gpt_oss | 4,705 | -0.47% | 3,425 | +0.15% | 0 |  | 27,330 | +10.59% |
| Render/hf_gpt_oss | 1,295 | -1.67% | 394 | -0.76% | 0 | -100.00% | 4,857 | -2.21% |
| Render/hf_gpt_oss@reflect | 1,668 | -0.48% | 532 | 0% | 0 | -100.00% | 6,744 | -1.23% |
| Load/hf_hermes2pro | 1,754 | -0.17% | 1,493 | -0.07% | 0 |  | 12,797 | +6.16% |
| Render/hf_hermes2pro | 796 | +0.51% | 207 | -3.27% | 0 |  | 4,441 | -1.79% |
| Render/hf_hermes2pro@reflect | 990 | +0.10% | 282 | +1.81% | 0 |  | 5,912 | -2.94% |
| Load/hf_mistral_nemo | 1,426 | +0.35% | 1,290 | -0.23% | 0 |  | 11,085 | +5.05% |
| Render/hf_mistral_nemo | 841 | -1.06% | 225 | +0.90% | 0 |  | 3,808 | -1.32% |
| Render/hf_mistral_nemo@reflect | 1,111 | -1.86% | 294 | -1.34% | 0 |  | 5,091 | -4.98% |
| Load/hf_mistral_small | 1,896 | -0.37% | 1,668 | 0% | 0 |  | 12,892 | +6.40% |
| Render/hf_mistral_small | 995 | -0.30% | 288 | -0.69% | 0 |  | 3,812 | -1.98% |
| Render/hf_mistral_small@reflect | 1,197 | -1.48% | 351 | -0.28% | 0 |  | 5,140 | -3.27% |
| Load/hf_qwen25 | 547 | +1.67% | 636 | -0.16% | 0 |  | 5,394 | +8.40% |
| Render/hf_qwen25 | 373 | +0.27% | 124 | +2.48% | 0 |  | 1,459 | -0.07% |
| Render/hf_qwen25@reflect | 521 | +1.56% | 179 | -1.10% | 0 |  | 2,314 | -3.90% |
| Load/hf_qwen3 | 1,531 | +0.46% | 1,308 | +0.08% | 0 |  | 10,285 | +4.77% |
| Render/hf_qwen3 | 695 | -0.29% | 198 | 0% | 0 |  | 2,868 | -0.03% |
| Render/hf_qwen3@reflect | 895 | +0.11% | 245 | +1.24% | 0 |  | 3,994 | -1.38% |
| Load/hf_smollm3 | 528 | +1.73% | 606 | +0.50% | 0 |  | 5,200 | +11.56% |
| Render/hf_smollm3 | 175 | -2.23% | 24 | -7.69% | 0 |  | 1,284 | +1.66% |
| Render/hf_smollm3@reflect | 227 | -5.02% | 41 | -6.82% | 0 |  | 1,644 | -7.28% |
| Load/html_autoescape | 489 | +0.20% | 547 | 0% | 0 |  | 4,282 | +1.06% |
| Render/html_autoescape | 3,777 | +16.22% | 1,390 | +9.45% | 0 |  | 32,600 | -11.53% |
| Render/html_autoescape@reflect | 5,808 | +11.61% | 1,843 | +5.37% | 0 |  | 41,007 | -3.94% |
| Load/inheritance | 3 | -50.00% | 4 | 0% | 0 |  | 717 | +1.99% |
| Render/inheritance | 572 | -0.69% | 110 | -0.90% | 0 |  | 806 | -46.90% |
| Render/inheritance@reflect | 419 | 0% | 94 | +3.30% | 0 |  | 1,401 | -43.19% |
| Load/inja_medium_template | 26 | +4.00% | 18 | 0% | 0 |  | 904 | -1.74% |
| Render/inja_medium_template | 109 | 0% | 326 | 0% | 0 |  | 140 | +23.89% |
| Render/inja_medium_template@reflect | 131 | +1.55% | 317 | +2.59% | 0 |  | 1,555 | +532.11% |
| Load/int_arith | 82 | +22.39% | 63 | +5.00% | 0 |  | 2,317 | +3.30% |
| Render/int_arith | 26 | -10.34% | 14 | +16.67% | 0 |  | 757 | -3.57% |
| Module/keep | 4 | 0% | 2 | 0% | 0 |  | 502 | -4.20% |
| Module/keep_written | 1,155 | -0.17% | 568 | 0% | 0 |  | 835 | 0% |
| Load/large_static | 1,919 | 0% | 906 | 0% | 0 |  | 257 | +4.05% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 4 | -20.00% |
| Load/macros | 78 | +4.00% | 70 | +2.94% | 0 |  | 1,794 | +2.69% |
| Render/macros | 753 | 0% | 237 | -0.42% | 0 |  | 5,471 | +17.93% |
| Render/macros@reflect | 519 | -1.14% | 207 | -0.48% | 0 |  | 9,885 | -0.92% |
| Load/many_tags | 27,977 | -0.71% | 22,795 | -0.68% | 0 |  | 271,393 | +7.10% |
| Render/many_tags | 6,106 | +0.20% | 768 | 0% | 0 |  | 91 | -14.15% |
| Render/many_tags@reflect | 6,166 | +0.19% | 781 | 0% | 0 |  | 110 | -26.17% |
| Load/minijinja_all_elements | 107 | +1.90% | 101 | +4.12% | 0 |  | 2,272 | +2.39% |
| Render/minijinja_all_elements | 393 | -1.01% | 204 | -1.92% | 0 |  | 1,033 | +2.99% |
| Render/minijinja_all_elements@reflect | 377 | -2.08% | 219 | -0.90% | 0 |  | 1,358 | -0.37% |
| Load/minijinja_comparison | 55 | -1.79% | 36 | -10.00% | 0 |  | 1,643 | +4.05% |
| Render/minijinja_comparison | 63 | -7.35% | 12 | +9.09% | 0 |  | 603 | +2.55% |
| Render/minijinja_comparison@reflect | 141 | -4.73% | 20 | -9.09% | 0 |  | 941 | -4.37% |
| Load/minijinja_macro_heavy | 707 | -0.42% | 734 | -0.54% | 0 |  | 6,169 | +2.61% |
| Render/minijinja_macro_heavy | 880 | -1.46% | 249 | +1.22% | 0 |  | 3,729 | -3.42% |
| Render/minijinja_macro_heavy@reflect | 1,157 | +4.42% | 299 | +1.01% | 0 |  | 6,162 | -0.63% |
| Load/minijinja_map_items | 7 | +75.00% | 6 | +50.00% | 0 |  | 816 | -0.61% |
| Render/minijinja_map_items | 57,657 | 0% | 12,552 | 0% | 0 |  | 190 | -10.38% |
| Render/minijinja_map_items@reflect | 70,290 | 0% | 25,063 | 0% | 0 |  | 346 | -2.26% |
| Load/minijinja_string_heavy | 263 | +1.15% | 247 | +2.07% | 0 |  | 3,040 | +3.16% |
| Render/minijinja_string_heavy | 258 | -1.90% | 93 | -4.12% | 0 |  | 850 | -1.39% |
| Render/minijinja_string_heavy@reflect | 336 | +0.30% | 132 | -2.94% | 0 |  | 1,447 | -9.73% |
| Load/minijinja_tuple_ops | 14 | +40.00% | 9 | 0% | 0 |  | 1,106 | +0.64% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 321 | -16.19% |
| Load/mitsuhiko_table | 32 | +14.29% | 42 | +13.51% | 0 |  | 873 | +0.69% |
| Render/mitsuhiko_table | 10,061 | +0.01% | 6,321 | 0% | 0 |  | 237 | +0.42% |
| RenderSink/mitsuhiko_table | 9,956 | -0.03% | 1,183 | -0.17% | 0 |  | 199 | -0.50% |
| RenderTo/mitsuhiko_table | 10,059 | +0.03% | 6,248 | -0.03% | 0 |  | 229 | +1.78% |
| Render/mitsuhiko_table@reflect | 4,154 | +0.29% | 5,115 | +0.06% | 0 |  | 22,295 | +167.10% |
| Load/mitsuhiko_table_wide | 61 | -7.58% | 76 | +1.33% | 0 |  | 1,053 | +5.62% |
| Render/mitsuhiko_table_wide | 10,183 | -0.16% | 22,579 | 0% | 0 |  | 247 | -2.37% |
| RenderSink/mitsuhiko_table_wide | 10,033 | +0.01% | 1,242 | -0.08% | 0 |  | 196 | -3.92% |
| RenderTo/mitsuhiko_table_wide | 10,168 | +0.03% | 22,655 | +0.01% | 0 |  | 220 | -8.71% |
| Nested/new_template | 2,419 | +1.38% | 1,883 | -3.29% | 0 |  | 25,480 | +1.62% |
| Load/pair_filters | 13 | -13.33% | 9 | -18.18% | 0 |  | 1,211 | +5.03% |
| Render/pair_filters | 48,961 | 0% | 11,899 | 0% | 0 |  | 577 | +2.85% |
| Render/pair_filters@reflect | 52,490 | 0% | 17,163 | 0% | 0 |  | 693 | +1.17% |
| Load/pair_list | 2 | -71.43% | 3 | -40.00% | 0 |  | 584 | -0.85% |
| Render/pair_list | 9,361 | 0% | 2,886 | 0% | 0 |  | 159 | -10.17% |
| Render/pair_list@reflect | 6,090 | -0.05% | 559 | 0% | 0 |  | 36,621 | +11168.00% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 8 | +300.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | -16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 58 | +7.41% | 35 | +6.06% | 0 |  | 1,462 | +3.10% |
| Render/prompt_budget | 4,839 | -0.02% | 553 | 0% | 0 |  | 867 | +5.09% |
| Render/prompt_budget@reflect | 6,960 | -0.17% | 1,511 | -0.59% | 0 |  | 1,490 | +45.51% |
| Nested/shared_globals | 293 | -2.01% | 158 | +6.04% | 0 |  | 9,816 | -1.29% |
| Load/strings | 144 | -1.37% | 85 | +11.84% | 0 |  | 3,022 | +3.49% |
| Render/strings | 432 | +1.41% | 473 | +0.42% | 0 |  | 1,616 | +1.00% |
| Render/strings@reflect | 639 | +0.63% | 489 | -0.41% | 0 |  | 2,550 | +38.44% |
| Load/substitute | 2 | 0% | 4 | 0% | 0 |  | 156 | +20.00% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | -50.00% | 0 |  | 0 |  | 4 | -20.00% |
| Load/tera_big_table | 5 | -16.67% | 5 | 0% | 0 |  | 569 | -0.35% |
| Render/tera_big_table | 6,688 | -0.03% | 1,647 | 0% | 0 |  | 70 | +66.67% |
| Render/tera_big_table@reflect | 2,741 | -1.33% | 1,632 | -0.55% | 0 |  | 2,325 | +147.34% |
| Load/tera_realistic | 2 | 0% | 3 | 0% | 0 |  | 574 | +2.14% |
| Render/tera_realistic | 226 | -3.42% | 78 | -1.27% | 0 |  | 1,226 | +0.99% |
| Render/tera_realistic@reflect | 302 | -2.89% | 90 | -10.00% | 0 |  | 1,340 | +0.15% |
| Load/tera_teams | 27 | +42.11% | 13 | +8.33% | 0 |  | 1,057 | +2.52% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 87 | -26.27% |
| Render/tera_teams@reflect | 13 | -27.78% | 2 | 0% | 0 |  | 270 | +17.90% |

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
