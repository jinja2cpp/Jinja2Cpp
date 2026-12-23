# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (296 so far, latest [271e171](https://github.com/jinja2cpp/Jinja2Cpp/commit/271e1710b96fb04e40db96664226bbba120396e1) on 2026-12-23). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,016 | -0.02% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,204 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 335,892 | +0.01% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,590 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 386,640 | 0% |  | 52 | 0% |  | 20,992 | 0% | -52.98% |
| [Render/chat_mistral](#renderchat_mistral) | 482,521 | 0% |  | 356 | 0% |  | 9,928 | 0% | -24.83% |
| [Load/chat_qwen](#loadchat_qwen) | 260,964 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 272,530 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 93,576 | +0.01% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,244,238 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 31,520 | 0% | -78.67% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 290,200 | 0% | -57.99% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 43,673 | 0% | -78.81% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 408,797 | 0% | -54.89% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,135 | -0.06% | -75.54% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 24,951 | 0% | -71.86% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,049 | 0% | -79.28% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 265,514 | 0% | -69.32% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 37,888 | 0% | -79.03% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 167,964 | 0% | -84.34% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,626 | 0% | -77.73% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 36,267 | 0% | -60.67% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 385,634 | 0% |  | 54 | 0% |  | 21,936 | 0% | +0.55% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 84,767 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,527,846 | 0% |  | 282 | 0% |  | 75,144 | 0% | +1.24% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 167,998 | 0% |  | 149 | 0% |  | 6,064 | 0% | +22.85% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 591,159 | 0% |  | 87 | 0% |  | 33,152 | 0% | +0.66% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 139,747 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 480,984 | 0% |  | 81 | 0% |  | 25,680 | 0% | +0.78% |
| [Render/hf_qwen3](#renderhf_qwen3) | 116,482 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 186,987 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,058 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,228 | 0% | -81.40% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 129,594 | 0% | -82.67% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 64,662 | 0% |  | 19 | 0% |  | 3,880 | 0% | +0.62% |
| [Render/int_arith](#renderint_arith) | 755,157 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,156 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,198 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,511 | 0% | -83.35% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,012 | 0% | -73.37% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,196 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,575 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 53,473 | 0% | -76.54% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 639,522 | 0% | -75.05% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,805,452 | +0.02% | -80.06% | 950 | 0% | -97.23% | 438,184 | 0% | -58.47% |
| [Render/many_tags](#rendermany_tags) | 725,573 | 0% | -65.17% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 44,293 | 0% | -81.36% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,009,506 | 0% | -59.46% | 27 | 0% | -99.33% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 4,937,515 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,009,043 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 51,786 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,355,641 | 0% |  | 27 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,179,610 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,355,168 | 0% |  | 26 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 451,186 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 940 | 0% | -86.16% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 642 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 741 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,136 | -0.02% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,329,320 | +0.25% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 162,510 | +0.01% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 68,570 | -0.01% | -76.50% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 545,947 | 0% | -73.97% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,692 | 0% | -77.59% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,607 | 0% | -81.77% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,312 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,412 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 95 | -5.00% | 59 | +3.51% | 0 |  | 2,028 | +0.55% |
| Render/big_int_radix | 364,055 | +0.01% | 350,912 | -0.01% | 0 |  | 3,554 | -6.67% |
| Load/chat_llama | 796 | -0.62% | 785 | -0.13% | 0 |  | 8,658 | +3.00% |
| Render/chat_llama | 1,214 | +0.25% | 538 | -1.10% | 0 |  | 4,507 | +3.04% |
| Load/chat_mistral | 1,162 | -0.77% | 1,127 | +0.18% | 0 |  | 10,004 | +1.89% |
| Render/chat_mistral | 1,969 | +0.10% | 602 | -1.79% | 0 |  | 10,671 | +2.32% |
| Load/chat_qwen | 567 | -0.18% | 664 | +0.61% | 0 |  | 5,296 | +1.59% |
| Render/chat_qwen | 1,086 | -1.36% | 411 | -1.44% | 0 |  | 3,883 | +7.38% |
| Load/config_file | 207 | -5.91% | 186 | -3.63% | 0 |  | 2,900 | +0.35% |
| Render/config_file | 6,249 | -0.67% | 1,667 | +1.83% | 0 |  | 44,791 | +2.87% |
| Load/dict_ops | 41 | -6.82% | 29 | +7.41% | 0 |  | 1,389 | -0.07% |
| Render/dict_ops | 665 | 0% | 411 | +0.24% | 0 |  | 774 | +3.20% |
| Load/expressions | 30 | -14.29% | 33 | +6.45% | 0 |  | 1,330 | -2.85% |
| Render/expressions | 12 | -20.00% | 10 | -9.09% | 0 |  | 263 | -10.85% |
| Load/filters | 96 | -5.88% | 48 | -4.00% | 0 |  | 1,607 | -2.96% |
| Render/filters | 16 | -15.79% | 4 | -20.00% | 0 |  | 723 | -0.69% |
| Load/for_filter_if | 10 | +100.00% | 3 | 0% | 0 |  | 1,072 | -3.07% |
| Render/for_filter_if | 1,703 | +0.18% | 83 | -1.19% | 0 |  | 105 | -13.93% |
| Load/for_loop_vars | 20 | +11.11% | 13 | 0% | 0 |  | 1,132 | -2.92% |
| Render/for_loop_vars | 4 | 0% | 1 | 0% | 0 |  | 115 | +11.65% |
| Load/for_range | 2 | -33.33% | 5 | -28.57% | 0 |  | 773 | +0.26% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 103 | -2.83% |
| Load/hf_deepseek_v31 | 975 | +0.41% | 980 | +0.41% | 0 |  | 7,561 | +1.16% |
| Render/hf_deepseek_v31 | 360 | +2.56% | 83 | +3.75% | 0 |  | 1,323 | -4.48% |
| Load/hf_gpt_oss | 4,803 | -0.58% | 3,437 | -0.12% | 0 |  | 26,586 | -0.54% |
| Render/hf_gpt_oss | 1,284 | -0.39% | 412 | +0.24% | 1 | 0% | 4,915 | +1.19% |
| Load/hf_mistral_small | 1,955 | 0% | 1,705 | -0.23% | 0 |  | 13,030 | +2.36% |
| Render/hf_mistral_small | 998 | -0.20% | 314 | +0.32% | 0 |  | 3,878 | -0.21% |
| Load/hf_qwen3 | 1,514 | +0.93% | 1,278 | -0.62% | 0 |  | 10,481 | +1.81% |
| Render/hf_qwen3 | 702 | +1.59% | 234 | -0.85% | 0 |  | 2,748 | +0.26% |
| Load/html_autoescape | 485 | +1.04% | 545 | +0.55% | 0 |  | 4,277 | -3.02% |
| Render/html_autoescape | 5,741 | -0.64% | 1,984 | +3.44% | 0 |  | 37,160 | -0.19% |
| Load/inheritance | 2 | -60.00% | 3 | 0% | 0 |  | 697 | -0.85% |
| Render/inheritance | 562 | +0.54% | 100 | -0.99% | 0 |  | 698 | -1.27% |
| Load/int_arith | 72 | +2.86% | 68 | -1.45% | 0 |  | 2,248 | -0.57% |
| Render/int_arith | 15 | -11.76% | 7 | -41.67% | 0 |  | 762 | +1.87% |
| Module/keep | 3 | -40.00% | 3 | 0% | 0 |  | 473 | +9.74% |
| Module/keep_written | 1,152 | 0% | 562 | 0% | 0 |  | 775 | +1.84% |
| Load/large_static | 1,920 | +0.10% | 905 | 0% | 0 |  | 257 | +8.44% |
| Render/large_static | 695 | 0% | 571 | 0% | 0 |  | 5 | 0% |
| RenderSink/large_static | 1 | -50.00% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/large_static | 676 | 0% | 570 | 0% | 0 |  | 3 | -40.00% |
| Load/macros | 54 | -11.48% | 49 | -10.91% | 0 |  | 1,810 | -1.63% |
| Render/macros | 758 | +0.13% | 242 | -1.22% | 0 |  | 3,282 | +254.43% |
| Load/many_tags | 29,560 | -1.15% | 22,889 | -0.71% | 0 |  | 271,951 | +1.02% |
| Render/many_tags | 6,130 | -0.03% | 791 | +0.76% | 0 |  | 87 | +31.82% |
| Load/mitsuhiko_table | 33 | -5.71% | 50 | 0% | 0 |  | 896 | -0.88% |
| Render/mitsuhiko_table | 10,029 | -0.04% | 6,346 | +0.06% | 0 |  | 292 | 0% |
| RenderSink/mitsuhiko_table | 9,982 | -0.06% | 1,201 | +0.17% | 0 |  | 262 | -8.39% |
| RenderTo/mitsuhiko_table | 10,061 | -0.09% | 6,286 | +0.03% | 0 |  | 277 | -1.07% |
| Load/mitsuhiko_table_wide | 85 | +1.19% | 76 | -8.43% | 0 |  | 977 | -4.59% |
| Render/mitsuhiko_table_wide | 10,192 | 0% | 22,570 | +0.03% | 0 |  | 287 | -8.01% |
| RenderSink/mitsuhiko_table_wide | 10,032 | +0.01% | 1,274 | +0.55% | 0 |  | 226 | -14.07% |
| RenderTo/mitsuhiko_table_wide | 10,186 | +0.05% | 22,667 | +0.03% | 0 |  | 277 | -7.67% |
| Nested/new_template | 2,356 | -0.76% | 1,621 | +1.06% | 0 |  | 25,367 | +2.06% |
| Load/plain_text | 0 |  | 2 | 0% | 0 |  | 2 | -77.78% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 7 | +40.00% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| Load/prompt_budget | 59 | -3.28% | 40 | -11.11% | 0 |  | 1,427 | +0.14% |
| Render/prompt_budget | 4,831 | +1.00% | 539 | -0.74% | 0 |  | 1,098 | +33.41% |
| Nested/shared_globals | 267 | -13.03% | 101 | +12.22% | 0 |  | 9,603 | +0.45% |
| Load/strings | 132 | -3.65% | 75 | -2.60% | 0 |  | 2,946 | +0.10% |
| Render/strings | 420 | +1.69% | 489 | 0% | 0 |  | 1,602 | +0.63% |
| Load/substitute | 1 | 0% | 4 | +33.33% | 0 |  | 148 | +45.10% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 3 | -40.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 3 | -40.00% |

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
