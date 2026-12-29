# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (335 so far, latest [5276802](https://github.com/jinja2cpp/Jinja2Cpp/commit/52768020a5660989088525ecffb2d91954163bd9) on 2026-12-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,297 | +0.05% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,904,454 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,238 | +0.03% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 290,446 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 501,112 | -0.02% |  | 550 | 0% |  | 16,664 | 0% | 0% |
| [Load/chat_mistral](#loadchat_mistral) | 388,227 | +0.02% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 468,157 | 0% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 754,664 | -0.02% |  | 773 | 0% |  | 15,496 | 0% | +0.31% |
| [Load/chat_qwen](#loadchat_qwen) | 261,917 | +0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,517 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 504,981 | -0.02% |  | 595 | 0% |  | 9,808 | 0% | +0.49% |
| [Load/config_file](#loadconfig_file) | 94,058 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,257,736 | 0% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,893,950 | -0.02% |  | 2,025 | 0% |  | 26,376 | 0% | +0.37% |
| [Load/cycler_methods](#loadcycler_methods) | 43,327 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 617,877 | +0.05% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,834 | +0.02% | -78.46% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,288 | 0% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 762,268 | 0% |  | 113 | 0% |  | 24,472 | 0% | 0% |
| [Load/expressions](#loadexpressions) | 43,893 | -0.03% | -78.71% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 407,489 | 0% | -55.03% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,429 | +0.09% | -75.43% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,931 | 0% | -71.88% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,350 | -0.01% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,226 | 0% | -79.15% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,680 | 0% | -69.30% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 593,470 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,141 | 0% | -78.89% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 168,101 | 0% | -84.33% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 198,011 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,751 | 0% | -77.50% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,210 | 0% | -60.73% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,184 | +0.01% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,408 | +0.01% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 131,031 | -0.01% |  | 119 | 0% |  | 4,064 | 0% | +2.42% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,268 | +0.01% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,862 | 0% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 251,915 | -0.02% |  | 287 | 0% |  | 9,856 | 0% | +1.15% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,889 | +0.02% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,306 | +0.02% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 237,612 | -0.01% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,539 | +0.03% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,653 | 0% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 211,333 | -0.02% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 593,110 | +0.01% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,125 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 217,422 | -0.02% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,490 | +0.01% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,176 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 140,284 | -0.03% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,314 | +0.01% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,625 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 187,372 | -0.02% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,919 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,384 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 87,895 | 0% |  | 95 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,850 | -0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,142,753 | 0% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,599,855 | 0% |  | 1,413 | 0% |  | 41,928 | 0% | +0.11% |
| [Load/inheritance](#loadinheritance) | 21,453 | 0% | -81.20% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,869 | 0% | -82.63% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 224,257 | 0% |  | 162 | 0% |  | 4,376 | 0% | +1.11% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,100 | +0.02% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 807,683 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,278,244 | -0.02% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,163 | +0.02% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 749,134 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,376 | +0.03% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,407 | +0.01% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,522 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,199 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,904 | 0% | -76.35% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 645,287 | -0.02% | -74.82% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 866,792 | -0.01% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,841,282 | +0.02% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,366 | 0% | -65.08% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,081,396 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,598 | +0.02% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,324 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 365,951 | 0% |  | 30 | 0% |  | 9,256 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,661 | +0.03% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,990 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 40,926 | -0.03% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,921 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,243 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 248,004 | -0.03% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,963 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,746,092 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 1,599,751,442 | 0% |  | 5 | 0% |  | 1,127,960 | 0% | 0% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,749 | +0.02% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,523 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 140,868 | -0.02% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,454 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 453,806 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,612 | 0% | -81.22% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,012,483 | 0% | -59.43% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,940,088 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,012,012 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,838,869 | -0.02% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,202 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,358,060 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,181,870 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,357,424 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 456,526 | +0.02% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,021 | 0% | -68.78% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 942 | 0% | -86.13% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 645 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 743 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,338 | +0.03% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,704 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,904,455 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 165,452 | +0.05% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,925 | +0.02% | -76.38% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 544,120 | 0% | -74.06% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 686,650 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,793 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,606 | 0% | -81.78% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,315 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,411 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,596 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,964,711 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,769,998 | 0% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,723 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,744 | 0% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,794 | 0% |  | 24 | 0% |  | 7,864 | 0% | +0.61% |
| [Load/tera_teams](#loadtera_teams) | 28,250 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,554 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 16,777 | -0.01% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 95 | -4.04% | 58 | -4.92% | 0 |  | 2,074 | -3.71% |
| Render/big_int_radix | 363,969 | +0.01% | 350,899 | 0% | 0 |  | 3,419 | -15.56% |
| Load/chat_llama | 776 | +0.26% | 779 | 0% | 0 |  | 8,589 | +0.83% |
| Render/chat_llama | 1,216 | -0.08% | 541 | -0.55% | 0 |  | 4,358 | -2.51% |
| Render/chat_llama@reflect | 1,810 | -1.04% | 758 | -0.92% | 0 |  | 8,047 | +2.35% |
| Load/chat_mistral | 1,168 | +0.09% | 1,121 | 0% | 0 |  | 9,858 | +0.47% |
| Render/chat_mistral | 2,088 | -0.67% | 648 | +0.47% | 0 |  | 11,374 | +8.55% |
| Render/chat_mistral@reflect | 2,989 | -0.40% | 869 | -0.23% | 0 |  | 16,512 | +5.67% |
| Load/chat_qwen | 543 | -0.91% | 669 | +0.15% | 0 |  | 5,355 | +1.21% |
| Render/chat_qwen | 1,091 | -2.50% | 428 | -0.70% | 0 |  | 3,758 | +6.13% |
| Render/chat_qwen@reflect | 1,450 | -2.42% | 551 | -0.54% | 0 |  | 7,531 | +13.04% |
| Load/config_file | 181 | +1.69% | 200 | +1.01% | 0 |  | 3,103 | +2.38% |
| Render/config_file | 6,634 | +0.24% | 1,718 | +0.47% | 0 |  | 44,683 | -3.08% |
| Render/config_file@reflect | 9,653 | +0.93% | 2,455 | +0.12% | 0 |  | 69,617 | -3.65% |
| Load/cycler_methods | 28 | +12.00% | 38 | +5.56% | 0 |  | 1,580 | +6.33% |
| Render/cycler_methods | 58 | 0% | 33 | 0% | 0 |  | 4,816 | -24.47% |
| Load/dict_ops | 26 | 0% | 19 | 0% | 0 |  | 1,440 | +0.21% |
| Render/dict_ops | 689 | -0.14% | 396 | 0% | 0 |  | 784 | -3.80% |
| Render/dict_ops@reflect | 458 | +0.22% | 386 | 0% | 0 |  | 864 | -4.64% |
| Load/expressions | 26 | 0% | 23 | +4.55% | 0 |  | 1,392 | -0.71% |
| Render/expressions | 2 | 0% | 2 | +100.00% | 0 |  | 296 | -9.48% |
| Load/filters | 92 | -1.08% | 59 | +1.72% | 0 |  | 1,675 | -1.59% |
| Render/filters | 8 | 0% | 2 | 0% | 0 |  | 731 | +1.95% |
| Render/filters@reflect | 30 | +3.45% | 8 | -11.11% | 0 |  | 854 | -1.04% |
| Load/for_filter_if | 12 | 0% | 14 | 0% | 0 |  | 1,173 | +2.45% |
| Render/for_filter_if | 1,712 | +0.12% | 84 | 0% | 0 |  | 181 | +33.09% |
| Render/for_filter_if@reflect | 981 | 0% | 50 | 0% | 0 |  | 1,464 | +380.00% |
| Load/for_loop_vars | 28 | 0% | 16 | +6.67% | 0 |  | 1,283 | +3.38% |
| Render/for_loop_vars | 6 | +100.00% | 2 | +100.00% | 0 |  | 92 | -18.58% |
| Render/for_loop_vars@reflect | 33 | +10.00% | 4 | +33.33% | 0 |  | 222 | 0% |
| Load/for_range | 2 | 0% | 4 | 0% | 0 |  | 792 | -5.60% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 119 | -25.62% |
| Load/hf_deepseek_v31 | 1,032 | +0.29% | 1,002 | 0% | 0 |  | 7,496 | -0.15% |
| Render/hf_deepseek_v31 | 358 | -2.72% | 74 | -6.33% | 0 |  | 1,445 | +10.47% |
| Render/hf_deepseek_v31@reflect | 465 | -2.72% | 97 | -1.02% | 0 |  | 2,745 | +22.71% |
| Load/hf_gpt_oss | 4,722 | +0.02% | 3,427 | +0.03% | 0 |  | 26,941 | +0.23% |
| Render/hf_gpt_oss | 1,267 | -0.47% | 412 | +0.49% | 0 | -100.00% | 4,950 | +2.10% |
| Render/hf_gpt_oss@reflect | 1,654 | -0.30% | 535 | +0.56% | 0 | -100.00% | 6,970 | +4.73% |
| Load/hf_hermes2pro | 1,800 | +0.90% | 1,489 | 0% | 0 |  | 13,130 | +2.39% |
| Render/hf_hermes2pro | 775 | -0.39% | 213 | +1.43% | 0 |  | 4,392 | +3.12% |
| Render/hf_hermes2pro@reflect | 932 | -0.75% | 267 | +0.38% | 0 |  | 6,022 | +2.61% |
| Load/hf_mistral_nemo | 1,440 | 0% | 1,321 | -0.08% | 0 |  | 11,023 | -1.08% |
| Render/hf_mistral_nemo | 859 | 0% | 235 | +0.43% | 0 |  | 3,868 | +3.67% |
| Render/hf_mistral_nemo@reflect | 1,091 | -0.37% | 300 | 0% | 0 |  | 5,350 | +3.72% |
| Load/hf_mistral_small | 1,931 | +1.21% | 1,677 | +0.12% | 0 |  | 12,381 | -2.22% |
| Render/hf_mistral_small | 1,026 | -0.39% | 313 | -0.32% | 0 |  | 3,910 | +5.05% |
| Render/hf_mistral_small@reflect | 1,209 | -0.49% | 361 | -0.28% | 0 |  | 5,343 | +5.20% |
| Load/hf_qwen25 | 522 | -0.19% | 639 | +0.47% | 0 |  | 5,410 | +1.31% |
| Render/hf_qwen25 | 382 | -1.80% | 144 | 0% | 0 |  | 1,410 | +4.99% |
| Render/hf_qwen25@reflect | 514 | -1.53% | 171 | -0.58% | 0 |  | 2,535 | +8.99% |
| Load/hf_qwen3 | 1,480 | +0.82% | 1,286 | +0.08% | 0 |  | 10,730 | +2.03% |
| Render/hf_qwen3 | 689 | -1.15% | 222 | +0.45% | 0 |  | 2,794 | +2.42% |
| Render/hf_qwen3@reflect | 845 | 0% | 262 | -0.38% | 0 |  | 4,133 | +4.98% |
| Load/hf_smollm3 | 514 | -0.19% | 616 | -0.32% | 0 |  | 5,040 | -0.65% |
| Render/hf_smollm3 | 195 | +3.17% | 27 | -10.00% | 0 |  | 1,156 | -0.86% |
| Render/hf_smollm3@reflect | 246 | +2.50% | 42 | 0% | 0 |  | 1,775 | +6.10% |
| Load/html_autoescape | 483 | +1.05% | 539 | 0% | 0 |  | 4,658 | +0.43% |
| Render/html_autoescape | 3,747 | +6.33% | 1,243 | +6.06% | 0 |  | 35,028 | -3.27% |
| Render/html_autoescape@reflect | 5,780 | -2.81% | 1,734 | +0.52% | 0 |  | 44,674 | +1.01% |
| Load/inheritance | 2 | 0% | 2 | 0% | 0 |  | 748 | -1.32% |
| Render/inheritance | 585 | +0.52% | 121 | -0.82% | 0 |  | 790 | -2.95% |
| Render/inheritance@reflect | 460 | +0.66% | 102 | +0.99% | 0 |  | 2,455 | +60.67% |
| Load/inja_medium_template | 30 | -6.25% | 19 | -9.52% | 0 |  | 954 | -2.85% |
| Render/inja_medium_template | 109 | -0.91% | 306 | 0% | 0 |  | 163 | +10.14% |
| Render/inja_medium_template@reflect | 121 | -0.82% | 327 | -0.30% | 0 |  | 315 | -74.78% |
| Load/int_arith | 77 | +5.48% | 71 | +4.41% | 0 |  | 2,284 | -2.35% |
| Render/int_arith | 41 | +20.59% | 25 | +31.58% | 0 |  | 735 | -1.34% |
| Module/keep | 3 | 0% | 2 | -33.33% | 0 |  | 517 | +8.16% |
| Module/keep_written | 1,152 | +0.09% | 565 | +0.36% | 0 |  | 815 | -1.33% |
| Load/large_static | 1,921 | -0.05% | 909 | 0% | 0 |  | 261 | -10.62% |
| Render/large_static | 697 | 0% | 570 | 0% | 0 |  | 5 | -54.55% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 76 | -2.56% | 73 | -9.88% | 0 |  | 1,921 | +0.52% |
| Render/macros | 752 | 0% | 219 | 0% | 0 |  | 606 | -19.63% |
| Render/macros@reflect | 750 | 0% | 307 | 0% | 0 |  | 7,172 | +10.41% |
| Load/many_tags | 27,848 | -0.28% | 22,732 | -0.14% | 0 |  | 269,702 | +1.94% |
| Render/many_tags | 6,116 | +0.34% | 782 | +0.13% | 0 |  | 1,945 | +2135.63% |
| Render/many_tags@reflect | 6,151 | +0.23% | 811 | -0.25% | 0 |  | 1,998 | -49.81% |
| Load/minijinja_all_elements | 105 | -0.94% | 94 | -3.09% | 0 |  | 2,396 | +0.93% |
| Render/minijinja_all_elements | 400 | +0.76% | 211 | 0% | 0 |  | 987 | +0.30% |
| Render/minijinja_all_elements@reflect | 385 | +0.26% | 214 | -0.93% | 0 |  | 1,363 | +1.19% |
| Load/minijinja_comparison | 66 | -8.33% | 48 | -5.88% | 0 |  | 1,705 | +1.01% |
| Render/minijinja_comparison | 64 | -1.54% | 12 | +9.09% | 0 |  | 568 | -2.41% |
| Render/minijinja_comparison@reflect | 119 | -4.03% | 21 | +5.00% | 0 |  | 943 | -1.36% |
| Load/minijinja_macro_heavy | 737 | +0.14% | 745 | -0.13% | 0 |  | 6,566 | -3.21% |
| Render/minijinja_macro_heavy | 835 | -4.57% | 225 | 0% | 0 |  | 3,647 | +6.92% |
| Render/minijinja_macro_heavy@reflect | 1,098 | -0.54% | 325 | +1.56% | 0 |  | 6,334 | +2.79% |
| Load/minijinja_map_items | 4 | 0% | 5 | 0% | 0 |  | 845 | -0.82% |
| Render/minijinja_map_items | 57,658 | 0% | 12,550 | 0% | 0 |  | 221 | -6.36% |
| Render/minijinja_map_items@reflect | 37,614,480 | 0% | 116,583 | 0% | 0 |  | 367 | -3.93% |
| Load/minijinja_string_heavy | 265 | -0.75% | 250 | 0% | 0 |  | 3,205 | +0.34% |
| Render/minijinja_string_heavy | 242 | -2.42% | 91 | -2.15% | 0 |  | 848 | +2.66% |
| Render/minijinja_string_heavy@reflect | 329 | -0.90% | 138 | -0.72% | 0 |  | 1,618 | +6.03% |
| Load/minijinja_tuple_ops | 8 | 0% | 8 | -11.11% | 0 |  | 1,124 | -2.01% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 364 | +2.54% |
| Load/mitsuhiko_table | 32 | -11.11% | 49 | -3.92% | 0 |  | 955 | +2.03% |
| Render/mitsuhiko_table | 10,089 | -0.01% | 6,312 | -0.03% | 0 |  | 243 | -1.22% |
| RenderSink/mitsuhiko_table | 9,985 | +0.07% | 1,182 | 0% | 0 |  | 181 | +2.26% |
| RenderTo/mitsuhiko_table | 10,103 | +0.11% | 6,252 | 0% | 0 |  | 233 | +6.88% |
| Render/mitsuhiko_table@reflect | 4,371 | 0% | 5,250 | 0% | 0 |  | 11,121 | -67.41% |
| Load/mitsuhiko_table_wide | 85 | +7.59% | 78 | -1.27% | 0 |  | 1,158 | +9.35% |
| Render/mitsuhiko_table_wide | 10,236 | -0.01% | 22,587 | 0% | 0 |  | 4,636 | +2016.89% |
| RenderSink/mitsuhiko_table_wide | 10,042 | 0% | 1,246 | 0% | 0 |  | 225 | +48.03% |
| RenderTo/mitsuhiko_table_wide | 10,202 | -0.02% | 22,656 | 0% | 0 |  | 4,625 | +2334.21% |
| Nested/new_template | 2,384 | -0.33% | 1,935 | +0.57% | 0 |  | 25,643 | +0.38% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 28 | +7.69% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | -14.29% |
| Load/prompt_budget | 52 | -1.89% | 34 | +3.03% | 0 |  | 1,475 | -0.14% |
| Render/prompt_budget | 4,843 | +0.02% | 550 | +0.18% | 0 |  | 1,013 | +23.69% |
| Render/prompt_budget@reflect | 6,890 | -0.01% | 1,513 | 0% | 0 |  | 1,661 | +33.09% |
| Nested/shared_globals | 339 | +32.42% | 106 | +20.45% | 0 |  | 10,053 | +3.67% |
| Load/strings | 135 | -1.46% | 80 | -2.44% | 0 |  | 3,022 | -1.11% |
| Render/strings | 437 | -1.13% | 481 | -0.21% | 0 |  | 1,621 | -28.53% |
| Render/strings@reflect | 619 | -0.32% | 502 | 0% | 0 |  | 1,861 | -42.70% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 143 | -11.18% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | 0% | 2 | 0% | 0 |  | 586 | -9.57% |
| Render/tera_big_table | 6,687 | +0.01% | 1,649 | 0% | 0 |  | 96 | +11.63% |
| Render/tera_big_table@reflect | 2,744 | 0% | 1,630 | 0% | 0 |  | 1,343 | -66.78% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 540 | -5.10% |
| Render/tera_realistic | 256 | +3.23% | 94 | +3.30% | 0 |  | 1,191 | +0.42% |
| Render/tera_realistic@reflect | 282 | +2.55% | 108 | -1.82% | 0 |  | 1,339 | +1.44% |
| Load/tera_teams | 12 | 0% | 6 | 0% | 0 |  | 1,119 | +0.63% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 128 | +4.92% |
| Render/tera_teams@reflect | 7 | 0% | 2 | 0% | 0 |  | 312 | +9.86% |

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
