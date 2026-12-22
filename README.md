# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (294 so far, latest [c3af620](https://github.com/jinja2cpp/Jinja2Cpp/commit/c3af620c7738a39de3f25de676d5e7c4700ce4d2) on 2026-12-22). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,545 | -0.03% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,204 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,701 | -0.02% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 292,106 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,238 | +0.03% |  | 52 | 0% |  | 21,008 | -0.08% | -52.95% |
| [Render/chat_mistral](#renderchat_mistral) | 482,682 | -2.68% |  | 356 | -9.18% |  | 9,944 | 0% | -24.71% |
| [Load/chat_qwen](#loadchat_qwen) | 263,939 | -0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 273,058 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 94,940 | -0.03% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,244,238 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,167 | -0.09% | -78.23% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,200 | 0% | -57.99% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,449 | -0.02% | -78.44% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,797 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,104 | 0% | -75.55% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,951 | 0% | -71.86% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,831 | -0.03% | -78.70% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,514 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,599 | -0.03% | -78.63% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,964 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,698 | -0.07% | -77.60% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,267 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,438 | +0.20% |  | 54 | 0% |  | 21,952 | -0.51% | +0.62% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,820 | -6.14% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,540,167 | +0.02% |  | 282 | 0% |  | 75,144 | -0.13% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 168,510 | -0.90% |  | 149 | -2.61% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,582 | 0% |  | 87 | 0% |  | 33,152 | -0.05% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 139,701 | -0.69% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,172 | +0.02% |  | 81 | 0% |  | 25,728 | -0.06% | +0.97% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,650 | -0.62% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,055 | -0.02% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,196,963 | -0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,596 | +0.20% | -81.08% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,594 | 0% | -82.67% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,597 | +0.01% |  | 19 | 0% |  | 3,880 | -0.41% | +0.62% |
| [Render/int_arith](#renderint_arith) | 755,157 | -7.81% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,240 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,282 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,467 | 0% | -83.36% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,196 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,575 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,812 | +0.06% | -75.95% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,522 | 0% | -75.05% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,798,282 | -0.01% | -80.08% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 725,573 | 0% | -65.17% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,926 | -0.09% | -81.09% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,009,506 | -0.02% | -59.46% | 27 | -18.18% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,937,515 | -0.02% |  | 26 | -18.75% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,009,043 | -0.02% |  | 26 | -18.75% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,408 | -0.08% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,355,641 | -0.03% |  | 27 | -18.18% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,179,610 | -0.02% |  | 26 | -18.75% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,355,168 | -0.02% |  | 26 | -18.75% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 457,135 | -0.02% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,953 | 0% | -69.48% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 940 | 0% | -86.16% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 642 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 741 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,392 | -0.03% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,019 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 162,440 | -0.03% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,070 | +0.10% | -76.33% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 545,955 | -6.09% | -73.97% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,691 | 0% | -77.59% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,607 | 0% | -81.77% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,312 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,412 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 95 | 0% | 60 | 0% | 0 |  | 2,079 | -2.49% |
| Render/big_int_radix | 364,035 | 0% | 350,932 | 0% | 0 |  | 4,733 | +57.40% |
| Load/chat_llama | 804 | 0% | 776 | 0% | 0 |  | 8,070 | -5.89% |
| Render/chat_llama | 1,211 | 0% | 544 | 0% | 0 |  | 4,657 | +6.57% |
| Load/chat_mistral | 1,168 | +0.95% | 1,117 | -0.27% | 0 |  | 9,411 | -4.82% |
| Render/chat_mistral | 1,988 | -0.60% | 626 | -1.73% | 0 |  | 11,498 | +6.81% |
| Load/chat_qwen | 570 | 0% | 658 | 0% | 0 |  | 5,124 | -9.52% |
| Render/chat_qwen | 1,101 | 0% | 417 | 0% | 0 |  | 3,807 | +4.96% |
| Load/config_file | 219 | -0.45% | 190 | 0% | 0 |  | 2,864 | -3.44% |
| Render/config_file | 6,276 | -0.24% | 1,624 | -0.79% | 0 |  | 45,059 | -3.15% |
| Load/dict_ops | 42 | 0% | 27 | 0% | 0 |  | 1,423 | -0.35% |
| Render/dict_ops | 665 | 0% | 410 | 0% | 0 |  | 780 | -3.47% |
| Load/expressions | 37 | 0% | 30 | 0% | 0 |  | 1,412 | +0.71% |
| Render/expressions | 15 | 0% | 11 | 0% | 0 |  | 298 | -2.93% |
| Load/filters | 93 | 0% | 52 | 0% | 0 |  | 1,685 | -19.80% |
| Render/filters | 19 | 0% | 5 | 0% | 0 |  | 709 | +1.72% |
| Load/for_filter_if | 5 | 0% | 3 | 0% | 0 |  | 1,087 | -5.31% |
| Render/for_filter_if | 1,700 | 0% | 83 | -1.19% | 0 |  | 148 | +17.46% |
| Load/for_loop_vars | 17 | 0% | 13 | 0% | 0 |  | 1,148 | -6.36% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 110 | +3.77% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 788 | +1.29% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 119 | -12.50% |
| Load/hf_deepseek_v31 | 967 | -2.03% | 974 | -0.61% | 0 |  | 6,994 | -5.77% |
| Render/hf_deepseek_v31 | 345 | -6.50% | 85 | +8.97% | 0 |  | 1,412 | -2.82% |
| Load/hf_gpt_oss | 4,820 | +0.17% | 3,433 | -0.06% | 0 |  | 25,568 | -6.02% |
| Render/hf_gpt_oss | 1,285 | -0.54% | 407 | +0.74% | 1 | 0% | 4,977 | +0.65% |
| Load/hf_mistral_small | 1,953 | +0.05% | 1,686 | +0.42% | 0 |  | 12,329 | -3.82% |
| Render/hf_mistral_small | 988 | -0.40% | 310 | 0% | 0 |  | 3,817 | +0.61% |
| Load/hf_qwen3 | 1,509 | -0.46% | 1,272 | -0.39% | 0 |  | 10,076 | -6.88% |
| Render/hf_qwen3 | 691 | +0.58% | 232 | -2.52% | 0 |  | 2,768 | -1.04% |
| Load/html_autoescape | 475 | -0.21% | 544 | 0% | 0 |  | 4,319 | -9.78% |
| Render/html_autoescape | 5,731 | -0.81% | 1,946 | +1.46% | 0 |  | 35,585 | +1.93% |
| Load/inheritance | 6 | 0% | 4 | 0% | 0 |  | 710 | +2.31% |
| Render/inheritance | 559 | 0% | 100 | -0.99% | 0 |  | 704 | -3.03% |
| Load/int_arith | 67 | -2.90% | 60 | -3.23% | 0 |  | 2,266 | -1.65% |
| Render/int_arith | 17 | 0% | 12 | 0% | 0 |  | 763 | -1.93% |
| Module/keep | 2 | 0% | 3 | 0% | 0 |  | 456 | -3.59% |
| Module/keep_written | 1,154 | 0% | 572 | 0% | 0 |  | 776 | +0.13% |
| Load/large_static | 1,915 | 0% | 905 | 0% | 0 |  | 206 | -11.97% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 4 | 0% |
| RenderSink/large_static | 2 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 676 | 0% | 570 | 0% | 0 |  | 4 | 0% |
| Load/macros | 63 | 0% | 58 | 0% | 0 |  | 1,852 | +1.87% |
| Render/macros | 757 | 0% | 245 | 0% | 0 |  | 1,670 | +187.93% |
| Load/many_tags | 29,253 | 0% | 22,916 | 0% | 0 |  | 259,322 | -1.41% |
| Render/many_tags | 6,129 | 0% | 793 | 0% | 0 |  | 96 | +17.07% |
| Load/mitsuhiko_table | 34 | 0% | 51 | 0% | 0 |  | 893 | -3.04% |
| Render/mitsuhiko_table | 10,033 | +0.15% | 6,342 | +0.13% | 0 |  | 299 | -8.28% |
| RenderSink/mitsuhiko_table | 9,988 | +0.23% | 1,199 | 0% | 0 |  | 230 | -6.88% |
| RenderTo/mitsuhiko_table | 10,070 | +0.28% | 6,284 | +0.02% | 0 |  | 272 | -9.03% |
| Load/mitsuhiko_table_wide | 81 | 0% | 83 | 0% | 0 |  | 1,036 | -0.58% |
| Render/mitsuhiko_table_wide | 10,192 | -0.10% | 22,564 | +0.59% | 0 |  | 316 | -6.51% |
| RenderSink/mitsuhiko_table_wide | 10,031 | +0.15% | 1,267 | +0.80% | 0 |  | 246 | -7.52% |
| RenderTo/mitsuhiko_table_wide | 10,181 | +0.06% | 22,661 | +0.02% | 0 |  | 283 | -11.01% |
| Nested/new_template | 2,350 | 0% | 1,614 | 0% | 0 |  | 24,979 | -1.37% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 12 | +500.00% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | -16.67% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 63 | 0% | 47 | 0% | 0 |  | 1,435 | -0.97% |
| Render/prompt_budget | 4,784 | +0.02% | 543 | 0% | 0 |  | 814 | -1.21% |
| Nested/shared_globals | 307 | 0% | 90 | 0% | 0 |  | 9,368 | -3.24% |
| Load/strings | 132 | 0% | 81 | 0% | 0 |  | 2,849 | -3.68% |
| Render/strings | 413 | -0.24% | 489 | +0.41% | 0 |  | 1,603 | -0.19% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 110 | -19.12% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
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
