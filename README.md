# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (356 so far, latest [a5364b1](https://github.com/jinja2cpp/Jinja2Cpp/commit/a5364b15b3dc60b0a651ec0f4fecd40a948e0ded) on 2027-01-02). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,242 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,580,413 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,151 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 282,746 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,768 | +0.07% |  | 550 | 0% |  | 16,760 | 0% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 384,976 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,344 | 0% |  | 335 | 0% |  | 9,912 | 0% | -24.95% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 727,542 | +0.05% |  | 773 | 0% |  | 15,512 | 0% | +0.41% |
| [Load/chat_qwen](#loadchat_qwen) | 260,450 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 263,133 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,865 | +0.08% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 93,495 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,224,515 | 0% |  | 882 | 0% |  | 26,072 | 0% | +9.51% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,832,325 | +0.05% |  | 2,025 | 0% |  | 26,312 | 0% | +0.12% |
| [Load/cycler_methods](#loadcycler_methods) | 42,951 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 592,593 | 0% |  | 343 | 0% |  | 8,072 | 0% | -1.94% |
| [Load/dict_ops](#loaddict_ops) | 31,549 | 0% | -78.65% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,713 | 0% | -58.79% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 417,685 | 0% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 44,101 | 0% | -78.61% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,528 | 0% | -62.86% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,971 | 0% | -75.23% | 26 | 0% | -88.60% | 3,872 | 0% | -66.08% |
| [Render/filters](#renderfilters) | 24,732 | 0% | -72.11% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,006 | -0.01% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,959 | 0% | -79.35% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 243,193 | 0% | -71.90% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 542,340 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,756 | 0% | -79.10% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,977 | 0% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,677 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,609 | 0% | -77.76% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,260 | 0% | -61.76% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 384,892 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,451 | +0.01% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,812 | +0.03% |  | 119 | 0% |  | 4,160 | 0% | +4.84% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,530,775 | 0% |  | 282 | 0% |  | 75,080 | 0% | +1.15% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 156,092 | 0% |  | 146 | 0% |  | 5,928 | 0% | +20.10% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,620 | +0.07% |  | 287 | 0% |  | 9,728 | 0% | -0.16% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 547,629 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,656 | 0% |  | 150 | 0% |  | 4,624 | 0% | +0.87% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,261 | +0.10% |  | 292 | 0% |  | 6,464 | 0% | +1.00% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 438,833 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,422 | 0% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,537 | +0.04% |  | 209 | 0% |  | 6,808 | 0% | +1.19% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 588,131 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,478 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 206,039 | +0.04% |  | 196 | 0% |  | 8,704 | 0% | +1.30% |
| [Load/hf_qwen25](#loadhf_qwen25) | 262,021 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,889 | +0.01% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,748 | +0.07% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,344 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,842 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 174,879 | +0.06% |  | 213 | 0% |  | 5,032 | 0% | +1.29% |
| [Load/hf_smollm3](#loadhf_smollm3) | 280,378 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,235 | 0% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,301 | 0% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,720 | +0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,097,645 | +0.08% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,521,326 | +0.06% |  | 1,413 | 0% |  | 41,928 | 0% | +0.11% |
| [Load/inheritance](#loadinheritance) | 20,985 | 0% | -81.61% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,151 | 0% | -83.67% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 209,861 | 0% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,537 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,488 | +0.03% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,189 | -0.02% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,459 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 639,461 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,420 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,480 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,556 | 0% | -83.35% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,575 | 0% | -73.95% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,138 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,594 | 0% | -76.49% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 618,104 | 0% | -75.88% | 308 | 0% | -88.71% | 20,576 | 0% | +39.78% |
| [Render/macros@reflect](#rendermacrosreflect) | 826,499 | 0% |  | 608 | 0% |  | 14,192 | 0% | +0.11% |
| [Load/many_tags](#loadmany_tags) | 8,797,438 | 0% | -80.08% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,122 | 0% | -67.68% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 993,248 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,404 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,244 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,108 | +0.01% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,399 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,241 | +0.02% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,381 | +0.10% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 272,346 | 0% |  | 69 | 0% |  | 18,552 | 0% | -0.09% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 148,775 | 0% |  | 107 | 0% |  | 6,680 | 0% | -2.45% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,346 | +0.08% |  | 274 | 0% |  | 7,648 | 0% | +0.42% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,839 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,061 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,803 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,556 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,476 | +0.01% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,842 | +0.06% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,303 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,765 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,217 | 0% | -81.39% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,934,176 | 0% | -60.07% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,861,829 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,933,734 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,689,664 | -0.02% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,168 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,280,073 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,103,738 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,279,332 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 452,248 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,495 | 0% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,854,661 | 0% |  | 2,012 | 0% |  | 519,768 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,196,927 | 0% |  | 2,014 | 0% |  | 519,816 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,792 | 0% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,753 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,800,527 | -0.05% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,961 | 0% | -69.40% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 955 | 0% | -85.94% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 756 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,306 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,411 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,852,848 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 162,529 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,830 | 0% | -76.42% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 533,621 | +0.24% | -74.56% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 674,454 | +0.19% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,701 | 0% | -77.56% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,601 | 0% | -81.83% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,406 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,322 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,886 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,638,061 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,200 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,009 | 0% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,718 | 0% |  | 24 | 0% |  | 7,864 | 0% | +0.61% |
| [Load/tera_teams](#loadtera_teams) | 27,999 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,796 | +0.02% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,699 | -0.01% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 101 | +1.00% | 63 | +3.28% | 0 |  | 2,021 | -1.37% |
| Render/big_int_radix | 364,075 | +0.02% | 350,864 | +0.01% | 0 |  | 4,499 | +11.17% |
| Load/chat_llama | 790 | +2.60% | 778 | +0.65% | 0 |  | 8,299 | +0.39% |
| Render/chat_llama | 1,201 | +0.33% | 526 | +0.19% | 0 |  | 4,620 | +5.02% |
| Render/chat_llama@reflect | 1,854 | -0.48% | 785 | -0.63% | 0 |  | 7,801 | -0.31% |
| Load/chat_mistral | 1,214 | +0.83% | 1,127 | -0.18% | 0 |  | 9,410 | -2.33% |
| Render/chat_mistral | 1,957 | -0.41% | 602 | +0.33% | 0 |  | 10,542 | -0.14% |
| Render/chat_mistral@reflect | 3,057 | -1.13% | 880 | -0.34% | 0 |  | 15,759 | -0.06% |
| Load/chat_qwen | 562 | +2.37% | 665 | -0.30% | 0 |  | 5,119 | +0.77% |
| Render/chat_qwen | 1,117 | -0.45% | 430 | -1.15% | 0 |  | 3,944 | +0.48% |
| Render/chat_qwen@reflect | 1,565 | -1.26% | 591 | +0.68% | 0 |  | 6,868 | -1.18% |
| Load/config_file | 225 | +4.17% | 209 | 0% | 0 |  | 2,766 | -4.36% |
| Render/config_file | 7,221 | +0.57% | 1,798 | +1.18% | 0 |  | 48,094 | +4.58% |
| Render/config_file@reflect | 9,233 | -1.64% | 2,557 | +1.51% | 0 |  | 71,936 | +2.88% |
| Load/cycler_methods | 31 | +3.33% | 33 | +22.22% | 0 |  | 1,355 | -4.91% |
| Render/cycler_methods | 74 | +10.45% | 28 | 0% | 0 |  | 3,240 | +180.28% |
| Load/dict_ops | 36 | -18.18% | 18 | -18.18% | 0 |  | 1,369 | -1.93% |
| Render/dict_ops | 682 | -0.44% | 405 | 0% | 0 |  | 790 | +1.80% |
| Render/dict_ops@reflect | 433 | +0.70% | 424 | -0.47% | 0 |  | 901 | +0.33% |
| Load/expressions | 38 | +15.15% | 31 | +10.71% | 0 |  | 1,385 | +0.51% |
| Render/expressions | 3 | +50.00% | 2 | +100.00% | 0 |  | 331 | +0.30% |
| Load/filters | 106 | +10.42% | 69 | +6.15% | 0 |  | 1,841 | +6.85% |
| Render/filters | 12 | 0% | 3 | 0% | 0 |  | 737 | +0.14% |
| Render/filters@reflect | 46 | -2.13% | 13 | +8.33% | 0 |  | 882 | +1.85% |
| Load/for_filter_if | 15 | -11.76% | 8 | -20.00% | 0 |  | 1,065 | -5.84% |
| Render/for_filter_if | 1,703 | -0.06% | 81 | -1.22% | 0 |  | 133 | -3.62% |
| Render/for_filter_if@reflect | 984 | -0.10% | 52 | +1.96% | 0 |  | 263 | 0% |
| Load/for_loop_vars | 9 | -40.00% | 8 | -27.27% | 0 |  | 1,114 | -1.07% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 75 | -23.47% |
| Render/for_loop_vars@reflect | 43 | -18.87% | 6 | -14.29% | 0 |  | 217 | -4.82% |
| Load/for_range | 7 | -12.50% | 7 | 0% | 0 |  | 785 | -2.73% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 121 | -30.86% |
| Load/hf_deepseek_v31 | 1,008 | +1.00% | 958 | -0.21% | 0 |  | 7,211 | -5.80% |
| Render/hf_deepseek_v31 | 367 | -1.34% | 74 | -2.63% | 0 |  | 1,443 | -2.70% |
| Render/hf_deepseek_v31@reflect | 490 | -3.92% | 106 | -0.93% | 0 |  | 2,293 | +4.51% |
| Load/hf_gpt_oss | 4,883 | +0.89% | 3,442 | +0.32% | 0 |  | 25,452 | -2.72% |
| Render/hf_gpt_oss | 1,269 | -1.01% | 405 | -0.25% | 1 |  | 4,895 | +1.70% |
| Render/hf_gpt_oss@reflect | 1,659 | -1.07% | 513 | -0.39% | 1 |  | 6,815 | +2.25% |
| Load/hf_hermes2pro | 1,846 | +0.22% | 1,506 | +0.47% | 0 |  | 12,267 | -2.12% |
| Render/hf_hermes2pro | 753 | -1.18% | 194 | +1.04% | 0 |  | 4,511 | +1.67% |
| Render/hf_hermes2pro@reflect | 996 | -0.90% | 272 | -1.81% | 0 |  | 5,981 | +1.89% |
| Load/hf_mistral_nemo | 1,492 | 0% | 1,321 | +0.30% | 0 |  | 10,473 | -3.20% |
| Render/hf_mistral_nemo | 846 | -0.59% | 224 | -1.32% | 0 |  | 3,718 | -1.77% |
| Render/hf_mistral_nemo@reflect | 1,113 | +0.27% | 278 | -1.07% | 0 |  | 5,172 | +0.12% |
| Load/hf_mistral_small | 1,938 | +0.62% | 1,693 | +0.59% | 0 |  | 11,917 | -4.19% |
| Render/hf_mistral_small | 970 | +1.04% | 296 | -2.31% | 0 |  | 3,797 | -0.42% |
| Render/hf_mistral_small@reflect | 1,278 | +0.08% | 365 | +0.55% | 0 |  | 5,236 | +1.55% |
| Load/hf_qwen25 | 583 | +3.74% | 653 | +0.77% | 0 |  | 5,146 | +0.70% |
| Render/hf_qwen25 | 376 | -0.27% | 121 | -5.47% | 0 |  | 1,456 | +4.45% |
| Render/hf_qwen25@reflect | 519 | -2.99% | 179 | -2.19% | 0 |  | 2,366 | +2.69% |
| Load/hf_qwen3 | 1,579 | +1.87% | 1,314 | +0.15% | 0 |  | 9,921 | -1.90% |
| Render/hf_qwen3 | 677 | -0.73% | 188 | -1.57% | 0 |  | 2,857 | +0.99% |
| Render/hf_qwen3@reflect | 861 | -1.94% | 253 | +2.85% | 0 |  | 3,987 | +1.76% |
| Load/hf_smollm3 | 552 | +0.91% | 629 | 0% | 0 |  | 4,793 | -3.68% |
| Render/hf_smollm3 | 177 | 0% | 20 | -9.09% | 0 |  | 1,224 | +5.79% |
| Render/hf_smollm3@reflect | 229 | -2.97% | 38 | -11.63% | 0 |  | 1,608 | +3.47% |
| Load/html_autoescape | 502 | +1.21% | 545 | 0% | 0 |  | 4,198 | -2.85% |
| Render/html_autoescape | 3,807 | +2.56% | 1,248 | +4.44% | 0 |  | 34,500 | -0.54% |
| Render/html_autoescape@reflect | 4,600 | -7.16% | 1,409 | +13.63% | 0 |  | 41,875 | -1.55% |
| Load/inheritance | 2 | -33.33% | 4 | -33.33% | 0 |  | 692 | -0.72% |
| Render/inheritance | 581 | +0.17% | 115 | 0% | 0 |  | 844 | +1.81% |
| Render/inheritance@reflect | 414 | -2.82% | 92 | 0% | 0 |  | 971 | -21.38% |
| Load/inja_medium_template | 33 | +3.12% | 27 | +17.39% | 0 |  | 909 | -0.87% |
| Render/inja_medium_template | 111 | 0% | 322 | +2.55% | 0 |  | 141 | -11.32% |
| Render/inja_medium_template@reflect | 138 | -10.39% | 333 | -1.19% | 0 |  | 985 | +281.78% |
| Load/int_arith | 95 | +3.26% | 77 | +2.67% | 0 |  | 2,198 | -4.14% |
| Render/int_arith | 8 | -20.00% | 4 | -55.56% | 0 |  | 796 | +0.25% |
| Module/keep | 3 | 0% | 2 | 0% | 0 |  | 494 | -3.89% |
| Module/keep_written | 1,145 | -0.17% | 570 | 0% | 0 |  | 807 | +0.88% |
| Load/large_static | 1,952 | 0% | 926 | -0.11% | 0 |  | 277 | +4.92% |
| Render/large_static | 701 | 0% | 569 | 0% | 0 |  | 3 | -25.00% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/large_static | 680 | 0% | 571 | 0% | 0 |  | 3 | -25.00% |
| Load/macros | 102 | +12.09% | 82 | +10.81% | 0 |  | 1,761 | -0.56% |
| Render/macros | 764 | -0.13% | 238 | +0.42% | 0 |  | 603 | +0.50% |
| Render/macros@reflect | 517 | -0.96% | 228 | -0.87% | 0 |  | 4,181 | -28.35% |
| Load/many_tags | 29,001 | +3.55% | 22,890 | +0.89% | 0 |  | 268,197 | +2.21% |
| Render/many_tags | 6,125 | +0.39% | 757 | +0.13% | 0 |  | 53 | -28.38% |
| Render/many_tags@reflect | 6,153 | +0.31% | 807 | +0.88% | 0 |  | 274 | -79.69% |
| Load/minijinja_all_elements | 121 | +5.22% | 101 | +5.21% | 0 |  | 2,244 | -1.88% |
| Render/minijinja_all_elements | 413 | +1.72% | 206 | -0.48% | 0 |  | 1,040 | -1.05% |
| Render/minijinja_all_elements@reflect | 387 | +0.52% | 222 | -0.89% | 0 |  | 1,379 | -3.02% |
| Load/minijinja_comparison | 68 | 0% | 46 | +2.22% | 0 |  | 1,621 | -3.11% |
| Render/minijinja_comparison | 49 | +13.95% | 10 | +25.00% | 0 |  | 615 | +2.50% |
| Render/minijinja_comparison@reflect | 120 | -3.23% | 28 | +7.69% | 0 |  | 953 | +0.21% |
| Load/minijinja_macro_heavy | 741 | +1.79% | 739 | +1.09% | 0 |  | 6,035 | -3.36% |
| Render/minijinja_macro_heavy | 811 | +0.87% | 231 | +2.21% | 0 |  | 3,758 | +2.71% |
| Render/minijinja_macro_heavy@reflect | 1,183 | -1.83% | 305 | +0.33% | 0 |  | 6,115 | +2.00% |
| Load/minijinja_map_items | 11 | +22.22% | 8 | 0% | 0 |  | 813 | -0.73% |
| Render/minijinja_map_items | 57,661 | 0% | 12,549 | 0% | 0 |  | 237 | +8.22% |
| Render/minijinja_map_items@reflect | 70,287 | 0% | 25,063 | 0% | 0 |  | 351 | +6.04% |
| Load/minijinja_string_heavy | 285 | +4.01% | 243 | -0.41% | 0 |  | 2,990 | -3.36% |
| Render/minijinja_string_heavy | 242 | -1.22% | 86 | -1.15% | 0 |  | 865 | -0.46% |
| Render/minijinja_string_heavy@reflect | 316 | -2.47% | 126 | -2.33% | 0 |  | 1,425 | +0.28% |
| Load/minijinja_tuple_ops | 12 | +71.43% | 12 | +33.33% | 0 |  | 1,073 | -4.79% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 325 | -6.07% |
| Load/mitsuhiko_table | 33 | -8.33% | 37 | -17.78% | 0 |  | 873 | -0.34% |
| Render/mitsuhiko_table | 10,062 | +0.07% | 6,304 | -0.03% | 0 |  | 215 | +1.42% |
| RenderSink/mitsuhiko_table | 9,963 | +0.04% | 1,191 | 0% | 0 |  | 147 | -6.96% |
| RenderTo/mitsuhiko_table | 10,088 | +0.10% | 6,267 | +0.03% | 0 |  | 188 | -1.57% |
| Render/mitsuhiko_table@reflect | 6,935 | +30.92% | 5,203 | +0.35% | 0 |  | 19,693 | -12.03% |
| Load/mitsuhiko_table_wide | 62 | -13.89% | 78 | -9.30% | 0 |  | 1,024 | +2.09% |
| Render/mitsuhiko_table_wide | 10,188 | +0.11% | 22,552 | 0% | 0 |  | 217 | +2.36% |
| RenderSink/mitsuhiko_table_wide | 10,012 | -0.01% | 1,243 | 0% | 0 |  | 151 | -5.63% |
| RenderTo/mitsuhiko_table_wide | 10,177 | +0.09% | 22,661 | 0% | 0 |  | 193 | -0.52% |
| Nested/new_template | 2,499 | -0.12% | 1,936 | -0.26% | 0 |  | 25,318 | -0.55% |
| Load/pair_filters | 25 | -16.67% | 14 | -26.32% | 0 |  | 1,202 | +3.09% |
| Render/pair_filters | 48,980 | 0% | 11,894 | 0% | 0 |  | 558 | 0% |
| Render/pair_filters@reflect | 52,424 | 0% | 17,292 | 0% | 0 |  | 680 | +4.29% |
| Load/pair_list | 10 | -9.09% | 5 | 0% | 0 |  | 615 | +3.54% |
| Render/pair_list | 9,372 | -0.05% | 2,908 | +0.03% | 0 |  | 136 | -16.56% |
| Render/pair_list@reflect | 6,095 | -0.02% | 553 | -0.18% | 0 |  | 18,310 | +2214.79% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | -28.57% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 3 | -40.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -42.86% |
| Load/prompt_budget | 75 | -5.06% | 48 | -4.00% | 0 |  | 1,444 | -0.41% |
| Render/prompt_budget | 4,835 | +0.27% | 554 | +0.18% | 0 |  | 823 | -0.12% |
| Render/prompt_budget@reflect | 6,965 | +0.04% | 1,537 | +0.07% | 0 |  | 1,265 | -13.83% |
| Nested/shared_globals | 374 | -2.35% | 157 | +6.08% | 0 |  | 10,059 | +1.08% |
| Load/strings | 148 | 0% | 113 | -2.59% | 0 |  | 2,957 | -1.37% |
| Render/strings | 428 | +2.39% | 466 | 0% | 0 |  | 1,606 | -0.68% |
| Render/strings@reflect | 622 | -2.81% | 492 | -0.20% | 0 |  | 1,873 | +0.97% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 126 | -5.97% |
| Render/substitute | 0 |  | 1 | 0% | 0 |  | 3 | -25.00% |
| RenderSink/substitute | 0 | -100.00% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| Load/tera_big_table | 4 | +33.33% | 5 | 0% | 0 |  | 582 | -0.85% |
| Render/tera_big_table | 6,693 | -0.01% | 1,646 | -0.06% | 0 |  | 57 | -33.72% |
| Render/tera_big_table@reflect | 2,832 | +2.65% | 1,637 | +0.18% | 0 |  | 2,148 | -11.64% |
| Load/tera_realistic | 1 | -66.67% | 4 | -33.33% | 0 |  | 551 | +0.36% |
| Render/tera_realistic | 216 | -4.42% | 81 | -2.41% | 0 |  | 1,224 | 0% |
| Render/tera_realistic@reflect | 290 | -0.68% | 98 | -2.97% | 0 |  | 1,372 | +2.39% |
| Load/tera_teams | 17 | -22.73% | 19 | +11.76% | 0 |  | 1,064 | -2.30% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 100 | -1.96% |
| Render/tera_teams@reflect | 9 | 0% | 1 | 0% | 0 |  | 241 | +5.24% |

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
