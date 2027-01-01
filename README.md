# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (353 so far, latest [de481e1](https://github.com/jinja2cpp/Jinja2Cpp/commit/de481e1d4ce6b93134c8e45516942be6c3499221) on 2027-01-01). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,171 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,581,568 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,262 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,525 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,982 | 0% |  | 550 | 0% |  | 16,760 | 0% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 384,957 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,732 | 0% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 727,849 | 0% |  | 773 | 0% |  | 15,624 | 0% | +1.14% |
| [Load/chat_qwen](#loadchat_qwen) | 260,579 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 263,190 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,659 | 0% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 93,389 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,225,250 | 0% |  | 882 | 0% |  | 26,200 | 0% | +10.05% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,832,542 | 0% |  | 2,025 | 0% |  | 26,440 | 0% | +0.61% |
| [Load/cycler_methods](#loadcycler_methods) | 42,941 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 598,212 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,599 | 0% | -78.62% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,967 | 0% | -58.75% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 419,025 | 0% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 44,113 | 0% | -78.60% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,741 | 0% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,703 | 0% | -75.33% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,713 | 0% | -72.13% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,012 | 0% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,945 | 0% | -79.36% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,994 | 0% | -71.92% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 542,045 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,764 | 0% | -79.10% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 157,063 | 0% | -85.36% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,764 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,610 | 0% | -77.75% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,290 | 0% | -61.73% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 384,482 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,452 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,763 | 0% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,529,091 | 0% |  | 282 | 0% |  | 75,112 | 0% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,909 | 0% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,940 | 0% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 547,387 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,400 | 0% |  | 150 | 0% |  | 4,656 | 0% | +1.57% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,723 | 0% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 438,971 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,421 | 0% |  | 105 | 0% |  | 4,128 | 0% | -0.39% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,457 | 0% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 588,062 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,279 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 206,215 | 0% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 262,234 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,861 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,790 | 0% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,127 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,923 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 175,056 | 0% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 280,470 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,224 | 0% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,314 | 0% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,548 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,098,034 | 0% |  | 674 | 0% |  | 46,448 | 0% | +15.02% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,522,901 | 0% |  | 1,413 | 0% |  | 41,992 | 0% | +0.27% |
| [Load/inheritance](#loadinheritance) | 21,002 | 0% | -81.60% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,046 | 0% | -83.68% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 210,258 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,582 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,265 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,610 | 0% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,481 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 637,426 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,435 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,477 | 0% |  | 10 | 0% |  |  |  |  |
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
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,426 | 0% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 272,039 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,045 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,333 | 0% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,817 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,042 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,792 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,337 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,347 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,855 | 0% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,296 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,780 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,254 | 0% | -81.37% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,934,238 | 0% | -60.07% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,861,840 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,933,767 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,693,638 | 0% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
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
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,808,520 | 0% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,951 | 0% | -69.50% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,186 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,400 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,853,242 | 0% |  | 1,124 | 0% |  | 62,224 | 0% | +0.03% |
| [Nested/shared_globals](#nestedshared_globals) | 164,090 | 0% |  | 160 | 0% |  |  |  |  |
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
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,684 | 0% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 79 | 0% | 48 | 0% | 0 |  | 2,140 | +3.93% |
| Render/big_int_radix | 364,133 | 0% | 350,903 | 0% | 0 |  | 4,196 | +12.43% |
| Load/chat_llama | 762 | 0% | 784 | 0% | 0 |  | 8,965 | +4.39% |
| Render/chat_llama | 1,228 | 0% | 534 | 0% | 0 |  | 4,480 | -3.86% |
| Render/chat_llama@reflect | 1,849 | 0% | 770 | 0% | 0 |  | 7,323 | -2.49% |
| Load/chat_mistral | 1,198 | 0% | 1,118 | 0% | 0 |  | 10,048 | +3.39% |
| Render/chat_mistral | 2,061 | +0.10% | 616 | 0% | 0 |  | 10,801 | -6.69% |
| Render/chat_mistral@reflect | 3,087 | +0.03% | 879 | 0% | 0 |  | 15,417 | -6.68% |
| Load/chat_qwen | 546 | 0% | 659 | 0% | 0 |  | 5,579 | +5.66% |
| Render/chat_qwen | 1,112 | -0.27% | 407 | 0% | 0 |  | 3,958 | -4.28% |
| Render/chat_qwen@reflect | 1,580 | 0% | 605 | 0% | 0 |  | 6,606 | -5.53% |
| Load/config_file | 187 | 0% | 193 | 0% | 0 |  | 2,995 | +3.88% |
| Render/config_file | 6,878 | -0.01% | 1,522 | 0% | 0 |  | 48,827 | +1.56% |
| Render/config_file@reflect | 9,603 | +0.06% | 2,632 | 0% | 0 |  | 69,361 | -2.34% |
| Load/cycler_methods | 32 | 0% | 36 | 0% | 0 |  | 1,609 | +7.63% |
| Render/cycler_methods | 58 | 0% | 36 | 0% | 0 |  | 4,075 | +4.46% |
| Load/dict_ops | 36 | 0% | 23 | 0% | 0 |  | 1,424 | +2.08% |
| Render/dict_ops | 688 | 0% | 395 | 0% | 0 |  | 791 | +2.33% |
| Render/dict_ops@reflect | 436 | 0% | 439 | 0% | 0 |  | 898 | +0.67% |
| Load/expressions | 38 | 0% | 24 | 0% | 0 |  | 1,416 | 0% |
| Render/expressions | 3 | 0% | 1 | 0% | 0 |  | 317 | +1.28% |
| Load/filters | 99 | 0% | 66 | 0% | 0 |  | 2,020 | +9.01% |
| Render/filters | 9 | 0% | 3 | 0% | 0 |  | 753 | +3.58% |
| Render/filters@reflect | 38 | +2.70% | 10 | 0% | 0 |  | 886 | +1.49% |
| Load/for_filter_if | 18 | 0% | 11 | 0% | 0 |  | 1,143 | +1.87% |
| Render/for_filter_if | 1,701 | 0% | 78 | 0% | 0 |  | 106 | -18.46% |
| Render/for_filter_if@reflect | 983 | 0% | 48 | 0% | 0 |  | 306 | +12.09% |
| Load/for_loop_vars | 23 | 0% | 18 | 0% | 0 |  | 1,221 | +4.00% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 94 | -6.93% |
| Render/for_loop_vars@reflect | 55 | 0% | 10 | 0% | 0 |  | 251 | +7.26% |
| Load/for_range | 9 | 0% | 12 | 0% | 0 |  | 807 | +2.54% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 89 | -21.93% |
| Load/hf_deepseek_v31 | 1,042 | 0% | 997 | 0% | 0 |  | 8,202 | +6.19% |
| Render/hf_deepseek_v31 | 381 | 0% | 75 | 0% | 0 |  | 1,396 | -7.12% |
| Render/hf_deepseek_v31@reflect | 505 | 0% | 97 | 0% | 0 |  | 2,159 | -7.66% |
| Load/hf_gpt_oss | 4,716 | 0% | 3,428 | 0% | 0 |  | 28,319 | +8.00% |
| Render/hf_gpt_oss | 1,306 | 0% | 396 | 0% | 1 | 0% | 4,921 | -2.77% |
| Render/hf_gpt_oss@reflect | 1,679 | 0% | 531 | 0% | 1 | 0% | 6,773 | -2.27% |
| Load/hf_hermes2pro | 1,756 | 0% | 1,497 | 0% | 0 |  | 13,058 | +3.62% |
| Render/hf_hermes2pro | 784 | 0% | 208 | 0% | 0 |  | 4,435 | -3.14% |
| Render/hf_hermes2pro@reflect | 994 | 0% | 286 | 0% | 0 |  | 5,928 | -1.61% |
| Load/hf_mistral_nemo | 1,428 | 0% | 1,292 | 0% | 0 |  | 11,301 | +3.53% |
| Render/hf_mistral_nemo | 842 | 0% | 227 | 0% | 0 |  | 3,818 | -5.10% |
| Render/hf_mistral_nemo@reflect | 1,127 | 0% | 295 | 0% | 0 |  | 5,114 | -4.05% |
| Load/hf_mistral_small | 1,905 | 0% | 1,673 | 0% | 0 |  | 13,196 | +4.14% |
| Render/hf_mistral_small | 1,004 | 0% | 287 | 0% | 0 |  | 3,832 | -4.01% |
| Render/hf_mistral_small@reflect | 1,206 | 0% | 353 | 0% | 0 |  | 5,095 | -3.76% |
| Load/hf_qwen25 | 549 | 0% | 636 | 0% | 0 |  | 5,635 | +6.00% |
| Render/hf_qwen25 | 377 | 0% | 123 | 0% | 0 |  | 1,421 | -2.60% |
| Render/hf_qwen25@reflect | 514 | 0% | 179 | 0% | 0 |  | 2,293 | -4.02% |
| Load/hf_qwen3 | 1,533 | 0% | 1,309 | 0% | 0 |  | 10,652 | +3.76% |
| Render/hf_qwen3 | 699 | 0% | 200 | 0% | 0 |  | 2,908 | +0.28% |
| Render/hf_qwen3@reflect | 898 | 0% | 244 | 0% | 0 |  | 3,974 | -1.07% |
| Load/hf_smollm3 | 525 | 0% | 606 | 0% | 0 |  | 5,630 | +9.19% |
| Render/hf_smollm3 | 171 | 0% | 29 | 0% | 0 |  | 1,387 | +3.35% |
| Render/hf_smollm3@reflect | 232 | 0% | 43 | 0% | 0 |  | 1,731 | -0.75% |
| Load/html_autoescape | 492 | 0% | 546 | 0% | 0 |  | 4,752 | +4.01% |
| Render/html_autoescape | 3,950 | 0% | 1,465 | 0% | 0 |  | 34,109 | -5.85% |
| Render/html_autoescape@reflect | 5,122 | 0% | 1,689 | 0% | 0 |  | 40,967 | -3.59% |
| Load/inheritance | 5 | 0% | 4 | 0% | 0 |  | 713 | -3.91% |
| Render/inheritance | 573 | 0% | 111 | 0% | 0 |  | 815 | +2.26% |
| Render/inheritance@reflect | 420 | 0% | 94 | 0% | 0 |  | 1,839 | +99.03% |
| Load/inja_medium_template | 24 | 0% | 17 | 0% | 0 |  | 979 | -2.10% |
| Render/inja_medium_template | 110 | 0% | 326 | 0% | 0 |  | 112 | -17.65% |
| Render/inja_medium_template@reflect | 143 | 0% | 320 | 0% | 0 |  | 1,780 | +739.62% |
| Load/int_arith | 81 | 0% | 61 | 0% | 0 |  | 2,376 | +2.55% |
| Render/int_arith | 21 | 0% | 11 | 0% | 0 |  | 766 | -4.73% |
| Module/keep | 5 | 0% | 2 | 0% | 0 |  | 520 | -1.70% |
| Module/keep_written | 1,157 | 0% | 568 | 0% | 0 |  | 798 | -1.60% |
| Load/large_static | 1,919 | 0% | 906 | 0% | 0 |  | 300 | +22.95% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 4 | -20.00% |
| Load/macros | 74 | 0% | 73 | 0% | 0 |  | 1,824 | +2.76% |
| Render/macros | 755 | 0% | 237 | 0% | 0 |  | 1,707 | +39.57% |
| Render/macros@reflect | 521 | 0% | 207 | 0% | 0 |  | 4,777 | +65.07% |
| Load/many_tags | 28,072 | 0% | 22,949 | 0% | 0 |  | 273,676 | +1.95% |
| Render/many_tags | 6,101 | 0% | 763 | 0% | 0 |  | 51 | -57.85% |
| Render/many_tags@reflect | 6,148 | 0% | 774 | 0% | 0 |  | 118 | -42.44% |
| Load/minijinja_all_elements | 105 | 0% | 93 | 0% | 0 |  | 2,382 | +2.98% |
| Render/minijinja_all_elements | 395 | 0% | 204 | 0% | 0 |  | 993 | +1.02% |
| Render/minijinja_all_elements@reflect | 379 | 0% | 219 | 0% | 0 |  | 1,330 | -1.19% |
| Load/minijinja_comparison | 58 | 0% | 42 | 0% | 0 |  | 1,727 | +2.55% |
| Render/minijinja_comparison | 63 | 0% | 13 | 0% | 0 |  | 601 | +1.35% |
| Render/minijinja_comparison@reflect | 142 | 0% | 21 | 0% | 0 |  | 932 | -1.38% |
| Load/minijinja_macro_heavy | 707 | 0% | 734 | 0% | 0 |  | 6,724 | +5.08% |
| Render/minijinja_macro_heavy | 913 | 0% | 255 | 0% | 0 |  | 3,629 | -1.63% |
| Render/minijinja_macro_heavy@reflect | 1,133 | 0% | 303 | 0% | 0 |  | 6,257 | +0.39% |
| Load/minijinja_map_items | 6 | 0% | 6 | 0% | 0 |  | 847 | +1.56% |
| Render/minijinja_map_items | 57,657 | 0% | 12,552 | 0% | 0 |  | 236 | +15.69% |
| Render/minijinja_map_items@reflect | 70,290 | 0% | 25,063 | 0% | 0 |  | 355 | +3.20% |
| Load/minijinja_string_heavy | 266 | 0% | 243 | 0% | 0 |  | 3,237 | +3.95% |
| Render/minijinja_string_heavy | 257 | 0% | 92 | 0% | 0 |  | 898 | +9.11% |
| Render/minijinja_string_heavy@reflect | 318 | 0% | 134 | 0% | 0 |  | 1,421 | -1.52% |
| Load/minijinja_tuple_ops | 12 | 0% | 11 | 0% | 0 |  | 1,127 | +0.90% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 354 | +3.21% |
| Load/mitsuhiko_table | 32 | 0% | 44 | 0% | 0 |  | 934 | -1.06% |
| Render/mitsuhiko_table | 10,061 | 0% | 6,321 | 0% | 0 |  | 232 | +3.11% |
| RenderSink/mitsuhiko_table | 9,956 | 0% | 1,184 | 0% | 0 |  | 171 | -12.31% |
| RenderTo/mitsuhiko_table | 10,057 | 0% | 6,249 | 0% | 0 |  | 209 | -11.06% |
| Render/mitsuhiko_table@reflect | 4,154 | 0% | 5,115 | 0% | 0 |  | 8,872 | +5.39% |
| Load/mitsuhiko_table_wide | 62 | 0% | 73 | 0% | 0 |  | 1,149 | +9.53% |
| Render/mitsuhiko_table_wide | 10,191 | 0% | 22,583 | 0% | 0 |  | 227 | -4.62% |
| RenderSink/mitsuhiko_table_wide | 10,040 | 0% | 1,245 | 0% | 0 |  | 183 | -5.67% |
| RenderTo/mitsuhiko_table_wide | 10,176 | 0% | 22,653 | 0% | 0 |  | 205 | -8.89% |
| Nested/new_template | 2,450 | 0% | 1,906 | 0% | 0 |  | 25,788 | +2.40% |
| Load/pair_filters | 14 | 0% | 11 | 0% | 0 |  | 1,240 | +3.42% |
| Render/pair_filters | 48,961 | 0% | 11,899 | 0% | 0 |  | 565 | +2.17% |
| Render/pair_filters@reflect | 52,490 | 0% | 17,163 | 0% | 0 |  | 709 | +3.05% |
| Load/pair_list | 5 | 0% | 5 | 0% | 0 |  | 582 | -3.64% |
| Render/pair_list | 9,361 | 0% | 2,887 | 0% | 0 |  | 152 | -7.32% |
| Render/pair_list@reflect | 6,091 | 0% | 559 | 0% | 0 |  | 16,940 | +5177.26% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | -81.82% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 51 | 0% | 32 | 0% | 0 |  | 1,486 | +2.34% |
| Render/prompt_budget | 4,842 | 0% | 552 | 0% | 0 |  | 880 | +7.06% |
| Render/prompt_budget@reflect | 6,966 | 0% | 1,511 | 0% | 0 |  | 1,653 | +40.20% |
| Nested/shared_globals | 350 | 0% | 153 | 0% | 0 |  | 9,976 | +1.21% |
| Load/strings | 148 | 0% | 81 | 0% | 0 |  | 3,079 | +2.46% |
| Render/strings | 430 | -0.23% | 473 | 0% | 0 |  | 1,595 | -1.05% |
| Render/strings@reflect | 644 | -0.16% | 490 | 0% | 0 |  | 1,862 | +0.32% |
| Load/substitute | 2 | 0% | 4 | 0% | 0 |  | 199 | +74.56% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| Load/tera_big_table | 8 | 0% | 7 | 0% | 0 |  | 592 | -0.34% |
| Render/tera_big_table | 6,687 | 0% | 1,647 | 0% | 0 |  | 68 | -9.33% |
| Render/tera_big_table@reflect | 2,737 | 0% | 1,632 | 0% | 0 |  | 993 | -4.70% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 558 | +1.09% |
| Render/tera_realistic | 228 | 0% | 79 | 0% | 0 |  | 1,235 | +1.15% |
| Render/tera_realistic@reflect | 311 | 0% | 96 | 0% | 0 |  | 1,359 | +1.49% |
| Load/tera_teams | 29 | 0% | 14 | 0% | 0 |  | 1,114 | +1.64% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 70 | -39.13% |
| Render/tera_teams@reflect | 10 | 0% | 2 | 0% | 0 |  | 273 | +20.26% |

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
