# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (342 so far, latest [2e01016](https://github.com/jinja2cpp/Jinja2Cpp/commit/2e010167e9b4e48aa16d22dd6aa3f44a7b31b86e) on 2026-12-31). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,871 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,580,447 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 332,987 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,158 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 488,058 | -0.07% |  | 550 | 0% |  | 16,728 | 0% | +0.38% |
| [Load/chat_mistral](#loadchat_mistral) | 382,979 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 453,431 | 0% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 731,493 | -0.05% |  | 773 | 0% |  | 15,592 | 0% | +0.93% |
| [Load/chat_qwen](#loadchat_qwen) | 259,121 | +0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 262,001 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 488,493 | -0.09% |  | 595 | 0% |  | 9,920 | 0% | +1.64% |
| [Load/config_file](#loadconfig_file) | 92,852 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,220,992 | 0% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,837,967 | -0.05% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,657 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 597,643 | +0.05% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,375 | 0% | -78.77% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,877 | 0% | -58.76% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 570,694 | 0% |  | 113 | 0% |  | 24,488 | 0% | +0.07% |
| [Load/expressions](#loadexpressions) | 43,854 | 0% | -78.73% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,724 | 0% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 66,980 | 0% | -75.59% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,628 | +0.09% | -72.22% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 31,995 | +0.07% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,769 | 0% | -79.49% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,992 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 550,620 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,512 | +0.06% | -79.24% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,962 | 0% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,853 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,523 | 0% | -77.91% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,273 | 0% | -61.75% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,535 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,155 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 124,394 | -0.04% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,521,641 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,157 | 0% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 239,979 | -0.08% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 544,106 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,146 | +0.42% |  | 150 | 0% |  | 4,656 | +1.57% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 227,291 | +0.09% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,812 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,044 | +0.01% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 199,720 | -0.04% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,726 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 132,982 | +0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 208,256 | -0.04% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,786 | +0.01% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,658 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 132,835 | -0.07% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 478,013 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,516 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 176,135 | -0.06% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 279,156 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,376 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 83,281 | 0% |  | 95 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,106 | +0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,097,608 | +0.01% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,537,459 | -0.10% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 20,873 | 0% | -81.71% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,037 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 212,873 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,118 | +0.02% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,040 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,245,384 | 0% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,063 | -0.02% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 636,402 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,294 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,360 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 146,136 | 0% | -83.51% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,351 | 0% | -76.60% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 623,030 | 0% | -75.69% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 837,916 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,710,802 | 0% | -80.28% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 672,207 | 0% | -67.73% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,012,739 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 73,966 | +0.03% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 317,640 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,415 | -0.01% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 45,959 | +0.05% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,213 | 0% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,572 | -0.11% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 270,152 | +0.02% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 148,957 | -0.02% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 240,902 | -0.07% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,698 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,536,049 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,469,805 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,474 | +0.04% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,151 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 136,806 | -0.06% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,172 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,563 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 43,940 | 0% | -81.50% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,932,276 | 0% | -60.08% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,859,878 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,931,805 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,705,643 | 0% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,465 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,277,853 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,101,660 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,277,217 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 450,486 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,245 |  |  | 8 |  |  | 2,232 |  | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,850,778 |  |  | 2,012 |  |  | 519,784 |  | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,171,725 |  |  | 2,014 |  |  | 519,816 |  | 0% |
| [Load/pair_list](#loadpair_list) | 13,665 |  |  | 6 |  |  | 1,288 |  | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,746 |  |  | 2,018 |  |  | 72,920 |  | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,772,505 |  |  | 10,004 |  |  | 36,472 |  | 0% |
| [Load/plain_text](#loadplain_text) | 2,931 | 0% | -69.71% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,018 | +0.04% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,300,598 | -0.07% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,855,794 | -0.04% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 163,926 | +0.01% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,335 | +0.02% | -76.59% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 531,969 | +0.01% | -74.64% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 674,384 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,617 | 0% | -77.84% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,225 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,671 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,675,639 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,060 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,159 | +0.15% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,204 | +0.51% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 27,791 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,789 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,797 | 0% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 104 | +6.12% | 64 | +3.23% | 0 |  | 2,070 | -2.31% |
| Render/big_int_radix | 364,085 | +0.01% | 350,889 | 0% | 0 |  | 4,043 | +2.61% |
| Load/chat_llama | 776 | -1.52% | 785 | +0.26% | 0 |  | 8,598 | +1.14% |
| Render/chat_llama | 1,222 | -1.05% | 546 | 0% | 0 |  | 4,271 | -5.99% |
| Render/chat_llama@reflect | 1,882 | -1.21% | 771 | -0.90% | 0 |  | 7,582 | -1.07% |
| Load/chat_mistral | 1,198 | +0.50% | 1,128 | -0.35% | 0 |  | 10,069 | +1.43% |
| Render/chat_mistral | 2,004 | -2.24% | 610 | +0.99% | 0 |  | 10,308 | +0.77% |
| Render/chat_mistral@reflect | 3,101 | +0.10% | 912 | +2.70% | 0 |  | 15,319 | -2.41% |
| Load/chat_qwen | 542 | -0.37% | 660 | +0.15% | 0 |  | 5,348 | +1.46% |
| Render/chat_qwen | 1,129 | -2.84% | 411 | -0.96% | 0 |  | 3,845 | +1.18% |
| Render/chat_qwen@reflect | 1,673 | +1.09% | 599 | +0.17% | 0 |  | 6,677 | -4.60% |
| Load/config_file | 176 | -3.30% | 196 | -1.01% | 0 |  | 2,900 | -0.21% |
| Render/config_file | 6,704 | +1.96% | 1,675 | +4.82% | 0 |  | 44,566 | +1.21% |
| Render/config_file@reflect | 9,674 | +1.52% | 2,590 | +8.23% | 0 |  | 68,949 | +1.82% |
| Load/cycler_methods | 27 | -15.62% | 37 | 0% | 0 |  | 1,495 | -1.45% |
| Render/cycler_methods | 63 | +23.53% | 33 | +13.79% | 0 |  | 3,180 | -49.10% |
| Load/dict_ops | 25 | -24.24% | 18 | -25.00% | 0 |  | 1,422 | -0.42% |
| Render/dict_ops | 703 | +1.44% | 401 | +0.75% | 0 |  | 756 | +4.71% |
| Render/dict_ops@reflect | 460 | -2.95% | 449 | +1.35% | 0 |  | 849 | +0.71% |
| Load/expressions | 30 | -9.09% | 22 | -12.00% | 0 |  | 1,400 | -2.30% |
| Render/expressions | 5 | +66.67% | 4 | +300.00% | 0 |  | 329 | +8.22% |
| Load/filters | 84 | -4.55% | 52 | -5.45% | 0 |  | 2,114 | -0.61% |
| Render/filters | 13 | -7.14% | 5 | 0% | 0 |  | 709 | -1.66% |
| Render/filters@reflect | 24 | -11.11% | 8 | 0% | 0 |  | 854 | +0.83% |
| Load/for_filter_if | 23 | +64.29% | 15 | +25.00% | 0 |  | 1,135 | +1.25% |
| Render/for_filter_if | 1,705 | -0.06% | 80 | 0% | 0 |  | 154 | +6.21% |
| Render/for_filter_if@reflect | 984 | -0.10% | 51 | +6.25% | 0 |  | 251 | -9.06% |
| Load/for_loop_vars | 33 | +22.22% | 18 | +5.88% | 0 |  | 1,159 | +0.52% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 146 | +31.53% |
| Render/for_loop_vars@reflect | 53 | +103.85% | 9 | +125.00% | 0 |  | 227 | -3.81% |
| Load/for_range | 7 | +75.00% | 7 | 0% | 0 |  | 824 | +1.35% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 126 | -17.11% |
| Load/hf_deepseek_v31 | 1,011 | -0.59% | 978 | -1.11% | 0 |  | 7,659 | +2.61% |
| Render/hf_deepseek_v31 | 378 | +1.89% | 77 | 0% | 0 |  | 1,392 | +1.09% |
| Render/hf_deepseek_v31@reflect | 506 | +3.05% | 110 | 0% | 0 |  | 2,135 | -6.28% |
| Load/hf_gpt_oss | 4,708 | +0.06% | 3,414 | -0.15% | 0 |  | 27,226 | +0.95% |
| Render/hf_gpt_oss | 1,304 | +1.16% | 388 | -0.51% | 0 | -100.00% | 4,774 | -0.62% |
| Render/hf_gpt_oss@reflect | 1,651 | +1.16% | 524 | -1.32% | 0 | -100.00% | 6,653 | -1.71% |
| Load/hf_hermes2pro | 1,751 | +0.23% | 1,488 | 0% | 0 |  | 12,877 | +1.54% |
| Render/hf_hermes2pro | 773 | -0.90% | 206 | +3.52% | 0 |  | 4,374 | +2.03% |
| Render/hf_hermes2pro@reflect | 1,009 | +3.49% | 280 | -1.75% | 0 |  | 5,870 | -0.09% |
| Load/hf_mistral_nemo | 1,458 | 0% | 1,304 | -1.81% | 0 |  | 11,363 | +2.07% |
| Render/hf_mistral_nemo | 845 | -1.63% | 230 | +0.44% | 0 |  | 3,766 | +2.53% |
| Render/hf_mistral_nemo@reflect | 1,098 | -0.90% | 294 | -0.34% | 0 |  | 5,037 | -3.30% |
| Load/hf_mistral_small | 1,917 | -0.42% | 1,679 | 0% | 0 |  | 13,127 | +2.20% |
| Render/hf_mistral_small | 1,016 | +1.70% | 293 | -1.68% | 0 |  | 3,788 | -0.24% |
| Render/hf_mistral_small@reflect | 1,211 | +0.17% | 358 | -1.92% | 0 |  | 5,052 | -3.11% |
| Load/hf_qwen25 | 540 | +1.50% | 633 | +0.32% | 0 |  | 5,423 | +1.74% |
| Render/hf_qwen25 | 382 | +3.80% | 123 | -3.15% | 0 |  | 1,399 | +2.04% |
| Render/hf_qwen25@reflect | 554 | +2.03% | 169 | -1.17% | 0 |  | 2,280 | -1.81% |
| Load/hf_qwen3 | 1,513 | -0.33% | 1,299 | -0.23% | 0 |  | 10,399 | +1.26% |
| Render/hf_qwen3 | 687 | -3.10% | 202 | +1.51% | 0 |  | 2,828 | +1.91% |
| Render/hf_qwen3@reflect | 891 | +0.11% | 255 | -1.16% | 0 |  | 3,894 | -1.07% |
| Load/hf_smollm3 | 515 | -1.72% | 605 | +0.17% | 0 |  | 5,298 | +2.93% |
| Render/hf_smollm3 | 186 | +20.00% | 21 | +5.00% | 0 |  | 1,163 | -2.60% |
| Render/hf_smollm3@reflect | 234 | -1.27% | 40 | +5.26% | 0 |  | 1,614 | -7.13% |
| Load/html_autoescape | 485 | +1.68% | 546 | +0.18% | 0 |  | 4,553 | +1.09% |
| Render/html_autoescape | 3,520 | -11.13% | 1,288 | -16.85% | 0 |  | 35,960 | +6.83% |
| Render/html_autoescape@reflect | 5,856 | +24.86% | 1,832 | +1.50% | 0 |  | 43,453 | +5.08% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 702 | 0% |
| Render/inheritance | 582 | +0.69% | 113 | -3.42% | 0 |  | 1,161 | +42.80% |
| Render/inheritance@reflect | 401 | -3.37% | 88 | -1.12% | 0 |  | 2,259 | -23.66% |
| Load/inja_medium_template | 22 | -21.43% | 18 | -18.18% | 0 |  | 986 | +6.94% |
| Render/inja_medium_template | 110 | +0.92% | 306 | 0% | 0 |  | 187 | +3.31% |
| Render/inja_medium_template@reflect | 133 | +6.40% | 334 | +0.60% | 0 |  | 285 | -47.61% |
| Load/int_arith | 75 | -2.60% | 78 | +1.30% | 0 |  | 2,370 | +0.59% |
| Render/int_arith | 43 | +53.57% | 19 | +58.33% | 0 |  | 759 | +2.43% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 500 | +0.81% |
| Module/keep_written | 1,149 | 0% | 566 | 0% | 0 |  | 798 | +1.53% |
| Load/large_static | 1,920 | +0.10% | 907 | 0% | 0 |  | 286 | -7.14% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 14 | +250.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 72 | 0% | 65 | -5.80% | 0 |  | 1,828 | +1.95% |
| Render/macros | 761 | +1.33% | 224 | +3.70% | 0 |  | 616 | -22.32% |
| Render/macros@reflect | 544 | -4.90% | 240 | +3.00% | 0 |  | 3,691 | -7.75% |
| Load/many_tags | 27,864 | -0.57% | 22,780 | -0.22% | 0 |  | 263,513 | +1.98% |
| Render/many_tags | 6,135 | +0.33% | 795 | +2.19% | 0 |  | 101 | -12.17% |
| Render/many_tags@reflect | 6,163 | +0.46% | 832 | +2.46% | 0 |  | 153 | -22.34% |
| Load/minijinja_all_elements | 99 | -11.61% | 96 | -5.88% | 0 |  | 2,369 | +3.27% |
| Render/minijinja_all_elements | 401 | +1.26% | 206 | -1.90% | 0 |  | 1,006 | -1.85% |
| Render/minijinja_all_elements@reflect | 383 | -0.78% | 215 | -2.27% | 0 |  | 1,328 | -3.77% |
| Load/minijinja_comparison | 48 | -35.14% | 40 | -25.93% | 0 |  | 1,698 | +4.11% |
| Render/minijinja_comparison | 54 | +12.50% | 9 | 0% | 0 |  | 585 | +1.04% |
| Render/minijinja_comparison@reflect | 115 | +1.77% | 21 | -4.55% | 0 |  | 914 | -4.29% |
| Load/minijinja_macro_heavy | 717 | -1.38% | 745 | -1.59% | 0 |  | 6,359 | +1.02% |
| Render/minijinja_macro_heavy | 862 | +4.48% | 244 | +8.44% | 0 |  | 3,488 | +1.04% |
| Render/minijinja_macro_heavy@reflect | 1,181 | +5.16% | 323 | +11.38% | 0 |  | 5,887 | -4.73% |
| Load/minijinja_map_items | 4 | -42.86% | 5 | -28.57% | 0 |  | 868 | +0.23% |
| Render/minijinja_map_items | 57,656 | 0% | 12,548 | -0.01% | 0 |  | 234 | +12.50% |
| Render/minijinja_map_items@reflect | 70,289 | 0% | 25,067 | -0.01% | 0 |  | 337 | +1.51% |
| Load/minijinja_string_heavy | 261 | -4.04% | 238 | -0.42% | 0 |  | 3,189 | +2.31% |
| Render/minijinja_string_heavy | 271 | +8.40% | 95 | +3.26% | 0 |  | 825 | -4.95% |
| Render/minijinja_string_heavy@reflect | 347 | +4.83% | 138 | +3.76% | 0 |  | 1,413 | -0.84% |
| Load/minijinja_tuple_ops | 7 | -30.00% | 6 | -25.00% | 0 |  | 1,137 | +0.71% |
| Render/minijinja_tuple_ops | 2 | +100.00% | 1 | 0% | 0 |  | 353 | +11.71% |
| Load/mitsuhiko_table | 35 | +9.38% | 46 | +4.55% | 0 |  | 944 | +3.74% |
| Render/mitsuhiko_table | 10,077 | -0.20% | 6,317 | +0.08% | 0 |  | 222 | -3.06% |
| RenderSink/mitsuhiko_table | 9,999 | +0.34% | 1,185 | -0.34% | 0 |  | 151 | -22.16% |
| RenderTo/mitsuhiko_table | 10,067 | -0.18% | 6,250 | -0.11% | 0 |  | 195 | -12.16% |
| Render/mitsuhiko_table@reflect | 4,801 | +6.48% | 5,260 | +0.19% | 0 |  | 6,127 | -84.66% |
| Load/mitsuhiko_table_wide | 92 | +21.05% | 87 | +10.13% | 0 |  | 1,069 | +0.47% |
| Render/mitsuhiko_table_wide | 10,179 | -0.40% | 22,579 | -0.03% | 0 |  | 203 | -21.01% |
| RenderSink/mitsuhiko_table_wide | 10,039 | +0.11% | 1,245 | -0.16% | 0 |  | 151 | -27.05% |
| RenderTo/mitsuhiko_table_wide | 10,161 | 0% | 22,650 | -0.03% | 0 |  | 179 | -26.03% |
| Nested/new_template | 2,431 | -0.37% | 1,999 | -1.38% | 0 |  | 25,246 | -0.02% |
| Load/pair_filters | 20 |  | 8 |  | 0 |  | 1,216 |  |
| Render/pair_filters | 48,932 |  | 11,939 |  | 0 |  | 541 |  |
| Render/pair_filters@reflect | 52,517 |  | 17,142 |  | 0 |  | 687 |  |
| Load/pair_list | 2 |  | 3 |  | 0 |  | 600 |  |
| Render/pair_list | 9,444 |  | 2,917 |  | 0 |  | 188 |  |
| Render/pair_list@reflect | 6,096 |  | 577 |  | 0 |  | 60,474 |  |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | -50.00% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 52 | -1.89% | 37 | -9.76% | 0 |  | 1,484 | -0.93% |
| Render/prompt_budget | 4,854 | +0.52% | 556 | +0.54% | 0 |  | 1,007 | +24.78% |
| Render/prompt_budget@reflect | 6,903 | +0.07% | 1,531 | +1.06% | 0 |  | 1,643 | +24.85% |
| Nested/shared_globals | 305 | +9.32% | 105 | -21.05% | 0 |  | 9,854 | -0.57% |
| Load/strings | 132 | 0% | 79 | -9.20% | 0 |  | 2,955 | -1.50% |
| Render/strings | 419 | -2.78% | 477 | -0.21% | 0 |  | 2,543 | +3.75% |
| Render/strings@reflect | 635 | +5.66% | 489 | -0.41% | 0 |  | 2,788 | +51.52% |
| Load/substitute | 1 | -50.00% | 5 | 0% | 0 |  | 135 | +8.00% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 12 | +200.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +66.67% |
| Load/tera_big_table | 1 | -50.00% | 2 | -33.33% | 0 |  | 587 | +6.92% |
| Render/tera_big_table | 6,699 | +0.19% | 1,647 | 0% | 0 |  | 102 | -2.86% |
| Render/tera_big_table@reflect | 3,042 | +8.92% | 1,633 | +0.18% | 0 |  | 740 | -82.88% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 521 | -2.80% |
| Render/tera_realistic | 242 | +13.62% | 83 | +1.22% | 0 |  | 1,198 | -0.66% |
| Render/tera_realistic@reflect | 295 | +3.51% | 106 | +10.42% | 0 |  | 1,335 | 0% |
| Load/tera_teams | 19 | +26.67% | 8 | -27.27% | 0 |  | 1,092 | +0.28% |
| Render/tera_teams | 3 | -25.00% | 1 | 0% | 0 |  | 129 | +2.38% |
| Render/tera_teams@reflect | 16 | +128.57% | 3 | +200.00% | 0 |  | 259 | +12.61% |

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
