# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (345 so far, latest [2e77775](https://github.com/jinja2cpp/Jinja2Cpp/commit/2e77775614b628b53714d583f8531f7ebd0d9c31) on 2026-12-31). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,897 | +0.05% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,991 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 333,100 | +0.02% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,143 | +0.16% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,672 | -0.60% |  | 550 | 0% |  | 16,760 | +0.19% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 383,040 | +0.01% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,256 | +0.21% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 726,851 | -0.61% |  | 773 | 0% |  | 15,592 | 0% | +0.93% |
| [Load/chat_qwen](#loadchat_qwen) | 259,148 | +0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 262,732 | +0.28% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,083 | -0.90% |  | 595 | 0% |  | 9,904 | -0.16% | +1.48% |
| [Load/config_file](#loadconfig_file) | 92,818 | -0.02% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,222,304 | +0.10% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,828,524 | -0.51% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,677 | +0.05% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 598,195 | +0.14% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,395 | +0.06% | -78.76% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,927 | +0.01% | -58.76% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 419,118 | -26.56% |  | 113 | 0% |  | 24,472 | -0.07% | 0% |
| [Load/expressions](#loadexpressions) | 43,874 | +0.05% | -78.72% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,724 | -0.06% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 66,985 | +0.02% | -75.59% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,691 | +0.09% | -72.15% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 31,986 | -0.17% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,789 | +0.07% | -79.47% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,992 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 542,041 | -1.56% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,532 | +0.05% | -79.22% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,962 | 0% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,663 | -0.10% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,543 | +0.16% | -77.87% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,273 | -0.04% | -61.75% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,520 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,360 | +0.26% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,621 | -0.62% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,521,774 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,660 | +0.24% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,812 | -0.96% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 544,126 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,494 | +0.24% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,426 | -0.82% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,866 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,352 | +0.22% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,246 | -0.74% |  | 209 | 0% |  | 6,792 | -0.47% | +0.95% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,786 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,240 | +0.13% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 206,078 | -1.05% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,803 | +0.01% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,834 | +0.24% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,654 | -0.88% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 478,042 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,788 | +0.19% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 174,824 | -0.78% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 279,176 | +0.01% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,200 | +0.21% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,288 | -0.84% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,173 | +0.03% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,097,936 | +0.01% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,522,339 | -0.99% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 20,915 | +0.10% | -81.67% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,037 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 210,009 | -1.34% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,137 | +0.05% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,043 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,166 | -0.24% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,155 | +0.05% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 637,409 | +0.16% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,400 | +0.89% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,466 | +0.22% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 145,978 | -0.11% | -83.52% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,381 | +0.01% | -76.58% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 623,030 | 0% | -75.69% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 831,887 | -0.72% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,712,945 | -0.02% | -80.27% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,107 | 0% | -67.69% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 993,239 | -2.01% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,057 | +0.06% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,240 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,069 | -0.26% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,014 | +0.12% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,243 | 0% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,343 | -0.64% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 270,252 | +0.02% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,171 | +0.08% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,246 | -0.72% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,717 | +0.11% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,040 | -2.45% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,790 | -1.92% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,518 | +0.05% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,341 | +0.04% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,755 | -0.88% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,191 | +0.09% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,763 | +0.04% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 43,960 | +0.05% | -81.50% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,932,276 | 0% | -60.08% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,859,878 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,931,805 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,689,667 | -0.16% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,484 | +0.04% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,277,853 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,101,660 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,277,217 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 450,686 | +0.02% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,265 | +0.07% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,850,778 | 0% |  | 2,012 | 0% |  | 519,784 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,136,058 | -0.50% |  | 2,014 | 0% |  | 519,800 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,685 | +0.15% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,746 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,804,516 | +0.41% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,951 | +0.68% | -69.50% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,038 | +0.08% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,782 | +0.40% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,853,341 | -0.13% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 163,936 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,338 | +0.03% | -76.58% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,424 | +0.03% | -74.62% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 673,176 | -0.22% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,637 | +0.30% | -77.77% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,236 | +0.06% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,671 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,638,050 | -0.66% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,102 | +0.10% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,094 | -0.15% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,885 | -0.63% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 27,811 | +0.07% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,789 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,680 | -0.73% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 81 | -16.49% | 54 | -14.29% | 0 |  | 2,020 | +2.02% |
| Render/big_int_radix | 364,108 | -0.01% | 350,908 | 0% | 0 |  | 4,206 | -14.30% |
| Load/chat_llama | 767 | -3.03% | 781 | -1.76% | 0 |  | 8,031 | +2.24% |
| Render/chat_llama | 1,201 | +0.50% | 539 | -0.37% | 0 |  | 4,407 | -2.04% |
| Render/chat_llama@reflect | 1,861 | +0.98% | 772 | -0.64% | 0 |  | 7,745 | +1.44% |
| Load/chat_mistral | 1,193 | -3.32% | 1,121 | -1.06% | 0 |  | 9,331 | +1.31% |
| Render/chat_mistral | 2,081 | +4.36% | 607 | -1.46% | 0 |  | 10,784 | +2.44% |
| Render/chat_mistral@reflect | 3,057 | +1.26% | 874 | -4.38% | 0 |  | 15,575 | -0.70% |
| Load/chat_qwen | 539 | -3.75% | 663 | +0.45% | 0 |  | 4,960 | +4.01% |
| Render/chat_qwen | 1,117 | +0.72% | 414 | +0.73% | 0 |  | 3,761 | -1.93% |
| Render/chat_qwen@reflect | 1,672 | +4.50% | 621 | +4.02% | 0 |  | 7,143 | +5.08% |
| Load/config_file | 191 | -2.55% | 192 | -2.54% | 0 |  | 2,794 | +0.68% |
| Render/config_file | 6,279 | -3.68% | 1,645 | -2.08% | 0 |  | 46,210 | -6.56% |
| Render/config_file@reflect | 9,548 | -0.13% | 2,679 | +3.92% | 0 |  | 68,300 | -3.16% |
| Load/cycler_methods | 32 | -28.89% | 38 | -24.00% | 0 |  | 1,444 | +5.02% |
| Render/cycler_methods | 43 | -17.31% | 27 | -3.57% | 0 |  | 3,729 | -20.66% |
| Load/dict_ops | 39 | -4.88% | 21 | -19.23% | 0 |  | 1,386 | +1.46% |
| Render/dict_ops | 692 | -1.14% | 396 | -0.25% | 0 |  | 778 | -1.77% |
| Render/dict_ops@reflect | 447 | -3.66% | 370 | -17.23% | 0 |  | 907 | +1.57% |
| Load/expressions | 45 | +15.38% | 32 | +10.34% | 0 |  | 1,389 | +2.21% |
| Render/expressions | 6 | +100.00% | 2 | -33.33% | 0 |  | 306 | -12.57% |
| Load/filters | 85 | -7.61% | 58 | +13.73% | 0 |  | 1,792 | +0.96% |
| Render/filters | 8 | -38.46% | 2 | -33.33% | 0 |  | 699 | -4.51% |
| Render/filters@reflect | 38 | +46.15% | 11 | +37.50% | 0 |  | 844 | -1.75% |
| Load/for_filter_if | 24 | +4.35% | 11 | 0% | 0 |  | 1,096 | +0.64% |
| Render/for_filter_if | 1,705 | -0.29% | 80 | -1.23% | 0 |  | 115 | -27.22% |
| Render/for_filter_if@reflect | 987 | +0.20% | 54 | +8.00% | 0 |  | 298 | -0.33% |
| Load/for_loop_vars | 29 | +38.10% | 19 | +35.71% | 0 |  | 1,122 | +1.36% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 135 | -6.90% |
| Render/for_loop_vars@reflect | 58 | +7.41% | 10 | +11.11% | 0 |  | 237 | -4.44% |
| Load/for_range | 15 | +66.67% | 13 | +18.18% | 0 |  | 789 | +4.50% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 142 | -15.48% |
| Load/hf_deepseek_v31 | 1,023 | -0.10% | 995 | +0.61% | 0 |  | 7,031 | +3.21% |
| Render/hf_deepseek_v31 | 397 | +8.47% | 75 | +2.74% | 0 |  | 1,388 | -3.07% |
| Render/hf_deepseek_v31@reflect | 509 | +1.60% | 102 | -5.56% | 0 |  | 2,216 | -2.46% |
| Load/hf_gpt_oss | 4,714 | -1.11% | 3,425 | -0.44% | 0 |  | 24,797 | -1.23% |
| Render/hf_gpt_oss | 1,326 | +3.67% | 398 | +1.79% | 1 |  | 4,869 | +0.21% |
| Render/hf_gpt_oss@reflect | 1,700 | +5.39% | 530 | +1.53% | 1 |  | 6,735 | +0.39% |
| Load/hf_hermes2pro | 1,770 | -0.84% | 1,495 | -0.27% | 0 |  | 11,878 | +0.86% |
| Render/hf_hermes2pro | 774 | +0.91% | 202 | -2.88% | 0 |  | 4,444 | +0.18% |
| Render/hf_hermes2pro@reflect | 1,012 | +2.33% | 293 | +3.90% | 0 |  | 5,968 | -0.07% |
| Load/hf_mistral_nemo | 1,423 | -1.93% | 1,298 | -0.15% | 0 |  | 10,503 | +0.61% |
| Render/hf_mistral_nemo | 847 | +1.32% | 231 | -0.43% | 0 |  | 3,755 | +0.91% |
| Render/hf_mistral_nemo@reflect | 1,091 | +1.11% | 295 | +0.34% | 0 |  | 5,061 | -2.09% |
| Load/hf_mistral_small | 1,902 | -1.81% | 1,669 | -1.13% | 0 |  | 12,090 | +1.18% |
| Render/hf_mistral_small | 1,011 | +0.20% | 294 | +1.03% | 0 |  | 3,817 | +0.08% |
| Render/hf_mistral_small@reflect | 1,224 | +3.03% | 354 | -3.54% | 0 |  | 5,128 | -1.04% |
| Load/hf_qwen25 | 539 | -2.00% | 630 | -1.72% | 0 |  | 5,025 | +4.08% |
| Render/hf_qwen25 | 378 | +2.72% | 114 | -7.32% | 0 |  | 1,387 | -1.56% |
| Render/hf_qwen25@reflect | 542 | +2.85% | 172 | +0.58% | 0 |  | 2,360 | +0.34% |
| Load/hf_qwen3 | 1,515 | -1.88% | 1,303 | -0.31% | 0 |  | 9,784 | +2.45% |
| Render/hf_qwen3 | 700 | +0.29% | 198 | -1.00% | 0 |  | 2,796 | +0.36% |
| Render/hf_qwen3@reflect | 907 | +2.95% | 255 | -0.78% | 0 |  | 3,982 | +1.87% |
| Load/hf_smollm3 | 519 | -1.14% | 604 | -0.49% | 0 |  | 4,608 | 0% |
| Render/hf_smollm3 | 166 | -3.49% | 26 | -3.70% | 0 |  | 1,229 | -4.21% |
| Render/hf_smollm3@reflect | 248 | +8.30% | 45 | +7.14% | 0 |  | 1,733 | +4.33% |
| Load/html_autoescape | 487 | -2.79% | 543 | -0.37% | 0 |  | 4,332 | +4.29% |
| Render/html_autoescape | 3,710 | +1.01% | 1,408 | +7.73% | 0 |  | 35,402 | +3.34% |
| Render/html_autoescape@reflect | 5,330 | -9.92% | 1,476 | -18.72% | 0 |  | 42,215 | +0.93% |
| Load/inheritance | 8 | +166.67% | 5 | +66.67% | 0 |  | 681 | 0% |
| Render/inheritance | 578 | -0.86% | 122 | +3.39% | 0 |  | 803 | -4.29% |
| Render/inheritance@reflect | 401 | -8.24% | 91 | -8.08% | 0 |  | 1,323 | -17.52% |
| Load/inja_medium_template | 26 | -18.75% | 23 | +9.52% | 0 |  | 907 | -0.33% |
| Render/inja_medium_template | 111 | +0.91% | 311 | +0.32% | 0 |  | 128 | -24.26% |
| Render/inja_medium_template@reflect | 116 | -10.77% | 335 | +0.90% | 0 |  | 652 | -32.22% |
| Load/int_arith | 82 | -7.87% | 69 | -12.66% | 0 |  | 2,220 | +0.50% |
| Render/int_arith | 28 | +21.74% | 12 | +20.00% | 0 |  | 792 | +4.07% |
| Module/keep | 3 | +50.00% | 2 | 0% | 0 |  | 531 | +18.53% |
| Module/keep_written | 1,156 | +0.52% | 564 | 0% | 0 |  | 793 | -1.49% |
| Load/large_static | 1,918 | 0% | 906 | -0.11% | 0 |  | 225 | -21.33% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | +100.00% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 78 | -2.50% | 73 | +1.39% | 0 |  | 1,745 | -2.35% |
| Render/macros | 751 | -0.53% | 217 | +0.46% | 0 |  | 1,986 | +143.08% |
| Render/macros@reflect | 522 | 0% | 233 | +1.30% | 0 |  | 8,107 | +41.76% |
| Load/many_tags | 28,162 | -4.45% | 22,951 | +0.08% | 0 |  | 249,028 | +2.69% |
| Render/many_tags | 6,097 | -0.41% | 770 | -2.65% | 0 |  | 73 | -2.67% |
| Render/many_tags@reflect | 6,152 | +0.07% | 779 | -5.92% | 0 |  | 118 | -15.71% |
| Load/minijinja_all_elements | 109 | +2.83% | 99 | -5.71% | 0 |  | 2,199 | +1.15% |
| Render/minijinja_all_elements | 399 | -1.97% | 210 | -0.94% | 0 |  | 1,006 | -1.37% |
| Render/minijinja_all_elements@reflect | 382 | -3.78% | 224 | +2.75% | 0 |  | 1,347 | -3.09% |
| Load/minijinja_comparison | 66 | +17.86% | 43 | +10.26% | 0 |  | 1,573 | +1.48% |
| Render/minijinja_comparison | 59 | +31.11% | 10 | +25.00% | 0 |  | 589 | +2.26% |
| Render/minijinja_comparison@reflect | 140 | +28.44% | 25 | +13.64% | 0 |  | 914 | -2.25% |
| Load/minijinja_macro_heavy | 711 | -1.80% | 734 | -0.94% | 0 |  | 6,055 | +1.17% |
| Render/minijinja_macro_heavy | 868 | -0.46% | 247 | +2.49% | 0 |  | 3,591 | -1.80% |
| Render/minijinja_macro_heavy@reflect | 1,144 | -0.69% | 297 | -8.05% | 0 |  | 5,942 | -4.30% |
| Load/minijinja_map_items | 7 | -36.36% | 5 | -16.67% | 0 |  | 824 | +1.23% |
| Render/minijinja_map_items | 57,658 | 0% | 12,550 | +0.02% | 0 |  | 232 | -4.13% |
| Render/minijinja_map_items@reflect | 70,289 | 0% | 25,063 | -0.02% | 0 |  | 326 | -9.94% |
| Load/minijinja_string_heavy | 251 | -6.34% | 239 | -4.02% | 0 |  | 3,038 | +4.98% |
| Render/minijinja_string_heavy | 250 | -9.09% | 99 | -2.94% | 0 |  | 798 | -3.74% |
| Render/minijinja_string_heavy@reflect | 338 | +0.90% | 131 | -3.68% | 0 |  | 1,410 | -2.42% |
| Load/minijinja_tuple_ops | 16 | -5.88% | 11 | -21.43% | 0 |  | 1,104 | -0.63% |
| Render/minijinja_tuple_ops | 1 | -50.00% | 1 | 0% | 0 |  | 313 | -13.54% |
| Load/mitsuhiko_table | 35 | -2.78% | 42 | -6.67% | 0 |  | 857 | -0.35% |
| Render/mitsuhiko_table | 10,064 | -0.01% | 6,309 | -0.03% | 0 |  | 235 | -6.37% |
| RenderSink/mitsuhiko_table | 9,958 | -0.04% | 1,181 | -0.34% | 0 |  | 193 | -6.31% |
| RenderTo/mitsuhiko_table | 10,052 | -0.01% | 6,246 | +0.02% | 0 |  | 221 | -7.92% |
| Render/mitsuhiko_table@reflect | 4,202 | -13.63% | 5,120 | -2.61% | 0 |  | 29,009 | +91.73% |
| Load/mitsuhiko_table_wide | 67 | -15.19% | 70 | -15.66% | 0 |  | 1,018 | -6.95% |
| Render/mitsuhiko_table_wide | 10,186 | -0.03% | 22,585 | +0.03% | 0 |  | 240 | -12.73% |
| RenderSink/mitsuhiko_table_wide | 10,019 | -0.17% | 1,240 | -0.40% | 0 |  | 200 | -6.54% |
| RenderTo/mitsuhiko_table_wide | 10,158 | -0.08% | 22,650 | -0.01% | 0 |  | 232 | -10.77% |
| Nested/new_template | 2,502 | +5.75% | 2,054 | +2.65% | 0 |  | 24,868 | -1.53% |
| Load/pair_filters | 21 | -4.55% | 12 | -14.29% | 0 |  | 1,159 | +1.22% |
| Render/pair_filters | 48,930 | 0% | 11,939 | 0% | 0 |  | 561 | -4.10% |
| Render/pair_filters@reflect | 52,487 | -0.06% | 17,166 | +0.14% | 0 |  | 665 | -9.52% |
| Load/pair_list | 7 | +250.00% | 5 | +66.67% | 0 |  | 573 | -4.34% |
| Render/pair_list | 9,369 | -1.05% | 2,896 | -0.58% | 0 |  | 123 | -12.14% |
| Render/pair_list@reflect | 6,090 | -0.05% | 559 | +0.18% | 0 |  | 807 | -94.51% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | -83.33% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 56 | -20.00% | 29 | -19.44% | 0 |  | 1,438 | +0.28% |
| Render/prompt_budget | 4,836 | +0.04% | 557 | +0.72% | 0 |  | 818 | -5.54% |
| Render/prompt_budget@reflect | 6,930 | +0.41% | 1,524 | -0.46% | 0 |  | 1,225 | +4.17% |
| Nested/shared_globals | 235 | +15.76% | 114 | +2.70% | 0 |  | 9,804 | -3.39% |
| Load/strings | 144 | -2.70% | 79 | -9.20% | 0 |  | 2,888 | -1.20% |
| Render/strings | 429 | +0.70% | 480 | +0.84% | 0 |  | 1,608 | +0.50% |
| Render/strings@reflect | 645 | 0% | 491 | -0.61% | 0 |  | 1,836 | +0.16% |
| Load/substitute | 2 | 0% | 4 | -20.00% | 0 |  | 109 | -28.76% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +66.67% |
| RenderTo/substitute | 2 | +100.00% | 0 |  | 0 |  | 5 | +25.00% |
| Load/tera_big_table | 8 | +300.00% | 6 | +200.00% | 0 |  | 547 | -5.03% |
| Render/tera_big_table | 6,686 | -0.01% | 1,649 | +0.18% | 0 |  | 72 | -37.39% |
| Render/tera_big_table@reflect | 2,776 | -0.86% | 1,648 | +1.10% | 0 |  | 2,432 | +53.54% |
| Load/tera_realistic | 3 | +200.00% | 4 | 0% | 0 |  | 538 | -1.65% |
| Render/tera_realistic | 218 | -8.40% | 86 | +3.61% | 0 |  | 1,212 | -0.08% |
| Render/tera_realistic@reflect | 291 | -5.83% | 96 | -11.93% | 0 |  | 1,350 | +0.75% |
| Load/tera_teams | 31 | +55.00% | 15 | +7.14% | 0 |  | 1,047 | +0.48% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 88 | -34.81% |
| Render/tera_teams@reflect | 13 | -7.14% | 2 | +100.00% | 0 |  | 251 | -15.77% |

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
