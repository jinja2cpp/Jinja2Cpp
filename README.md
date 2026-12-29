# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (333 so far, latest [7ed5111](https://github.com/jinja2cpp/Jinja2Cpp/commit/7ed5111c88b4c878e867d6f060b88c74d381e82f) on 2026-12-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,277 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,904,091 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,121 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 290,440 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 500,795 |  |  | 550 |  |  | 16,664 |  | 0% |
| [Load/chat_mistral](#loadchat_mistral) | 388,146 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 467,908 | 0% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 754,171 |  |  | 773 |  |  | 15,448 |  | 0% |
| [Load/chat_qwen](#loadchat_qwen) | 261,896 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,539 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 504,730 |  |  | 595 |  |  | 9,760 |  | 0% |
| [Load/config_file](#loadconfig_file) | 94,058 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,257,823 | 0% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,891,654 |  |  | 2,025 |  |  | 26,280 |  | 0% |
| [Load/cycler_methods](#loadcycler_methods) | 43,327 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 617,667 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,827 | 0% | -78.46% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,833 | 0% | -57.90% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 764,563 |  |  | 113 |  |  | 24,472 |  | 0% |
| [Load/expressions](#loadexpressions) | 43,907 | 0% | -78.70% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 407,286 | 0% | -55.05% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,366 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,931 | 0% | -71.88% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,284 |  |  | 25 |  |  | 800 |  | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,226 | 0% | -79.15% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,539 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 593,296 |  |  | 604 |  |  | 3,256 |  | 0% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,141 | 0% | -78.89% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,998 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 197,875 |  |  | 4 |  |  | 1,728 |  | 0% |
| [Load/for_range](#loadfor_range) | 12,751 | 0% | -77.50% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,107 | 0% | -60.84% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,140 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,349 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 130,878 |  |  | 119 |  |  | 3,968 |  | 0% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,146 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,810 | 0% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 252,390 |  |  | 287 |  |  | 9,744 |  | 0% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,763 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,250 | 0% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 237,396 |  |  | 292 |  |  | 6,400 |  | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,423 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,577 | 0% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 211,142 |  |  | 209 |  |  | 6,728 |  | 0% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 593,030 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,090 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 217,261 |  |  | 196 |  |  | 8,592 |  | 0% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,469 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,144 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 140,089 |  |  | 156 |  |  | 4,936 |  | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,246 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,594 | 0% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 187,053 |  |  | 213 |  |  | 4,968 |  | 0% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,905 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,383 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 87,841 |  |  | 95 |  |  | 2,312 |  | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,871 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,142,561 | 0% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,601,003 |  |  | 1,413 |  |  | 41,880 |  | 0% |
| [Load/inheritance](#loadinheritance) | 21,453 | 0% | -81.20% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,816 | 0% | -82.64% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 224,037 |  |  | 162 |  |  | 4,328 |  | 0% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,093 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 806,240 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,273,148 |  |  | 226 |  |  | 22,896 |  | 0% |
| [Load/int_arith](#loadint_arith) | 65,150 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 748,530 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,374 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,405 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,522 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,199 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,527 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,905 | 0% | -76.35% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 645,281 | 0% | -74.82% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 866,753 |  |  | 608 |  |  | 14,176 |  | 0% |
| [Load/many_tags](#loadmany_tags) | 8,839,182 | 0% | -79.99% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,366 | 0% | -65.08% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,081,396 |  |  | 2 |  |  | 5,680 |  | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,584 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,118 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 365,687 |  |  | 30 |  |  | 9,256 |  | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,647 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,974 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 40,844 |  |  | 30 |  |  | 2,352 |  | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,921 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 153,194 | 0% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 247,719 |  |  | 274 |  |  | 7,616 |  | 0% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,963 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,756,077 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 1,599,761,427 |  |  | 5 |  |  | 1,127,960 |  | 0% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,728 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,496 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 140,721 |  |  | 136 |  |  | 6,304 |  | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,454 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 453,603 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,612 | 0% | -81.22% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,998,478 | 0% | -59.55% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,926,083 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,998,007 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,791,829 |  |  | 5,017 |  |  | 345,440 |  | 0% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,202 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,344,055 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,167,865 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,343,419 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 456,350 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,021 | 0% | -68.78% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 942 | 0% | -86.13% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 645 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 743 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,328 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,677 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,904,395 |  |  | 1,124 |  |  | 62,208 |  | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 165,276 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,908 | 0% | -76.39% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 543,674 | 0% | -74.08% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 686,060 |  |  | 352 |  |  | 9,152 |  | 0% |
| [Load/substitute](#loadsubstitute) | 6,793 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,606 | 0% | -81.78% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,315 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,411 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,596 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,954,308 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,756,262 |  |  | 504 |  |  | 111,088 |  | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,723 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,671 | 0% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,511 |  |  | 24 |  |  | 7,816 |  | 0% |
| [Load/tera_teams](#loadtera_teams) | 28,250 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,547 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 16,737 |  |  | 16 |  |  | 1,424 |  | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 101 | 0% | 64 | 0% | 0 |  | 2,184 | 0% |
| Render/big_int_radix | 364,064 | 0% | 350,839 | 0% | 0 |  | 3,549 | 0% |
| Load/chat_llama | 760 | 0% | 768 | 0% | 0 |  | 8,785 | 0% |
| Render/chat_llama | 1,222 | 0% | 541 | 0% | 0 |  | 4,564 | 0% |
| Render/chat_llama@reflect | 1,838 |  | 756 |  | 0 |  | 8,280 |  |
| Load/chat_mistral | 1,165 | 0% | 1,125 | 0% | 0 |  | 10,107 | 0% |
| Render/chat_mistral | 2,072 | 0% | 636 | 0% | 0 |  | 10,486 | 0% |
| Render/chat_mistral@reflect | 3,020 |  | 867 |  | 0 |  | 15,910 |  |
| Load/chat_qwen | 553 | 0% | 666 | 0% | 0 |  | 5,588 | 0% |
| Render/chat_qwen | 1,103 | 0% | 431 | 0% | 0 |  | 3,673 | 0% |
| Render/chat_qwen@reflect | 1,523 |  | 567 |  | 0 |  | 6,817 |  |
| Load/config_file | 183 | 0% | 206 | 0% | 0 |  | 3,066 | 0% |
| Render/config_file | 6,015 | 0% | 1,609 | 0% | 0 |  | 45,172 | 0% |
| Render/config_file@reflect | 9,139 |  | 2,396 |  | 0 |  | 70,467 |  |
| Load/cycler_methods | 23 | 0% | 30 | 0% | 0 |  | 1,558 | 0% |
| Render/cycler_methods | 47 | 0% | 22 | 0% | 0 |  | 6,748 | 0% |
| Load/dict_ops | 31 | 0% | 21 | 0% | 0 |  | 1,433 | 0% |
| Render/dict_ops | 687 | 0% | 399 | 0% | 0 |  | 795 | 0% |
| Render/dict_ops@reflect | 439 |  | 388 |  | 0 |  | 894 |  |
| Load/expressions | 22 | 0% | 17 | 0% | 0 |  | 1,456 | 0% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 284 | 0% |
| Load/filters | 95 | 0% | 51 | 0% | 0 |  | 1,822 | 0% |
| Render/filters | 11 | 0% | 3 | 0% | 0 |  | 707 | 0% |
| Render/filters@reflect | 37 |  | 11 |  | 0 |  | 834 |  |
| Load/for_filter_if | 12 | 0% | 14 | 0% | 0 |  | 1,138 | 0% |
| Render/for_filter_if | 1,709 | 0% | 82 | 0% | 0 |  | 148 | 0% |
| Render/for_filter_if@reflect | 976 |  | 49 |  | 0 |  | 333 |  |
| Load/for_loop_vars | 25 | 0% | 15 | 0% | 0 |  | 1,277 | 0% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 89 | 0% |
| Render/for_loop_vars@reflect | 34 |  | 3 |  | 0 |  | 213 |  |
| Load/for_range | 2 | 0% | 4 | 0% | 0 |  | 806 | 0% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 129 | 0% |
| Load/hf_deepseek_v31 | 1,035 | 0% | 999 | 0% | 0 |  | 7,839 | 0% |
| Render/hf_deepseek_v31 | 366 | 0% | 82 | 0% | 0 |  | 1,339 | 0% |
| Render/hf_deepseek_v31@reflect | 500 |  | 95 |  | 0 |  | 2,280 |  |
| Load/hf_gpt_oss | 4,739 | 0% | 3,423 | 0% | 0 |  | 28,314 | 0% |
| Render/hf_gpt_oss | 1,274 | 0% | 414 | 0% | 1 | 0% | 4,918 | 0% |
| Render/hf_gpt_oss@reflect | 1,705 |  | 542 |  | 1 |  | 6,825 |  |
| Load/hf_hermes2pro | 1,786 | 0% | 1,488 | 0% | 0 |  | 13,267 | 0% |
| Render/hf_hermes2pro | 787 | 0% | 218 | 0% | 0 |  | 4,414 | 0% |
| Render/hf_hermes2pro@reflect | 938 |  | 264 |  | 0 |  | 5,960 |  |
| Load/hf_mistral_nemo | 1,430 | 0% | 1,322 | 0% | 0 |  | 11,440 | 0% |
| Render/hf_mistral_nemo | 848 | 0% | 238 | 0% | 0 |  | 3,707 | 0% |
| Render/hf_mistral_nemo@reflect | 1,115 |  | 303 |  | 0 |  | 5,195 |  |
| Load/hf_mistral_small | 1,917 | 0% | 1,672 | 0% | 0 |  | 12,981 | 0% |
| Render/hf_mistral_small | 1,032 | 0% | 317 | 0% | 0 |  | 3,786 | 0% |
| Render/hf_mistral_small@reflect | 1,193 |  | 369 |  | 0 |  | 5,219 |  |
| Load/hf_qwen25 | 514 | 0% | 624 | 0% | 0 |  | 5,618 | 0% |
| Render/hf_qwen25 | 385 | 0% | 143 | 0% | 0 |  | 1,387 | 0% |
| Render/hf_qwen25@reflect | 521 |  | 178 |  | 0 |  | 2,330 |  |
| Load/hf_qwen3 | 1,476 | 0% | 1,286 | 0% | 0 |  | 10,975 | 0% |
| Render/hf_qwen3 | 707 | 0% | 221 | 0% | 0 |  | 2,765 | 0% |
| Render/hf_qwen3@reflect | 881 |  | 263 |  | 0 |  | 3,994 |  |
| Load/hf_smollm3 | 516 | 0% | 614 | 0% | 0 |  | 5,196 | 0% |
| Render/hf_smollm3 | 169 | 0% | 26 | 0% | 0 |  | 1,199 | 0% |
| Render/hf_smollm3@reflect | 241 |  | 44 |  | 0 |  | 1,665 |  |
| Load/html_autoescape | 470 | 0% | 542 | 0% | 0 |  | 4,941 | 0% |
| Render/html_autoescape | 4,025 | 0% | 1,179 | 0% | 0 |  | 35,131 | 0% |
| Render/html_autoescape@reflect | 5,644 |  | 1,565 |  | 0 |  | 44,735 |  |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 751 | 0% |
| Render/inheritance | 587 | 0% | 118 | 0% | 0 |  | 777 | 0% |
| Render/inheritance@reflect | 411 |  | 100 |  | 0 |  | 1,925 |  |
| Load/inja_medium_template | 34 | 0% | 22 | 0% | 0 |  | 1,023 | 0% |
| Render/inja_medium_template | 112 | 0% | 319 | 0% | 0 |  | 139 | 0% |
| Render/inja_medium_template@reflect | 121 |  | 328 |  | 0 |  | 547 |  |
| Load/int_arith | 65 | 0% | 56 | 0% | 0 |  | 2,366 | 0% |
| Render/int_arith | 23 | 0% | 16 | 0% | 0 |  | 763 | 0% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 521 | 0% |
| Module/keep_written | 1,151 | 0% | 561 | 0% | 0 |  | 810 | 0% |
| Load/large_static | 1,920 | 0% | 909 | 0% | 0 |  | 708 | 0% |
| Render/large_static | 697 | 0% | 570 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 72 | 0% | 70 | 0% | 0 |  | 1,925 | 0% |
| Render/macros | 759 | 0% | 218 | 0% | 0 |  | 638 | 0% |
| Render/macros@reflect | 1,034 |  | 309 |  | 0 |  | 4,426 |  |
| Load/many_tags | 27,825 | 0% | 22,742 | 0% | 0 |  | 273,264 | 0% |
| Render/many_tags | 6,091 | 0% | 786 | 0% | 0 |  | 100 | 0% |
| Render/many_tags@reflect | 6,134 |  | 823 |  | 0 |  | 2,569 |  |
| Load/minijinja_all_elements | 116 | 0% | 103 | 0% | 0 |  | 2,407 | 0% |
| Render/minijinja_all_elements | 387 | 0% | 215 | 0% | 0 |  | 953 | 0% |
| Render/minijinja_all_elements@reflect | 389 |  | 213 |  | 0 |  | 1,326 |  |
| Load/minijinja_comparison | 70 | 0% | 49 | 0% | 0 |  | 1,735 | 0% |
| Render/minijinja_comparison | 50 | 0% | 9 | 0% | 0 |  | 563 | 0% |
| Render/minijinja_comparison@reflect | 101 |  | 18 |  | 0 |  | 932 |  |
| Load/minijinja_macro_heavy | 713 | 0% | 741 | 0% | 0 |  | 6,954 | 0% |
| Render/minijinja_macro_heavy | 855 | 0% | 229 | 0% | 0 |  | 3,599 | 0% |
| Render/minijinja_macro_heavy@reflect | 1,165 |  | 337 |  | 0 |  | 6,194 |  |
| Load/minijinja_map_items | 6 | 0% | 6 | 0% | 0 |  | 857 | 0% |
| Render/minijinja_map_items | 57,657 | 0% | 12,545 | 0% | 0 |  | 214 | 0% |
| Render/minijinja_map_items@reflect | 37,615,135 |  | 126,171 |  | 0 |  | 396 |  |
| Load/minijinja_string_heavy | 268 | 0% | 243 | 0% | 0 |  | 3,294 | 0% |
| Render/minijinja_string_heavy | 257 | 0% | 98 | 0% | 0 |  | 820 | 0% |
| Render/minijinja_string_heavy@reflect | 329 |  | 133 |  | 0 |  | 1,412 |  |
| Load/minijinja_tuple_ops | 2 | 0% | 4 | 0% | 0 |  | 1,156 | 0% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 360 | 0% |
| Load/mitsuhiko_table | 32 | 0% | 43 | 0% | 0 |  | 959 | 0% |
| Render/mitsuhiko_table | 10,091 | 0% | 6,313 | 0% | 0 |  | 228 | 0% |
| RenderSink/mitsuhiko_table | 9,993 | 0% | 1,194 | 0% | 0 |  | 181 | 0% |
| RenderTo/mitsuhiko_table | 10,084 | 0% | 6,256 | 0% | 0 |  | 206 | 0% |
| Render/mitsuhiko_table@reflect | 4,133 |  | 5,107 |  | 0 |  | 740 |  |
| Load/mitsuhiko_table_wide | 81 | 0% | 81 | 0% | 0 |  | 1,105 | 0% |
| Render/mitsuhiko_table_wide | 10,196 | 0% | 22,584 | 0% | 0 |  | 234 | 0% |
| RenderSink/mitsuhiko_table_wide | 10,031 | 0% | 1,250 | 0% | 0 |  | 189 | 0% |
| RenderTo/mitsuhiko_table_wide | 10,180 | 0% | 22,660 | 0% | 0 |  | 224 | 0% |
| Nested/new_template | 2,392 | 0% | 1,928 | 0% | 0 |  | 25,782 | 0% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 31 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 58 | 0% | 36 | 0% | 0 |  | 1,471 | 0% |
| Render/prompt_budget | 4,831 | 0% | 544 | 0% | 0 |  | 1,023 | 0% |
| Render/prompt_budget@reflect | 6,876 |  | 1,505 |  | 0 |  | 1,786 |  |
| Nested/shared_globals | 336 | 0% | 98 | 0% | 0 |  | 9,771 | 0% |
| Load/strings | 134 | 0% | 80 | 0% | 0 |  | 3,066 | 0% |
| Render/strings | 424 | 0% | 476 | 0% | 0 |  | 1,636 | 0% |
| Render/strings@reflect | 625 |  | 494 |  | 0 |  | 1,832 |  |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 168 | 0% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 2 | 0% | 2 | 0% | 0 |  | 601 | 0% |
| Render/tera_big_table | 6,686 | 0% | 1,650 | 0% | 0 |  | 66 | 0% |
| Render/tera_big_table@reflect | 2,741 |  | 1,630 |  | 0 |  | 155 |  |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 555 | 0% |
| Render/tera_realistic | 234 | 0% | 83 | 0% | 0 |  | 1,170 | 0% |
| Render/tera_realistic@reflect | 281 |  | 98 |  | 0 |  | 1,308 |  |
| Load/tera_teams | 11 | 0% | 6 | 0% | 0 |  | 1,113 | 0% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 87 | 0% |
| Render/tera_teams@reflect | 7 |  | 1 |  | 0 |  | 230 |  |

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
