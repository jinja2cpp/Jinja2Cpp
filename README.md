# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (344 so far, latest [bb66685](https://github.com/jinja2cpp/Jinja2Cpp/commit/bb666853188766ccc4839a9e5254f8395f22aef3) on 2026-12-31). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,877 | +0.01% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,580,022 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 333,049 | +0.02% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 282,703 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 487,585 | 0% |  | 550 | 0% |  | 16,728 | 0% | +0.38% |
| [Load/chat_mistral](#loadchat_mistral) | 383,014 | +0.01% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 453,287 | 0% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 731,331 | 0% |  | 773 | 0% |  | 15,592 | 0% | +0.93% |
| [Load/chat_qwen](#loadchat_qwen) | 259,128 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 262,006 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 488,478 | 0% |  | 595 | 0% |  | 9,920 | 0% | +1.64% |
| [Load/config_file](#loadconfig_file) | 92,840 | -0.01% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,221,092 | 0% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,837,967 | -0.01% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,657 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 597,376 | -0.04% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,375 | 0% | -78.77% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,892 | +0.01% | -58.76% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 570,709 | 0% |  | 113 | 0% |  | 24,488 | 0% | +0.07% |
| [Load/expressions](#loadexpressions) | 43,854 | 0% | -78.73% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,939 | 0% | -62.82% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 66,972 | -0.01% | -75.60% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,670 | -0.04% | -72.18% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,042 | -0.01% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,769 | 0% | -79.49% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,992 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 550,618 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,512 | 0% | -79.24% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,962 | 0% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,851 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,523 | 0% | -77.91% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,288 | +0.04% | -61.73% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,535 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,158 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 124,391 | 0% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,521,772 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,293 | 0% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 240,107 | 0% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 544,106 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,148 | 0% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 227,283 | 0% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,845 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,064 | 0% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 199,732 | 0% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,775 | +0.01% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,067 | +0.05% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 208,261 | 0% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,779 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,659 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 132,826 | -0.01% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 478,027 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,588 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 176,197 | -0.01% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 279,156 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,075 | 0% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,985 | -0.01% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,112 | -0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,097,788 | +0.01% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,537,633 | -0.10% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 20,895 | 0% | -81.69% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,037 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 212,871 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,118 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,043 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,245,165 | -0.02% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,123 | +0.07% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 636,417 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,335 | +0.56% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,401 | +0.14% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 146,136 | 0% | -83.51% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,375 | -0.07% | -76.58% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 623,030 | 0% | -75.69% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 837,914 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,715,002 | +0.05% | -80.27% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,107 | 0% | -67.69% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,013,639 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,010 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,240 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 359,011 | 0% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 45,959 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,243 | 0% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,598 | -0.01% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 270,211 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,056 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 240,987 | -0.01% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,698 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,536,049 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,469,805 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,466 | -0.01% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,312 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 136,959 | -0.01% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,172 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,578 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 43,940 | 0% | -81.50% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,932,276 | 0% | -60.08% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,859,878 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,931,805 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,703,641 | -0.02% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,465 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,277,853 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,101,660 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,277,217 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 450,581 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,245 | 0% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,850,778 | 0% |  | 2,012 | 0% |  | 519,784 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,171,725 | 0% |  | 2,014 | 0% |  | 519,816 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,665 | 0% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,746 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,768,503 | -0.05% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,931 | 0% | -69.71% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,011 | -0.02% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,300,598 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,855,792 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 163,941 | +0.01% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,318 | -0.04% | -76.59% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,238 | 0% | -74.63% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 674,645 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,617 | 0% | -77.84% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,225 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,671 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,675,437 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,082 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,159 | +0.15% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,202 | +0.51% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 27,791 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,789 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,795 | -0.01% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 97 | -9.35% | 63 | -3.08% | 0 |  | 1,980 | -1.39% |
| Render/big_int_radix | 364,144 | +0.01% | 350,909 | +0.01% | 0 |  | 4,908 | -6.30% |
| Load/chat_llama | 791 | +1.41% | 795 | +0.63% | 0 |  | 7,855 | -4.18% |
| Render/chat_llama | 1,195 | -1.73% | 541 | -0.18% | 0 |  | 4,499 | +1.60% |
| Render/chat_llama@reflect | 1,843 | -2.02% | 777 | -1.40% | 0 |  | 7,635 | -2.42% |
| Load/chat_mistral | 1,234 | +1.65% | 1,133 | +0.27% | 0 |  | 9,210 | -4.59% |
| Render/chat_mistral | 1,994 | -0.75% | 616 | 0% | 0 |  | 10,527 | +1.27% |
| Render/chat_mistral@reflect | 3,019 | -0.79% | 914 | +1.11% | 0 |  | 15,685 | +2.40% |
| Load/chat_qwen | 560 | +2.00% | 660 | -0.45% | 0 |  | 4,769 | -10.49% |
| Render/chat_qwen | 1,109 | +2.31% | 411 | +0.24% | 0 |  | 3,835 | -0.29% |
| Render/chat_qwen@reflect | 1,600 | -1.36% | 597 | -0.17% | 0 |  | 6,798 | -5.11% |
| Load/config_file | 196 | +3.70% | 197 | 0% | 0 |  | 2,775 | -2.01% |
| Render/config_file | 6,519 | -4.15% | 1,680 | -1.93% | 0 |  | 49,453 | +0.94% |
| Render/config_file@reflect | 9,560 | -0.79% | 2,578 | -2.39% | 0 |  | 70,531 | -2.13% |
| Load/cycler_methods | 45 | +40.62% | 50 | +11.11% | 0 |  | 1,375 | -0.22% |
| Render/cycler_methods | 52 | -13.33% | 28 | 0% | 0 |  | 4,700 | +53.90% |
| Load/dict_ops | 41 | +17.14% | 26 | +13.04% | 0 |  | 1,366 | -0.80% |
| Render/dict_ops | 700 | +0.57% | 397 | -0.75% | 0 |  | 792 | -1.12% |
| Render/dict_ops@reflect | 464 | -0.22% | 447 | -0.67% | 0 |  | 893 | -17.54% |
| Load/expressions | 39 | -4.88% | 29 | 0% | 0 |  | 1,359 | +0.37% |
| Render/expressions | 3 | -50.00% | 3 | -25.00% | 0 |  | 350 | +8.70% |
| Load/filters | 92 | -3.16% | 51 | -13.56% | 0 |  | 1,775 | -2.15% |
| Render/filters | 13 | +62.50% | 3 | +50.00% | 0 |  | 732 | -3.68% |
| Render/filters@reflect | 26 | +18.18% | 8 | 0% | 0 |  | 859 | -5.50% |
| Load/for_filter_if | 23 | +43.75% | 11 | +22.22% | 0 |  | 1,089 | -2.85% |
| Render/for_filter_if | 1,710 | +0.06% | 81 | +2.53% | 0 |  | 158 | -13.19% |
| Render/for_filter_if@reflect | 985 | 0% | 50 | 0% | 0 |  | 299 | -11.01% |
| Load/for_loop_vars | 21 | +5.00% | 14 | +7.69% | 0 |  | 1,107 | +0.54% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 145 | +16.94% |
| Render/for_loop_vars@reflect | 54 | +20.00% | 9 | 0% | 0 |  | 248 | +6.90% |
| Load/for_range | 9 | +50.00% | 11 | +37.50% | 0 |  | 755 | -1.31% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 168 | +13.51% |
| Load/hf_deepseek_v31 | 1,024 | +1.69% | 989 | +0.41% | 0 |  | 6,812 | -6.22% |
| Render/hf_deepseek_v31 | 366 | -4.19% | 73 | -2.67% | 0 |  | 1,432 | -0.21% |
| Render/hf_deepseek_v31@reflect | 501 | +0.80% | 108 | -4.42% | 0 |  | 2,272 | +2.39% |
| Load/hf_gpt_oss | 4,767 | +0.57% | 3,440 | +0.20% | 0 |  | 25,106 | -5.41% |
| Render/hf_gpt_oss | 1,279 | -2.37% | 391 | -0.51% | 0 |  | 4,859 | -0.41% |
| Render/hf_gpt_oss@reflect | 1,613 | -2.66% | 522 | 0% | 0 |  | 6,709 | -0.64% |
| Load/hf_hermes2pro | 1,785 | +0.85% | 1,499 | 0% | 0 |  | 11,777 | -4.82% |
| Render/hf_hermes2pro | 767 | -0.90% | 208 | +2.46% | 0 |  | 4,436 | -0.56% |
| Render/hf_hermes2pro@reflect | 989 | +1.02% | 282 | +2.55% | 0 |  | 5,972 | -1.09% |
| Load/hf_mistral_nemo | 1,451 | -0.07% | 1,300 | -0.08% | 0 |  | 10,439 | -3.83% |
| Render/hf_mistral_nemo | 836 | -0.71% | 232 | +1.75% | 0 |  | 3,721 | +0.59% |
| Render/hf_mistral_nemo@reflect | 1,079 | -1.82% | 294 | -0.34% | 0 |  | 5,169 | +2.15% |
| Load/hf_mistral_small | 1,937 | -0.36% | 1,688 | +0.36% | 0 |  | 11,949 | -4.31% |
| Render/hf_mistral_small | 1,009 | -0.69% | 291 | -0.68% | 0 |  | 3,814 | +0.34% |
| Render/hf_mistral_small@reflect | 1,188 | -1.74% | 367 | +1.94% | 0 |  | 5,182 | +0.45% |
| Load/hf_qwen25 | 550 | +1.29% | 641 | +1.10% | 0 |  | 4,828 | -9.86% |
| Render/hf_qwen25 | 368 | -2.13% | 123 | -3.15% | 0 |  | 1,409 | +0.43% |
| Render/hf_qwen25@reflect | 527 | -5.39% | 171 | -1.16% | 0 |  | 2,352 | -3.05% |
| Load/hf_qwen3 | 1,544 | +0.72% | 1,307 | -0.31% | 0 |  | 9,550 | -6.46% |
| Render/hf_qwen3 | 698 | +2.50% | 200 | +2.04% | 0 |  | 2,786 | -0.85% |
| Render/hf_qwen3@reflect | 881 | -0.34% | 257 | +0.78% | 0 |  | 3,909 | -2.64% |
| Load/hf_smollm3 | 525 | +1.35% | 607 | -0.65% | 0 |  | 4,608 | -1.03% |
| Render/hf_smollm3 | 172 | +3.61% | 27 | 0% | 0 |  | 1,283 | +7.10% |
| Render/hf_smollm3@reflect | 229 | +0.44% | 42 | -4.55% | 0 |  | 1,661 | +1.78% |
| Load/html_autoescape | 501 | +2.66% | 545 | -0.55% | 0 |  | 4,154 | -5.14% |
| Render/html_autoescape | 3,673 | +7.74% | 1,307 | -6.84% | 0 |  | 34,259 | -0.94% |
| Render/html_autoescape@reflect | 5,917 | +8.93% | 1,816 | -10.28% | 0 |  | 41,826 | -2.29% |
| Load/inheritance | 3 | +50.00% | 3 | 0% | 0 |  | 681 | -4.76% |
| Render/inheritance | 583 | 0% | 118 | +3.51% | 0 |  | 839 | +4.22% |
| Render/inheritance@reflect | 437 | +10.08% | 99 | +8.79% | 0 |  | 1,604 | +18.38% |
| Load/inja_medium_template | 32 | +18.52% | 21 | -4.55% | 0 |  | 910 | +0.55% |
| Render/inja_medium_template | 110 | +2.80% | 310 | +1.31% | 0 |  | 169 | +13.42% |
| Render/inja_medium_template@reflect | 130 | +2.36% | 332 | -1.19% | 0 |  | 962 | -50.51% |
| Load/int_arith | 89 | +3.49% | 79 | -3.66% | 0 |  | 2,209 | -1.07% |
| Render/int_arith | 23 | -23.33% | 10 | 0% | 0 |  | 761 | -4.52% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 448 | -7.25% |
| Module/keep_written | 1,150 | +0.09% | 564 | -0.35% | 0 |  | 805 | +2.94% |
| Load/large_static | 1,918 | -0.05% | 907 | 0% | 0 |  | 286 | +20.68% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 4 | 0% |
| RenderSink/large_static | 2 | +100.00% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 4 | 0% |
| Load/macros | 80 | +8.11% | 72 | +5.88% | 0 |  | 1,787 | 0% |
| Render/macros | 755 | +0.27% | 216 | -2.70% | 0 |  | 817 | -57.31% |
| Render/macros@reflect | 522 | +0.19% | 230 | -0.43% | 0 |  | 5,719 | +15.33% |
| Load/many_tags | 29,475 | +4.60% | 22,933 | +0.33% | 0 |  | 242,514 | -6.10% |
| Render/many_tags | 6,122 | -0.15% | 791 | +0.13% | 0 |  | 75 | -26.47% |
| Render/many_tags@reflect | 6,148 | -0.16% | 828 | -0.48% | 0 |  | 140 | -4.76% |
| Load/minijinja_all_elements | 106 | -3.64% | 105 | -4.55% | 0 |  | 2,174 | -2.25% |
| Render/minijinja_all_elements | 407 | +2.26% | 212 | +4.95% | 0 |  | 1,020 | +0.79% |
| Render/minijinja_all_elements@reflect | 397 | +2.85% | 218 | +1.87% | 0 |  | 1,390 | -0.22% |
| Load/minijinja_comparison | 56 | +24.44% | 39 | +21.88% | 0 |  | 1,550 | -1.40% |
| Render/minijinja_comparison | 45 | -21.05% | 8 | -11.11% | 0 |  | 576 | +0.35% |
| Render/minijinja_comparison@reflect | 109 | -8.40% | 22 | +4.76% | 0 |  | 935 | -0.85% |
| Load/minijinja_macro_heavy | 724 | +1.97% | 741 | 0% | 0 |  | 5,985 | -3.06% |
| Render/minijinja_macro_heavy | 872 | -0.11% | 241 | -0.82% | 0 |  | 3,657 | -2.79% |
| Render/minijinja_macro_heavy@reflect | 1,152 | -0.60% | 323 | -0.92% | 0 |  | 6,209 | -0.78% |
| Load/minijinja_map_items | 11 | +175.00% | 6 | +50.00% | 0 |  | 814 | +0.62% |
| Render/minijinja_map_items | 57,658 | 0% | 12,548 | 0% | 0 |  | 242 | +11.01% |
| Render/minijinja_map_items@reflect | 70,290 | 0% | 25,067 | 0% | 0 |  | 362 | +12.77% |
| Load/minijinja_string_heavy | 268 | -0.37% | 249 | -2.73% | 0 |  | 2,894 | -0.82% |
| Render/minijinja_string_heavy | 275 | +3.77% | 102 | +12.09% | 0 |  | 829 | -7.79% |
| Render/minijinja_string_heavy@reflect | 335 | +0.60% | 136 | +3.03% | 0 |  | 1,445 | -11.57% |
| Load/minijinja_tuple_ops | 17 | +54.55% | 14 | +16.67% | 0 |  | 1,111 | +1.09% |
| Render/minijinja_tuple_ops | 2 | +100.00% | 1 | 0% | 0 |  | 362 | +4.62% |
| Load/mitsuhiko_table | 36 | -2.70% | 45 | -6.25% | 0 |  | 860 | +2.02% |
| Render/mitsuhiko_table | 10,065 | -0.14% | 6,311 | 0% | 0 |  | 251 | -2.71% |
| RenderSink/mitsuhiko_table | 9,962 | -0.18% | 1,185 | -0.25% | 0 |  | 206 | +0.49% |
| RenderTo/mitsuhiko_table | 10,053 | -0.02% | 6,245 | -0.05% | 0 |  | 240 | -0.83% |
| Render/mitsuhiko_table@reflect | 4,865 | +11.40% | 5,257 | +0.15% | 0 |  | 15,130 | -28.54% |
| Load/mitsuhiko_table_wide | 79 | +3.95% | 83 | +9.21% | 0 |  | 1,094 | -1.97% |
| Render/mitsuhiko_table_wide | 10,189 | -0.02% | 22,578 | +0.01% | 0 |  | 275 | -1.79% |
| RenderSink/mitsuhiko_table_wide | 10,036 | -0.13% | 1,245 | +0.81% | 0 |  | 214 | +3.38% |
| RenderTo/mitsuhiko_table_wide | 10,166 | 0% | 22,652 | +0.04% | 0 |  | 260 | -1.14% |
| Nested/new_template | 2,366 | +0.51% | 2,001 | +1.63% | 0 |  | 25,255 | -0.12% |
| Load/pair_filters | 22 | +4.76% | 14 | +40.00% | 0 |  | 1,145 | +0.35% |
| Render/pair_filters | 48,932 | 0% | 11,939 | 0% | 0 |  | 585 | +1.74% |
| Render/pair_filters@reflect | 52,516 | 0% | 17,142 | 0% | 0 |  | 735 | +4.70% |
| Load/pair_list | 2 | +100.00% | 3 | 0% | 0 |  | 599 | +6.58% |
| Render/pair_list | 9,468 | +0.68% | 2,913 | +0.10% | 0 |  | 140 | -22.22% |
| Render/pair_list@reflect | 6,093 | 0% | 558 | -2.96% | 0 |  | 14,710 | -70.98% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 12 | +500.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 70 | +18.64% | 36 | +2.86% | 0 |  | 1,434 | +0.99% |
| Render/prompt_budget | 4,834 | -0.31% | 553 | -0.18% | 0 |  | 866 | +1.76% |
| Render/prompt_budget@reflect | 6,902 | +0.01% | 1,531 | +0.20% | 0 |  | 1,176 | +14.62% |
| Nested/shared_globals | 203 | -37.35% | 111 | +7.77% | 0 |  | 10,148 | -0.40% |
| Load/strings | 148 | +6.47% | 87 | -2.25% | 0 |  | 2,923 | -1.62% |
| Render/strings | 426 | +0.47% | 476 | -0.42% | 0 |  | 1,600 | -0.87% |
| Render/strings@reflect | 645 | +0.94% | 494 | +0.61% | 0 |  | 1,833 | -2.19% |
| Load/substitute | 2 | +100.00% | 5 | +25.00% | 0 |  | 153 | +4.08% |
| Render/substitute | 1 | 0% | 0 | -100.00% | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| Load/tera_big_table | 2 | 0% | 2 | 0% | 0 |  | 576 | +8.88% |
| Render/tera_big_table | 6,687 | -0.13% | 1,646 | -0.06% | 0 |  | 115 | 0% |
| Render/tera_big_table@reflect | 2,800 | +1.41% | 1,630 | -0.06% | 0 |  | 1,584 | -32.91% |
| Load/tera_realistic | 1 |  | 4 | 0% | 0 |  | 547 | -0.91% |
| Render/tera_realistic | 238 | +10.19% | 83 | -4.60% | 0 |  | 1,213 | -2.73% |
| Render/tera_realistic@reflect | 309 | +6.19% | 109 | +13.54% | 0 |  | 1,340 | -1.62% |
| Load/tera_teams | 20 | 0% | 14 | +40.00% | 0 |  | 1,042 | -0.57% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 135 | +8.87% |
| Render/tera_teams@reflect | 14 | +100.00% | 1 | -66.67% | 0 |  | 298 | -3.87% |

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
