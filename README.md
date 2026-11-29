# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (279 so far, latest [a019357](https://github.com/jinja2cpp/Jinja2Cpp/commit/a0193577da5854aaf1425c20b862cf1fd7783634) on 2026-11-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,614 | +0.01% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,846 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,904 | +0.01% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,344 | -0.01% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,153 | +0.01% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 496,488 | +0.05% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,065 | +0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 273,852 | -0.02% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,113 | +0.02% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,253,012 | +0.17% |  | 882 | 0% |  | 26,072 | +0.25% | +9.51% |
| [Load/dict_ops](#loaddict_ops) | 32,231 | +0.02% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,314 | 0% | -57.69% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,468 | +0.01% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 414,629 | 0% | -54.24% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,285 | +0.01% | -75.48% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,047 | 0% | -71.75% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,871 | +0.01% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,198 | 0% | -69.24% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,656 | +0.01% | -78.60% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 170,805 | 0% | -84.08% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,213 | 0% | -59.64% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,059 | +0.02% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,410 | -0.01% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,937 | +0.01% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,414 | +0.07% |  | 153 | 0% |  | 6,128 | 0% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,922 | +0.01% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,120 | -0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,476 | +0.01% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,607 | -0.03% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,325 | +0.03% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,545 | +0.09% |  | 674 | 0% |  | 46,336 | +0.14% | +14.74% |
| [Load/inheritance](#loadinheritance) | 21,565 | 0% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,342 | -5.01% | -82.57% | 18 | -48.57% | -97.11% | 6,736 | -17.53% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,645 | +0.01% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,311 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,243 | +0.21% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,290 | +0.05% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,718 | -0.03% | -83.33% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,320 | 0% | -72.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,607 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,873 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,837 | 0% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 647,989 | +0.53% | -74.72% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,816,979 | +0.03% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 730,334 | -0.08% | -64.94% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,018 | +0.02% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,130,106 | 0% | -58.48% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,059,880 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,129,663 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,495 | +0.01% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,476,136 | 0% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,301,913 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,475,404 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 458,500 | +0.72% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 950 | 0% | -86.02% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 654 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 751 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,478 | +0.01% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,325,281 | -0.01% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,613 | +1.92% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,311 | +0.01% | -76.25% | 29 | 0% | -87.05% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,535 | 0% | -72.04% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,698 | +0.06% | -77.57% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,631 | 0% | -81.49% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,337 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,436 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 97 | -7.62% | 69 | +9.52% | 0 |  | 2,107 | +4.10% |
| Render/big_int_radix | 364,127 | -0.02% | 350,975 | 0% | 0 |  | 4,356 | +7.74% |
| Load/chat_llama | 799 | 0% | 781 | -0.38% | 0 |  | 8,379 | +3.84% |
| Render/chat_llama | 1,229 | +1.40% | 543 | -0.91% | 0 |  | 4,954 | +11.85% |
| Load/chat_mistral | 1,146 | -1.04% | 1,113 | +0.82% | 0 |  | 9,655 | +2.98% |
| Render/chat_mistral | 2,014 | +0.95% | 638 | +0.47% | 0 |  | 11,783 | +12.24% |
| Load/chat_qwen | 537 | -1.65% | 649 | -0.46% | 0 |  | 5,103 | -0.93% |
| Render/chat_qwen | 1,101 | +2.32% | 438 | +4.29% | 0 |  | 4,040 | +10.32% |
| Load/config_file | 198 | -5.26% | 183 | -4.69% | 0 |  | 3,002 | +3.88% |
| Render/config_file | 6,756 | +6.73% | 1,694 | +1.68% | 0 |  | 46,918 | +6.10% |
| Load/dict_ops | 37 | +12.12% | 31 | +24.00% | 0 |  | 1,477 | +6.11% |
| Render/dict_ops | 724 | -0.28% | 401 | 0% | 0 |  | 783 | -1.26% |
| Load/expressions | 33 | +3.12% | 34 | +9.68% | 0 |  | 1,398 | +4.02% |
| Render/expressions | 3 | -57.14% | 2 | -33.33% | 0 |  | 283 | -3.08% |
| Load/filters | 86 | +6.17% | 55 | +10.00% | 0 |  | 1,816 | +3.53% |
| Render/filters | 19 | +58.33% | 4 | +33.33% | 0 |  | 714 | +3.03% |
| Load/for_filter_if | 14 | -22.22% | 7 | 0% | 0 |  | 1,136 | +4.70% |
| Render/for_filter_if | 1,704 | +0.18% | 92 | +3.37% | 0 |  | 191 | +57.85% |
| Load/for_loop_vars | 17 | -15.00% | 16 | 0% | 0 |  | 1,164 | +1.04% |
| Render/for_loop_vars | 7 | +133.33% | 1 | 0% | 0 |  | 149 | +47.52% |
| Load/for_range | 4 | -42.86% | 7 | 0% | 0 |  | 769 | -2.90% |
| Render/for_range | 2 | +100.00% | 0 |  | 0 |  | 159 | -3.64% |
| Load/hf_deepseek_v31 | 977 | -0.91% | 988 | 0% | 0 |  | 7,175 | +1.01% |
| Render/hf_deepseek_v31 | 376 | +1.35% | 87 | +4.82% | 0 |  | 1,669 | +15.66% |
| Load/hf_gpt_oss | 4,787 | -0.60% | 3,388 | -0.09% | 0 |  | 25,393 | -1.08% |
| Render/hf_gpt_oss | 1,334 | -0.07% | 428 | -1.38% | 0 |  | 5,260 | +4.20% |
| Load/hf_mistral_small | 1,971 | -0.45% | 1,678 | +0.18% | 0 |  | 12,574 | +2.87% |
| Render/hf_mistral_small | 1,034 | +0.98% | 320 | -0.31% | 0 |  | 3,979 | +6.31% |
| Load/hf_qwen3 | 1,531 | -1.42% | 1,313 | +0.08% | 0 |  | 10,320 | +1.05% |
| Render/hf_qwen3 | 709 | +0.14% | 242 | +2.54% | 0 |  | 2,887 | +5.75% |
| Load/html_autoescape | 490 | -0.41% | 551 | 0% | 0 |  | 4,635 | +9.50% |
| Render/html_autoescape | 4,518 | -9.08% | 1,724 | -5.27% | 0 |  | 37,809 | +4.87% |
| Load/inheritance | 8 | -20.00% | 4 | 0% | 0 |  | 714 | -2.72% |
| Render/inheritance | 563 | -4.74% | 106 | -5.36% | 0 |  | 701 | -31.21% |
| Load/int_arith | 74 | -9.76% | 60 | -6.25% | 0 |  | 2,347 | +7.56% |
| Render/int_arith | 27 | -15.62% | 12 | +9.09% | 0 |  | 788 | +4.37% |
| Module/keep | 6 | +100.00% | 4 | +100.00% | 0 |  | 464 | -6.64% |
| Module/keep_written | 1,155 | +0.35% | 572 | -1.04% | 0 |  | 791 | +1.02% |
| Load/large_static | 1,919 | -0.10% | 905 | 0% | 0 |  | 234 | -13.97% |
| Render/large_static | 699 | +0.14% | 571 | 0% | 0 |  | 13 | +225.00% |
| RenderSink/large_static | 1 | -50.00% | 0 |  | 0 |  | 3 | +50.00% |
| RenderTo/large_static | 678 | +0.15% | 574 | 0% | 0 |  | 4 | 0% |
| Load/macros | 61 | -6.15% | 52 | +10.64% | 0 |  | 1,852 | +3.18% |
| Render/macros | 767 | -0.39% | 269 | -2.18% | 0 |  | 2,876 | +361.64% |
| Load/many_tags | 28,949 | -2.45% | 22,825 | -0.15% | 0 |  | 258,011 | +4.00% |
| Render/many_tags | 6,126 | +0.08% | 806 | -0.12% | 0 |  | 108 | +45.95% |
| Load/mitsuhiko_table | 48 | +4.35% | 52 | +8.33% | 0 |  | 940 | +3.18% |
| Render/mitsuhiko_table | 10,072 | +0.26% | 6,142 | +0.15% | 0 |  | 307 | -11.53% |
| RenderSink/mitsuhiko_table | 9,981 | +0.24% | 1,189 | -0.08% | 0 |  | 238 | -22.48% |
| RenderTo/mitsuhiko_table | 10,083 | +0.28% | 6,254 | +0.14% | 0 |  | 279 | -16.22% |
| Load/mitsuhiko_table_wide | 90 | -2.17% | 79 | -5.95% | 0 |  | 1,080 | -2.00% |
| Render/mitsuhiko_table_wide | 10,179 | +0.22% | 22,414 | +0.01% | 0 |  | 321 | -12.30% |
| RenderSink/mitsuhiko_table_wide | 10,060 | +0.28% | 1,256 | +0.40% | 0 |  | 248 | -15.65% |
| RenderTo/mitsuhiko_table_wide | 10,191 | +0.41% | 22,659 | -0.03% | 0 |  | 304 | -11.88% |
| Nested/new_template | 2,222 | -0.89% | 1,643 | -7.38% | 0 |  | 25,296 | +2.84% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 9 | -78.05% |
| Render/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 54 | -11.48% | 40 | 0% | 0 |  | 1,444 | +0.28% |
| Render/prompt_budget | 4,770 | -0.08% | 543 | +0.93% | 0 |  | 896 | +12.28% |
| Nested/shared_globals | 254 | -24.18% | 104 | -26.76% | 0 |  | 9,628 | +3.22% |
| Load/strings | 137 | 0% | 84 | +7.69% | 0 |  | 2,970 | +1.54% |
| Render/strings | 432 | -0.23% | 482 | -0.41% | 0 |  | 2,794 | +73.43% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 101 | -38.79% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |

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

### Load/hf_mistral_small

![Load/hf_mistral_small](charts/Load_hf_mistral_small.svg)

### Render/hf_mistral_small

![Render/hf_mistral_small](charts/Render_hf_mistral_small.svg)

### Load/hf_qwen3

![Load/hf_qwen3](charts/Load_hf_qwen3.svg)

### Render/hf_qwen3

![Render/hf_qwen3](charts/Render_hf_qwen3.svg)

### Load/html_autoescape

![Load/html_autoescape](charts/Load_html_autoescape.svg)

### Render/html_autoescape

![Render/html_autoescape](charts/Render_html_autoescape.svg)

### Load/inheritance

![Load/inheritance](charts/Load_inheritance.svg)

### Render/inheritance

![Render/inheritance](charts/Render_inheritance.svg)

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
