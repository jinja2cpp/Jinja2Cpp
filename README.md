# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (314 so far, latest [92420f2](https://github.com/jinja2cpp/Jinja2Cpp/commit/92420f284b69437d7bec9179d6d05d666bcf01c6) on 2026-12-25). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,135 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,612 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 337,075 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,211 | 0% |  | 224 | 0% |  | 11,640 | 0% | -18.94% |
| [Load/chat_mistral](#loadchat_mistral) | 387,675 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 483,800 | 0% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 261,724 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,419 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,847 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,247,753 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/cycler_methods](#loadcycler_methods) | 43,198 | 0% |  | 12 | 0% |  | 2,664 | 0% | 0% |
| [Render/cycler_methods](#rendercycler_methods) | 616,378 | 0% |  | 343 | 0% |  | 8,232 | 0% | 0% |
| [Load/dict_ops](#loaddict_ops) | 31,697 | 0% | -78.55% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,312 | 0% | -57.98% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,831 | 0% | -78.74% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,817 | 0% | -54.88% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,361 | 0% | -75.45% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,945 | 0% | -71.87% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,160 | 0% | -79.20% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,521 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,049 | 0% | -78.94% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,888 | 0% | -84.35% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,700 | 0% | -77.59% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,289 | 0% | -60.65% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,588 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 85,506 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,535,710 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,583 | 0% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_hermes2pro](#loadhf_hermes2pro) | 549,976 | 0% |  | 74 | 0% |  | 30,144 | 0% | 0% |
| [Render/hf_hermes2pro](#renderhf_hermes2pro) | 157,397 | 0% |  | 154 | 0% |  | 4,584 | 0% | 0% |
| [Load/hf_mistral_nemo](#loadhf_mistral_nemo) | 441,911 | 0% |  | 57 | 0% |  | 23,856 | 0% | 0% |
| [Render/hf_mistral_nemo](#renderhf_mistral_nemo) | 146,741 | 0% |  | 112 | 0% |  | 4,144 | 0% | 0% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 592,465 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 140,461 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen25](#loadhf_qwen25) | 263,257 | 0% |  | 43 | 0% |  | 14,600 | 0% | 0% |
| [Render/hf_qwen25](#renderhf_qwen25) | 77,196 | 0% |  | 60 | 0% |  | 3,224 | 0% | 0% |
| [Load/hf_qwen3](#loadhf_qwen3) | 482,770 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,182 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/hf_smollm3](#loadhf_smollm3) | 281,772 | 0% |  | 42 | 0% |  | 15,240 | 0% | 0% |
| [Render/hf_smollm3](#renderhf_smollm3) | 63,916 | 0% |  | 55 | 0% |  | 1,952 | 0% | 0% |
| [Load/html_autoescape](#loadhtml_autoescape) | 187,695 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,775 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,315 | 0% | -81.32% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,929 | 0% | -82.63% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/inja_medium_template](#loadinja_medium_template) | 42,877 | 0% |  | 9 | 0% |  | 3,520 | 0% | 0% |
| [Render/inja_medium_template](#renderinja_medium_template) | 807,190 | 0% |  | 4 | 0% |  | 22,416 | 0% | 0% |
| [Load/int_arith](#loadint_arith) | 65,006 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 760,733 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,336 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,418 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 148,482 | 0% | -83.24% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,010 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,194 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,525 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,726 | 0% | -76.43% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 641,143 | 0% | -74.99% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,841,390 | 0% | -79.98% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 727,067 | 0% | -65.10% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/minijinja_all_elements](#loadminijinja_all_elements) | 75,378 | 0% |  | 11 | 0% |  | 5,104 | 0% | 0% |
| [Render/minijinja_all_elements](#renderminijinja_all_elements) | 429,408 | 0% |  | 21 | 0% |  | 9,072 | 0% | 0% |
| [Load/minijinja_comparison](#loadminijinja_comparison) | 46,593 | 0% |  | 9 | 0% |  | 3,584 | 0% | 0% |
| [Render/minijinja_comparison](#renderminijinja_comparison) | 28,742 | 0% |  | 10 | 0% |  | 1,672 | 0% | 0% |
| [Load/minijinja_macro_heavy](#loadminijinja_macro_heavy) | 272,944 | 0% |  | 69 | 0% |  | 18,568 | 0% | 0% |
| [Render/minijinja_macro_heavy](#renderminijinja_macro_heavy) | 165,934 | 0% |  | 123 | 0% |  | 6,848 | 0% | 0% |
| [Load/minijinja_map_items](#loadminijinja_map_items) | 16,910 | 0% |  | 7 | 0% |  | 1,552 | 0% | 0% |
| [Render/minijinja_map_items](#renderminijinja_map_items) | 32,708,791 | 0% |  | 40,005 | 0% |  | 2,967,944 | 0% | 0% |
| [Load/minijinja_string_heavy](#loadminijinja_string_heavy) | 110,586 | 0% |  | 25 | 0% |  | 7,768 | 0% | 0% |
| [Render/minijinja_string_heavy](#renderminijinja_string_heavy) | 83,662 | 0% |  | 27 | 0% |  | 5,288 | 0% | 0% |
| [Load/minijinja_tuple_ops](#loadminijinja_tuple_ops) | 22,398 | 0% |  | 10 | 0% |  | 1,568 | 0% | 0% |
| [Render/minijinja_tuple_ops](#renderminijinja_tuple_ops) | 458,979 | 0% |  | 603 | 0% |  | 760 | 0% | 0% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,505 | 0% | -81.27% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,012,822 | 0% | -59.43% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,940,633 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,012,203 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,090 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,358,735 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,182,560 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,358,118 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 454,537 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 3,005 | 0% | -68.94% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 640 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,213 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,408 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 164,404 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,771 | 0% | -76.44% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 548,778 | 0% | -73.84% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,779 | 0% | -77.29% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,605 | 0% | -81.79% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,310 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,410 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/tera_big_table](#loadtera_big_table) | 17,527 | 0% |  | 6 | 0% |  | 1,560 | 0% | 0% |
| [Render/tera_big_table](#rendertera_big_table) | 3,973,395 | 0% |  | 4 | 0% |  | 117,456 | 0% | 0% |
| [Load/tera_realistic](#loadtera_realistic) | 20,647 | 0% |  | 6 | 0% |  | 1,432 | 0% | 0% |
| [Render/tera_realistic](#rendertera_realistic) | 53,846 | 0% |  | 32 | 0% |  | 7,376 | 0% | 0% |
| [Load/tera_teams](#loadtera_teams) | 28,204 | 0% |  | 6 | 0% |  | 2,360 | 0% | 0% |
| [Render/tera_teams](#rendertera_teams) | 9,547 | 0% |  | 4 | 0% |  | 816 | 0% | 0% |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 103 | 0% | 66 | 0% | 0 |  | 2,100 | 0% |
| Render/big_int_radix | 364,205 | 0% | 351,063 | 0% | 0 |  | 3,552 | 0% |
| Load/chat_llama | 776 | 0% | 784 | 0% | 0 |  | 8,349 | 0% |
| Render/chat_llama | 1,183 | 0% | 549 | 0% | 0 |  | 4,516 | 0% |
| Load/chat_mistral | 1,184 | 0% | 1,120 | 0% | 0 |  | 9,493 | 0% |
| Render/chat_mistral | 2,023 | 0% | 629 | 0% | 0 |  | 10,774 | 0% |
| Load/chat_qwen | 555 | 0% | 665 | 0% | 0 |  | 5,174 | 0% |
| Render/chat_qwen | 1,057 | 0% | 446 | 0% | 0 |  | 3,869 | 0% |
| Load/config_file | 216 | 0% | 196 | 0% | 0 |  | 2,935 | 0% |
| Render/config_file | 6,576 | 0% | 1,787 | 0% | 0 |  | 48,169 | 0% |
| Load/cycler_methods | 38 | 0% | 41 | 0% | 0 |  | 1,420 | 0% |
| Render/cycler_methods | 66 | 0% | 40 | 0% | 0 |  | 6,172 | 0% |
| Load/dict_ops | 34 | 0% | 21 | 0% | 0 |  | 1,411 | 0% |
| Render/dict_ops | 691 | 0% | 399 | 0% | 0 |  | 814 | 0% |
| Load/expressions | 34 | 0% | 33 | 0% | 0 |  | 1,367 | 0% |
| Render/expressions | 3 | 0% | 4 | 0% | 0 |  | 315 | 0% |
| Load/filters | 96 | 0% | 54 | 0% | 0 |  | 1,773 | 0% |
| Render/filters | 19 | 0% | 7 | 0% | 0 |  | 712 | 0% |
| Load/for_filter_if | 17 | 0% | 16 | 0% | 0 |  | 1,177 | 0% |
| Render/for_filter_if | 1,705 | 0% | 80 | 0% | 0 |  | 165 | 0% |
| Load/for_loop_vars | 26 | 0% | 15 | 0% | 0 |  | 1,203 | 0% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 112 | 0% |
| Load/for_range | 6 | 0% | 8 | 0% | 0 |  | 800 | 0% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 201 | 0% |
| Load/hf_deepseek_v31 | 1,024 | 0% | 1,002 | 0% | 0 |  | 7,135 | 0% |
| Render/hf_deepseek_v31 | 358 | 0% | 91 | 0% | 0 |  | 1,406 | 0% |
| Load/hf_gpt_oss | 4,809 | 0% | 3,438 | 0% | 0 |  | 24,908 | 0% |
| Render/hf_gpt_oss | 1,293 | 0% | 421 | 0% | 0 |  | 5,088 | 0% |
| Load/hf_hermes2pro | 1,826 | 0% | 1,497 | 0% | 0 |  | 12,415 | 0% |
| Render/hf_hermes2pro | 804 | 0% | 216 | 0% | 0 |  | 4,737 | 0% |
| Load/hf_mistral_nemo | 1,458 | 0% | 1,320 | 0% | 0 |  | 10,749 | 0% |
| Render/hf_mistral_nemo | 845 | 0% | 250 | 0% | 0 |  | 3,830 | 0% |
| Load/hf_mistral_small | 1,983 | 0% | 1,684 | 0% | 0 |  | 12,197 | 0% |
| Render/hf_mistral_small | 1,003 | 0% | 322 | 0% | 0 |  | 3,866 | 0% |
| Load/hf_qwen25 | 538 | 0% | 637 | 0% | 0 |  | 5,219 | 0% |
| Render/hf_qwen25 | 390 | 0% | 140 | 0% | 0 |  | 1,435 | 0% |
| Load/hf_qwen3 | 1,520 | 0% | 1,296 | 0% | 0 |  | 10,086 | 0% |
| Render/hf_qwen3 | 685 | 0% | 222 | 0% | 0 |  | 2,900 | 0% |
| Load/hf_smollm3 | 516 | 0% | 611 | 0% | 0 |  | 4,618 | 0% |
| Render/hf_smollm3 | 169 | 0% | 29 | 0% | 0 |  | 1,186 | 0% |
| Load/html_autoescape | 480 | 0% | 542 | 0% | 0 |  | 4,626 | 0% |
| Render/html_autoescape | 4,797 | 0% | 1,403 | 0% | 0 |  | 38,756 | 0% |
| Load/inheritance | 1 | 0% | 3 | 0% | 0 |  | 743 | 0% |
| Render/inheritance | 563 | 0% | 104 | 0% | 0 |  | 736 | 0% |
| Load/inja_medium_template | 29 | 0% | 22 | 0% | 0 |  | 939 | 0% |
| Render/inja_medium_template | 108 | 0% | 314 | 0% | 0 |  | 151 | 0% |
| Load/int_arith | 86 | 0% | 76 | 0% | 0 |  | 2,279 | 0% |
| Render/int_arith | 21 | 0% | 14 | 0% | 0 |  | 786 | 0% |
| Module/keep | 2 | 0% | 2 | 0% | 0 |  | 503 | 0% |
| Module/keep_written | 1,148 | 0% | 572 | 0% | 0 |  | 821 | 0% |
| Load/large_static | 1,925 | 0% | 909 | 0% | 0 |  | 317 | 0% |
| Render/large_static | 697 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 677 | 0% | 577 | 0% | 0 |  | 5 | 0% |
| Load/macros | 63 | 0% | 57 | 0% | 0 |  | 1,847 | 0% |
| Render/macros | 750 | 0% | 234 | 0% | 0 |  | 8,898 | 0% |
| Load/many_tags | 29,601 | 0% | 23,205 | 0% | 0 |  | 260,596 | 0% |
| Render/many_tags | 6,124 | 0% | 800 | 0% | 0 |  | 132 | 0% |
| Load/minijinja_all_elements | 113 | 0% | 105 | 0% | 0 |  | 2,359 | 0% |
| Render/minijinja_all_elements | 389 | 0% | 211 | 0% | 0 |  | 1,037 | 0% |
| Load/minijinja_comparison | 63 | 0% | 46 | 0% | 0 |  | 1,725 | 0% |
| Render/minijinja_comparison | 60 | 0% | 10 | 0% | 0 |  | 668 | 0% |
| Load/minijinja_macro_heavy | 712 | 0% | 735 | 0% | 0 |  | 6,591 | 0% |
| Render/minijinja_macro_heavy | 867 | 0% | 260 | 0% | 0 |  | 4,174 | 0% |
| Load/minijinja_map_items | 4 | 0% | 4 | 0% | 0 |  | 859 | 0% |
| Render/minijinja_map_items | 185,009 | 0% | 53,311 | 0% | 0 |  | 423 | 0% |
| Load/minijinja_string_heavy | 274 | 0% | 242 | 0% | 0 |  | 3,246 | 0% |
| Render/minijinja_string_heavy | 255 | 0% | 98 | 0% | 0 |  | 923 | 0% |
| Load/minijinja_tuple_ops | 7 | 0% | 6 | 0% | 0 |  | 1,118 | 0% |
| Render/minijinja_tuple_ops | 2 | 0% | 1 | 0% | 0 |  | 298 | 0% |
| Load/mitsuhiko_table | 40 | 0% | 43 | 0% | 0 |  | 927 | 0% |
| Render/mitsuhiko_table | 10,056 | 0% | 6,152 | 0% | 0 |  | 436 | 0% |
| RenderSink/mitsuhiko_table | 9,977 | 0% | 1,187 | 0% | 0 |  | 384 | 0% |
| RenderTo/mitsuhiko_table | 10,060 | 0% | 6,253 | 0% | 0 |  | 429 | 0% |
| Load/mitsuhiko_table_wide | 78 | 0% | 71 | 0% | 0 |  | 1,076 | 0% |
| Render/mitsuhiko_table_wide | 10,192 | 0% | 22,592 | 0% | 0 |  | 342 | 0% |
| RenderSink/mitsuhiko_table_wide | 10,045 | 0% | 1,262 | 0% | 0 |  | 301 | 0% |
| RenderTo/mitsuhiko_table_wide | 10,183 | 0% | 22,658 | 0% | 0 |  | 333 | 0% |
| Nested/new_template | 2,397 | 0% | 1,817 | 0% | 0 |  | 24,974 | 0% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 11 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 58 | 0% | 36 | 0% | 0 |  | 1,485 | 0% |
| Render/prompt_budget | 4,825 | 0% | 544 | 0% | 0 |  | 1,169 | 0% |
| Nested/shared_globals | 292 | 0% | 101 | 0% | 0 |  | 9,634 | 0% |
| Load/strings | 151 | 0% | 82 | 0% | 0 |  | 2,978 | 0% |
| Render/strings | 436 | 0% | 481 | 0% | 0 |  | 1,587 | 0% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 145 | 0% |
| Render/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderSink/substitute | 2 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderTo/substitute | 2 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/tera_big_table | 1 | 0% | 2 | 0% | 0 |  | 628 | 0% |
| Render/tera_big_table | 6,685 | 0% | 1,650 | 0% | 0 |  | 94 | 0% |
| Load/tera_realistic | 1 | 0% | 3 | 0% | 0 |  | 617 | 0% |
| Render/tera_realistic | 249 | 0% | 96 | 0% | 0 |  | 1,180 | 0% |
| Load/tera_teams | 16 | 0% | 6 | 0% | 0 |  | 1,126 | 0% |
| Render/tera_teams | 3 | 0% | 1 | 0% | 0 |  | 122 | 0% |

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
