# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (339 so far, latest [9ea5577](https://github.com/jinja2cpp/Jinja2Cpp/commit/9ea5577663feae574f3c41a026886798613802cc) on 2026-12-30). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 42,809 | -0.55% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,580,445 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 332,465 | -1.20% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 283,108 | +0.10% |  | 224 | 0% |  | 11,624 | -0.14% | -19.05% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 488,371 | +0.02% |  | 550 | 0% |  | 16,728 | -0.10% | +0.38% |
| [Load/chat_mistral](#loadchat_mistral) | 382,439 | -1.41% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 453,570 | +0.04% |  | 335 | 0% |  | 9,944 | +0.16% | -24.71% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 731,995 | -0.04% |  | 773 | 0% |  | 15,592 | +0.52% | +0.93% |
| [Load/chat_qwen](#loadchat_qwen) | 258,734 | -1.19% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 261,994 | -0.12% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 488,904 | -0.01% |  | 595 | 0% |  | 9,920 | +0.16% | +1.64% |
| [Load/config_file](#loadconfig_file) | 92,682 | -0.94% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,219,867 | 0% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,838,191 | 0% |  | 2,025 | 0% |  | 26,376 | 0% | +0.37% |
| [Load/cycler_methods](#loadcycler_methods) | 42,589 | -0.93% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 596,845 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,309 | -0.66% | -78.81% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 284,873 | 0% | -58.76% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 570,690 | 0% |  | 113 | 0% |  | 24,488 | 0% | +0.07% |
| [Load/expressions](#loadexpressions) | 43,820 | -0.33% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 336,722 | 0% | -62.84% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 66,830 | -0.49% | -75.65% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,607 | 0% | -72.25% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 31,974 | 0% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,720 | -1.03% | -79.53% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 242,850 | 0% | -71.94% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 550,478 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,412 | -0.89% | -79.29% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 156,960 | 0% | -85.37% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 186,851 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,497 | -0.63% | -77.95% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 35,271 | 0% | -61.75% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 382,008 | -1.51% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 79,144 | +0.02% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 124,427 | +0.01% |  | 119 | 0% |  | 4,144 | 0% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,519,673 | -0.99% |  | 282 | 0% |  | 75,112 | -0.04% | +1.20% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 155,167 | -0.22% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 240,165 | +0.23% |  | 287 | 0% |  | 9,856 | -0.16% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 543,209 | -1.15% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 143,574 | +0.03% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 227,108 | +0.12% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 436,219 | -1.45% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 132,153 | 0% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 199,917 | -0.01% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 585,093 | -1.33% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 133,025 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 208,398 | +0.07% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 260,388 | -1.13% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 71,653 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 132,929 | +0.01% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 477,403 | -1.25% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 107,483 | -0.01% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 176,212 | 0% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 278,827 | -1.06% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 59,322 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 83,227 | 0% |  | 95 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 185,763 | -0.61% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,097,454 | 0% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,537,301 | 0% |  | 1,413 | 0% |  | 41,928 | 0% | +0.11% |
| [Load/inheritance](#loadinheritance) | 20,807 | -1.68% | -81.77% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 122,002 | 0% | -83.69% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 212,969 | 0% |  | 162 | 0% |  | 4,376 | 0% | +1.11% |
| [Load/inja_medium_template](#loadinja_medium_template) | 41,974 | -1.32% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 776,920 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,245,264 | 0% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,031 | -0.58% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 636,398 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,265 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,328 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 145,737 | -0.71% | -83.55% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 19,564 | 0% | -73.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 11,751 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,079 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,258 | -0.49% | -76.64% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 622,829 | 0% | -75.70% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 837,715 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,693,700 | -1.03% | -80.32% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 671,282 | 0% | -67.77% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,011,814 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 73,736 | -1.49% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 317,526 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 358,334 | 0% |  | 30 | 0% |  | 9,256 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 45,831 | -0.86% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,181 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 39,575 | 0% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 269,585 | -0.80% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 149,112 | +0.03% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 241,211 | -0.01% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,655 | -0.62% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,536,053 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,469,809 | 0% |  | 5 | 0% |  | 1,607,960 | 0% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 109,223 | -0.63% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 81,145 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 136,888 | 0% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,129 | -0.77% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 436,561 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 43,844 | -0.74% | -81.54% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,930,313 | 0% | -60.10% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,857,918 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,929,842 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,703,680 | 0% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,466 | -0.59% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,275,890 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,099,700 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,275,254 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 449,530 | -0.36% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,934 | +0.14% | -69.68% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 647 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 33,973 | -0.31% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,301,461 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,856,625 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 163,626 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,191 | -0.66% | -76.63% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 531,935 | 0% | -74.64% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 674,350 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,602 | -0.54% | -77.89% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,590 | 0% | -81.96% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,299 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,395 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,189 | -1.02% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,893,469 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,675,437 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,000 | -2.04% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,112 | 0% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,143 | 0% |  | 24 | 0% |  | 7,864 | 0% | +0.61% |
| [Load/tera_teams](#loadtera_teams) | 27,728 | -0.87% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 8,787 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 15,795 | 0% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 90 | -10.00% | 61 | -7.58% | 0 |  | 2,049 | +0.44% |
| Render/big_int_radix | 364,023 | -0.01% | 350,889 | 0% | 0 |  | 4,035 | -17.25% |
| Load/chat_llama | 777 | -0.13% | 782 | +0.77% | 0 |  | 8,358 | +0.18% |
| Render/chat_llama | 1,209 | -0.17% | 547 | +4.79% | 0 |  | 4,411 | -5.18% |
| Render/chat_llama@reflect | 1,901 | +1.06% | 777 | +2.51% | 0 |  | 8,020 | -0.74% |
| Load/chat_mistral | 1,208 | +2.20% | 1,138 | +1.61% | 0 |  | 9,676 | +0.83% |
| Render/chat_mistral | 2,037 | -1.74% | 607 | -1.62% | 0 |  | 10,279 | -0.34% |
| Render/chat_mistral@reflect | 3,092 | +0.75% | 896 | +1.13% | 0 |  | 15,585 | +0.97% |
| Load/chat_qwen | 547 | -0.36% | 658 | -0.90% | 0 |  | 5,159 | -4.52% |
| Render/chat_qwen | 1,147 | +2.41% | 426 | +0.24% | 0 |  | 3,729 | -3.64% |
| Render/chat_qwen@reflect | 1,676 | +7.57% | 604 | +3.78% | 0 |  | 7,059 | -0.68% |
| Load/config_file | 180 | +2.86% | 192 | +1.05% | 0 |  | 2,938 | +4.00% |
| Render/config_file | 6,104 | +0.54% | 1,611 | +0.50% | 0 |  | 45,943 | +1.18% |
| Render/config_file@reflect | 9,428 | -0.28% | 2,498 | +0.20% | 0 |  | 70,491 | +2.06% |
| Load/cycler_methods | 28 | +3.70% | 41 | +7.89% | 0 |  | 1,453 | +8.76% |
| Render/cycler_methods | 57 | +1.79% | 32 | 0% | 0 |  | 4,607 | +42.72% |
| Load/dict_ops | 33 | +10.00% | 22 | +15.79% | 0 |  | 1,400 | +0.57% |
| Render/dict_ops | 693 | 0% | 396 | 0% | 0 |  | 788 | -2.11% |
| Render/dict_ops@reflect | 474 | 0% | 446 | 0% | 0 |  | 901 | -1.21% |
| Load/expressions | 38 | +26.67% | 30 | +7.14% | 0 |  | 1,378 | +0.88% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 316 | -3.36% |
| Load/filters | 83 | -1.19% | 54 | -3.57% | 0 |  | 2,007 | -0.05% |
| Render/filters | 11 | -8.33% | 3 | 0% | 0 |  | 731 | +1.25% |
| Render/filters@reflect | 28 | 0% | 8 | 0% | 0 |  | 884 | +4.00% |
| Load/for_filter_if | 14 | 0% | 12 | 0% | 0 |  | 1,161 | +3.75% |
| Render/for_filter_if | 1,706 | +0.18% | 82 | 0% | 0 |  | 133 | -6.99% |
| Render/for_filter_if@reflect | 982 | 0% | 48 | 0% | 0 |  | 1,380 | +384.21% |
| Load/for_loop_vars | 27 | +3.85% | 16 | +6.67% | 0 |  | 1,234 | +8.63% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 105 | -14.63% |
| Render/for_loop_vars@reflect | 28 | 0% | 4 | 0% | 0 |  | 203 | -9.38% |
| Load/for_range | 4 | 0% | 7 | 0% | 0 |  | 777 | -1.27% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 157 | +91.46% |
| Load/hf_deepseek_v31 | 1,014 | -0.49% | 986 | -1.10% | 0 |  | 7,397 | +0.86% |
| Render/hf_deepseek_v31 | 377 | +3.86% | 74 | -5.13% | 0 |  | 1,374 | -0.43% |
| Render/hf_deepseek_v31@reflect | 496 | +1.02% | 113 | +15.31% | 0 |  | 2,259 | +0.58% |
| Load/hf_gpt_oss | 4,679 | -0.89% | 3,420 | +0.06% | 0 |  | 25,163 | -3.07% |
| Render/hf_gpt_oss | 1,302 | +2.84% | 388 | -1.52% | 1 | 0% | 4,814 | -1.76% |
| Render/hf_gpt_oss@reflect | 1,638 | -2.85% | 530 | +1.15% | 1 | 0% | 6,722 | +1.33% |
| Load/hf_hermes2pro | 1,764 | +0.17% | 1,488 | +0.27% | 0 |  | 12,321 | -2.85% |
| Render/hf_hermes2pro | 770 | -1.66% | 198 | -3.88% | 0 |  | 4,341 | -1.85% |
| Render/hf_hermes2pro@reflect | 965 | +0.73% | 285 | +7.95% | 0 |  | 5,934 | -0.12% |
| Load/hf_mistral_nemo | 1,454 | -1.16% | 1,319 | +0.15% | 0 |  | 10,793 | -0.70% |
| Render/hf_mistral_nemo | 857 | +0.47% | 226 | +3.67% | 0 |  | 3,707 | -0.59% |
| Render/hf_mistral_nemo@reflect | 1,102 | -0.90% | 298 | +1.02% | 0 |  | 5,097 | +0.49% |
| Load/hf_mistral_small | 1,924 | +1.00% | 1,675 | -0.65% | 0 |  | 12,103 | -2.81% |
| Render/hf_mistral_small | 1,009 | -0.79% | 297 | +3.85% | 0 |  | 3,837 | -1.18% |
| Render/hf_mistral_small@reflect | 1,212 | -0.57% | 362 | +0.84% | 0 |  | 5,144 | -0.02% |
| Load/hf_qwen25 | 541 | +1.31% | 627 | -0.48% | 0 |  | 5,221 | -3.92% |
| Render/hf_qwen25 | 369 | -1.34% | 125 | -0.79% | 0 |  | 1,411 | -0.70% |
| Render/hf_qwen25@reflect | 546 | -0.91% | 172 | -0.58% | 0 |  | 2,386 | +1.10% |
| Load/hf_qwen3 | 1,520 | +2.98% | 1,304 | +2.76% | 0 |  | 10,132 | -3.25% |
| Render/hf_qwen3 | 711 | +2.01% | 197 | -3.43% | 0 |  | 2,756 | -1.11% |
| Render/hf_qwen3@reflect | 903 | -1.42% | 259 | +2.78% | 0 |  | 4,016 | +1.21% |
| Load/hf_smollm3 | 522 | +1.56% | 599 | -1.32% | 0 |  | 4,914 | +1.42% |
| Render/hf_smollm3 | 156 | -10.86% | 21 | -16.00% | 0 |  | 1,244 | +2.47% |
| Render/hf_smollm3@reflect | 238 | -1.24% | 44 | +4.76% | 0 |  | 1,607 | -1.05% |
| Load/html_autoescape | 474 | +0.21% | 550 | +0.36% | 0 |  | 4,651 | +5.61% |
| Render/html_autoescape | 3,702 | +0.14% | 1,462 | -2.73% | 0 |  | 34,358 | -7.13% |
| Render/html_autoescape@reflect | 5,400 | -0.02% | 1,558 | +3.45% | 0 |  | 41,470 | -3.36% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 698 | -0.85% |
| Render/inheritance | 584 | 0% | 118 | 0% | 0 |  | 863 | +1.05% |
| Render/inheritance@reflect | 401 | 0% | 93 | 0% | 0 |  | 1,843 | +47.91% |
| Load/inja_medium_template | 27 | +12.50% | 18 | +5.88% | 0 |  | 969 | +8.27% |
| Render/inja_medium_template | 109 | 0% | 306 | 0% | 0 |  | 111 | -39.67% |
| Render/inja_medium_template@reflect | 128 | 0% | 337 | 0% | 0 |  | 247 | -4.63% |
| Load/int_arith | 73 | +2.82% | 68 | +9.68% | 0 |  | 2,245 | +0.04% |
| Render/int_arith | 31 | +3.33% | 16 | -5.88% | 0 |  | 821 | +4.59% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 520 | -4.76% |
| Module/keep_written | 1,153 | 0% | 564 | 0% | 0 |  | 803 | -1.59% |
| Load/large_static | 1,919 | +0.10% | 906 | -0.11% | 0 |  | 232 | -8.30% |
| Render/large_static | 699 | 0% | 569 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/large_static | 679 | 0% | 576 | 0% | 0 |  | 5 | 0% |
| Load/macros | 68 | +7.94% | 72 | +7.46% | 0 |  | 1,776 | +1.08% |
| Render/macros | 750 | 0% | 215 | 0% | 0 |  | 2,305 | +261.85% |
| Render/macros@reflect | 1,024 | 0% | 288 | 0% | 0 |  | 7,825 | +84.94% |
| Load/many_tags | 27,904 | -0.30% | 22,799 | -0.06% | 0 |  | 258,172 | -4.32% |
| Render/many_tags | 6,121 | -0.02% | 782 | -0.26% | 0 |  | 68 | -33.98% |
| Render/many_tags@reflect | 6,137 | -0.07% | 812 | -0.25% | 0 |  | 123 | -61.32% |
| Load/minijinja_all_elements | 110 | 0% | 101 | +4.12% | 0 |  | 2,323 | +0.61% |
| Render/minijinja_all_elements | 389 | 0% | 208 | 0% | 0 |  | 988 | -1.98% |
| Render/minijinja_all_elements@reflect | 380 | 0% | 218 | 0% | 0 |  | 1,342 | -0.81% |
| Load/minijinja_comparison | 74 | +8.82% | 53 | 0% | 0 |  | 1,728 | +5.69% |
| Render/minijinja_comparison | 50 | 0% | 9 | 0% | 0 |  | 588 | -0.51% |
| Render/minijinja_comparison@reflect | 102 | 0% | 18 | 0% | 0 |  | 931 | -0.64% |
| Load/minijinja_macro_heavy | 728 | -0.14% | 754 | +1.34% | 0 |  | 6,339 | +2.26% |
| Render/minijinja_macro_heavy | 817 | -2.62% | 233 | +4.95% | 0 |  | 3,589 | +0.25% |
| Render/minijinja_macro_heavy@reflect | 1,129 | +0.80% | 304 | -2.88% | 0 |  | 6,413 | +1.34% |
| Load/minijinja_map_items | 7 | 0% | 7 | 0% | 0 |  | 854 | +4.27% |
| Render/minijinja_map_items | 57,657 | 0% | 12,549 | 0% | 0 |  | 241 | +7.59% |
| Render/minijinja_map_items@reflect | 70,291 | 0% | 25,069 | 0% | 0 |  | 353 | +6.33% |
| Load/minijinja_string_heavy | 274 | +1.11% | 234 | -2.50% | 0 |  | 3,303 | +8.33% |
| Render/minijinja_string_heavy | 259 | -0.38% | 97 | 0% | 0 |  | 813 | -0.61% |
| Render/minijinja_string_heavy@reflect | 348 | -0.29% | 133 | -1.48% | 0 |  | 1,446 | -6.65% |
| Load/minijinja_tuple_ops | 5 | +25.00% | 4 | -33.33% | 0 |  | 1,099 | +0.55% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 315 | -7.08% |
| Load/mitsuhiko_table | 29 | -3.33% | 41 | +2.50% | 0 |  | 905 | +8.00% |
| Render/mitsuhiko_table | 10,096 | 0% | 6,317 | 0% | 0 |  | 252 | +5.88% |
| RenderSink/mitsuhiko_table | 9,953 | 0% | 1,191 | 0% | 0 |  | 230 | +21.05% |
| RenderTo/mitsuhiko_table | 10,083 | 0% | 6,252 | 0% | 0 |  | 245 | +7.46% |
| Render/mitsuhiko_table@reflect | 4,436 | 0% | 5,258 | 0% | 0 |  | 22,142 | +3.10% |
| Load/mitsuhiko_table_wide | 76 | -9.52% | 78 | -7.14% | 0 |  | 963 | -14.48% |
| Render/mitsuhiko_table_wide | 10,183 | 0% | 22,584 | 0% | 0 |  | 254 | +0.40% |
| RenderSink/mitsuhiko_table_wide | 10,029 | 0% | 1,247 | 0% | 0 |  | 196 | +1.03% |
| RenderTo/mitsuhiko_table_wide | 10,154 | 0% | 22,656 | 0% | 0 |  | 248 | +4.20% |
| Nested/new_template | 2,434 | +0.37% | 1,903 | -2.21% | 0 |  | 25,174 | -0.08% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 1 | -90.91% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | -16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 46 | 0% | 39 | +2.63% | 0 |  | 1,456 | +0.41% |
| Render/prompt_budget | 4,829 | 0% | 554 | 0% | 0 |  | 844 | -16.44% |
| Render/prompt_budget@reflect | 6,924 | 0% | 1,520 | 0% | 0 |  | 1,144 | -21.54% |
| Nested/shared_globals | 344 | -12.02% | 95 | -1.04% | 0 |  | 10,189 | +2.56% |
| Load/strings | 134 | +8.94% | 86 | +10.26% | 0 |  | 2,909 | -1.69% |
| Render/strings | 423 | -0.70% | 479 | -0.21% | 0 |  | 1,605 | +0.56% |
| Render/strings@reflect | 613 | +0.33% | 493 | 0% | 0 |  | 1,862 | +2.03% |
| Load/substitute | 2 | 0% | 5 | +25.00% | 0 |  | 162 | 0% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 2 | +100.00% | 2 | -33.33% | 0 |  | 585 | +3.36% |
| Render/tera_big_table | 6,686 | 0% | 1,647 | 0% | 0 |  | 85 | +26.87% |
| Render/tera_big_table@reflect | 2,940 | 0% | 1,632 | 0% | 0 |  | 2,489 | +2.34% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 543 | -3.55% |
| Render/tera_realistic | 245 | 0% | 88 | 0% | 0 |  | 1,215 | +1.67% |
| Render/tera_realistic@reflect | 274 | +0.74% | 100 | +1.01% | 0 |  | 1,345 | +0.30% |
| Load/tera_teams | 16 | +6.67% | 10 | 0% | 0 |  | 1,134 | +5.39% |
| Render/tera_teams | 4 | 0% | 1 | 0% | 0 |  | 103 | +5.10% |
| Render/tera_teams@reflect | 9 | 0% | 1 | 0% | 0 |  | 304 | +21.60% |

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
