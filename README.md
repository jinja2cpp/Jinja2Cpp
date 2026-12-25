# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (313 so far, latest [a328a99](https://github.com/jinja2cpp/Jinja2Cpp/commit/a328a99a55a496373b1d14c157212607372b4752) on 2026-12-25). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,135 | +0.18% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,612 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,075 | +0.28% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,211 | +0.01% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,675 | +0.21% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,800 | 0% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 261,724 | +0.26% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,419 | +0.01% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,847 | +0.23% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,247,753 | +0.15% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,198 | +0.30% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,378 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,697 | +0.34% | -78.55% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,312 | +0.01% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,831 | +0.19% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,817 | +0.01% | -54.88% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,361 | +0.19% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,945 | 0% | -71.87% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,160 | +0.34% | -79.20% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,521 | +0.01% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,049 | +0.35% | -78.94% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,888 | +0.01% | -84.35% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,700 | +0.40% | -77.59% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,289 | +0.06% | -60.65% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,588 | +0.22% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,506 | +0.02% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,535,710 | +0.23% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,583 | +0.02% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 549,976 | +0.28% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 157,397 | +0.02% |  | 154 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,911 | +0.20% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 146,741 | +0.01% |  | 112 | 0% |  | 4,144 | 0% | 0% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,465 | +0.16% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,461 | +0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,257 | +0.25% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,196 | +0.03% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,770 | +0.18% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,182 | +0.02% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,772 | +0.21% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,916 | +0.03% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,695 | +0.31% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,775 | +0.03% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,315 | +0.38% | -81.32% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,929 | 0% | -82.63% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,877 | +0.56% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 807,190 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,006 | +0.14% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,733 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,336 | +0.11% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,418 | +0.09% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,482 | +0.66% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,726 | +0.27% | -76.43% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 641,143 | +0.19% | -74.99% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,841,390 | +0.37% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,378 | +0.39% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 429,408 | 0% |  | 21 | 0% |  | 9,072 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,593 | +0.39% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 28,742 | +0.07% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 272,944 | +0.33% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 165,934 | +0.03% |  | 123 | 0% |  | 6,848 | 0% | 0% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,910 | +0.45% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 32,708,791 | 0% |  | 40,005 | 0% |  | 2,967,944 | 0% | 0% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,586 | +0.32% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,662 | +0.03% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,398 | +0.26% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 458,979 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,505 | +0.39% | -81.27% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,012,822 | 0% | -59.43% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,940,633 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,012,203 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,090 | +0.30% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,358,735 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,182,560 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,358,118 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 454,537 | +0.30% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,005 | +0.57% | -68.94% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,213 | +0.21% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,408 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,404 | +0.20% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,771 | +0.12% | -76.44% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,778 | 0% | -73.84% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,779 | +0.76% | -77.29% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,527 | +0.44% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,973,395 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,647 | +0.42% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 53,846 | +0.01% |  | 32 | 0% |  | 7,376 | 0% | 0% |
| [Load/tera_teams](#loadtera_teams) | 28,204 | +0.45% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,547 | +0.22% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 103 | -1.90% | 66 | -8.33% | 0 |  | 2,100 | +1.35% |
| Render/big_int_radix | 364,205 | 0% | 351,063 | 0% | 0 |  | 3,552 | -17.09% |
| Load/chat_llama | 776 | -1.52% | 784 | +0.38% | 0 |  | 8,349 | -0.31% |
| Render/chat_llama | 1,183 | -1.00% | 549 | +2.04% | 0 |  | 4,516 | -3.30% |
| Load/chat_mistral | 1,184 | +3.86% | 1,120 | +0.27% | 0 |  | 9,493 | -0.97% |
| Render/chat_mistral | 2,023 | -1.22% | 629 | 0% | 0 |  | 10,774 | +4.84% |
| Load/chat_qwen | 555 | -1.77% | 665 | +0.45% | 0 |  | 5,174 | +0.43% |
| Render/chat_qwen | 1,057 | -1.12% | 446 | +2.53% | 0 |  | 3,869 | +6.53% |
| Load/config_file | 216 | +5.88% | 196 | -4.85% | 0 |  | 2,935 | +0.58% |
| Render/config_file | 6,576 | +1.29% | 1,787 | +0.96% | 0 |  | 48,169 | +2.64% |
| Load/cycler_methods | 38 | 0% | 41 | -18.00% | 0 |  | 1,420 | -6.70% |
| Render/cycler_methods | 66 | +11.86% | 40 | +11.11% | 0 |  | 6,172 | +58.95% |
| Load/dict_ops | 34 | -26.09% | 21 | -34.38% | 0 |  | 1,411 | -2.49% |
| Render/dict_ops | 691 | -0.58% | 399 | +0.50% | 0 |  | 814 | -0.12% |
| Load/expressions | 34 | +3.03% | 33 | -15.38% | 0 |  | 1,367 | -2.08% |
| Render/expressions | 3 | 0% | 4 | +300.00% | 0 |  | 315 | +5.35% |
| Load/filters | 96 | +3.23% | 54 | -11.48% | 0 |  | 1,773 | -5.03% |
| Render/filters | 19 | -5.00% | 7 | +16.67% | 0 |  | 712 | +1.57% |
| Load/for_filter_if | 17 | +13.33% | 16 | +14.29% | 0 |  | 1,177 | +2.62% |
| Render/for_filter_if | 1,705 | +0.06% | 80 | 0% | 0 |  | 165 | +35.25% |
| Load/for_loop_vars | 26 | +62.50% | 15 | +7.14% | 0 |  | 1,203 | +4.88% |
| Render/for_loop_vars | 3 | -25.00% | 1 | 0% | 0 |  | 112 | +100.00% |
| Load/for_range | 6 | -14.29% | 8 | -11.11% | 0 |  | 800 | -0.87% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 201 | +63.41% |
| Load/hf_deepseek_v31 | 1,024 | +1.49% | 1,002 | +0.91% | 0 |  | 7,135 | -3.62% |
| Render/hf_deepseek_v31 | 358 | -1.92% | 91 | +1.11% | 0 |  | 1,406 | +3.00% |
| Load/hf_gpt_oss | 4,809 | +0.44% | 3,438 | 0% | 0 |  | 24,908 | -4.08% |
| Render/hf_gpt_oss | 1,293 | +1.81% | 421 | +0.24% | 0 |  | 5,088 | +1.86% |
| Load/hf_hermes2pro | 1,826 | +2.93% | 1,497 | +0.94% | 0 |  | 12,415 | +2.06% |
| Render/hf_hermes2pro | 804 | -0.50% | 216 | -2.26% | 0 |  | 4,737 | +1.11% |
| Load/hf_mistral_nemo | 1,458 | +1.04% | 1,320 | +0.15% | 0 |  | 10,749 | +0.01% |
| Render/hf_mistral_nemo | 845 | -0.12% | 250 | 0% | 0 |  | 3,830 | +5.45% |
| Load/hf_mistral_small | 1,983 | +2.53% | 1,684 | +0.36% | 0 |  | 12,197 | -0.31% |
| Render/hf_mistral_small | 1,003 | -0.20% | 322 | 0% | 0 |  | 3,866 | +3.04% |
| Load/hf_qwen25 | 538 | -2.18% | 637 | +0.16% | 0 |  | 5,219 | +0.38% |
| Render/hf_qwen25 | 390 | +1.56% | 140 | -2.10% | 0 |  | 1,435 | +5.44% |
| Load/hf_qwen3 | 1,520 | +0.66% | 1,296 | +0.78% | 0 |  | 10,086 | +0.22% |
| Render/hf_qwen3 | 685 | -1.86% | 222 | +1.37% | 0 |  | 2,900 | +5.84% |
| Load/hf_smollm3 | 516 | -2.09% | 611 | -0.49% | 0 |  | 4,618 | -5.25% |
| Render/hf_smollm3 | 169 | -6.11% | 29 | 0% | 0 |  | 1,186 | -2.06% |
| Load/html_autoescape | 480 | +1.27% | 542 | -0.73% | 0 |  | 4,626 | +5.38% |
| Render/html_autoescape | 4,797 | +18.50% | 1,403 | +4.47% | 0 |  | 38,756 | +8.08% |
| Load/inheritance | 1 | -50.00% | 3 | 0% | 0 |  | 743 | +4.80% |
| Render/inheritance | 563 | +0.18% | 104 | -2.80% | 0 |  | 736 | -3.41% |
| Load/inja_medium_template | 29 | +3.57% | 22 | +29.41% | 0 |  | 939 | -1.37% |
| Render/inja_medium_template | 108 | 0% | 314 | +0.64% | 0 |  | 151 | +41.12% |
| Load/int_arith | 86 | +21.13% | 76 | +10.14% | 0 |  | 2,279 | -2.57% |
| Render/int_arith | 21 | +16.67% | 14 | +40.00% | 0 |  | 786 | +2.21% |
| Module/keep | 2 | -33.33% | 2 | -33.33% | 0 |  | 503 | -2.33% |
| Module/keep_written | 1,148 | +0.17% | 572 | -0.35% | 0 |  | 821 | +2.37% |
| Load/large_static | 1,925 | +0.10% | 909 | -0.11% | 0 |  | 317 | +20.08% |
| Render/large_static | 697 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 63 | -13.70% | 57 | -27.85% | 0 |  | 1,847 | -0.11% |
| Render/macros | 750 | +0.54% | 234 | -0.85% | 0 |  | 8,898 | +323.92% |
| Load/many_tags | 29,601 | +3.33% | 23,205 | +1.02% | 0 |  | 260,596 | +0.34% |
| Render/many_tags | 6,124 | -0.08% | 800 | -0.37% | 0 |  | 132 | +65.00% |
| Load/minijinja_all_elements | 113 | +1.80% | 105 | 0% | 0 |  | 2,359 | +4.15% |
| Render/minijinja_all_elements | 389 | -0.26% | 211 | -2.31% | 0 |  | 1,037 | +0.48% |
| Load/minijinja_comparison | 63 | +3.28% | 46 | +15.00% | 0 |  | 1,725 | +6.48% |
| Render/minijinja_comparison | 60 | +1.69% | 10 | -16.67% | 0 |  | 668 | +1.37% |
| Load/minijinja_macro_heavy | 712 | -1.25% | 735 | 0% | 0 |  | 6,591 | +4.02% |
| Render/minijinja_macro_heavy | 867 | -6.07% | 260 | +1.17% | 0 |  | 4,174 | +0.48% |
| Load/minijinja_map_items | 4 | -20.00% | 4 | -20.00% | 0 |  | 859 | +1.42% |
| Render/minijinja_map_items | 185,009 | 0% | 53,311 | -0.01% | 0 |  | 423 | -4.30% |
| Load/minijinja_string_heavy | 274 | +1.11% | 242 | -0.82% | 0 |  | 3,246 | +6.43% |
| Render/minijinja_string_heavy | 255 | +2.82% | 98 | +5.38% | 0 |  | 923 | +8.33% |
| Load/minijinja_tuple_ops | 7 | -46.15% | 6 | -33.33% | 0 |  | 1,118 | -3.70% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 298 | -16.53% |
| Load/mitsuhiko_table | 40 | +33.33% | 43 | +7.50% | 0 |  | 927 | -1.07% |
| Render/mitsuhiko_table | 10,056 | -0.05% | 6,152 | -0.02% | 0 |  | 436 | +41.10% |
| RenderSink/mitsuhiko_table | 9,977 | -0.15% | 1,187 | +0.25% | 0 |  | 384 | +44.91% |
| RenderTo/mitsuhiko_table | 10,060 | +0.01% | 6,253 | -0.02% | 0 |  | 429 | +52.13% |
| Load/mitsuhiko_table_wide | 78 | -3.70% | 71 | -2.74% | 0 |  | 1,076 | -1.56% |
| Render/mitsuhiko_table_wide | 10,192 | -0.82% | 22,592 | -0.05% | 0 |  | 342 | +12.50% |
| RenderSink/mitsuhiko_table_wide | 10,045 | -0.09% | 1,262 | -0.24% | 0 |  | 301 | +17.12% |
| RenderTo/mitsuhiko_table_wide | 10,183 | -0.03% | 22,658 | -0.01% | 0 |  | 333 | +16.84% |
| Nested/new_template | 2,397 | -1.52% | 1,817 | -0.71% | 0 |  | 24,974 | -0.96% |
| Load/plain_text | 0 |  | 2 | -33.33% | 0 |  | 11 | +266.67% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | -20.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 58 | -1.69% | 36 | +2.86% | 0 |  | 1,485 | +1.09% |
| Render/prompt_budget | 4,825 | -0.17% | 544 | 0% | 0 |  | 1,169 | +27.34% |
| Nested/shared_globals | 292 | -23.16% | 101 | -19.84% | 0 |  | 9,634 | -1.14% |
| Load/strings | 151 | +7.86% | 82 | -5.75% | 0 |  | 2,978 | +1.15% |
| Render/strings | 436 | +0.46% | 481 | -0.21% | 0 |  | 1,587 | -2.88% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 145 | -14.20% |
| Render/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | 0% | 2 | 0% | 0 |  | 628 | +4.67% |
| Render/tera_big_table | 6,685 | -0.01% | 1,650 | +0.06% | 0 |  | 94 | +84.31% |
| Load/tera_realistic | 1 | 0% | 3 | +50.00% | 0 |  | 617 | +11.57% |
| Render/tera_realistic | 249 | -1.19% | 96 | +2.13% | 0 |  | 1,180 | -2.56% |
| Load/tera_teams | 16 | +33.33% | 6 | -25.00% | 0 |  | 1,126 | +1.72% |
| Render/tera_teams | 3 | -25.00% | 1 | 0% | 0 |  | 122 | +121.82% |

## Charts

### Load/big_int_radix

![Load/big_int_radix](charts/Load_big_int_radix.svg)

### Render/big_int_radix

![Render/big_int_radix](charts/Render_big_int_radix.svg)

### Load/chat_llama

![Load/chat_llama](charts/Load_chat_llama.svg)

### Render/chat_llama

![Render/chat_llama](charts/Render_chat_llama.svg)

### Load/chat_mistral

![Load/chat_mistral](charts/Load_chat_mistral.svg)

### Render/chat_mistral

![Render/chat_mistral](charts/Render_chat_mistral.svg)

### Load/chat_qwen

![Load/chat_qwen](charts/Load_chat_qwen.svg)

### Render/chat_qwen

![Render/chat_qwen](charts/Render_chat_qwen.svg)

### Load/config_file

![Load/config_file](charts/Load_config_file.svg)

### Render/config_file

![Render/config_file](charts/Render_config_file.svg)

### Load/cycler_methods

![Load/cycler_methods](charts/Load_cycler_methods.svg)

### Render/cycler_methods

![Render/cycler_methods](charts/Render_cycler_methods.svg)

### Load/dict_ops

![Load/dict_ops](charts/Load_dict_ops.svg)

### Render/dict_ops

![Render/dict_ops](charts/Render_dict_ops.svg)

### Load/expressions

![Load/expressions](charts/Load_expressions.svg)

### Render/expressions

![Render/expressions](charts/Render_expressions.svg)

### Load/filters

![Load/filters](charts/Load_filters.svg)

### Render/filters

![Render/filters](charts/Render_filters.svg)

### Load/for_filter_if

![Load/for_filter_if](charts/Load_for_filter_if.svg)

### Render/for_filter_if

![Render/for_filter_if](charts/Render_for_filter_if.svg)

### Load/for_loop_vars

![Load/for_loop_vars](charts/Load_for_loop_vars.svg)

### Render/for_loop_vars

![Render/for_loop_vars](charts/Render_for_loop_vars.svg)

### Load/for_range

![Load/for_range](charts/Load_for_range.svg)

### Render/for_range

![Render/for_range](charts/Render_for_range.svg)

### Load/hf_deepseek_v31

![Load/hf_deepseek_v31](charts/Load_hf_deepseek_v31.svg)

### Render/hf_deepseek_v31

![Render/hf_deepseek_v31](charts/Render_hf_deepseek_v31.svg)

### Load/hf_gpt_oss

![Load/hf_gpt_oss](charts/Load_hf_gpt_oss.svg)

### Render/hf_gpt_oss

![Render/hf_gpt_oss](charts/Render_hf_gpt_oss.svg)

### Load/hf_hermes2pro

![Load/hf_hermes2pro](charts/Load_hf_hermes2pro.svg)

### Render/hf_hermes2pro

![Render/hf_hermes2pro](charts/Render_hf_hermes2pro.svg)

### Load/hf_mistral_nemo

![Load/hf_mistral_nemo](charts/Load_hf_mistral_nemo.svg)

### Render/hf_mistral_nemo

![Render/hf_mistral_nemo](charts/Render_hf_mistral_nemo.svg)

### Load/hf_mistral_small

![Load/hf_mistral_small](charts/Load_hf_mistral_small.svg)

### Render/hf_mistral_small

![Render/hf_mistral_small](charts/Render_hf_mistral_small.svg)

### Load/hf_qwen25

![Load/hf_qwen25](charts/Load_hf_qwen25.svg)

### Render/hf_qwen25

![Render/hf_qwen25](charts/Render_hf_qwen25.svg)

### Load/hf_qwen3

![Load/hf_qwen3](charts/Load_hf_qwen3.svg)

### Render/hf_qwen3

![Render/hf_qwen3](charts/Render_hf_qwen3.svg)

### Load/hf_smollm3

![Load/hf_smollm3](charts/Load_hf_smollm3.svg)

### Render/hf_smollm3

![Render/hf_smollm3](charts/Render_hf_smollm3.svg)

### Load/html_autoescape

![Load/html_autoescape](charts/Load_html_autoescape.svg)

### Render/html_autoescape

![Render/html_autoescape](charts/Render_html_autoescape.svg)

### Load/inheritance

![Load/inheritance](charts/Load_inheritance.svg)

### Render/inheritance

![Render/inheritance](charts/Render_inheritance.svg)

### Load/inja_medium_template

![Load/inja_medium_template](charts/Load_inja_medium_template.svg)

### Render/inja_medium_template

![Render/inja_medium_template](charts/Render_inja_medium_template.svg)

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

### Load/many_tags

![Load/many_tags](charts/Load_many_tags.svg)

### Render/many_tags

![Render/many_tags](charts/Render_many_tags.svg)

### Load/minijinja_all_elements

![Load/minijinja_all_elements](charts/Load_minijinja_all_elements.svg)

### Render/minijinja_all_elements

![Render/minijinja_all_elements](charts/Render_minijinja_all_elements.svg)

### Load/minijinja_comparison

![Load/minijinja_comparison](charts/Load_minijinja_comparison.svg)

### Render/minijinja_comparison

![Render/minijinja_comparison](charts/Render_minijinja_comparison.svg)

### Load/minijinja_macro_heavy

![Load/minijinja_macro_heavy](charts/Load_minijinja_macro_heavy.svg)

### Render/minijinja_macro_heavy

![Render/minijinja_macro_heavy](charts/Render_minijinja_macro_heavy.svg)

### Load/minijinja_map_items

![Load/minijinja_map_items](charts/Load_minijinja_map_items.svg)

### Render/minijinja_map_items

![Render/minijinja_map_items](charts/Render_minijinja_map_items.svg)

### Load/minijinja_string_heavy

![Load/minijinja_string_heavy](charts/Load_minijinja_string_heavy.svg)

### Render/minijinja_string_heavy

![Render/minijinja_string_heavy](charts/Render_minijinja_string_heavy.svg)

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

### Nested/shared_globals

![Nested/shared_globals](charts/Nested_shared_globals.svg)

### Load/strings

![Load/strings](charts/Load_strings.svg)

### Render/strings

![Render/strings](charts/Render_strings.svg)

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

### Load/tera_realistic

![Load/tera_realistic](charts/Load_tera_realistic.svg)

### Render/tera_realistic

![Render/tera_realistic](charts/Render_tera_realistic.svg)

### Load/tera_teams

![Load/tera_teams](charts/Load_tera_teams.svg)

### Render/tera_teams

![Render/tera_teams](charts/Render_tera_teams.svg)
