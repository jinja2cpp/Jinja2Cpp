# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (297 so far, latest [6e62429](https://github.com/jinja2cpp/Jinja2Cpp/commit/6e624298f1ea807260a0df9db35c419afa3cd4d2) on 2026-12-23). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,026 | +0.02% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,204 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,740 | -0.05% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,590 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 385,893 | -0.19% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 482,549 | +0.01% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 260,595 | -0.14% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,530 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,423 | -0.16% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,244,238 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 31,524 | +0.01% | -78.67% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,200 | 0% | -57.99% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,573 | -0.23% | -78.86% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,797 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,257 | +0.18% | -75.49% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,951 | 0% | -71.86% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 27,951 | -0.35% | -79.35% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,514 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,812 | -0.20% | -79.07% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,964 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,610 | -0.13% | -77.75% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,267 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 386,131 | +0.13% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,799 | +0.04% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,529,920 | +0.14% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 167,997 | 0% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 590,303 | -0.14% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 139,753 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,360 | -0.13% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,487 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,619 | -0.20% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,196,963 | -0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,249 | +0.10% | -81.38% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,594 | 0% | -82.67% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 64,709 | +0.07% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 755,557 | +0.05% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,156 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,198 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,445 | -0.04% | -83.36% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,196 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,575 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,430 | -0.08% | -76.56% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,522 | 0% | -75.05% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,812,157 | +0.08% | -80.05% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 725,573 | 0% | -65.17% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,220 | -0.16% | -81.39% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,009,506 | 0% | -59.46% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,937,515 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,009,043 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,717 | -0.13% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,355,641 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,179,610 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,355,168 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 451,076 | -0.02% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,962 | +0.27% | -69.39% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 940 | 0% | -86.16% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 642 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 741 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,093 | -0.13% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,320 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 162,510 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,650 | +0.12% | -76.48% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 546,163 | +0.04% | -73.96% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,700 | +0.12% | -77.56% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,607 | 0% | -81.77% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,312 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,412 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 96 | +1.05% | 65 | +10.17% | 0 |  | 2,027 | -0.05% |
| Render/big_int_radix | 364,055 | 0% | 350,912 | 0% | 0 |  | 3,822 | +7.54% |
| Load/chat_llama | 773 | -2.89% | 774 | -1.40% | 0 |  | 8,326 | -3.83% |
| Render/chat_llama | 1,214 | 0% | 538 | 0% | 0 |  | 4,505 | -0.04% |
| Load/chat_mistral | 1,142 | -1.72% | 1,096 | -2.75% | 0 |  | 9,679 | -3.25% |
| Render/chat_mistral | 1,971 | +0.10% | 601 | -0.17% | 0 |  | 10,525 | -1.37% |
| Load/chat_qwen | 552 | -2.65% | 661 | -0.45% | 0 |  | 4,968 | -6.19% |
| Render/chat_qwen | 1,086 | 0% | 411 | 0% | 0 |  | 3,755 | -3.30% |
| Load/config_file | 209 | +0.97% | 204 | +9.68% | 0 |  | 2,805 | -3.28% |
| Render/config_file | 6,233 | -0.26% | 1,654 | -0.78% | 0 |  | 44,632 | -0.35% |
| Load/dict_ops | 35 | -14.63% | 28 | -3.45% | 0 |  | 1,362 | -1.94% |
| Render/dict_ops | 665 | 0% | 411 | 0% | 0 |  | 805 | +4.01% |
| Load/expressions | 32 | +6.67% | 30 | -9.09% | 0 |  | 1,359 | +2.18% |
| Render/expressions | 12 | 0% | 10 | 0% | 0 |  | 306 | +16.35% |
| Load/filters | 95 | -1.04% | 56 | +16.67% | 0 |  | 1,724 | +7.28% |
| Render/filters | 16 | 0% | 4 | 0% | 0 |  | 693 | -4.15% |
| Load/for_filter_if | 16 | +60.00% | 14 | +366.67% | 0 |  | 1,071 | -0.09% |
| Render/for_filter_if | 1,703 | 0% | 82 | -1.20% | 0 |  | 126 | +20.00% |
| Load/for_loop_vars | 22 | +10.00% | 18 | +38.46% | 0 |  | 1,180 | +4.24% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 127 | +10.43% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 764 | -1.16% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 126 | +22.33% |
| Load/hf_deepseek_v31 | 998 | +2.36% | 993 | +1.33% | 0 |  | 7,761 | +2.65% |
| Render/hf_deepseek_v31 | 360 | 0% | 83 | 0% | 0 |  | 1,414 | +6.88% |
| Load/hf_gpt_oss | 4,766 | -0.77% | 3,431 | -0.17% | 0 |  | 25,794 | -2.98% |
| Render/hf_gpt_oss | 1,284 | 0% | 412 | 0% | 1 | 0% | 4,925 | +0.20% |
| Load/hf_mistral_small | 1,967 | +0.61% | 1,672 | -1.94% | 0 |  | 12,521 | -3.91% |
| Render/hf_mistral_small | 998 | 0% | 314 | 0% | 0 |  | 3,767 | -2.86% |
| Load/hf_qwen3 | 1,478 | -2.38% | 1,273 | -0.39% | 0 |  | 10,128 | -3.37% |
| Render/hf_qwen3 | 702 | 0% | 234 | 0% | 0 |  | 2,736 | -0.44% |
| Load/html_autoescape | 476 | -1.86% | 531 | -2.57% | 0 |  | 4,344 | +1.57% |
| Render/html_autoescape | 5,881 | +2.44% | 1,944 | -2.02% | 0 |  | 38,300 | +3.07% |
| Load/inheritance | 6 | +200.00% | 3 | 0% | 0 |  | 666 | -4.45% |
| Render/inheritance | 562 | 0% | 100 | 0% | 0 |  | 721 | +3.30% |
| Load/int_arith | 74 | +2.78% | 71 | +4.41% | 0 |  | 2,320 | +3.20% |
| Render/int_arith | 15 | 0% | 7 | 0% | 0 |  | 768 | +0.79% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 482 | +1.90% |
| Module/keep_written | 1,152 | 0% | 562 | 0% | 0 |  | 766 | -1.16% |
| Load/large_static | 1,919 | -0.05% | 908 | +0.33% | 0 |  | 274 | +6.61% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/large_static | 676 | 0% | 570 | 0% | 0 |  | 4 | +33.33% |
| Load/macros | 58 | +7.41% | 60 | +22.45% | 0 |  | 1,814 | +0.22% |
| Render/macros | 758 | 0% | 242 | 0% | 0 |  | 2,234 | -31.93% |
| Load/many_tags | 28,766 | -2.69% | 22,816 | -0.32% | 0 |  | 254,532 | -6.41% |
| Render/many_tags | 6,130 | 0% | 791 | 0% | 0 |  | 75 | -13.79% |
| Load/mitsuhiko_table | 27 | -18.18% | 41 | -18.00% | 0 |  | 840 | -6.25% |
| Render/mitsuhiko_table | 10,029 | 0% | 6,346 | 0% | 0 |  | 319 | +9.25% |
| RenderSink/mitsuhiko_table | 9,982 | 0% | 1,201 | 0% | 0 |  | 277 | +5.73% |
| RenderTo/mitsuhiko_table | 10,061 | 0% | 6,286 | 0% | 0 |  | 305 | +10.11% |
| Load/mitsuhiko_table_wide | 76 | -10.59% | 71 | -6.58% | 0 |  | 989 | +1.23% |
| Render/mitsuhiko_table_wide | 10,192 | 0% | 22,570 | 0% | 0 |  | 364 | +26.83% |
| RenderSink/mitsuhiko_table_wide | 10,032 | 0% | 1,274 | 0% | 0 |  | 280 | +23.89% |
| RenderTo/mitsuhiko_table_wide | 10,186 | 0% | 22,667 | 0% | 0 |  | 337 | +21.66% |
| Nested/new_template | 2,376 | +0.85% | 1,641 | +1.23% | 0 |  | 24,805 | -2.22% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | 0% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| Load/prompt_budget | 57 | -3.39% | 37 | -7.50% | 0 |  | 1,420 | -0.49% |
| Render/prompt_budget | 4,831 | 0% | 539 | 0% | 0 |  | 823 | -25.05% |
| Nested/shared_globals | 267 | 0% | 101 | 0% | 0 |  | 9,578 | -0.26% |
| Load/strings | 134 | +1.52% | 84 | +12.00% | 0 |  | 2,935 | -0.37% |
| Render/strings | 420 | 0% | 489 | 0% | 0 |  | 1,594 | -0.50% |
| Load/substitute | 1 | 0% | 4 | 0% | 0 |  | 140 | -5.41% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 5 | +66.67% |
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
