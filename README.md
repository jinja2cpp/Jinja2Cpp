# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (337 so far, latest [be5e753](https://github.com/jinja2cpp/Jinja2Cpp/commit/be5e7535eb5190ffa0e1de3b8ec655dba9cb490b) on 2026-12-30). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,297 | -0.02% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,908,247 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,246 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 289,841 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Render/chat_llama@reflect](#renderchat_llamareflect) | 496,046 | -0.11% |  | 550 | 0% |  | 16,744 | +0.48% | +0.48% |
| [Load/chat_mistral](#loadchat_mistral) | 388,229 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 466,059 | +0.01% |  | 335 | 0% |  | 9,928 | 0% | -24.83% |
| [Render/chat_mistral@reflect](#renderchat_mistralreflect) | 746,410 | 0% |  | 773 | 0% |  | 15,512 | +0.10% | +0.41% |
| [Load/chat_qwen](#loadchat_qwen) | 262,001 | -0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,449 | -0.01% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Render/chat_qwen@reflect](#renderchat_qwenreflect) | 500,071 | 0% |  | 595 | 0% |  | 9,904 | +0.98% | +1.48% |
| [Load/config_file](#loadconfig_file) | 94,051 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,251,421 | +0.03% |  | 882 | 0% |  | 26,136 | 0% | +9.78% |
| [Render/config_file@reflect](#renderconfig_filereflect) | 1,872,654 | -0.02% |  | 2,025 | 0% |  | 26,376 | 0% | +0.37% |
| [Load/cycler_methods](#loadcycler_methods) | 43,327 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 607,795 | 0% |  | 343 | 0% |  | 8,264 | 0% | +0.39% |
| [Load/dict_ops](#loaddict_ops) | 31,834 | 0% | -78.46% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 289,223 | 0% | -58.13% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Render/dict_ops@reflect](#renderdict_opsreflect) | 577,389 | -24.00% |  | 113 | 0% |  | 24,488 | +0.07% | +0.07% |
| [Load/expressions](#loadexpressions) | 43,893 | 0% | -78.71% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,796 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,409 | 0% | -75.44% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,707 | -0.02% | -72.14% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Render/filters@reflect](#renderfiltersreflect) | 32,070 | -0.06% |  | 25 | 0% |  | 800 | 0% | 0% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,226 | 0% | -79.15% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,733 | 0% | -69.18% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Render/for_filter_if@reflect](#renderfor_filter_ifreflect) | 584,938 | 0% |  | 604 | 0% |  | 3,304 | 0% | +1.47% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,162 | 0% | -78.88% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 168,060 | 0% | -84.33% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Render/for_loop_vars@reflect](#renderfor_loop_varsreflect) | 197,945 | 0% |  | 4 | 0% |  | 1,776 | 0% | +2.78% |
| [Load/for_range](#loadfor_range) | 12,751 | 0% | -77.50% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,168 | 0% | -60.78% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,184 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 83,672 | -0.03% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Render/hf_deepseek_v31@reflect](#renderhf_deepseek_v31reflect) | 129,245 | -0.02% |  | 119 | 0% |  | 4,144 | +1.97% | +4.44% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,092 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 165,292 | -0.04% |  | 146 | 0% |  | 6,088 | 0% | +23.34% |
| [Render/hf_gpt_oss@reflect](#renderhf_gpt_ossreflect) | 249,908 | +0.06% |  | 287 | 0% |  | 9,872 | +0.16% | +1.31% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 550,896 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 152,000 | +0.02% |  | 150 | 0% |  | 4,584 | 0% | 0% |
| [Render/hf_hermes2pro@reflect](#renderhf_hermes2proreflect) | 235,695 | +0.09% |  | 292 | 0% |  | 6,496 | 0% | +1.50% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 442,528 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 141,029 | +0.07% |  | 105 | 0% |  | 4,144 | 0% | 0% |
| [Render/hf_mistral_nemo@reflect](#renderhf_mistral_nemoreflect) | 209,202 | +0.05% |  | 209 | 0% |  | 6,824 | 0% | +1.43% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 593,118 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 139,769 | +0.05% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Render/hf_mistral_small@reflect](#renderhf_mistral_smallreflect) | 215,342 | 0% |  | 196 | 0% |  | 8,688 | 0% | +1.12% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,574 | -0.01% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,099 | -0.01% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Render/hf_qwen25@reflect](#renderhf_qwen25reflect) | 138,653 | -0.22% |  | 156 | 0% |  | 5,032 | 0% | +1.94% |
| [Load/hf_qwen3](#loadhf_qwen3) | 483,327 | -0.01% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,229 | -0.02% |  | 98 | 0% |  | 3,224 | 0% | -0.74% |
| [Render/hf_qwen3@reflect](#renderhf_qwen3reflect) | 185,348 | -0.17% |  | 213 | 0% |  | 5,048 | 0% | +1.61% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,919 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,633 | -0.01% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Render/hf_smollm3@reflect](#renderhf_smollm3reflect) | 87,564 | -0.01% |  | 95 | 0% |  | 2,360 | 0% | +2.08% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,910 | +0.02% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,144,255 | +0.06% |  | 674 | 0% |  | 46,384 | 0% | +14.86% |
| [Render/html_autoescape@reflect](#renderhtml_autoescapereflect) | 1,586,142 | -0.06% |  | 1,413 | 0% |  | 41,928 | 0% | +0.11% |
| [Load/inheritance](#loadinheritance) | 21,453 | 0% | -81.20% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,290 | 0% | -82.58% | 12 | 0% | -98.07% | 7,032 | 0% | +16.89% |
| [Render/inheritance@reflect](#renderinheritancereflect) | 221,651 | 0% |  | 162 | 0% |  | 4,376 | 0% | +1.11% |
| [Load/inja_medium_template](#loadinja_medium_template) | 43,106 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 805,168 | +0.01% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Render/inja_medium_template@reflect](#renderinja_medium_templatereflect) | 1,272,846 | -0.04% |  | 226 | 0% |  | 23,040 | 0% | +0.63% |
| [Load/int_arith](#loadint_arith) | 65,163 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 741,243 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,275 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,338 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,522 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,014 | 0% | -73.36% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,201 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,529 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,861 | 0% | -76.37% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 643,529 | 0% | -74.89% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Render/macros@reflect](#rendermacrosreflect) | 859,009 | 0% |  | 608 | 0% |  | 14,224 | 0% | +0.34% |
| [Load/many_tags](#loadmany_tags) | 8,839,182 | 0% | -79.99% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 729,168 | 0% | -64.99% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Render/many_tags@reflect](#rendermany_tagsreflect) | 1,068,800 | 0% |  | 2 | 0% |  | 5,680 | 0% | 0% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,633 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 324,220 | 0% |  | 14 | 0% |  | 9,240 | 0% | +1.85% |
| [Render/minijinja_all_elements@reflect](#renderminijinja_all_elementsreflect) | 365,607 | 0% |  | 30 | 0% |  | 9,256 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,696 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 25,944 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Render/minijinja_comparison@reflect](#renderminijinja_comparisonreflect) | 40,574 | +0.08% |  | 30 | 0% |  | 2,400 | 0% | +2.04% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 273,839 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 152,816 | +0.10% |  | 107 | 0% |  | 6,744 | 0% | -1.52% |
| [Render/minijinja_macro_heavy@reflect](#renderminijinja_macro_heavyreflect) | 245,765 | +0.15% |  | 274 | 0% |  | 7,712 | 0% | +1.26% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,963 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 6,716,053 | 0% |  | 4 | 0% |  | 807,920 | 0% | -72.78% |
| [Render/minijinja_map_items@reflect](#renderminijinja_map_itemsreflect) | 12,649,808 | -99.21% |  | 5 | 0% |  | 1,607,960 | +42.55% | +42.55% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,762 | -0.01% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,498 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Render/minijinja_string_heavy@reflect](#renderminijinja_string_heavyreflect) | 139,721 | +0.05% |  | 136 | 0% |  | 6,352 | 0% | +0.76% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,454 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 451,358 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,612 | 0% | -81.22% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 4,989,385 | 0% | -59.62% | 24 | 0% | -99.41% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,916,990 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 4,988,914 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Render/mitsuhiko_table@reflect](#rendermitsuhiko_tablereflect) | 8,788,746 | -0.07% |  | 5,017 | 0% |  | 345,528 | 0% | +0.03% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,202 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,334,962 | 0% |  | 24 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,158,772 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,334,326 | 0% |  | 23 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 454,734 | -0.03% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,021 | 0% | -68.78% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | 0% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 647 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,294 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,328,175 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Render/prompt_budget@reflect](#renderprompt_budgetreflect) | 1,894,037 | 0% |  | 1,124 | 0% |  | 62,208 | 0% | 0% |
| [Nested/shared_globals](#nestedshared_globals) | 164,090 | -0.04% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,915 | 0% | -76.39% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 539,226 | 0% | -74.29% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Render/strings@reflect](#renderstringsreflect) | 681,653 | 0% |  | 352 | 0% |  | 9,152 | 0% | 0% |
| [Load/substitute](#loadsubstitute) | 6,793 | 0% | -77.25% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,608 | 0% | -81.76% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,317 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,413 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,596 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,962,369 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Render/tera_big_table@reflect](#rendertera_big_tablereflect) | 5,764,931 | -0.01% |  | 504 | 0% |  | 111,176 | 0% | +0.08% |
| [Load/tera_realistic](#loadtera_realistic) | 20,723 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 43,745 | +0.13% |  | 22 | 0% |  | 7,656 | 0% | +3.80% |
| [Render/tera_realistic@reflect](#rendertera_realisticreflect) | 50,770 | +0.42% |  | 24 | 0% |  | 7,864 | 0% | +0.61% |
| [Load/tera_teams](#loadtera_teams) | 28,250 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,532 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |
| [Render/tera_teams@reflect](#rendertera_teamsreflect) | 16,570 | -0.04% |  | 16 | 0% |  | 1,472 | 0% | +3.37% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 109 | +2.83% | 64 | +8.47% | 0 |  | 2,028 | -4.88% |
| Render/big_int_radix | 364,113 | +0.01% | 350,829 | 0% | 0 |  | 4,298 | +14.71% |
| Load/chat_llama | 765 | -1.03% | 778 | +0.13% | 0 |  | 8,368 | -8.03% |
| Render/chat_llama | 1,197 | -1.16% | 535 | -0.93% | 0 |  | 4,547 | +2.07% |
| Render/chat_llama@reflect | 1,825 | 0% | 773 | 0% | 0 |  | 7,904 | +1.59% |
| Load/chat_mistral | 1,178 | -0.34% | 1,117 | -0.09% | 0 |  | 9,588 | -4.38% |
| Render/chat_mistral | 2,085 | +0.68% | 650 | +2.36% | 0 |  | 10,442 | -1.14% |
| Render/chat_mistral@reflect | 3,059 | +2.93% | 895 | +3.11% | 0 |  | 15,821 | +1.74% |
| Load/chat_qwen | 547 | 0% | 668 | 0% | 0 |  | 5,136 | -7.02% |
| Render/chat_qwen | 1,086 | -2.34% | 430 | 0% | 0 |  | 3,682 | -0.57% |
| Render/chat_qwen@reflect | 1,509 | +0.87% | 599 | +5.83% | 0 |  | 7,187 | +4.54% |
| Load/config_file | 195 | +2.63% | 204 | +2.00% | 0 |  | 2,967 | +0.07% |
| Render/config_file | 6,494 | -1.89% | 1,669 | -2.45% | 0 |  | 44,558 | -2.88% |
| Render/config_file@reflect | 9,340 | -3.30% | 2,583 | +2.99% | 0 |  | 68,959 | -3.52% |
| Load/cycler_methods | 29 | +11.54% | 38 | 0% | 0 |  | 1,412 | -5.49% |
| Render/cycler_methods | 55 | +3.77% | 31 | -3.12% | 0 |  | 4,617 | +30.28% |
| Load/dict_ops | 37 | +23.33% | 26 | +30.00% | 0 |  | 1,410 | -2.49% |
| Render/dict_ops | 692 | +0.14% | 400 | 0% | 0 |  | 806 | +1.77% |
| Render/dict_ops@reflect | 499 | +9.19% | 449 | +16.02% | 0 |  | 992 | +13.11% |
| Load/expressions | 32 | +14.29% | 26 | +8.33% | 0 |  | 1,391 | -4.92% |
| Render/expressions | 3 | +50.00% | 1 | 0% | 0 |  | 286 | -8.04% |
| Load/filters | 85 | 0% | 62 | +8.77% | 0 |  | 1,644 | -10.46% |
| Render/filters | 17 | +21.43% | 5 | +25.00% | 0 |  | 734 | +0.55% |
| Render/filters@reflect | 31 | -3.12% | 10 | 0% | 0 |  | 863 | -1.26% |
| Load/for_filter_if | 18 | +50.00% | 13 | -7.14% | 0 |  | 1,106 | -2.12% |
| Render/for_filter_if | 1,711 | 0% | 83 | +1.22% | 0 |  | 144 | +14.29% |
| Render/for_filter_if@reflect | 985 | +0.41% | 49 | +2.08% | 0 |  | 1,401 | +339.18% |
| Load/for_loop_vars | 28 | -6.67% | 15 | -6.25% | 0 |  | 1,174 | -1.59% |
| Render/for_loop_vars | 7 | +133.33% | 2 | +100.00% | 0 |  | 104 | +4.00% |
| Render/for_loop_vars@reflect | 32 | +39.13% | 4 | +33.33% | 0 |  | 933 | +298.72% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 821 | +0.98% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 118 | -22.88% |
| Load/hf_deepseek_v31 | 1,045 | +0.58% | 1,006 | +0.40% | 0 |  | 7,361 | -4.39% |
| Render/hf_deepseek_v31 | 365 | -0.54% | 82 | +1.23% | 0 |  | 1,338 | -1.76% |
| Render/hf_deepseek_v31@reflect | 472 | +0.64% | 102 | +8.51% | 0 |  | 2,240 | -1.50% |
| Load/hf_gpt_oss | 4,735 | +0.04% | 3,419 | -0.09% | 0 |  | 27,405 | -4.17% |
| Render/hf_gpt_oss | 1,266 | -0.78% | 416 | +0.48% | 0 | -100.00% | 4,838 | -0.08% |
| Render/hf_gpt_oss@reflect | 1,669 | +1.15% | 546 | 0% | 0 | -100.00% | 6,817 | +0.50% |
| Load/hf_hermes2pro | 1,769 | 0% | 1,488 | +0.20% | 0 |  | 12,410 | -4.58% |
| Render/hf_hermes2pro | 772 | -0.64% | 213 | +0.95% | 0 |  | 4,363 | -1.29% |
| Render/hf_hermes2pro@reflect | 934 | -0.74% | 282 | +4.06% | 0 |  | 6,127 | +1.21% |
| Load/hf_mistral_nemo | 1,450 | 0% | 1,322 | +0.15% | 0 |  | 10,782 | -5.10% |
| Render/hf_mistral_nemo | 866 | +0.70% | 237 | +0.85% | 0 |  | 3,633 | -3.02% |
| Render/hf_mistral_nemo@reflect | 1,100 | -0.27% | 305 | +2.69% | 0 |  | 5,130 | -0.08% |
| Load/hf_mistral_small | 1,904 | -0.26% | 1,677 | -0.18% | 0 |  | 12,362 | -6.14% |
| Render/hf_mistral_small | 1,032 | -1.53% | 312 | -0.64% | 0 |  | 3,802 | +0.03% |
| Render/hf_mistral_small@reflect | 1,231 | +0.41% | 375 | +1.63% | 0 |  | 5,161 | +1.24% |
| Load/hf_qwen25 | 538 | +1.51% | 635 | -0.16% | 0 |  | 5,143 | -7.65% |
| Render/hf_qwen25 | 385 | +0.52% | 144 | +0.70% | 0 |  | 1,380 | -0.65% |
| Render/hf_qwen25@reflect | 539 | +1.51% | 186 | +5.68% | 0 |  | 2,467 | +3.44% |
| Load/hf_qwen3 | 1,457 | +0.34% | 1,282 | +0.23% | 0 |  | 10,080 | -5.04% |
| Render/hf_qwen3 | 692 | -1.28% | 221 | -1.78% | 0 |  | 2,760 | -0.90% |
| Render/hf_qwen3@reflect | 877 | +4.03% | 256 | -0.39% | 0 |  | 4,022 | +0.07% |
| Load/hf_smollm3 | 521 | +0.58% | 610 | -0.16% | 0 |  | 4,855 | -8.47% |
| Render/hf_smollm3 | 181 | -3.72% | 26 | -10.34% | 0 |  | 1,189 | -1.49% |
| Render/hf_smollm3@reflect | 245 | +1.66% | 43 | +2.38% | 0 |  | 1,556 | -11.24% |
| Load/html_autoescape | 485 | -0.82% | 541 | -0.18% | 0 |  | 4,272 | -9.16% |
| Render/html_autoescape | 4,216 | +13.70% | 1,411 | +11.28% | 0 |  | 34,592 | +4.88% |
| Render/html_autoescape@reflect | 6,286 | +3.15% | 1,740 | -9.04% | 0 |  | 42,780 | +0.39% |
| Load/inheritance | 2 | 0% | 2 | -33.33% | 0 |  | 765 | +0.92% |
| Render/inheritance | 587 | +1.03% | 117 | -2.50% | 0 |  | 837 | +2.83% |
| Render/inheritance@reflect | 465 | +0.65% | 103 | 0% | 0 |  | 1,157 | -39.99% |
| Load/inja_medium_template | 28 | 0% | 22 | +15.79% | 0 |  | 984 | -7.17% |
| Render/inja_medium_template | 111 | +1.83% | 310 | +1.31% | 0 |  | 104 | -34.59% |
| Render/inja_medium_template@reflect | 129 | +1.57% | 334 | -0.30% | 0 |  | 9,532 | +3443.49% |
| Load/int_arith | 77 | +10.00% | 71 | 0% | 0 |  | 2,220 | -3.69% |
| Render/int_arith | 43 | +4.88% | 19 | +11.76% | 0 |  | 736 | -1.34% |
| Module/keep | 3 | 0% | 2 | 0% | 0 |  | 503 | +7.25% |
| Module/keep_written | 1,154 | +0.09% | 564 | 0% | 0 |  | 769 | -3.39% |
| Load/large_static | 1,918 | -0.10% | 909 | 0% | 0 |  | 290 | -60.38% |
| Render/large_static | 697 | 0% | 569 | 0% | 0 |  | 5 | -16.67% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/large_static | 677 | 0% | 576 | 0% | 0 |  | 5 | 0% |
| Load/macros | 75 | 0% | 71 | -5.33% | 0 |  | 1,841 | -2.02% |
| Render/macros | 756 | +0.80% | 217 | -0.46% | 0 |  | 1,065 | -49.60% |
| Render/macros@reflect | 545 | +0.37% | 237 | +0.42% | 0 |  | 3,726 | -55.72% |
| Load/many_tags | 27,897 | +0.05% | 22,741 | -0.02% | 0 |  | 248,025 | -8.83% |
| Render/many_tags | 6,120 | +0.43% | 787 | +0.77% | 0 |  | 137 | +2.24% |
| Render/many_tags@reflect | 6,152 | +0.28% | 816 | +0.37% | 0 |  | 3,824 | +28.32% |
| Load/minijinja_all_elements | 101 | -8.18% | 97 | 0% | 0 |  | 2,343 | -1.26% |
| Render/minijinja_all_elements | 407 | +1.50% | 217 | +1.40% | 0 |  | 1,003 | 0% |
| Render/minijinja_all_elements@reflect | 393 | +1.03% | 224 | +1.36% | 0 |  | 2,684 | +94.21% |
| Load/minijinja_comparison | 67 | -6.94% | 48 | -7.69% | 0 |  | 1,634 | -2.56% |
| Render/minijinja_comparison | 58 | +9.43% | 9 | -10.00% | 0 |  | 580 | +3.76% |
| Render/minijinja_comparison@reflect | 110 | +0.92% | 20 | -4.76% | 0 |  | 993 | +7.24% |
| Load/minijinja_macro_heavy | 725 | -0.14% | 744 | -0.80% | 0 |  | 6,297 | -4.66% |
| Render/minijinja_macro_heavy | 837 | +0.60% | 226 | -2.59% | 0 |  | 3,683 | -0.38% |
| Render/minijinja_macro_heavy@reflect | 1,112 | +3.15% | 329 | +3.13% | 0 |  | 6,369 | +0.38% |
| Load/minijinja_map_items | 4 | 0% | 5 | +25.00% | 0 |  | 854 | -1.50% |
| Render/minijinja_map_items | 57,659 | 0% | 12,549 | 0% | 0 |  | 199 | -17.08% |
| Render/minijinja_map_items@reflect | 70,293 | -99.81% | 25,069 | -78.51% | 0 |  | 339 | -9.12% |
| Load/minijinja_string_heavy | 275 | +3.77% | 252 | +1.61% | 0 |  | 3,013 | -5.19% |
| Render/minijinja_string_heavy | 247 | +1.23% | 92 | +2.22% | 0 |  | 855 | +1.18% |
| Render/minijinja_string_heavy@reflect | 322 | +1.58% | 136 | +1.49% | 0 |  | 1,544 | +6.12% |
| Load/minijinja_tuple_ops | 8 | 0% | 8 | 0% | 0 |  | 1,116 | -1.50% |
| Render/minijinja_tuple_ops | 1 | 0% | 1 | 0% | 0 |  | 357 | +2.59% |
| Load/mitsuhiko_table | 38 | +22.58% | 50 | +2.04% | 0 |  | 944 | -1.15% |
| Render/mitsuhiko_table | 10,095 | +0.07% | 6,312 | -0.02% | 0 |  | 210 | -13.22% |
| RenderSink/mitsuhiko_table | 9,975 | -0.04% | 1,188 | +0.51% | 0 |  | 194 | -3.00% |
| RenderTo/mitsuhiko_table | 10,093 | +0.05% | 6,252 | 0% | 0 |  | 211 | -7.86% |
| Render/mitsuhiko_table@reflect | 5,600 | +27.45% | 5,573 | +6.13% | 0 |  | 17,415 | +4.01% |
| Load/mitsuhiko_table_wide | 84 | +5.00% | 77 | -1.28% | 0 |  | 1,073 | +3.57% |
| Render/mitsuhiko_table_wide | 10,233 | 0% | 22,589 | 0% | 0 |  | 241 | -6.23% |
| RenderSink/mitsuhiko_table_wide | 10,052 | +0.09% | 1,250 | +0.32% | 0 |  | 218 | +19.78% |
| RenderTo/mitsuhiko_table_wide | 10,189 | 0% | 22,652 | 0% | 0 |  | 221 | -2.21% |
| Nested/new_template | 2,445 | +1.96% | 1,913 | +0.47% | 0 |  | 25,347 | -1.19% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 3 | +50.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/plain_text | 2 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 52 | +4.00% | 37 | +8.82% | 0 |  | 1,439 | -3.42% |
| Render/prompt_budget | 4,839 | +0.02% | 552 | 0% | 0 |  | 834 | +1.58% |
| Render/prompt_budget@reflect | 6,900 | -0.09% | 1,518 | +0.07% | 0 |  | 1,023 | -1.73% |
| Nested/shared_globals | 342 | +13.25% | 112 | +25.84% | 0 |  | 9,896 | -1.26% |
| Load/strings | 141 | +3.68% | 85 | +6.25% | 0 |  | 2,994 | -0.76% |
| Render/strings | 425 | -1.39% | 479 | -0.42% | 0 |  | 1,619 | +0.25% |
| Render/strings@reflect | 616 | +0.33% | 490 | -0.61% | 0 |  | 2,901 | +57.66% |
| Load/substitute | 2 | 0% | 3 | 0% | 0 |  | 142 | -19.77% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -33.33% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| Load/tera_big_table | 1 | 0% | 2 | 0% | 0 |  | 615 | +2.16% |
| Render/tera_big_table | 6,687 | +0.01% | 1,648 | 0% | 0 |  | 84 | +33.33% |
| Render/tera_big_table@reflect | 2,788 | +1.31% | 1,634 | +0.25% | 0 |  | 1,947 | +18.57% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 621 | +4.90% |
| Render/tera_realistic | 251 | +23.65% | 86 | 0% | 0 |  | 1,200 | +0.84% |
| Render/tera_realistic@reflect | 282 | -0.35% | 101 | +3.06% | 0 |  | 1,443 | +8.41% |
| Load/tera_teams | 19 | +35.71% | 9 | +12.50% | 0 |  | 1,065 | -5.59% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 116 | +19.59% |
| Render/tera_teams@reflect | 7 | 0% | 2 | 0% | 0 |  | 278 | -8.25% |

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
