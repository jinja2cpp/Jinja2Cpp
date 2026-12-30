# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (338 so far, latest [462c942](https://github.com/jinja2cpp/Jinja2Cpp/commit/462c9422867aafdd93f048d0eb629736c875a146) on 2026-12-30). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,045 | -0.58% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,580,445 | -0.22% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 336,507 | -0.22% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 282,839 | -2.42% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 488,260 | -1.57% |  | 550 | 0% |  | 16,744 | 0% | +0.48% |
| [Load/chat_mistral](#loadchat_mistral) | 387,899 | -0.09% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 453,394 | -2.72% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 732,319 | -1.89% |  | 773 | 0% |  | 15,512 | 0% | +0.41% |
| [Load/chat_qwen](#loadchat_qwen) | 261,850 | -0.06% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 262,306 | -3.72% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 488,929 | -2.23% |  | 595 | 0% |  | 9,904 | 0% | +1.48% |
| [Load/config_file](#loadconfig_file) | 93,559 | -0.52% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,219,867 | -2.52% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,838,191 | -1.84% |  | 2,025 | 0% |  | 26,376 | 0% | +0.37% |
| [Load/cycler_methods](#loadcycler_methods) | 42,990 | -0.78% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 596,845 | -1.80% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,518 | -0.99% | -78.67% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,873 | -1.50% | -58.76% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 570,690 | -1.16% |  | 113 | 0% |  | 24,488 | 0% | +0.07% |
| [Load/expressions](#loadexpressions) | 43,967 | +0.17% | -78.67% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,722 | -17.63% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,160 | -0.37% | -75.53% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,607 | -0.40% | -72.25% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 31,974 | -0.30% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,008 | -0.77% | -79.31% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,850 | -8.95% | -71.94% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 550,478 | -5.89% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,747 | -1.09% | -79.11% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,960 | -6.60% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,851 | -5.60% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,576 | -1.37% | -77.81% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,271 | -2.48% | -61.75% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,880 | -0.08% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,131 | -5.43% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 124,414 | -3.74% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,534,942 | -0.27% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,516 | -5.91% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 239,610 | -4.12% |  | 287 | 0% |  | 9,872 | 0% | +1.31% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 549,514 | -0.25% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 143,538 | -5.57% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 226,846 | -3.75% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,643 | +0.03% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,152 | -6.29% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 199,936 | -4.43% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,997 | -0.02% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,024 | -4.83% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 208,257 | -3.29% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,351 | -0.08% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,653 | -7.06% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 132,921 | -4.13% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,441 | +0.02% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,497 | -7.51% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 176,204 | -4.93% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,802 | -0.04% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,322 | -6.77% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 83,227 | -4.95% |  | 95 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,895 | -0.54% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,097,454 | -4.09% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,537,301 | -3.08% |  | 1,413 | 0% |  | 41,928 | 0% | +0.11% |
| [Load/inheritance](#loadinheritance) | 21,163 | -1.35% | -81.46% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,002 | -6.36% | -83.69% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 212,969 | -3.92% |  | 162 | 0% |  | 4,376 | 0% | +1.11% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,535 | -1.32% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 776,920 | -3.51% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,245,264 | -2.17% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,408 | +0.38% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 636,398 | -14.14% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,265 | -0.14% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,328 | -0.03% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 146,783 | -1.17% | -83.43% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | -2.25% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,751 | -3.69% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | -2.30% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,520 | -0.63% | -76.52% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 622,829 | -3.22% | -75.70% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 837,715 | -2.48% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,784,294 | -0.62% | -80.11% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 671,282 | -7.94% | -67.77% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,011,814 | -5.33% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 74,855 | -1.03% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 317,526 | -2.06% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,334 | -1.99% |  | 30 | 0% |  | 9,256 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,227 | -1.00% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,181 | -2.94% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,575 | -2.46% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 271,756 | -0.76% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,067 | -2.45% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 241,227 | -1.85% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,759 | -1.20% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,536,053 | -2.68% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,469,809 | -1.42% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,921 | -0.76% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,145 | -2.82% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 136,888 | -2.03% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,301 | -0.68% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 436,561 | -3.28% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,173 | -0.98% | -81.41% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,930,313 | -1.18% | -60.10% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,857,918 | -1.20% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,929,842 | -1.18% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,703,680 | -0.97% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,771 | -0.83% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,275,890 | -1.11% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,099,700 | -1.15% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,275,254 | -1.11% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 451,170 | -0.78% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,930 | -3.01% | -69.72% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 647 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,077 | -0.63% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,301,461 | -2.01% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,856,625 | -1.98% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 163,626 | -0.28% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,645 | -0.39% | -76.48% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 531,935 | -1.35% | -74.64% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 674,350 | -1.07% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,638 | -2.28% | -77.77% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | -1.12% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,299 | -1.37% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | -1.27% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,367 | -1.30% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,469 | -1.74% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,675,437 | -1.55% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,417 | -1.48% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,112 | -1.45% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,143 | -1.23% |  | 24 | 0% |  | 7,864 | 0% | +0.61% |
| [Load/tera_teams](#loadtera_teams) | 27,970 | -0.99% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,787 | -7.82% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,795 | -4.68% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 100 | -8.26% | 66 | +3.12% | 0 |  | 2,040 | +0.59% |
| Render/big_int_radix | 364,043 | -0.02% | 350,889 | +0.02% | 0 |  | 4,876 | +13.45% |
| Load/chat_llama | 778 | +1.70% | 776 | -0.26% | 0 |  | 8,343 | -0.30% |
| Render/chat_llama | 1,211 | +1.17% | 522 | -2.43% | 0 |  | 4,652 | +2.31% |
| Render/chat_llama@reflect | 1,881 | +3.07% | 758 | -1.94% | 0 |  | 8,080 | +2.23% |
| Load/chat_mistral | 1,182 | +0.34% | 1,120 | +0.27% | 0 |  | 9,596 | +0.08% |
| Render/chat_mistral | 2,073 | -0.58% | 617 | -5.08% | 0 |  | 10,314 | -1.23% |
| Render/chat_mistral@reflect | 3,069 | +0.33% | 886 | -1.01% | 0 |  | 15,435 | -2.44% |
| Load/chat_qwen | 549 | +0.37% | 664 | -0.60% | 0 |  | 5,403 | +5.20% |
| Render/chat_qwen | 1,120 | +3.13% | 425 | -1.16% | 0 |  | 3,870 | +5.11% |
| Render/chat_qwen@reflect | 1,558 | +3.25% | 582 | -2.84% | 0 |  | 7,107 | -1.11% |
| Load/config_file | 175 | -10.26% | 190 | -6.86% | 0 |  | 2,825 | -4.79% |
| Render/config_file | 6,071 | -6.51% | 1,603 | -3.95% | 0 |  | 45,406 | +1.90% |
| Render/config_file@reflect | 9,454 | +1.22% | 2,493 | -3.48% | 0 |  | 69,068 | +0.16% |
| Load/cycler_methods | 27 | -6.90% | 38 | 0% | 0 |  | 1,336 | -5.38% |
| Render/cycler_methods | 56 | +1.82% | 32 | +3.23% | 0 |  | 3,228 | -30.08% |
| Load/dict_ops | 30 | -18.92% | 19 | -26.92% | 0 |  | 1,392 | -1.28% |
| Render/dict_ops | 693 | +0.14% | 396 | -1.00% | 0 |  | 805 | -0.12% |
| Render/dict_ops@reflect | 474 | -5.01% | 446 | -0.67% | 0 |  | 912 | -8.06% |
| Load/expressions | 30 | -6.25% | 28 | +7.69% | 0 |  | 1,366 | -1.80% |
| Render/expressions | 2 | -33.33% | 1 | 0% | 0 |  | 327 | +14.34% |
| Load/filters | 84 | -1.18% | 56 | -9.68% | 0 |  | 2,008 | +22.14% |
| Render/filters | 12 | -29.41% | 3 | -40.00% | 0 |  | 722 | -1.63% |
| Render/filters@reflect | 28 | -9.68% | 8 | -20.00% | 0 |  | 850 | -1.51% |
| Load/for_filter_if | 14 | -22.22% | 12 | -7.69% | 0 |  | 1,119 | +1.18% |
| Render/for_filter_if | 1,703 | -0.47% | 82 | -1.20% | 0 |  | 143 | -0.69% |
| Render/for_filter_if@reflect | 982 | -0.30% | 48 | -2.04% | 0 |  | 285 | -79.66% |
| Load/for_loop_vars | 26 | -7.14% | 15 | 0% | 0 |  | 1,136 | -3.24% |
| Render/for_loop_vars | 4 | -42.86% | 1 | -50.00% | 0 |  | 123 | +18.27% |
| Render/for_loop_vars@reflect | 28 | -12.50% | 4 | 0% | 0 |  | 224 | -75.99% |
| Load/for_range | 4 | +100.00% | 7 | +40.00% | 0 |  | 787 | -4.14% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 82 | -30.51% |
| Load/hf_deepseek_v31 | 1,019 | -2.49% | 997 | -0.89% | 0 |  | 7,334 | -0.37% |
| Render/hf_deepseek_v31 | 363 | -0.55% | 78 | -4.88% | 0 |  | 1,380 | +3.14% |
| Render/hf_deepseek_v31@reflect | 491 | +4.03% | 98 | -3.92% | 0 |  | 2,246 | +0.27% |
| Load/hf_gpt_oss | 4,721 | -0.30% | 3,418 | -0.03% | 0 |  | 25,960 | -5.27% |
| Render/hf_gpt_oss | 1,266 | 0% | 394 | -5.29% | 1 |  | 4,900 | +1.28% |
| Render/hf_gpt_oss@reflect | 1,686 | +1.02% | 524 | -4.03% | 1 |  | 6,634 | -2.68% |
| Load/hf_hermes2pro | 1,761 | -0.45% | 1,484 | -0.27% | 0 |  | 12,682 | +2.19% |
| Render/hf_hermes2pro | 783 | +1.42% | 206 | -3.29% | 0 |  | 4,423 | +1.38% |
| Render/hf_hermes2pro@reflect | 958 | +2.57% | 264 | -6.38% | 0 |  | 5,941 | -3.04% |
| Load/hf_mistral_nemo | 1,471 | +1.45% | 1,317 | -0.38% | 0 |  | 10,869 | +0.81% |
| Render/hf_mistral_nemo | 853 | -1.50% | 218 | -8.02% | 0 |  | 3,729 | +2.64% |
| Render/hf_mistral_nemo@reflect | 1,112 | +1.09% | 295 | -3.28% | 0 |  | 5,072 | -1.13% |
| Load/hf_mistral_small | 1,905 | +0.05% | 1,686 | +0.54% | 0 |  | 12,453 | +0.74% |
| Render/hf_mistral_small | 1,017 | -1.45% | 286 | -8.33% | 0 |  | 3,883 | +2.13% |
| Render/hf_mistral_small@reflect | 1,219 | -0.97% | 359 | -4.27% | 0 |  | 5,145 | -0.31% |
| Load/hf_qwen25 | 534 | -0.74% | 630 | -0.79% | 0 |  | 5,434 | +5.66% |
| Render/hf_qwen25 | 374 | -2.86% | 126 | -12.50% | 0 |  | 1,421 | +2.97% |
| Render/hf_qwen25@reflect | 551 | +2.23% | 173 | -6.99% | 0 |  | 2,360 | -4.34% |
| Load/hf_qwen3 | 1,476 | +1.30% | 1,269 | -1.01% | 0 |  | 10,472 | +3.89% |
| Render/hf_qwen3 | 697 | +0.72% | 204 | -7.69% | 0 |  | 2,787 | +0.98% |
| Render/hf_qwen3@reflect | 916 | +4.45% | 252 | -1.56% | 0 |  | 3,968 | -1.34% |
| Load/hf_smollm3 | 514 | -1.34% | 607 | -0.49% | 0 |  | 4,845 | -0.21% |
| Render/hf_smollm3 | 175 | -3.31% | 25 | -3.85% | 0 |  | 1,214 | +2.10% |
| Render/hf_smollm3@reflect | 241 | -1.63% | 42 | -2.33% | 0 |  | 1,624 | +4.37% |
| Load/html_autoescape | 473 | -2.47% | 548 | +1.29% | 0 |  | 4,404 | +3.09% |
| Render/html_autoescape | 3,697 | -12.31% | 1,503 | +6.52% | 0 |  | 36,996 | +6.95% |
| Render/html_autoescape@reflect | 5,401 | -14.08% | 1,506 | -13.45% | 0 |  | 42,911 | +0.31% |
| Load/inheritance | 2 | 0% | 3 | +50.00% | 0 |  | 704 | -7.97% |
| Render/inheritance | 584 | -0.51% | 118 | +0.85% | 0 |  | 854 | +2.03% |
| Render/inheritance@reflect | 401 | -13.76% | 93 | -9.71% | 0 |  | 1,246 | +7.69% |
| Load/inja_medium_template | 24 | -14.29% | 17 | -22.73% | 0 |  | 895 | -9.04% |
| Render/inja_medium_template | 109 | -1.80% | 306 | -1.29% | 0 |  | 184 | +76.92% |
| Render/inja_medium_template@reflect | 128 | -0.78% | 337 | +0.90% | 0 |  | 259 | -97.28% |
| Load/int_arith | 71 | -7.79% | 62 | -12.68% | 0 |  | 2,244 | +1.08% |
| Render/int_arith | 30 | -30.23% | 17 | -10.53% | 0 |  | 785 | +6.66% |
| Module/keep | 2 | -33.33% | 2 | 0% | 0 |  | 546 | +8.55% |
| Module/keep_written | 1,153 | -0.09% | 564 | 0% | 0 |  | 816 | +6.11% |
| Load/large_static | 1,917 | -0.05% | 907 | -0.22% | 0 |  | 253 | -12.76% |
| Render/large_static | 699 | +0.29% | 569 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/large_static | 679 | +0.30% | 576 | 0% | 0 |  | 5 | 0% |
| Load/macros | 63 | -16.00% | 67 | -5.63% | 0 |  | 1,757 | -4.56% |
| Render/macros | 750 | -0.79% | 215 | -0.92% | 0 |  | 637 | -40.19% |
| Render/macros@reflect | 1,024 | +87.89% | 288 | +21.52% | 0 |  | 4,231 | +13.55% |
| Load/many_tags | 27,988 | +0.33% | 22,812 | +0.31% | 0 |  | 269,823 | +8.79% |
| Render/many_tags | 6,122 | +0.03% | 784 | -0.38% | 0 |  | 103 | -24.82% |
| Render/many_tags@reflect | 6,141 | -0.18% | 814 | -0.25% | 0 |  | 318 | -91.68% |
| Load/minijinja_all_elements | 110 | +8.91% | 97 | 0% | 0 |  | 2,309 | -1.45% |
| Render/minijinja_all_elements | 389 | -4.42% | 208 | -4.15% | 0 |  | 1,008 | +0.50% |
| Render/minijinja_all_elements@reflect | 380 | -3.31% | 218 | -2.68% | 0 |  | 1,353 | -49.59% |
| Load/minijinja_comparison | 68 | +1.49% | 53 | +10.42% | 0 |  | 1,635 | +0.06% |
| Render/minijinja_comparison | 50 | -13.79% | 9 | 0% | 0 |  | 591 | +1.90% |
| Render/minijinja_comparison@reflect | 102 | -7.27% | 18 | -10.00% | 0 |  | 937 | -5.64% |
| Load/minijinja_macro_heavy | 729 | +0.55% | 744 | 0% | 0 |  | 6,199 | -1.56% |
| Render/minijinja_macro_heavy | 839 | +0.24% | 222 | -1.77% | 0 |  | 3,580 | -2.80% |
| Render/minijinja_macro_heavy@reflect | 1,120 | +0.72% | 313 | -4.86% | 0 |  | 6,328 | -0.64% |
| Load/minijinja_map_items | 7 | +75.00% | 7 | +40.00% | 0 |  | 819 | -4.10% |
| Render/minijinja_map_items | 57,657 | 0% | 12,549 | 0% | 0 |  | 224 | +12.56% |
| Render/minijinja_map_items@reflect | 70,291 | 0% | 25,069 | 0% | 0 |  | 332 | -2.06% |
| Load/minijinja_string_heavy | 271 | -1.45% | 240 | -4.76% | 0 |  | 3,049 | +1.19% |
| Render/minijinja_string_heavy | 260 | +5.26% | 97 | +5.43% | 0 |  | 818 | -4.33% |
| Render/minijinja_string_heavy@reflect | 349 | +8.39% | 135 | -0.74% | 0 |  | 1,549 | +0.32% |
| Load/minijinja_tuple_ops | 4 | -50.00% | 6 | -25.00% | 0 |  | 1,093 | -2.06% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 339 | -5.04% |
| Load/mitsuhiko_table | 30 | -21.05% | 40 | -20.00% | 0 |  | 838 | -11.23% |
| Render/mitsuhiko_table | 10,096 | +0.01% | 6,317 | +0.08% | 0 |  | 238 | +13.33% |
| RenderSink/mitsuhiko_table | 9,953 | -0.22% | 1,191 | +0.25% | 0 |  | 190 | -2.06% |
| RenderTo/mitsuhiko_table | 10,083 | -0.10% | 6,252 | 0% | 0 |  | 228 | +8.06% |
| Render/mitsuhiko_table@reflect | 4,436 | -20.79% | 5,258 | -5.65% | 0 |  | 21,476 | +23.32% |
| Load/mitsuhiko_table_wide | 84 | 0% | 84 | +9.09% | 0 |  | 1,126 | +4.94% |
| Render/mitsuhiko_table_wide | 10,183 | -0.49% | 22,584 | -0.02% | 0 |  | 253 | +4.98% |
| RenderSink/mitsuhiko_table_wide | 10,029 | -0.23% | 1,247 | -0.24% | 0 |  | 194 | -11.01% |
| RenderTo/mitsuhiko_table_wide | 10,154 | -0.34% | 22,656 | +0.02% | 0 |  | 238 | +7.69% |
| Nested/new_template | 2,425 | -0.82% | 1,946 | +1.73% | 0 |  | 25,194 | -0.60% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 11 | +266.67% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 46 | -11.54% | 38 | +2.70% | 0 |  | 1,450 | +0.76% |
| Render/prompt_budget | 4,829 | -0.21% | 554 | +0.36% | 0 |  | 1,010 | +21.10% |
| Render/prompt_budget@reflect | 6,924 | +0.35% | 1,520 | +0.13% | 0 |  | 1,458 | +42.52% |
| Nested/shared_globals | 391 | +14.33% | 96 | -14.29% | 0 |  | 9,935 | +0.39% |
| Load/strings | 123 | -12.77% | 78 | -8.24% | 0 |  | 2,959 | -1.17% |
| Render/strings | 426 | +0.24% | 480 | +0.21% | 0 |  | 1,596 | -1.42% |
| Render/strings@reflect | 611 | -0.81% | 493 | +0.61% | 0 |  | 1,825 | -37.09% |
| Load/substitute | 2 | 0% | 4 | +33.33% | 0 |  | 162 | +14.08% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/substitute | 2 | +100.00% | 0 |  | 0 |  | 5 | +25.00% |
| Load/tera_big_table | 1 | 0% | 3 | +50.00% | 0 |  | 566 | -7.97% |
| Render/tera_big_table | 6,686 | -0.01% | 1,647 | -0.06% | 0 |  | 67 | -20.24% |
| Render/tera_big_table@reflect | 2,940 | +5.45% | 1,632 | -0.12% | 0 |  | 2,432 | +24.91% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 563 | -9.34% |
| Render/tera_realistic | 245 | -2.39% | 88 | +2.33% | 0 |  | 1,195 | -0.42% |
| Render/tera_realistic@reflect | 272 | -3.55% | 99 | -1.98% | 0 |  | 1,341 | -7.07% |
| Load/tera_teams | 15 | -21.05% | 10 | +11.11% | 0 |  | 1,076 | +1.03% |
| Render/tera_teams | 4 | +33.33% | 1 | 0% | 0 |  | 98 | -15.52% |
| Render/tera_teams@reflect | 9 | +28.57% | 1 | -50.00% | 0 |  | 250 | -10.07% |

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
