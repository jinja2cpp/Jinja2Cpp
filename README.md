# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (341 so far, latest [c41613c](https://github.com/jinja2cpp/Jinja2Cpp/commit/c41613c1f54a965f13d6bf1c4cf82ee013044063) on 2026-12-31). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,870 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,580,447 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 332,987 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,158 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 488,421 | 0% |  | 550 | 0% |  | 16,728 | 0% | +0.38% |
| [Load/chat_mistral](#loadchat_mistral) | 382,980 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 453,435 | 0% |  | 335 | 0% |  | 9,944 | 0% | -24.71% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 731,860 | 0% |  | 773 | 0% |  | 15,592 | 0% | +0.93% |
| [Load/chat_qwen](#loadchat_qwen) | 259,100 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 262,001 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 488,911 | 0% |  | 595 | 0% |  | 9,920 | 0% | +1.64% |
| [Load/config_file](#loadconfig_file) | 92,852 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,220,992 | 0% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,838,902 | 0% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,657 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 597,343 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,375 | 0% | -78.77% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,877 | 0% | -58.76% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 570,694 | 0% |  | 113 | 0% |  | 24,488 | 0% | +0.07% |
| [Load/expressions](#loadexpressions) | 43,854 | 0% | -78.73% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,724 | 0% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 66,980 | 0% | -75.59% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,607 | 0% | -72.25% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 31,974 | 0% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,769 | 0% | -79.49% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,992 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 550,620 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,491 | 0% | -79.25% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,962 | 0% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,853 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,523 | 0% | -77.91% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,273 | 0% | -61.75% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,535 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,155 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 124,438 | 0% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,521,654 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,163 | 0% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 240,161 | 0% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 544,100 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 143,545 | 0% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 227,079 | 0% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,819 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,036 | 0% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 199,800 | 0% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,726 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 132,968 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 208,341 | 0% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,765 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,658 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 132,934 | 0% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 477,993 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,516 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 176,245 | 0% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 279,156 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,376 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 83,281 | 0% |  | 95 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,092 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,097,516 | -0.01% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,538,986 | +0.10% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 20,873 | 0% | -81.71% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,037 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 212,873 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,111 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,040 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,245,384 | 0% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,075 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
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
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 73,945 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 317,640 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,456 | 0% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 45,938 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,213 | 0% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,616 | 0% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 270,111 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 148,981 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 241,080 | 0% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,698 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,536,055 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,469,811 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,432 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,151 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 136,894 | 0% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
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
| [Nested/new_template](#nestednew_template) | 450,466 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,931 | 0% | -69.71% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,004 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,301,463 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,856,627 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 163,906 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,321 | 0% | -76.59% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 531,941 | 0% | -74.64% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 674,356 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,617 | 0% | -77.84% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,225 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,671 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,675,639 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,060 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,094 | -0.15% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,946 | -0.51% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 27,791 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,789 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,797 | 0% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 98 | 0% | 62 | 0% | 0 |  | 2,119 | 0% |
| Render/big_int_radix | 364,041 | 0% | 350,889 | 0% | 0 |  | 3,940 | 0% |
| Load/chat_llama | 788 | 0% | 783 | 0% | 0 |  | 8,501 | 0% |
| Render/chat_llama | 1,235 | 0% | 546 | 0% | 0 |  | 4,543 | 0% |
| Render/chat_llama@reflect | 1,905 | 0% | 778 | 0% | 0 |  | 7,664 | 0% |
| Load/chat_mistral | 1,192 | -0.08% | 1,132 | -0.09% | 0 |  | 9,927 | 0% |
| Render/chat_mistral | 2,050 | 0% | 604 | 0% | 0 |  | 10,229 | 0% |
| Render/chat_mistral@reflect | 3,098 | -0.23% | 888 | +0.11% | 0 |  | 15,697 | 0% |
| Load/chat_qwen | 544 | 0% | 659 | 0% | 0 |  | 5,271 | 0% |
| Render/chat_qwen | 1,162 | 0% | 415 | 0% | 0 |  | 3,800 | 0% |
| Render/chat_qwen@reflect | 1,655 | 0% | 598 | 0% | 0 |  | 6,999 | 0% |
| Load/config_file | 182 | +0.55% | 198 | +0.51% | 0 |  | 2,906 | 0% |
| Render/config_file | 6,575 | +0.34% | 1,598 | +1.59% | 0 |  | 44,033 | 0% |
| Render/config_file@reflect | 9,529 | +0.54% | 2,393 | +0.97% | 0 |  | 67,715 | 0% |
| Load/cycler_methods | 32 | 0% | 37 | 0% | 0 |  | 1,517 | 0% |
| Render/cycler_methods | 51 | 0% | 29 | 0% | 0 |  | 6,248 | 0% |
| Load/dict_ops | 33 | 0% | 24 | 0% | 0 |  | 1,428 | 0% |
| Render/dict_ops | 693 | 0% | 398 | 0% | 0 |  | 722 | 0% |
| Render/dict_ops@reflect | 474 | 0% | 443 | 0% | 0 |  | 843 | 0% |
| Load/expressions | 33 | 0% | 25 | 0% | 0 |  | 1,433 | 0% |
| Render/expressions | 3 | 0% | 1 | 0% | 0 |  | 304 | 0% |
| Load/filters | 88 | 0% | 55 | 0% | 0 |  | 2,127 | 0% |
| Render/filters | 14 | 0% | 5 | 0% | 0 |  | 721 | 0% |
| Render/filters@reflect | 27 | 0% | 8 | 0% | 0 |  | 847 | 0% |
| Load/for_filter_if | 14 | 0% | 12 | 0% | 0 |  | 1,121 | 0% |
| Render/for_filter_if | 1,706 | +0.06% | 80 | -1.23% | 0 |  | 145 | 0% |
| Render/for_filter_if@reflect | 985 | +0.20% | 48 | -2.04% | 0 |  | 276 | 0% |
| Load/for_loop_vars | 27 | 0% | 17 | 0% | 0 |  | 1,153 | 0% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 111 | 0% |
| Render/for_loop_vars@reflect | 26 | -10.34% | 4 | 0% | 0 |  | 236 | 0% |
| Load/for_range | 4 | 0% | 7 | 0% | 0 |  | 813 | 0% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 152 | 0% |
| Load/hf_deepseek_v31 | 1,017 | 0% | 989 | 0% | 0 |  | 7,464 | 0% |
| Render/hf_deepseek_v31 | 371 | 0% | 77 | 0% | 0 |  | 1,377 | 0% |
| Render/hf_deepseek_v31@reflect | 491 | 0% | 110 | 0% | 0 |  | 2,278 | 0% |
| Load/hf_gpt_oss | 4,705 | 0% | 3,419 | 0% | 0 |  | 26,970 | 0% |
| Render/hf_gpt_oss | 1,289 | 0% | 390 | 0% | 1 | 0% | 4,804 | 0% |
| Render/hf_gpt_oss@reflect | 1,632 | 0% | 531 | 0% | 1 | 0% | 6,769 | 0% |
| Load/hf_hermes2pro | 1,747 | 0% | 1,488 | 0% | 0 |  | 12,682 | 0% |
| Render/hf_hermes2pro | 780 | 0% | 199 | 0% | 0 |  | 4,287 | 0% |
| Render/hf_hermes2pro@reflect | 975 | 0% | 285 | 0% | 0 |  | 5,875 | 0% |
| Load/hf_mistral_nemo | 1,458 | 0% | 1,328 | 0% | 0 |  | 11,133 | 0% |
| Render/hf_mistral_nemo | 859 | 0% | 229 | 0% | 0 |  | 3,673 | 0% |
| Render/hf_mistral_nemo@reflect | 1,108 | 0% | 295 | 0% | 0 |  | 5,209 | 0% |
| Load/hf_mistral_small | 1,925 | 0% | 1,679 | 0% | 0 |  | 12,844 | 0% |
| Render/hf_mistral_small | 999 | 0% | 298 | 0% | 0 |  | 3,797 | 0% |
| Render/hf_mistral_small@reflect | 1,209 | 0% | 365 | 0% | 0 |  | 5,214 | 0% |
| Load/hf_qwen25 | 532 | 0% | 631 | 0% | 0 |  | 5,330 | 0% |
| Render/hf_qwen25 | 368 | 0% | 127 | 0% | 0 |  | 1,371 | 0% |
| Render/hf_qwen25@reflect | 543 | 0% | 171 | 0% | 0 |  | 2,322 | 0% |
| Load/hf_qwen3 | 1,518 | 0% | 1,302 | 0% | 0 |  | 10,270 | 0% |
| Render/hf_qwen3 | 709 | 0% | 199 | 0% | 0 |  | 2,775 | 0% |
| Render/hf_qwen3@reflect | 890 | 0% | 258 | 0% | 0 |  | 3,936 | 0% |
| Load/hf_smollm3 | 524 | 0% | 604 | 0% | 0 |  | 5,147 | 0% |
| Render/hf_smollm3 | 155 | 0% | 20 | 0% | 0 |  | 1,194 | 0% |
| Render/hf_smollm3@reflect | 237 | 0% | 38 | 0% | 0 |  | 1,738 | 0% |
| Load/html_autoescape | 477 | 0% | 545 | -0.18% | 0 |  | 4,504 | 0% |
| Render/html_autoescape | 3,961 | +8.34% | 1,549 | +10.09% | 0 |  | 33,660 | 0% |
| Render/html_autoescape@reflect | 4,690 | -13.76% | 1,805 | +4.15% | 0 |  | 41,352 | +0.28% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 702 | 0% |
| Render/inheritance | 578 | 0% | 117 | 0% | 0 |  | 813 | 0% |
| Render/inheritance@reflect | 415 | +0.24% | 89 | -1.11% | 0 |  | 2,959 | 0% |
| Load/inja_medium_template | 28 | 0% | 22 | 0% | 0 |  | 922 | 0% |
| Render/inja_medium_template | 109 | 0% | 306 | 0% | 0 |  | 181 | 0% |
| Render/inja_medium_template@reflect | 125 | 0% | 332 | 0% | 0 |  | 544 | 0% |
| Load/int_arith | 77 | 0% | 77 | 0% | 0 |  | 2,356 | 0% |
| Render/int_arith | 28 | 0% | 12 | 0% | 0 |  | 741 | 0% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 496 | 0% |
| Module/keep_written | 1,149 | 0% | 566 | 0% | 0 |  | 786 | 0% |
| Load/large_static | 1,918 | 0% | 907 | 0% | 0 |  | 308 | 0% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 4 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 4 | 0% |
| Load/macros | 72 | 0% | 69 | 0% | 0 |  | 1,793 | 0% |
| Render/macros | 751 | 0% | 216 | 0% | 0 |  | 793 | 0% |
| Render/macros@reflect | 572 | 0% | 233 | 0% | 0 |  | 4,001 | 0% |
| Load/many_tags | 28,023 | 0% | 22,830 | 0% | 0 |  | 258,386 | 0% |
| Render/many_tags | 6,115 | 0% | 778 | 0% | 0 |  | 115 | 0% |
| Render/many_tags@reflect | 6,135 | 0% | 812 | 0% | 0 |  | 197 | 0% |
| Load/minijinja_all_elements | 112 | 0% | 102 | 0% | 0 |  | 2,294 | 0% |
| Render/minijinja_all_elements | 396 | 0% | 210 | 0% | 0 |  | 1,025 | 0% |
| Render/minijinja_all_elements@reflect | 386 | +0.52% | 220 | -0.45% | 0 |  | 1,380 | +0.44% |
| Load/minijinja_comparison | 74 | 0% | 54 | 0% | 0 |  | 1,631 | 0% |
| Render/minijinja_comparison | 48 | 0% | 9 | 0% | 0 |  | 579 | 0% |
| Render/minijinja_comparison@reflect | 113 | 0% | 22 | 0% | 0 |  | 955 | 0% |
| Load/minijinja_macro_heavy | 727 | 0% | 757 | 0% | 0 |  | 6,295 | 0% |
| Render/minijinja_macro_heavy | 825 | 0% | 225 | 0% | 0 |  | 3,452 | 0% |
| Render/minijinja_macro_heavy@reflect | 1,123 | 0% | 290 | 0% | 0 |  | 6,179 | 0% |
| Load/minijinja_map_items | 7 | 0% | 7 | 0% | 0 |  | 866 | 0% |
| Render/minijinja_map_items | 57,657 | 0% | 12,549 | 0% | 0 |  | 208 | 0% |
| Render/minijinja_map_items@reflect | 70,290 | 0% | 25,069 | 0% | 0 |  | 332 | 0% |
| Load/minijinja_string_heavy | 272 | 0% | 239 | 0% | 0 |  | 3,117 | 0% |
| Render/minijinja_string_heavy | 250 | 0% | 92 | 0% | 0 |  | 868 | 0% |
| Render/minijinja_string_heavy@reflect | 331 | 0% | 133 | 0% | 0 |  | 1,425 | 0% |
| Load/minijinja_tuple_ops | 10 | 0% | 8 | 0% | 0 |  | 1,129 | 0% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 316 | 0% |
| Load/mitsuhiko_table | 32 | 0% | 44 | 0% | 0 |  | 910 | 0% |
| Render/mitsuhiko_table | 10,097 | 0% | 6,312 | 0% | 0 |  | 229 | 0% |
| RenderSink/mitsuhiko_table | 9,965 | 0% | 1,189 | 0% | 0 |  | 194 | 0% |
| RenderTo/mitsuhiko_table | 10,085 | 0% | 6,257 | 0% | 0 |  | 222 | 0% |
| Render/mitsuhiko_table@reflect | 4,509 | 0% | 5,250 | 0% | 0 |  | 39,936 | 0% |
| Load/mitsuhiko_table_wide | 76 | 0% | 79 | 0% | 0 |  | 1,064 | 0% |
| Render/mitsuhiko_table_wide | 10,220 | 0% | 22,585 | 0% | 0 |  | 257 | 0% |
| RenderSink/mitsuhiko_table_wide | 10,028 | 0% | 1,247 | 0% | 0 |  | 207 | 0% |
| RenderTo/mitsuhiko_table_wide | 10,161 | 0% | 22,657 | 0% | 0 |  | 242 | 0% |
| Nested/new_template | 2,440 | 0% | 2,027 | 0% | 0 |  | 25,251 | 0% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 53 | 0% | 41 | 0% | 0 |  | 1,498 | 0% |
| Render/prompt_budget | 4,829 | 0% | 553 | 0% | 0 |  | 807 | 0% |
| Render/prompt_budget@reflect | 6,898 | 0% | 1,515 | 0% | 0 |  | 1,316 | 0% |
| Nested/shared_globals | 279 | 0% | 133 | 0% | 0 |  | 9,910 | 0% |
| Load/strings | 132 | 0% | 87 | 0% | 0 |  | 3,000 | 0% |
| Render/strings | 431 | 0% | 478 | 0% | 0 |  | 2,451 | 0% |
| Render/strings@reflect | 601 | 0% | 491 | 0% | 0 |  | 1,840 | 0% |
| Load/substitute | 2 | 0% | 5 | 0% | 0 |  | 125 | 0% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 3 | 0% |
| Load/tera_big_table | 2 | 0% | 3 | 0% | 0 |  | 549 | 0% |
| Render/tera_big_table | 6,686 | 0% | 1,647 | 0% | 0 |  | 105 | 0% |
| Render/tera_big_table@reflect | 2,793 | 0% | 1,630 | 0% | 0 |  | 4,322 | 0% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 536 | 0% |
| Render/tera_realistic | 213 | -8.19% | 82 | +1.23% | 0 |  | 1,206 | +0.25% |
| Render/tera_realistic@reflect | 285 | +1.06% | 96 | -8.57% | 0 |  | 1,335 | -0.67% |
| Load/tera_teams | 15 | 0% | 11 | 0% | 0 |  | 1,089 | 0% |
| Render/tera_teams | 4 | 0% | 1 | 0% | 0 |  | 126 | 0% |
| Render/tera_teams@reflect | 7 | 0% | 1 | 0% | 0 |  | 230 | 0% |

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
