# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (277 so far, latest [7171afd](https://github.com/jinja2cpp/Jinja2Cpp/commit/7171afd11f01516921df6b356780b4e6e1790392) on 2026-11-28). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,598 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,787 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,846 | -0.01% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,440 | +0.07% |  | 224 | 0% |  | 11,624 | +0.14% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,084 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 496,410 | +0.22% |  | 392 | 0% |  | 9,912 | +0.98% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,019 | -0.01% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 273,945 | -0.11% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,086 | -0.01% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,251,525 | -0.25% |  | 882 | 0% |  | 26,008 | +0.06% | +9.24% |
| [Load/dict_ops](#loaddict_ops) | 32,215 | 0% | -78.20% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,335 | -0.31% | -57.68% | 112 | 0% | -75.11% | 24,440 | +0.07% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,453 | 0% | -78.44% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 414,652 | 0% | -54.24% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,266 | +0.01% | -75.49% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,060 | -0.19% | -71.74% | 22 | 0% | -70.27% | 816 | +4.08% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,857 | 0% | -78.69% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,219 | -0.36% | -69.24% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,640 | 0% | -78.61% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 170,826 | 0% | -84.08% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,706 | 0% | -77.58% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,234 | 0% | -59.62% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,987 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,462 | -0.01% |  | 42 | 0% |  | 2,472 | +0.65% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,772 | +0.06% |  | 282 | 0% |  | 75,224 | +0.04% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,242 | +0.34% |  | 153 | 0% |  | 6,048 | +0.80% | +22.53% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,853 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,134 | +0.49% |  | 97 | 0% |  | 6,192 | +1.04% | +0.91% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,397 | -0.01% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,675 | +0.10% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,272 | -0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,196,279 | -0.12% |  | 674 | 0% |  | 46,272 | 0% | +14.58% |
| [Load/inheritance](#loadinheritance) | 21,555 | 0% | -81.11% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 137,236 | -0.22% | -81.65% | 35 | 0% | -94.37% | 8,168 | 0% | +35.77% |
| [Load/int_arith](#loadint_arith) | 65,625 | 0% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,334 | -0.15% |  | 12 | 0% |  | 3,320 | +0.97% | +0.97% |
| [Module/keep](#modulekeep) | 7,228 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,274 | +0.09% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,757 | 0% | -83.32% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,341 | 0% | -72.93% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,630 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,894 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,824 | 0% | -75.95% | 25 | 0% | -86.56% | 4,504 | +0.36% | -27.54% |
| [Render/macros](#rendermacros) | 644,611 | -0.09% | -74.85% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,814,273 | 0% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 730,652 | -0.25% | -64.92% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,000 | 0% | -81.06% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,130,072 | +0.02% | -58.48% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,059,849 | +0.02% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,129,629 | +0.02% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,477 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,476,102 | +0.01% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,301,881 | +0.02% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,475,370 | +0.02% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 455,350 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,943 | 0% | -69.58% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 971 | 0% | -85.71% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 676 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 772 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,463 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,325,159 | -0.03% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 160,774 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,303 | 0% | -76.25% | 29 | 0% | -87.05% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,454 | -0.15% | -72.04% | 344 | 0% | -83.73% | 9,168 | +0.53% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,683 | 0% | -77.62% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,652 | 0% | -81.26% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,361 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,457 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 84 | -12.50% | 56 | -3.45% | 0 |  | 2,083 | +3.68% |
| Render/big_int_radix | 364,050 | -0.02% | 350,913 | 0% | 0 |  | 4,774 | -0.02% |
| Load/chat_llama | 778 | -0.26% | 773 | +0.13% | 0 |  | 7,953 | -0.06% |
| Render/chat_llama | 1,208 | -0.08% | 547 | +1.67% | 0 |  | 4,343 | -1.94% |
| Load/chat_mistral | 1,136 | +0.71% | 1,108 | +0.09% | 0 |  | 9,051 | +0.44% |
| Render/chat_mistral | 1,968 | -2.14% | 636 | -1.85% | 0 |  | 10,577 | -3.51% |
| Load/chat_qwen | 536 | +1.71% | 651 | +0.62% | 0 |  | 4,911 | +1.97% |
| Render/chat_qwen | 1,097 | -2.14% | 425 | -2.75% | 0 |  | 3,719 | +2.31% |
| Load/config_file | 211 | +1.44% | 190 | -1.55% | 0 |  | 2,859 | +2.47% |
| Render/config_file | 6,006 | -6.40% | 1,624 | -3.73% | 0 |  | 45,903 | -1.88% |
| Load/dict_ops | 34 | -20.93% | 25 | -16.67% | 0 |  | 1,416 | +0.64% |
| Render/dict_ops | 713 | +0.14% | 397 | +0.76% | 0 |  | 768 | -3.15% |
| Load/expressions | 30 | -3.23% | 28 | -15.15% | 0 |  | 1,359 | -0.22% |
| Render/expressions | 8 | +14.29% | 4 | +33.33% | 0 |  | 310 | -11.43% |
| Load/filters | 75 | -9.64% | 51 | -10.53% | 0 |  | 1,711 | +1.66% |
| Render/filters | 19 | -34.48% | 6 | -33.33% | 0 |  | 732 | +6.09% |
| Load/for_filter_if | 12 | 0% | 4 | 0% | 0 |  | 1,103 | +3.76% |
| Render/for_filter_if | 1,703 | -0.06% | 93 | 0% | 0 |  | 125 | -6.02% |
| Load/for_loop_vars | 28 | +21.74% | 18 | +5.88% | 0 |  | 1,146 | -0.52% |
| Render/for_loop_vars | 5 | -28.57% | 0 | -100.00% | 0 |  | 126 | +2.44% |
| Load/for_range | 6 | +200.00% | 6 | +50.00% | 0 |  | 792 | +3.26% |
| Render/for_range | 1 | -75.00% | 1 | 0% | 0 |  | 152 | -10.06% |
| Load/hf_deepseek_v31 | 966 | 0% | 983 | +0.41% | 0 |  | 6,904 | +2.15% |
| Render/hf_deepseek_v31 | 378 | -4.55% | 90 | +1.12% | 0 |  | 1,397 | -2.38% |
| Load/hf_gpt_oss | 4,776 | +1.14% | 3,397 | -0.29% | 0 |  | 24,448 | +4.34% |
| Render/hf_gpt_oss | 1,318 | +1.23% | 427 | -1.16% | 0 |  | 5,026 | +0.78% |
| Load/hf_mistral_small | 1,916 | +0.74% | 1,660 | +0.36% | 0 |  | 11,959 | +1.42% |
| Render/hf_mistral_small | 1,007 | +1.41% | 330 | +1.54% | 0 |  | 3,787 | +0.93% |
| Load/hf_qwen3 | 1,522 | +1.53% | 1,310 | +0.77% | 0 |  | 9,760 | +1.77% |
| Render/hf_qwen3 | 705 | -3.42% | 231 | -1.28% | 0 |  | 2,754 | -0.61% |
| Load/html_autoescape | 467 | +1.52% | 544 | +0.93% | 0 |  | 4,414 | +6.80% |
| Render/html_autoescape | 5,148 | -0.92% | 1,728 | -0.40% | 0 |  | 39,231 | +3.69% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 724 | +0.42% |
| Render/inheritance | 598 | +1.36% | 122 | +5.17% | 0 |  | 1,044 | -0.57% |
| Load/int_arith | 66 | -5.71% | 63 | 0% | 0 |  | 2,245 | +4.13% |
| Render/int_arith | 30 | +11.11% | 12 | +20.00% | 0 |  | 773 | +4.04% |
| Module/keep | 2 | -60.00% | 2 | -33.33% | 0 |  | 484 | +1.26% |
| Module/keep_written | 1,152 | +0.35% | 579 | +0.52% | 0 |  | 774 | -1.40% |
| Load/large_static | 1,918 | -0.16% | 905 | 0% | 0 |  | 304 | +11.36% |
| Render/large_static | 700 | 0% | 571 | 0% | 0 |  | 5 | +25.00% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 3 | +50.00% |
| RenderTo/large_static | 679 | 0% | 574 | 0% | 0 |  | 4 | 0% |
| Load/macros | 59 | -3.28% | 45 | -16.67% | 0 |  | 1,809 | +0.39% |
| Render/macros | 764 | +1.06% | 271 | +9.72% | 0 |  | 1,186 | +92.85% |
| Load/many_tags | 29,102 | +2.67% | 22,785 | +0.53% | 0 |  | 238,756 | -4.22% |
| Render/many_tags | 6,093 | -0.51% | 803 | -0.50% | 0 |  | 84 | +5.00% |
| Load/mitsuhiko_table | 36 | -7.69% | 49 | +4.26% | 0 |  | 899 | -2.71% |
| Render/mitsuhiko_table | 10,042 | -0.18% | 6,148 | -3.10% | 0 |  | 329 | +11.53% |
| RenderSink/mitsuhiko_table | 9,955 | -0.01% | 1,191 | -0.08% | 0 |  | 263 | +17.94% |
| RenderTo/mitsuhiko_table | 10,043 | -0.17% | 6,249 | -0.75% | 0 |  | 308 | +12.00% |
| Load/mitsuhiko_table_wide | 89 | +5.95% | 74 | -1.33% | 0 |  | 1,062 | -10.53% |
| Render/mitsuhiko_table_wide | 10,170 | +0.18% | 22,424 | -0.61% | 0 |  | 334 | +6.37% |
| RenderSink/mitsuhiko_table_wide | 10,038 | +0.27% | 1,250 | +0.64% | 0 |  | 264 | +8.64% |
| RenderTo/mitsuhiko_table_wide | 10,159 | +0.16% | 22,664 | 0% | 0 |  | 313 | +12.59% |
| Nested/new_template | 2,278 | -4.73% | 1,685 | +1.14% | 0 |  | 24,739 | -0.76% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 11 | +175.00% |
| Render/plain_text | 1 | 0% | 0 |  | 0 |  | 7 | -12.50% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | -14.29% |
| Load/prompt_budget | 64 | +4.92% | 44 | -4.35% | 0 |  | 1,423 | +0.42% |
| Render/prompt_budget | 4,789 | +0.25% | 545 | -0.37% | 0 |  | 974 | +3.62% |
| Nested/shared_globals | 267 | -9.49% | 114 | -19.15% | 0 |  | 9,330 | -0.50% |
| Load/strings | 129 | -4.44% | 78 | -4.88% | 0 |  | 2,900 | +0.45% |
| Render/strings | 434 | +1.40% | 483 | +0.63% | 0 |  | 2,324 | +45.07% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 170 | +33.86% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |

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
