# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (343 so far, latest [cbfb463](https://github.com/jinja2cpp/Jinja2Cpp/commit/cbfb46312238ac1adbf6e898abdb8d08ffa98420) on 2026-12-31). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,871 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,580,007 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 332,987 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 282,703 | -0.16% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 487,603 | -0.09% |  | 550 | 0% |  | 16,728 | 0% | +0.38% |
| [Load/chat_mistral](#loadchat_mistral) | 382,986 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 453,287 | -0.03% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 731,349 | -0.02% |  | 773 | 0% |  | 15,592 | 0% | +0.93% |
| [Load/chat_qwen](#loadchat_qwen) | 259,121 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 262,006 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 488,498 | 0% |  | 595 | 0% |  | 9,920 | 0% | +1.64% |
| [Load/config_file](#loadconfig_file) | 92,852 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,221,092 | +0.01% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,838,067 | +0.01% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,657 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 597,643 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,375 | 0% | -78.77% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,877 | 0% | -58.76% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 570,694 | 0% |  | 113 | 0% |  | 24,488 | 0% | +0.07% |
| [Load/expressions](#loadexpressions) | 43,854 | 0% | -78.73% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,924 | +0.06% | -62.82% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 66,980 | 0% | -75.59% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,679 | +0.21% | -72.17% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,046 | +0.16% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,769 | 0% | -79.49% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,992 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 550,620 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,512 | 0% | -79.24% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,962 | 0% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,853 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,523 | 0% | -77.91% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,273 | 0% | -61.75% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,535 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,158 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 124,397 | 0% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,521,720 | +0.01% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,293 | +0.09% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 240,115 | +0.06% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 544,114 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,148 | 0% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 227,293 | 0% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,833 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,064 | +0.02% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 199,740 | +0.01% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,733 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 132,995 | +0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 208,269 | +0.01% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,786 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,659 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 132,836 | 0% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 478,014 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,588 | +0.07% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 176,207 | +0.04% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 279,156 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,075 | -0.51% |  | 53 | -3.64% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,995 | -0.34% |  | 93 | -2.11% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,127 | +0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,097,696 | +0.01% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,539,166 | +0.11% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 20,895 | +0.11% | -81.69% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,037 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 212,873 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,118 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,043 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,245,387 | 0% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,075 | +0.02% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 636,402 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,294 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,360 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 146,136 | 0% | -83.51% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,410 | +0.11% | -76.57% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 623,030 | 0% | -75.69% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 837,916 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,710,802 | 0% | -80.28% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,107 | +0.13% | -67.69% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,013,639 | +0.09% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,010 | +0.06% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,240 | +0.19% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 359,023 | +0.17% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 45,959 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,243 | +0.12% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,602 | +0.08% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 270,202 | +0.02% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,056 | +0.07% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 241,001 | +0.04% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,698 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,536,049 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,469,805 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,474 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,312 | +0.20% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 136,967 | +0.12% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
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
| [Nested/new_template](#nestednew_template) | 450,566 | +0.02% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,245 | 0% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,850,778 | 0% |  | 2,012 | 0% |  | 519,784 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,171,725 | 0% |  | 2,014 | 0% |  | 519,816 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,665 | 0% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,746 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,772,505 | 0% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,931 | 0% | -69.71% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,018 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,300,598 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,855,794 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 163,926 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,342 | +0.01% | -76.58% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,238 | +0.05% | -74.63% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 674,653 | +0.04% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,617 | 0% | -77.84% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,225 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,671 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,675,639 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,082 | +0.11% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,094 | -0.15% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,946 | -0.51% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 27,791 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,789 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,797 | 0% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 107 | +2.88% | 65 | +1.56% | 0 |  | 2,008 | -3.00% |
| Render/big_int_radix | 364,105 | +0.01% | 350,889 | 0% | 0 |  | 5,238 | +29.56% |
| Load/chat_llama | 780 | +0.52% | 790 | +0.64% | 0 |  | 8,198 | -4.65% |
| Render/chat_llama | 1,216 | -0.49% | 542 | -0.73% | 0 |  | 4,428 | +3.68% |
| Render/chat_llama@reflect | 1,881 | -0.05% | 788 | +2.20% | 0 |  | 7,824 | +3.19% |
| Load/chat_mistral | 1,214 | +1.34% | 1,130 | +0.18% | 0 |  | 9,653 | -4.13% |
| Render/chat_mistral | 2,009 | +0.25% | 616 | +0.98% | 0 |  | 10,395 | +0.84% |
| Render/chat_mistral@reflect | 3,043 | -1.87% | 904 | -0.88% | 0 |  | 15,317 | -0.01% |
| Load/chat_qwen | 549 | +1.29% | 663 | +0.45% | 0 |  | 5,328 | -0.37% |
| Render/chat_qwen | 1,084 | -3.99% | 410 | -0.24% | 0 |  | 3,846 | +0.03% |
| Render/chat_qwen@reflect | 1,622 | -3.05% | 598 | -0.17% | 0 |  | 7,164 | +7.29% |
| Load/config_file | 189 | +7.39% | 197 | +0.51% | 0 |  | 2,832 | -2.34% |
| Render/config_file | 6,801 | +1.45% | 1,713 | +2.27% | 0 |  | 48,994 | +9.94% |
| Render/config_file@reflect | 9,636 | -0.39% | 2,641 | +1.97% | 0 |  | 72,067 | +4.52% |
| Load/cycler_methods | 32 | +18.52% | 45 | +21.62% | 0 |  | 1,378 | -7.83% |
| Render/cycler_methods | 60 | -4.76% | 28 | -15.15% | 0 |  | 3,054 | -3.96% |
| Load/dict_ops | 35 | +40.00% | 23 | +27.78% | 0 |  | 1,377 | -3.16% |
| Render/dict_ops | 696 | -1.00% | 400 | -0.25% | 0 |  | 801 | +5.95% |
| Render/dict_ops@reflect | 465 | +1.09% | 450 | +0.22% | 0 |  | 1,083 | +27.56% |
| Load/expressions | 41 | +36.67% | 29 | +31.82% | 0 |  | 1,354 | -3.29% |
| Render/expressions | 6 | +20.00% | 4 | 0% | 0 |  | 322 | -2.13% |
| Load/filters | 95 | +13.10% | 59 | +13.46% | 0 |  | 1,814 | -14.19% |
| Render/filters | 8 | -38.46% | 2 | -60.00% | 0 |  | 760 | +7.19% |
| Render/filters@reflect | 22 | -8.33% | 8 | 0% | 0 |  | 909 | +6.44% |
| Load/for_filter_if | 16 | -30.43% | 9 | -40.00% | 0 |  | 1,121 | -1.23% |
| Render/for_filter_if | 1,709 | +0.23% | 79 | -1.25% | 0 |  | 182 | +18.18% |
| Render/for_filter_if@reflect | 985 | +0.10% | 50 | -1.96% | 0 |  | 336 | +33.86% |
| Load/for_loop_vars | 20 | -39.39% | 13 | -27.78% | 0 |  | 1,101 | -5.00% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 124 | -15.07% |
| Render/for_loop_vars@reflect | 45 | -15.09% | 9 | 0% | 0 |  | 232 | +2.20% |
| Load/for_range | 6 | -14.29% | 8 | +14.29% | 0 |  | 765 | -7.16% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 148 | +17.46% |
| Load/hf_deepseek_v31 | 1,007 | -0.40% | 985 | +0.72% | 0 |  | 7,264 | -5.16% |
| Render/hf_deepseek_v31 | 382 | +1.06% | 75 | -2.60% | 0 |  | 1,435 | +3.09% |
| Render/hf_deepseek_v31@reflect | 497 | -1.78% | 113 | +2.73% | 0 |  | 2,219 | +3.93% |
| Load/hf_gpt_oss | 4,740 | +0.68% | 3,433 | +0.56% | 0 |  | 26,543 | -2.51% |
| Render/hf_gpt_oss | 1,310 | +0.46% | 393 | +1.29% | 0 |  | 4,879 | +2.20% |
| Render/hf_gpt_oss@reflect | 1,657 | +0.36% | 522 | -0.38% | 0 |  | 6,752 | +1.49% |
| Load/hf_hermes2pro | 1,770 | +1.09% | 1,499 | +0.74% | 0 |  | 12,374 | -3.91% |
| Render/hf_hermes2pro | 774 | +0.13% | 203 | -1.46% | 0 |  | 4,461 | +1.99% |
| Render/hf_hermes2pro@reflect | 979 | -2.97% | 275 | -1.79% | 0 |  | 6,038 | +2.86% |
| Load/hf_mistral_nemo | 1,452 | -0.41% | 1,301 | -0.23% | 0 |  | 10,855 | -4.47% |
| Render/hf_mistral_nemo | 842 | -0.36% | 228 | -0.87% | 0 |  | 3,699 | -1.78% |
| Render/hf_mistral_nemo@reflect | 1,099 | +0.09% | 295 | +0.34% | 0 |  | 5,060 | +0.46% |
| Load/hf_mistral_small | 1,944 | +1.41% | 1,682 | +0.18% | 0 |  | 12,487 | -4.88% |
| Render/hf_mistral_small | 1,016 | 0% | 293 | 0% | 0 |  | 3,801 | +0.34% |
| Render/hf_mistral_small@reflect | 1,209 | -0.17% | 360 | +0.56% | 0 |  | 5,159 | +2.12% |
| Load/hf_qwen25 | 543 | +0.56% | 634 | +0.16% | 0 |  | 5,356 | -1.24% |
| Render/hf_qwen25 | 376 | -1.57% | 127 | +3.25% | 0 |  | 1,403 | +0.29% |
| Render/hf_qwen25@reflect | 557 | +0.54% | 173 | +2.37% | 0 |  | 2,426 | +6.40% |
| Load/hf_qwen3 | 1,533 | +1.32% | 1,311 | +0.92% | 0 |  | 10,210 | -1.82% |
| Render/hf_qwen3 | 681 | -0.87% | 196 | -2.97% | 0 |  | 2,810 | -0.64% |
| Render/hf_qwen3@reflect | 884 | -0.79% | 255 | 0% | 0 |  | 4,015 | +3.11% |
| Load/hf_smollm3 | 518 | +0.58% | 611 | +0.99% | 0 |  | 4,656 | -12.12% |
| Render/hf_smollm3 | 166 | -10.75% | 27 | +28.57% | 0 |  | 1,198 | +3.01% |
| Render/hf_smollm3@reflect | 228 | -2.56% | 44 | +10.00% | 0 |  | 1,632 | +1.12% |
| Load/html_autoescape | 488 | +0.62% | 548 | +0.37% | 0 |  | 4,379 | -3.82% |
| Render/html_autoescape | 3,409 | -3.15% | 1,403 | +8.93% | 0 |  | 34,585 | -3.82% |
| Render/html_autoescape@reflect | 5,432 | -7.24% | 2,024 | +10.48% | 0 |  | 42,808 | -1.48% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 715 | +1.85% |
| Render/inheritance | 583 | +0.17% | 114 | +0.88% | 0 |  | 805 | -30.66% |
| Render/inheritance@reflect | 397 | -1.00% | 91 | +3.41% | 0 |  | 1,355 | -40.02% |
| Load/inja_medium_template | 27 | +22.73% | 22 | +22.22% | 0 |  | 905 | -8.22% |
| Render/inja_medium_template | 107 | -2.73% | 306 | 0% | 0 |  | 149 | -20.32% |
| Render/inja_medium_template@reflect | 127 | -4.51% | 336 | +0.60% | 0 |  | 1,944 | +582.11% |
| Load/int_arith | 86 | +14.67% | 82 | +5.13% | 0 |  | 2,233 | -5.78% |
| Render/int_arith | 30 | -30.23% | 10 | -47.37% | 0 |  | 797 | +5.01% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 483 | -3.40% |
| Module/keep_written | 1,149 | 0% | 566 | 0% | 0 |  | 782 | -2.01% |
| Load/large_static | 1,919 | -0.05% | 907 | 0% | 0 |  | 237 | -17.13% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 4 | -71.43% |
| RenderSink/large_static | 1 | -50.00% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 4 | -20.00% |
| Load/macros | 74 | +2.78% | 68 | +4.62% | 0 |  | 1,787 | -2.24% |
| Render/macros | 753 | -1.05% | 222 | -0.89% | 0 |  | 1,914 | +210.71% |
| Render/macros@reflect | 521 | -4.23% | 231 | -3.75% | 0 |  | 4,959 | +34.35% |
| Load/many_tags | 28,180 | +1.13% | 22,857 | +0.34% | 0 |  | 258,259 | -1.99% |
| Render/many_tags | 6,131 | -0.07% | 790 | -0.63% | 0 |  | 102 | +0.99% |
| Render/many_tags@reflect | 6,158 | -0.08% | 832 | 0% | 0 |  | 147 | -3.92% |
| Load/minijinja_all_elements | 110 | +11.11% | 110 | +14.58% | 0 |  | 2,224 | -6.12% |
| Render/minijinja_all_elements | 398 | -0.75% | 202 | -1.94% | 0 |  | 1,012 | +0.60% |
| Render/minijinja_all_elements@reflect | 386 | +0.78% | 214 | -0.47% | 0 |  | 1,393 | +4.89% |
| Load/minijinja_comparison | 45 | -6.25% | 32 | -20.00% | 0 |  | 1,572 | -7.42% |
| Render/minijinja_comparison | 57 | +5.56% | 9 | 0% | 0 |  | 574 | -1.88% |
| Render/minijinja_comparison@reflect | 119 | +3.48% | 21 | 0% | 0 |  | 943 | +3.17% |
| Load/minijinja_macro_heavy | 710 | -0.98% | 741 | -0.54% | 0 |  | 6,174 | -2.91% |
| Render/minijinja_macro_heavy | 873 | +1.28% | 243 | -0.41% | 0 |  | 3,762 | +7.86% |
| Render/minijinja_macro_heavy@reflect | 1,159 | -1.86% | 326 | +0.93% | 0 |  | 6,258 | +6.30% |
| Load/minijinja_map_items | 4 | 0% | 4 | -20.00% | 0 |  | 809 | -6.80% |
| Render/minijinja_map_items | 57,656 | 0% | 12,548 | 0% | 0 |  | 218 | -6.84% |
| Render/minijinja_map_items@reflect | 70,289 | 0% | 25,067 | 0% | 0 |  | 321 | -4.75% |
| Load/minijinja_string_heavy | 269 | +3.07% | 256 | +7.56% | 0 |  | 2,918 | -8.50% |
| Render/minijinja_string_heavy | 265 | -2.21% | 91 | -4.21% | 0 |  | 899 | +8.97% |
| Render/minijinja_string_heavy@reflect | 333 | -4.03% | 132 | -4.35% | 0 |  | 1,634 | +15.64% |
| Load/minijinja_tuple_ops | 11 | +57.14% | 12 | +100.00% | 0 |  | 1,099 | -3.34% |
| Render/minijinja_tuple_ops | 1 | -50.00% | 1 | 0% | 0 |  | 346 | -1.98% |
| Load/mitsuhiko_table | 37 | +5.71% | 48 | +4.35% | 0 |  | 843 | -10.70% |
| Render/mitsuhiko_table | 10,079 | +0.02% | 6,311 | -0.09% | 0 |  | 258 | +16.22% |
| RenderSink/mitsuhiko_table | 9,980 | -0.19% | 1,188 | +0.25% | 0 |  | 205 | +35.76% |
| RenderTo/mitsuhiko_table | 10,055 | -0.12% | 6,248 | -0.03% | 0 |  | 242 | +24.10% |
| Render/mitsuhiko_table@reflect | 4,367 | -9.04% | 5,249 | -0.21% | 0 |  | 21,172 | +245.55% |
| Load/mitsuhiko_table_wide | 76 | -17.39% | 76 | -12.64% | 0 |  | 1,116 | +4.40% |
| Render/mitsuhiko_table_wide | 10,191 | +0.12% | 22,576 | -0.01% | 0 |  | 280 | +37.93% |
| RenderSink/mitsuhiko_table_wide | 10,049 | +0.10% | 1,235 | -0.80% | 0 |  | 207 | +37.09% |
| RenderTo/mitsuhiko_table_wide | 10,166 | +0.05% | 22,643 | -0.03% | 0 |  | 263 | +46.93% |
| Nested/new_template | 2,354 | -3.17% | 1,969 | -1.50% | 0 |  | 25,286 | +0.16% |
| Load/pair_filters | 21 | +5.00% | 10 | +25.00% | 0 |  | 1,141 | -6.17% |
| Render/pair_filters | 48,932 | 0% | 11,939 | 0% | 0 |  | 575 | +6.28% |
| Render/pair_filters@reflect | 52,516 | 0% | 17,142 | 0% | 0 |  | 702 | +2.18% |
| Load/pair_list | 1 | -50.00% | 3 | 0% | 0 |  | 562 | -6.33% |
| Render/pair_list | 9,404 | -0.42% | 2,910 | -0.24% | 0 |  | 180 | -4.26% |
| Render/pair_list@reflect | 6,093 | -0.05% | 575 | -0.35% | 0 |  | 50,683 | -16.19% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| Load/prompt_budget | 59 | +13.46% | 35 | -5.41% | 0 |  | 1,420 | -4.31% |
| Render/prompt_budget | 4,849 | -0.10% | 554 | -0.36% | 0 |  | 851 | -15.49% |
| Render/prompt_budget@reflect | 6,901 | -0.03% | 1,528 | -0.20% | 0 |  | 1,026 | -37.55% |
| Nested/shared_globals | 324 | +6.23% | 103 | -1.90% | 0 |  | 10,189 | +3.40% |
| Load/strings | 139 | +5.30% | 89 | +12.66% | 0 |  | 2,971 | +0.54% |
| Render/strings | 424 | +1.19% | 478 | +0.21% | 0 |  | 1,614 | -36.53% |
| Render/strings@reflect | 639 | +0.63% | 491 | +0.41% | 0 |  | 1,874 | -32.78% |
| Load/substitute | 1 | 0% | 4 | -20.00% | 0 |  | 147 | +8.89% |
| Render/substitute | 1 | 0% | 1 |  | 0 |  | 4 | -66.67% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| Load/tera_big_table | 2 | +100.00% | 2 | 0% | 0 |  | 529 | -9.88% |
| Render/tera_big_table | 6,696 | -0.04% | 1,647 | 0% | 0 |  | 115 | +12.75% |
| Render/tera_big_table@reflect | 2,761 | -9.24% | 1,631 | -0.12% | 0 |  | 2,361 | +219.05% |
| Load/tera_realistic | 0 | -100.00% | 4 | +33.33% | 0 |  | 552 | +5.95% |
| Render/tera_realistic | 216 | -10.74% | 87 | +4.82% | 0 |  | 1,247 | +4.09% |
| Render/tera_realistic@reflect | 291 | -1.36% | 96 | -9.43% | 0 |  | 1,362 | +2.02% |
| Load/tera_teams | 20 | +5.26% | 10 | +25.00% | 0 |  | 1,048 | -4.03% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 124 | -3.88% |
| Render/tera_teams@reflect | 7 | -56.25% | 3 | 0% | 0 |  | 310 | +19.69% |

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
