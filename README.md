# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (355 so far, latest [b181e07](https://github.com/jinja2cpp/Jinja2Cpp/commit/b181e07c49ed2a55cacc7d2b4f4b5bbe753e21e1) on 2027-01-02). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,242 | +0.16% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,580,193 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,144 | -0.04% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 282,738 | -0.28% |  | 224 | 0% |  | 11,624 | -0.14% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 484,423 | -0.12% |  | 550 | 0% |  | 16,760 | 0% | +0.58% |
| [Load/chat_mistral](#loadchat_mistral) | 384,964 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 454,334 | -0.09% |  | 335 | 0% |  | 9,912 | -0.16% | -24.95% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 727,197 | -0.09% |  | 773 | 0% |  | 15,512 | -0.72% | +0.41% |
| [Load/chat_qwen](#loadchat_qwen) | 260,450 | -0.05% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 263,121 | -0.03% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 484,467 | -0.04% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 93,495 | +0.11% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,224,489 | -0.06% |  | 882 | 0% |  | 26,072 | -0.49% | +9.51% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,831,490 | -0.06% |  | 2,025 | 0% |  | 26,312 | -0.48% | +0.12% |
| [Load/cycler_methods](#loadcycler_methods) | 42,951 | +0.02% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 592,593 | -0.94% |  | 343 | 0% |  | 8,072 | -2.32% | -1.94% |
| [Load/dict_ops](#loaddict_ops) | 31,549 | -0.16% | -78.65% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,713 | -0.09% | -58.79% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 417,685 | -0.32% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 44,101 | -0.03% | -78.61% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,528 | -0.06% | -62.86% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,971 | +0.40% | -75.23% | 26 | 0% | -88.60% | 3,872 | +0.41% | -66.08% |
| [Render/filters](#renderfilters) | 24,732 | +0.08% | -72.11% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,010 | -0.01% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,959 | +0.05% | -79.35% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 243,191 | +0.08% | -71.90% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 542,342 | +0.05% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,756 | -0.02% | -79.10% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,975 | -0.06% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,679 | -0.05% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,609 | -0.01% | -77.76% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,260 | -0.09% | -61.76% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 384,892 | +0.11% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,445 | -0.01% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 123,774 | +0.01% |  | 119 | 0% |  | 4,160 | +0.39% | +4.84% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,530,775 | +0.11% |  | 282 | 0% |  | 75,080 | -0.04% | +1.15% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 156,092 | +0.12% |  | 146 | 0% |  | 5,928 | -2.63% | +20.10% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 237,452 | -0.20% |  | 287 | 0% |  | 9,728 | -1.30% | -0.16% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 547,629 | +0.04% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 144,652 | +0.17% |  | 150 | 0% |  | 4,624 | -0.69% | +0.87% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 225,029 | -0.31% |  | 292 | 0% |  | 6,464 | -0.49% | +1.00% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 438,821 | -0.03% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,418 | 0% |  | 105 | 0% |  | 4,144 | +0.39% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 198,457 | 0% |  | 209 | 0% |  | 6,808 | -0.23% | +1.19% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 588,131 | +0.01% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,476 | +0.15% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 205,948 | -0.13% |  | 196 | 0% |  | 8,704 | +0.18% | +1.30% |
| [Load/hf_qwen25](#loadhf_qwen25) | 262,021 | -0.08% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,883 | +0.03% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 131,659 | -0.10% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,344 | +0.05% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,838 | -0.08% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 174,779 | -0.16% |  | 213 | 0% |  | 5,032 | -0.32% | +1.29% |
| [Load/hf_smollm3](#loadhf_smollm3) | 280,378 | -0.03% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,233 | +0.02% |  | 53 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 82,303 | -0.01% |  | 93 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,709 | +0.09% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,096,739 | -0.12% |  | 674 | 0% |  | 46,384 | -0.14% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,520,432 | -0.16% |  | 1,413 | 0% |  | 41,928 | -0.15% | +0.11% |
| [Load/inheritance](#loadinheritance) | 20,985 | -0.08% | -81.61% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,149 | +0.08% | -83.67% | 12 | 0% | -98.07% | 7,096 | 0% | +17.95% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 209,863 | -0.19% |  | 162 | 0% |  | 4,440 | 0% | +2.59% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,537 | -0.11% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 777,266 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,242,411 | -0.02% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,459 | -0.03% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 639,461 | +0.32% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,420 | -0.20% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,480 | +0.01% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,556 | -0.15% | -83.35% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,575 | +0.06% | -73.95% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,749 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,138 | +0.31% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,594 | -0.24% | -76.49% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 618,102 | -0.79% | -75.88% | 308 | 0% | -88.71% | 20,576 | -0.16% | +39.78% |
| [Render/macros@reflect](#rendermacrosreflect) | 826,501 | -0.65% |  | 608 | 0% |  | 14,192 | -0.22% | +0.11% |
| [Load/many_tags](#loadmany_tags) | 8,797,438 | +0.03% | -80.08% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 673,122 | 0% | -67.68% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 993,248 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,404 | -0.09% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 318,240 | 0% |  | 14 | 0% |  | 9,304 | 0% | +2.56% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,079 | -0.01% |  | 30 | 0% |  | 9,320 | 0% | +0.69% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,399 | +0.05% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,237 | -0.04% |  | 10 | 0% |  | 1,736 | 0% | +3.83% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,341 | -0.22% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 272,346 | +0.11% |  | 69 | 0% |  | 18,552 | -0.09% | -0.09% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 148,769 | -0.19% |  | 107 | 0% |  | 6,680 | -0.95% | -2.45% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 239,162 | -0.07% |  | 274 | 0% |  | 7,648 | -0.83% | +0.42% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,839 | +0.13% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,376,061 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,229,803 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,556 | +0.20% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,470 | +0.15% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 135,762 | -0.07% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,303 | +0.03% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 437,765 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,217 | -0.08% | -81.39% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,934,176 | 0% | -60.07% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,861,829 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,933,734 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,691,666 | -0.02% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,168 | +0.75% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,280,073 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,103,738 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,279,332 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 452,248 | -0.07% |  | 323 | 0% |  |  |  |  |
| [Load/pair_filters](#loadpair_filters) | 30,495 | +0.10% |  | 8 | 0% |  | 2,232 | 0% | 0% |
| [Render/pair_filters](#renderpair_filters) | 4,854,661 | 0% |  | 2,012 | 0% |  | 519,768 | 0% | 0% |
| [Render/pair_filters@reflect](#renderpair_filtersreflect) | 7,196,927 | +0.85% |  | 2,014 | 0% |  | 519,816 | 0% | 0% |
| [Load/pair_list](#loadpair_list) | 13,792 | +0.04% |  | 6 | 0% |  | 1,288 | 0% | 0% |
| [Render/pair_list](#renderpair_list) | 3,657,751 | 0% |  | 2,018 | 0% |  | 72,920 | 0% | 0% |
| [Render/pair_list@reflect](#renderpair_listreflect) | 8,804,529 | -0.05% |  | 10,004 | 0% |  | 36,472 | 0% | 0% |
| [Load/plain_text](#loadplain_text) | 2,961 | +0.34% | -69.40% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 955 | +1.17% | -85.94% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 756 | +1.48% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,306 | +0.35% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,305,411 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,852,850 | -0.02% |  | 1,124 | 0% |  | 62,208 | -0.03% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 162,529 | -0.95% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,830 | +0.11% | -76.42% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 532,321 | -0.02% | -74.62% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 673,166 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,701 | -0.12% | -77.56% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,601 | +0.69% | -81.83% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,296 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,406 | +0.79% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,322 | -0.05% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,884 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,638,263 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,200 | +0.02% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,007 | -0.35% |  | 22 | 0% |  | 7,656 | -0.83% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 49,720 | -0.39% |  | 24 | 0% |  | 7,864 | -0.81% | +0.61% |
| [Load/tera_teams](#loadtera_teams) | 27,999 | -0.04% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,794 | +0.03% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,701 | +0.11% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 100 | +26.58% | 61 | +27.08% | 0 |  | 2,049 | -4.25% |
| Render/big_int_radix | 364,017 | -0.03% | 350,844 | -0.02% | 0 |  | 4,047 | -3.55% |
| Load/chat_llama | 770 | +1.05% | 773 | -1.40% | 0 |  | 8,267 | -7.79% |
| Render/chat_llama | 1,197 | -2.52% | 525 | -1.69% | 0 |  | 4,399 | -1.81% |
| Render/chat_llama@reflect | 1,863 | +0.76% | 790 | +2.60% | 0 |  | 7,825 | +6.86% |
| Load/chat_mistral | 1,204 | +0.50% | 1,129 | +0.98% | 0 |  | 9,634 | -4.12% |
| Render/chat_mistral | 1,965 | -4.66% | 600 | -2.60% | 0 |  | 10,557 | -2.26% |
| Render/chat_mistral@reflect | 3,092 | +0.16% | 883 | +0.46% | 0 |  | 15,769 | +2.28% |
| Load/chat_qwen | 549 | +0.55% | 667 | +1.21% | 0 |  | 5,080 | -8.94% |
| Render/chat_qwen | 1,122 | +0.90% | 435 | +6.88% | 0 |  | 3,925 | -0.83% |
| Render/chat_qwen@reflect | 1,585 | +0.32% | 587 | -2.98% | 0 |  | 6,950 | +5.21% |
| Load/config_file | 216 | +15.51% | 209 | +8.29% | 0 |  | 2,892 | -3.44% |
| Render/config_file | 7,180 | +4.39% | 1,777 | +16.75% | 0 |  | 45,989 | -5.81% |
| Render/config_file@reflect | 9,387 | -2.25% | 2,519 | -4.29% | 0 |  | 69,924 | +0.81% |
| Load/cycler_methods | 30 | -6.25% | 27 | -25.00% | 0 |  | 1,425 | -11.44% |
| Render/cycler_methods | 67 | +15.52% | 28 | -22.22% | 0 |  | 1,156 | -71.63% |
| Load/dict_ops | 44 | +22.22% | 22 | -4.35% | 0 |  | 1,396 | -1.97% |
| Render/dict_ops | 685 | -0.44% | 405 | +2.53% | 0 |  | 776 | -1.90% |
| Render/dict_ops@reflect | 430 | -1.38% | 426 | -2.96% | 0 |  | 898 | 0% |
| Load/expressions | 33 | -13.16% | 28 | +16.67% | 0 |  | 1,378 | -2.68% |
| Render/expressions | 2 | -33.33% | 1 | 0% | 0 |  | 330 | +4.10% |
| Load/filters | 96 | -3.03% | 65 | -1.52% | 0 |  | 1,723 | -14.70% |
| Render/filters | 12 | +33.33% | 3 | 0% | 0 |  | 736 | -2.26% |
| Render/filters@reflect | 47 | +23.68% | 12 | +20.00% | 0 |  | 866 | -2.26% |
| Load/for_filter_if | 17 | -5.56% | 10 | -9.09% | 0 |  | 1,131 | -1.05% |
| Render/for_filter_if | 1,704 | +0.18% | 82 | +5.13% | 0 |  | 138 | +30.19% |
| Render/for_filter_if@reflect | 985 | +0.20% | 51 | +6.25% | 0 |  | 263 | -14.05% |
| Load/for_loop_vars | 15 | -34.78% | 11 | -38.89% | 0 |  | 1,126 | -7.78% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 98 | +4.26% |
| Render/for_loop_vars@reflect | 53 | -3.64% | 7 | -30.00% | 0 |  | 228 | -9.16% |
| Load/for_range | 8 | -11.11% | 7 | -41.67% | 0 |  | 807 | 0% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 175 | +96.63% |
| Load/hf_deepseek_v31 | 998 | -4.22% | 960 | -3.71% | 0 |  | 7,655 | -6.67% |
| Render/hf_deepseek_v31 | 372 | -2.36% | 76 | +1.33% | 0 |  | 1,483 | +6.23% |
| Render/hf_deepseek_v31@reflect | 510 | +0.99% | 107 | +10.31% | 0 |  | 2,194 | +1.62% |
| Load/hf_gpt_oss | 4,840 | +2.63% | 3,431 | +0.09% | 0 |  | 26,164 | -7.61% |
| Render/hf_gpt_oss | 1,282 | -1.84% | 406 | +2.53% | 0 | -100.00% | 4,813 | -2.19% |
| Render/hf_gpt_oss@reflect | 1,677 | -0.12% | 515 | -3.01% | 0 | -100.00% | 6,665 | -1.59% |
| Load/hf_hermes2pro | 1,842 | +4.90% | 1,499 | +0.13% | 0 |  | 12,533 | -4.02% |
| Render/hf_hermes2pro | 762 | -2.81% | 192 | -7.69% | 0 |  | 4,437 | +0.05% |
| Render/hf_hermes2pro@reflect | 1,005 | +1.11% | 277 | -3.15% | 0 |  | 5,870 | -0.98% |
| Load/hf_mistral_nemo | 1,492 | +4.48% | 1,317 | +1.93% | 0 |  | 10,819 | -4.27% |
| Render/hf_mistral_nemo | 851 | +1.07% | 227 | 0% | 0 |  | 3,785 | -0.86% |
| Render/hf_mistral_nemo@reflect | 1,110 | -1.51% | 281 | -4.75% | 0 |  | 5,166 | +1.02% |
| Load/hf_mistral_small | 1,926 | +1.10% | 1,683 | +0.60% | 0 |  | 12,438 | -5.74% |
| Render/hf_mistral_small | 960 | -4.38% | 303 | +5.57% | 0 |  | 3,813 | -0.50% |
| Render/hf_mistral_small@reflect | 1,277 | +5.89% | 363 | +2.83% | 0 |  | 5,156 | +1.20% |
| Load/hf_qwen25 | 562 | +2.37% | 648 | +1.89% | 0 |  | 5,110 | -9.32% |
| Render/hf_qwen25 | 377 | 0% | 128 | +4.07% | 0 |  | 1,394 | -1.90% |
| Render/hf_qwen25@reflect | 535 | +4.09% | 183 | +2.23% | 0 |  | 2,304 | +0.48% |
| Load/hf_qwen3 | 1,550 | +1.11% | 1,312 | +0.23% | 0 |  | 10,113 | -5.06% |
| Render/hf_qwen3 | 682 | -2.43% | 191 | -4.50% | 0 |  | 2,829 | -2.72% |
| Render/hf_qwen3@reflect | 878 | -2.23% | 246 | +0.82% | 0 |  | 3,918 | -1.41% |
| Load/hf_smollm3 | 547 | +4.19% | 629 | +3.80% | 0 |  | 4,976 | -11.62% |
| Render/hf_smollm3 | 177 | +3.51% | 22 | -24.14% | 0 |  | 1,157 | -16.58% |
| Render/hf_smollm3@reflect | 236 | +1.72% | 43 | 0% | 0 |  | 1,554 | -10.23% |
| Load/html_autoescape | 496 | +0.81% | 545 | -0.18% | 0 |  | 4,321 | -9.07% |
| Render/html_autoescape | 3,712 | -6.03% | 1,195 | -18.43% | 0 |  | 34,686 | +1.69% |
| Render/html_autoescape@reflect | 4,955 | -3.26% | 1,240 | -26.58% | 0 |  | 42,535 | +3.83% |
| Load/inheritance | 3 | -40.00% | 6 | +50.00% | 0 |  | 697 | -2.24% |
| Render/inheritance | 580 | +1.22% | 115 | +3.60% | 0 |  | 829 | +1.72% |
| Render/inheritance@reflect | 426 | +1.43% | 92 | -2.13% | 0 |  | 1,235 | -32.84% |
| Load/inja_medium_template | 32 | +33.33% | 23 | +35.29% | 0 |  | 917 | -6.33% |
| Render/inja_medium_template | 111 | +0.91% | 314 | -3.68% | 0 |  | 159 | +41.96% |
| Render/inja_medium_template@reflect | 154 | +7.69% | 337 | +5.31% | 0 |  | 258 | -85.51% |
| Load/int_arith | 92 | +13.58% | 75 | +22.95% | 0 |  | 2,293 | -3.49% |
| Render/int_arith | 10 | -52.38% | 9 | -18.18% | 0 |  | 794 | +3.66% |
| Module/keep | 3 | -40.00% | 2 | 0% | 0 |  | 514 | -1.15% |
| Module/keep_written | 1,147 | -0.86% | 570 | +0.35% | 0 |  | 800 | +0.25% |
| Load/large_static | 1,952 | +1.72% | 927 | +2.32% | 0 |  | 264 | -12.00% |
| Render/large_static | 701 | +0.29% | 569 | 0% | 0 |  | 4 | 0% |
| RenderSink/large_static | 1 | -50.00% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/large_static | 680 | +0.15% | 571 | -0.87% | 0 |  | 4 | 0% |
| Load/macros | 91 | +22.97% | 74 | +1.37% | 0 |  | 1,771 | -2.91% |
| Render/macros | 765 | +1.32% | 237 | 0% | 0 |  | 600 | -64.85% |
| Render/macros@reflect | 522 | +0.19% | 230 | +11.11% | 0 |  | 5,835 | +22.15% |
| Load/many_tags | 28,007 | -0.23% | 22,687 | -1.14% | 0 |  | 262,401 | -4.12% |
| Render/many_tags | 6,101 | 0% | 756 | -0.92% | 0 |  | 74 | +45.10% |
| Render/many_tags@reflect | 6,134 | -0.23% | 800 | +3.36% | 0 |  | 1,349 | +1043.22% |
| Load/minijinja_all_elements | 115 | +9.52% | 96 | +3.23% | 0 |  | 2,287 | -3.99% |
| Render/minijinja_all_elements | 406 | +2.78% | 207 | +1.47% | 0 |  | 1,051 | +5.84% |
| Render/minijinja_all_elements@reflect | 385 | +1.58% | 224 | +2.28% | 0 |  | 1,422 | +6.92% |
| Load/minijinja_comparison | 68 | +17.24% | 45 | +7.14% | 0 |  | 1,673 | -3.13% |
| Render/minijinja_comparison | 43 | -31.75% | 8 | -38.46% | 0 |  | 600 | -0.17% |
| Render/minijinja_comparison@reflect | 124 | -12.68% | 26 | +23.81% | 0 |  | 951 | +2.04% |
| Load/minijinja_macro_heavy | 728 | +2.97% | 731 | -0.41% | 0 |  | 6,245 | -7.12% |
| Render/minijinja_macro_heavy | 804 | -11.94% | 226 | -11.37% | 0 |  | 3,659 | +0.83% |
| Render/minijinja_macro_heavy@reflect | 1,205 | +6.35% | 304 | +0.33% | 0 |  | 5,995 | -4.19% |
| Load/minijinja_map_items | 9 | +50.00% | 8 | +33.33% | 0 |  | 819 | -3.31% |
| Render/minijinja_map_items | 57,661 | +0.01% | 12,549 | -0.02% | 0 |  | 219 | -7.20% |
| Render/minijinja_map_items@reflect | 70,287 | 0% | 25,063 | 0% | 0 |  | 331 | -6.76% |
| Load/minijinja_string_heavy | 274 | +3.01% | 244 | +0.41% | 0 |  | 3,094 | -4.42% |
| Render/minijinja_string_heavy | 245 | -4.67% | 87 | -5.43% | 0 |  | 869 | -3.23% |
| Render/minijinja_string_heavy@reflect | 324 | +1.89% | 129 | -3.73% | 0 |  | 1,421 | 0% |
| Load/minijinja_tuple_ops | 7 | -41.67% | 9 | -18.18% | 0 |  | 1,127 | 0% |
| Render/minijinja_tuple_ops | 1 | -50.00% | 1 | 0% | 0 |  | 346 | -2.26% |
| Load/mitsuhiko_table | 36 | +12.50% | 45 | +2.27% | 0 |  | 876 | -6.21% |
| Render/mitsuhiko_table | 10,055 | -0.06% | 6,306 | -0.24% | 0 |  | 212 | -8.62% |
| RenderSink/mitsuhiko_table | 9,959 | +0.03% | 1,191 | +0.59% | 0 |  | 158 | -7.60% |
| RenderTo/mitsuhiko_table | 10,078 | +0.21% | 6,265 | +0.26% | 0 |  | 191 | -8.61% |
| Render/mitsuhiko_table@reflect | 5,297 | +27.52% | 5,185 | +1.37% | 0 |  | 22,386 | +152.32% |
| Load/mitsuhiko_table_wide | 72 | +16.13% | 86 | +17.81% | 0 |  | 1,003 | -12.71% |
| Render/mitsuhiko_table_wide | 10,177 | -0.14% | 22,552 | -0.14% | 0 |  | 212 | -6.61% |
| RenderSink/mitsuhiko_table_wide | 10,013 | -0.27% | 1,243 | -0.16% | 0 |  | 160 | -12.57% |
| RenderTo/mitsuhiko_table_wide | 10,168 | -0.08% | 22,661 | +0.04% | 0 |  | 194 | -5.37% |
| Nested/new_template | 2,502 | +2.12% | 1,941 | +1.84% | 0 |  | 25,457 | -1.28% |
| Load/pair_filters | 30 | +114.29% | 19 | +72.73% | 0 |  | 1,166 | -5.97% |
| Render/pair_filters | 48,980 | +0.04% | 11,894 | -0.04% | 0 |  | 558 | -1.24% |
| Render/pair_filters@reflect | 52,424 | -0.13% | 17,292 | +0.75% | 0 |  | 652 | -8.04% |
| Load/pair_list | 11 | +120.00% | 5 | 0% | 0 |  | 594 | +2.06% |
| Render/pair_list | 9,377 | +0.17% | 2,907 | +0.69% | 0 |  | 163 | +7.24% |
| Render/pair_list@reflect | 6,096 | +0.08% | 554 | -0.89% | 0 |  | 791 | -95.33% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 7 | +40.00% |
| Load/prompt_budget | 79 | +54.90% | 50 | +56.25% | 0 |  | 1,450 | -2.42% |
| Render/prompt_budget | 4,822 | -0.41% | 553 | +0.18% | 0 |  | 824 | -6.36% |
| Render/prompt_budget@reflect | 6,962 | -0.06% | 1,536 | +1.65% | 0 |  | 1,468 | -11.19% |
| Nested/shared_globals | 383 | +9.43% | 148 | -3.27% | 0 |  | 9,952 | -0.24% |
| Load/strings | 148 | 0% | 116 | +43.21% | 0 |  | 2,998 | -2.63% |
| Render/strings | 418 | -2.79% | 466 | -1.48% | 0 |  | 1,617 | +1.38% |
| Render/strings@reflect | 640 | -0.62% | 493 | +0.61% | 0 |  | 1,855 | -0.38% |
| Load/substitute | 1 | -50.00% | 4 | 0% | 0 |  | 134 | -32.66% |
| Render/substitute | 0 | -100.00% | 1 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 3 | -25.00% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| Load/tera_big_table | 3 | -62.50% | 5 | -28.57% | 0 |  | 587 | -0.84% |
| Render/tera_big_table | 6,694 | +0.10% | 1,647 | 0% | 0 |  | 86 | +26.47% |
| Render/tera_big_table@reflect | 2,759 | +0.80% | 1,634 | +0.12% | 0 |  | 2,431 | +144.81% |
| Load/tera_realistic | 3 | +200.00% | 6 | +100.00% | 0 |  | 549 | -1.61% |
| Render/tera_realistic | 226 | -0.88% | 83 | +5.06% | 0 |  | 1,224 | -0.89% |
| Render/tera_realistic@reflect | 292 | -6.11% | 101 | +5.21% | 0 |  | 1,340 | -1.40% |
| Load/tera_teams | 22 | -24.14% | 17 | +21.43% | 0 |  | 1,089 | -2.24% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 102 | +45.71% |
| Render/tera_teams@reflect | 9 | -10.00% | 1 | -50.00% | 0 |  | 229 | -16.12% |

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
