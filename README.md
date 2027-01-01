# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (352 so far, latest [670edd6](https://github.com/jinja2cpp/Jinja2Cpp/commit/670edd65fa16b19b98537aab8c5b5032592ea331) on 2027-01-01). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,171 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,581,568 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,262 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,525 | +0.01% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,982 | 0% |  | 550 | 0% |  | 16,760 | 0% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 384,957 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,732 | +0.13% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 727,849 | +0.08% |  | 773 | 0% |  | 15,624 | 0% | +1.14% |
| [Load/chat_qwen](#loadchat_qwen) | 260,579 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 263,190 | +0.05% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,659 | +0.02% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 93,389 | +0.02% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,225,250 | +0.23% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,832,542 | +0.15% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,941 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 598,212 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,599 | 0% | -78.62% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,967 | +0.01% | -58.75% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 419,025 | 0% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 44,113 | 0% | -78.60% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,741 | 0% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,703 | 0% | -75.33% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,713 | +0.09% | -72.13% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,012 | +0.06% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,945 | 0% | -79.36% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,994 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 542,045 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,764 | 0% | -79.10% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 157,063 | 0% | -85.36% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,764 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,610 | 0% | -77.75% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,290 | +0.04% | -61.73% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 384,482 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,452 | +0.11% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,763 | +0.06% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,529,091 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,909 | +0.16% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,940 | +0.10% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 547,387 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,400 | +0.07% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,723 | +0.04% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 438,971 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,421 | +0.10% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,457 | +0.06% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 588,062 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,279 | +0.02% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 206,215 | +0.01% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 262,234 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,861 | +0.03% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,790 | +0.01% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,127 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,923 | +0.08% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 175,056 | +0.04% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 280,470 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,224 | +0.04% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,314 | +0.02% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,548 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,098,034 | 0% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,522,901 | 0% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 21,002 | 0% | -81.60% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,046 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 210,258 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,582 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,265 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,610 | -0.02% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,481 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 637,426 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,435 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,477 | -0.08% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,778 | 0% | -83.32% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,721 | 0% | -76.43% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 623,032 | 0% | -75.69% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 831,891 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,794,545 | 0% | -80.09% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,107 | 0% | -67.69% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 993,239 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,474 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,248 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,114 | 0% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,374 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,247 | 0% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,426 | -0.01% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 272,039 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,045 | +0.01% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,333 | 0% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,817 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,042 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,792 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,337 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,347 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,855 | -0.01% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,296 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,780 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,254 | 0% | -81.37% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,934,238 | 0% | -60.07% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,861,840 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,933,767 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,693,638 | -0.02% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,778 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,279,813 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,103,614 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,279,171 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 452,580 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,465 | 0% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,854,482 | 0% |  | 2,012 | 0% |  | 519,784 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,135,935 | 0% |  | 2,014 | 0% |  | 519,816 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,786 | 0% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,750 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,808,520 | -0.05% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,951 | 0% | -69.50% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,186 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,400 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,853,242 | 0% |  | 1,124 | 0% |  | 62,224 | 0% | +0.03% |
| [Nested/shared_globals](#nestedshared_globals) | 164,090 | +0.01% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,754 | 0% | -76.44% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,428 | 0% | -74.62% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 673,188 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,709 | 0% | -77.53% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,330 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,873 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,638,454 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,196 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,158 | 0% |  | 22 | 0% |  | 7,720 | 0% | +4.66% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,913 | 0% |  | 24 | 0% |  | 7,928 | 0% | +1.43% |
| [Load/tera_teams](#loadtera_teams) | 28,011 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,791 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,684 | -0.01% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 79 | +1.28% | 48 | -4.00% | 0 |  | 2,059 | -0.63% |
| Render/big_int_radix | 364,133 | 0% | 350,903 | -0.01% | 0 |  | 3,732 | -20.61% |
| Load/chat_llama | 762 | +0.40% | 784 | +0.38% | 0 |  | 8,588 | -0.64% |
| Render/chat_llama | 1,228 | -0.08% | 534 | +1.33% | 0 |  | 4,660 | +5.19% |
| Render/chat_llama@reflect | 1,849 | -1.02% | 770 | +0.52% | 0 |  | 7,510 | +0.32% |
| Load/chat_mistral | 1,198 | +0.25% | 1,118 | +0.36% | 0 |  | 9,719 | -1.58% |
| Render/chat_mistral | 2,059 | +0.10% | 616 | +1.15% | 0 |  | 11,575 | +8.46% |
| Render/chat_mistral@reflect | 3,086 | +0.65% | 879 | +1.15% | 0 |  | 16,520 | +7.09% |
| Load/chat_qwen | 546 | +0.18% | 659 | -0.30% | 0 |  | 5,280 | -1.29% |
| Render/chat_qwen | 1,115 | +1.27% | 407 | +0.74% | 0 |  | 4,135 | +6.85% |
| Render/chat_qwen@reflect | 1,580 | -0.63% | 605 | +0.50% | 0 |  | 6,993 | +6.57% |
| Load/config_file | 187 | +1.63% | 193 | -0.52% | 0 |  | 2,883 | +0.17% |
| Render/config_file | 6,879 | -1.22% | 1,522 | -2.31% | 0 |  | 48,076 | -0.90% |
| Render/config_file@reflect | 9,597 | -2.00% | 2,632 | -0.53% | 0 |  | 71,024 | -0.13% |
| Load/cycler_methods | 32 | -3.03% | 36 | -2.70% | 0 |  | 1,495 | +4.47% |
| Render/cycler_methods | 58 | -6.45% | 36 | +5.88% | 0 |  | 3,901 | +18.50% |
| Load/dict_ops | 36 | -2.70% | 23 | -11.54% | 0 |  | 1,395 | -2.72% |
| Render/dict_ops | 688 | -0.15% | 395 | -0.75% | 0 |  | 773 | -0.26% |
| Render/dict_ops@reflect | 436 | +0.46% | 439 | 0% | 0 |  | 892 | -0.56% |
| Load/expressions | 38 | +2.70% | 24 | -4.00% | 0 |  | 1,416 | -0.49% |
| Render/expressions | 3 | -25.00% | 1 | -66.67% | 0 |  | 313 | +1.95% |
| Load/filters | 99 | +1.02% | 66 | -4.35% | 0 |  | 1,853 | -1.17% |
| Render/filters | 9 | 0% | 3 | 0% | 0 |  | 727 | -1.09% |
| Render/filters@reflect | 37 | -2.63% | 10 | 0% | 0 |  | 873 | -0.34% |
| Load/for_filter_if | 18 | +5.88% | 11 | 0% | 0 |  | 1,122 | +2.00% |
| Render/for_filter_if | 1,701 | 0% | 78 | -1.27% | 0 |  | 130 | +17.12% |
| Render/for_filter_if@reflect | 983 | +0.20% | 48 | 0% | 0 |  | 273 | +5.00% |
| Load/for_loop_vars | 23 | 0% | 18 | -5.26% | 0 |  | 1,174 | +5.58% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 101 | -21.71% |
| Render/for_loop_vars@reflect | 55 | +12.24% | 10 | +25.00% | 0 |  | 234 | -0.85% |
| Load/for_range | 9 | +12.50% | 12 | 0% | 0 |  | 787 | -3.32% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 114 | +32.56% |
| Load/hf_deepseek_v31 | 1,042 | -0.29% | 997 | -0.10% | 0 |  | 7,724 | +0.51% |
| Render/hf_deepseek_v31 | 381 | +2.14% | 75 | +4.17% | 0 |  | 1,503 | +2.52% |
| Render/hf_deepseek_v31@reflect | 505 | -0.39% | 97 | +3.19% | 0 |  | 2,338 | +6.13% |
| Load/hf_gpt_oss | 4,716 | +0.23% | 3,428 | +0.09% | 0 |  | 26,221 | -4.06% |
| Render/hf_gpt_oss | 1,306 | +0.85% | 396 | +0.51% | 1 |  | 5,061 | +4.20% |
| Render/hf_gpt_oss@reflect | 1,679 | +0.66% | 531 | -0.19% | 1 |  | 6,930 | +2.76% |
| Load/hf_hermes2pro | 1,756 | +0.11% | 1,497 | +0.27% | 0 |  | 12,602 | -1.52% |
| Render/hf_hermes2pro | 784 | -1.51% | 208 | +0.48% | 0 |  | 4,579 | +3.11% |
| Render/hf_hermes2pro@reflect | 994 | +0.40% | 286 | +1.42% | 0 |  | 6,025 | +1.91% |
| Load/hf_mistral_nemo | 1,428 | +0.14% | 1,292 | +0.16% | 0 |  | 10,916 | -1.52% |
| Render/hf_mistral_nemo | 842 | +0.12% | 227 | +0.89% | 0 |  | 4,023 | +5.65% |
| Render/hf_mistral_nemo@reflect | 1,127 | +1.44% | 295 | +0.34% | 0 |  | 5,330 | +4.69% |
| Load/hf_mistral_small | 1,905 | +0.47% | 1,673 | +0.30% | 0 |  | 12,672 | -1.71% |
| Render/hf_mistral_small | 1,004 | +0.90% | 287 | -0.35% | 0 |  | 3,992 | +4.72% |
| Render/hf_mistral_small@reflect | 1,206 | +0.75% | 353 | +0.57% | 0 |  | 5,294 | +3.00% |
| Load/hf_qwen25 | 549 | +0.37% | 636 | 0% | 0 |  | 5,316 | -1.45% |
| Render/hf_qwen25 | 377 | +1.07% | 123 | -0.81% | 0 |  | 1,459 | 0% |
| Render/hf_qwen25@reflect | 514 | -1.34% | 179 | 0% | 0 |  | 2,389 | +3.24% |
| Load/hf_qwen3 | 1,533 | +0.13% | 1,309 | +0.08% | 0 |  | 10,266 | -0.18% |
| Render/hf_qwen3 | 699 | +0.58% | 200 | +1.01% | 0 |  | 2,900 | +1.12% |
| Render/hf_qwen3@reflect | 898 | +0.34% | 244 | -0.41% | 0 |  | 4,017 | +0.58% |
| Load/hf_smollm3 | 525 | -0.57% | 606 | 0% | 0 |  | 5,156 | -0.85% |
| Render/hf_smollm3 | 171 | -2.29% | 29 | +20.83% | 0 |  | 1,342 | +4.52% |
| Render/hf_smollm3@reflect | 232 | +2.20% | 43 | +4.88% | 0 |  | 1,744 | +6.08% |
| Load/html_autoescape | 492 | +0.61% | 546 | -0.18% | 0 |  | 4,569 | +6.70% |
| Render/html_autoescape | 3,950 | +4.58% | 1,465 | +5.40% | 0 |  | 36,228 | +11.13% |
| Render/html_autoescape@reflect | 5,122 | -11.81% | 1,689 | -8.36% | 0 |  | 42,491 | +3.62% |
| Load/inheritance | 5 | +66.67% | 4 | 0% | 0 |  | 742 | +3.49% |
| Render/inheritance | 573 | +0.17% | 111 | +0.91% | 0 |  | 797 | -1.12% |
| Render/inheritance@reflect | 420 | +0.24% | 94 | 0% | 0 |  | 924 | -34.05% |
| Load/inja_medium_template | 24 | -7.69% | 17 | -5.56% | 0 |  | 1,000 | +10.62% |
| Render/inja_medium_template | 110 | +0.92% | 326 | 0% | 0 |  | 136 | -2.86% |
| Render/inja_medium_template@reflect | 143 | +9.16% | 320 | +0.95% | 0 |  | 212 | -86.37% |
| Load/int_arith | 81 | -1.22% | 61 | -3.17% | 0 |  | 2,317 | 0% |
| Render/int_arith | 21 | -19.23% | 11 | -21.43% | 0 |  | 804 | +6.21% |
| Module/keep | 5 | +25.00% | 2 | 0% | 0 |  | 529 | +5.38% |
| Module/keep_written | 1,157 | +0.17% | 568 | 0% | 0 |  | 811 | -2.87% |
| Load/large_static | 1,919 | 0% | 906 | 0% | 0 |  | 244 | -5.06% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 74 | -5.13% | 73 | +4.29% | 0 |  | 1,775 | -1.06% |
| Render/macros | 755 | +0.27% | 237 | 0% | 0 |  | 1,223 | -77.65% |
| Render/macros@reflect | 521 | +0.39% | 207 | 0% | 0 |  | 2,894 | -70.72% |
| Load/many_tags | 28,072 | +0.34% | 22,949 | +0.68% | 0 |  | 268,447 | -1.09% |
| Render/many_tags | 6,101 | -0.08% | 763 | -0.65% | 0 |  | 121 | +32.97% |
| Render/many_tags@reflect | 6,148 | -0.29% | 774 | -0.90% | 0 |  | 205 | +86.36% |
| Load/minijinja_all_elements | 105 | -1.87% | 93 | -7.92% | 0 |  | 2,313 | +1.80% |
| Render/minijinja_all_elements | 395 | +0.51% | 204 | 0% | 0 |  | 983 | -4.84% |
| Render/minijinja_all_elements@reflect | 379 | +0.53% | 219 | 0% | 0 |  | 1,346 | -0.88% |
| Load/minijinja_comparison | 58 | +5.45% | 42 | +16.67% | 0 |  | 1,684 | +2.50% |
| Render/minijinja_comparison | 63 | 0% | 13 | +8.33% | 0 |  | 593 | -1.66% |
| Render/minijinja_comparison@reflect | 142 | +0.71% | 21 | +5.00% | 0 |  | 945 | +0.43% |
| Load/minijinja_macro_heavy | 707 | 0% | 734 | 0% | 0 |  | 6,399 | +3.73% |
| Render/minijinja_macro_heavy | 913 | +3.75% | 255 | +2.41% | 0 |  | 3,689 | -1.07% |
| Render/minijinja_macro_heavy@reflect | 1,133 | -2.07% | 303 | +1.34% | 0 |  | 6,233 | +1.15% |
| Load/minijinja_map_items | 6 | -14.29% | 6 | 0% | 0 |  | 834 | +2.21% |
| Render/minijinja_map_items | 57,657 | 0% | 12,552 | 0% | 0 |  | 204 | +7.37% |
| Render/minijinja_map_items@reflect | 70,290 | 0% | 25,063 | 0% | 0 |  | 344 | -0.58% |
| Load/minijinja_string_heavy | 266 | +1.14% | 243 | -1.62% | 0 |  | 3,114 | +2.43% |
| Render/minijinja_string_heavy | 257 | -0.39% | 92 | -1.08% | 0 |  | 823 | -3.18% |
| Render/minijinja_string_heavy@reflect | 318 | -5.36% | 134 | +1.52% | 0 |  | 1,443 | -0.28% |
| Load/minijinja_tuple_ops | 12 | -14.29% | 11 | +22.22% | 0 |  | 1,117 | +0.99% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 343 | +6.85% |
| Load/mitsuhiko_table | 32 | 0% | 44 | +4.76% | 0 |  | 944 | +8.13% |
| Render/mitsuhiko_table | 10,061 | 0% | 6,321 | 0% | 0 |  | 225 | -5.06% |
| RenderSink/mitsuhiko_table | 9,956 | 0% | 1,184 | +0.08% | 0 |  | 195 | -2.01% |
| RenderTo/mitsuhiko_table | 10,057 | -0.02% | 6,249 | +0.02% | 0 |  | 235 | +2.62% |
| Render/mitsuhiko_table@reflect | 4,154 | 0% | 5,115 | 0% | 0 |  | 8,418 | -62.24% |
| Load/mitsuhiko_table_wide | 62 | +1.64% | 73 | -3.95% | 0 |  | 1,049 | -0.38% |
| Render/mitsuhiko_table_wide | 10,191 | +0.08% | 22,583 | +0.02% | 0 |  | 238 | -3.64% |
| RenderSink/mitsuhiko_table_wide | 10,040 | +0.07% | 1,245 | +0.24% | 0 |  | 194 | -1.02% |
| RenderTo/mitsuhiko_table_wide | 10,176 | +0.08% | 22,653 | -0.01% | 0 |  | 225 | +2.27% |
| Nested/new_template | 2,450 | +1.28% | 1,906 | +1.22% | 0 |  | 25,183 | -1.17% |
| Load/pair_filters | 14 | +7.69% | 11 | +22.22% | 0 |  | 1,199 | -0.99% |
| Render/pair_filters | 48,961 | 0% | 11,899 | 0% | 0 |  | 553 | -4.16% |
| Render/pair_filters@reflect | 52,490 | 0% | 17,163 | 0% | 0 |  | 688 | -0.72% |
| Load/pair_list | 5 | +150.00% | 5 | +66.67% | 0 |  | 604 | +3.42% |
| Render/pair_list | 9,361 | 0% | 2,887 | +0.03% | 0 |  | 164 | +3.14% |
| Render/pair_list@reflect | 6,091 | +0.02% | 559 | 0% | 0 |  | 321 | -99.12% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 11 | +37.50% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | +20.00% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 51 | -12.07% | 32 | -8.57% | 0 |  | 1,452 | -0.68% |
| Render/prompt_budget | 4,842 | +0.06% | 552 | -0.18% | 0 |  | 822 | -5.19% |
| Render/prompt_budget@reflect | 6,966 | +0.09% | 1,511 | 0% | 0 |  | 1,179 | -20.87% |
| Nested/shared_globals | 350 | +19.45% | 153 | -3.16% | 0 |  | 9,857 | +0.42% |
| Load/strings | 148 | +2.78% | 81 | -4.71% | 0 |  | 3,005 | -0.56% |
| Render/strings | 431 | -0.23% | 473 | 0% | 0 |  | 1,612 | -0.25% |
| Render/strings@reflect | 645 | +0.94% | 490 | +0.20% | 0 |  | 1,856 | -27.22% |
| Load/substitute | 2 | 0% | 4 | 0% | 0 |  | 114 | -26.92% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| Load/tera_big_table | 8 | +60.00% | 7 | +40.00% | 0 |  | 594 | +4.39% |
| Render/tera_big_table | 6,687 | -0.01% | 1,647 | 0% | 0 |  | 75 | +7.14% |
| Render/tera_big_table@reflect | 2,737 | -0.15% | 1,632 | 0% | 0 |  | 1,042 | -55.18% |
| Load/tera_realistic | 1 | -50.00% | 3 | 0% | 0 |  | 552 | -3.83% |
| Render/tera_realistic | 228 | +0.88% | 79 | +1.28% | 0 |  | 1,221 | -0.41% |
| Render/tera_realistic@reflect | 311 | +2.98% | 96 | +6.67% | 0 |  | 1,339 | -0.07% |
| Load/tera_teams | 29 | +7.41% | 14 | +7.69% | 0 |  | 1,096 | +3.69% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 115 | +32.18% |
| Render/tera_teams@reflect | 10 | -23.08% | 2 | 0% | 0 |  | 227 | -15.93% |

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
