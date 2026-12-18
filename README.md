# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (286 so far, latest [c2370d4](https://github.com/jinja2cpp/Jinja2Cpp/commit/c2370d453a6b825381cb3a026c85c259a2624fac) on 2026-12-18). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,592 | -0.03% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,984 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,909 | +0.02% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,935 | +0.03% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,126 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 497,027 | +0.02% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,126 | +0.03% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 274,153 | +0.03% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,093 | -0.01% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,253,698 | +0.09% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,228 | 0% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 293,062 | +0.11% | -57.58% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,465 | 0% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 416,040 | +0.44% | -54.09% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,193 | -0.08% | -75.52% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,069 | +0.08% | -71.73% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,871 | 0% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,826 | +0.06% | -69.17% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,663 | +0.02% | -78.60% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 171,409 | +0.36% | -84.02% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,206 | +0.56% | -59.65% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,038 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,706 | +0.01% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,949 | 0% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,568 | +0.02% |  | 153 | 0% |  | 6,128 | 0% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,870 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,358 | +0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,547 | +0.02% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 118,107 | +0.02% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,313 | +0.01% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,198,131 | +0.04% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,565 | 0% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 131,093 | +0.21% | -82.47% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,645 | +0.01% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 825,931 | +0.17% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,239 | +0.06% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,286 | +0.01% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,718 | 0% | -83.33% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,516 | +1.02% | -72.69% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,651 | +0.44% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 20,019 | +1.04% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,837 | 0% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 646,288 | +0.17% | -74.78% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,813,379 | -0.02% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 733,077 | +0.13% | -64.81% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,018 | 0% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,135,711 | +0.45% | -58.44% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,062,837 | +0.40% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,135,267 | +0.45% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,500 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,481,824 | +0.42% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,304,863 | +0.38% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,481,108 | +0.42% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 458,139 | +0.04% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 945 | +0.75% | -86.09% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 647 | +0.94% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 746 | +0.95% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,425 | -0.07% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,485 | +0.01% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,379 | +0.10% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,015 | -0.05% | -76.35% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,696 | +0.02% | -72.03% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,698 | 0% | -77.57% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,630 | +0.62% | -81.51% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,335 | +0.68% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,435 | +0.70% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 92 | -1.08% | 61 | -1.61% | 0 |  | 2,114 | +1.73% |
| Render/big_int_radix | 363,959 | -0.01% | 350,929 | 0% | 0 |  | 3,965 | -13.09% |
| Load/chat_llama | 794 | -0.38% | 775 | +0.13% | 0 |  | 8,678 | +2.72% |
| Render/chat_llama | 1,187 | 0% | 535 | -0.19% | 0 |  | 4,598 | -4.68% |
| Load/chat_mistral | 1,158 | -0.52% | 1,110 | 0% | 0 |  | 10,066 | +3.71% |
| Render/chat_mistral | 2,041 | +0.59% | 645 | +0.62% | 0 |  | 12,036 | -1.90% |
| Load/chat_qwen | 553 | -0.72% | 647 | 0% | 0 |  | 5,552 | +4.52% |
| Render/chat_qwen | 1,083 | +0.56% | 432 | +0.23% | 0 |  | 3,707 | -2.88% |
| Load/config_file | 212 | -0.47% | 190 | -1.04% | 0 |  | 3,036 | +1.47% |
| Render/config_file | 6,646 | -0.70% | 1,764 | -0.51% | 0 |  | 45,781 | -0.78% |
| Load/dict_ops | 40 | +11.11% | 27 | +17.39% | 0 |  | 1,449 | -0.62% |
| Render/dict_ops | 691 | +0.14% | 397 | -0.25% | 0 |  | 784 | -1.88% |
| Load/expressions | 30 | -6.25% | 30 | 0% | 0 |  | 1,408 | +4.61% |
| Render/expressions | 6 | 0% | 4 | 0% | 0 |  | 304 | +1.00% |
| Load/filters | 93 | -1.06% | 52 | -5.45% | 0 |  | 2,000 | +5.54% |
| Render/filters | 30 | 0% | 9 | 0% | 0 |  | 717 | -0.14% |
| Load/for_filter_if | 5 | -44.44% | 3 | 0% | 0 |  | 1,167 | +3.46% |
| Render/for_filter_if | 1,703 | +0.06% | 84 | 0% | 0 |  | 99 | -7.48% |
| Load/for_loop_vars | 16 | -5.88% | 13 | 0% | 0 |  | 1,225 | +5.24% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 118 | +5.36% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 784 | +0.64% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 106 | -38.73% |
| Load/hf_deepseek_v31 | 961 | -0.52% | 977 | -0.10% | 0 |  | 7,854 | +9.30% |
| Render/hf_deepseek_v31 | 391 | 0% | 83 | 0% | 0 |  | 1,566 | +0.45% |
| Load/hf_gpt_oss | 4,750 | -0.04% | 3,372 | -0.09% | 0 |  | 26,945 | +4.29% |
| Render/hf_gpt_oss | 1,328 | +0.15% | 420 | +0.24% | 0 |  | 5,240 | +0.58% |
| Load/hf_mistral_small | 1,934 | -0.46% | 1,653 | -0.12% | 0 |  | 13,047 | +3.88% |
| Render/hf_mistral_small | 1,012 | +0.30% | 321 | 0% | 0 |  | 3,902 | -0.89% |
| Load/hf_qwen3 | 1,527 | +0.26% | 1,312 | 0% | 0 |  | 10,675 | +4.18% |
| Render/hf_qwen3 | 693 | +0.73% | 224 | -0.44% | 0 |  | 2,871 | -0.03% |
| Load/html_autoescape | 463 | +0.22% | 546 | 0% | 0 |  | 4,710 | +8.80% |
| Render/html_autoescape | 4,156 | +0.10% | 1,678 | +0.30% | 0 |  | 35,717 | -7.43% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 742 | +0.68% |
| Render/inheritance | 562 | 0% | 107 | -0.93% | 0 |  | 897 | +18.34% |
| Load/int_arith | 73 | 0% | 65 | +1.56% | 0 |  | 2,243 | +1.36% |
| Render/int_arith | 19 | 0% | 9 | 0% | 0 |  | 1,732 | +126.41% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 487 | -1.22% |
| Module/keep_written | 1,157 | -0.09% | 572 | +0.18% | 0 |  | 761 | -5.23% |
| Load/large_static | 1,917 | 0% | 905 | 0% | 0 |  | 277 | -12.06% |
| Render/large_static | 695 | 0% | 572 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 1 | -50.00% |
| RenderTo/large_static | 675 | 0% | 582 | 0% | 0 |  | 3 | -40.00% |
| Load/macros | 59 | -6.35% | 51 | 0% | 0 |  | 1,889 | +3.06% |
| Render/macros | 762 | -0.13% | 285 | 0% | 0 |  | 722 | -48.43% |
| Load/many_tags | 28,476 | +0.16% | 22,896 | +0.18% | 0 |  | 263,839 | +0.83% |
| Render/many_tags | 6,103 | +0.16% | 802 | +0.25% | 0 |  | 65 | -38.68% |
| Load/mitsuhiko_table | 36 | 0% | 53 | 0% | 0 |  | 961 | +1.26% |
| Render/mitsuhiko_table | 10,068 | 0% | 6,363 | 0% | 0 |  | 320 | -2.14% |
| RenderSink/mitsuhiko_table | 9,956 | 0% | 1,180 | -0.08% | 0 |  | 242 | -8.33% |
| RenderTo/mitsuhiko_table | 10,064 | 0% | 6,287 | -0.03% | 0 |  | 290 | -8.81% |
| Load/mitsuhiko_table_wide | 84 | -2.33% | 80 | +1.27% | 0 |  | 1,143 | +2.88% |
| Render/mitsuhiko_table_wide | 10,181 | 0% | 22,423 | +0.04% | 0 |  | 318 | -3.64% |
| RenderSink/mitsuhiko_table_wide | 10,050 | 0% | 1,243 | -0.08% | 0 |  | 243 | -6.90% |
| RenderTo/mitsuhiko_table_wide | 10,189 | 0% | 22,665 | 0% | 0 |  | 299 | -4.47% |
| Nested/new_template | 2,273 | -0.70% | 1,708 | +0.83% | 0 |  | 25,460 | -0.48% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 11 | 0% |
| Render/plain_text | 1 | 0% | 1 |  | 0 |  | 5 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 66 | +4.76% | 42 | +5.00% | 0 |  | 1,496 | +1.56% |
| Render/prompt_budget | 4,785 | 0% | 541 | 0% | 0 |  | 820 | 0% |
| Nested/shared_globals | 394 | +0.77% | 153 | +1.32% | 0 |  | 9,645 | -1.25% |
| Load/strings | 128 | -3.76% | 72 | -5.26% | 0 |  | 2,997 | -1.45% |
| Render/strings | 433 | +0.93% | 486 | +0.41% | 0 |  | 2,555 | +58.01% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 142 | -27.92% |
| Render/substitute | 1 | 0% | 1 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 3 | -25.00% |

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
