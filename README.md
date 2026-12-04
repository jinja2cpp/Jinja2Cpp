# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (283 so far, latest [bea686a](https://github.com/jinja2cpp/Jinja2Cpp/commit/bea686a32ee4a1fb07f0aeb61f406912f401b91c) on 2026-12-05). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,614 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,835 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,904 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,864 | +0.01% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,153 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 496,926 | 0% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,065 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 274,053 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,113 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,254,342 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,231 | 0% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,749 | 0% | -57.62% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,468 | 0% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 414,619 | 0% | -54.24% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,285 | 0% | -75.48% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,048 | +0.05% | -71.75% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,871 | 0% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,665 | 0% | -69.19% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,656 | 0% | -78.60% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 170,794 | 0% | -84.08% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,201 | 0% | -59.66% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,059 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,699 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,937 | 0% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,618 | 0% |  | 153 | 0% |  | 6,128 | 0% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,922 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,348 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,476 | 0% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 118,101 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,325 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,198,590 | +0.01% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,565 | 0% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,781 | 0% | -82.51% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,645 | 0% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,898 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,253 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,300 | +0.01% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,718 | 0% | -83.33% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,309 | 0% | -72.97% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,595 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,812 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,837 | 0% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 648,288 | 0% | -74.71% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,816,979 | 0% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 732,123 | +0.12% | -64.85% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,018 | 0% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,129,981 | 0% | -58.48% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,059,860 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,129,535 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,500 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,476,116 | 0% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,301,892 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,475,384 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 458,332 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 938 | 0% | -86.19% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 641 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 739 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,478 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,478 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,542 | 0% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,311 | 0% | -76.25% | 29 | 0% | -87.05% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,966 | +0.06% | -72.02% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,698 | 0% | -77.57% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,620 | 0% | -81.62% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,326 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,425 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 94 | 0% | 61 | 0% | 0 |  | 2,096 | +3.00% |
| Render/big_int_radix | 364,058 | 0% | 350,909 | 0% | 0 |  | 3,484 | +3.72% |
| Load/chat_llama | 803 | 0% | 779 | 0% | 0 |  | 8,486 | +5.29% |
| Render/chat_llama | 1,186 | 0% | 534 | 0% | 0 |  | 4,312 | +1.55% |
| Load/chat_mistral | 1,158 | 0% | 1,114 | -0.09% | 0 |  | 9,706 | +4.73% |
| Render/chat_mistral | 2,050 | -0.24% | 644 | -0.31% | 0 |  | 11,211 | -1.53% |
| Load/chat_qwen | 552 | 0% | 646 | 0% | 0 |  | 5,202 | +2.79% |
| Render/chat_qwen | 1,079 | 0% | 431 | 0% | 0 |  | 3,701 | -1.96% |
| Load/config_file | 212 | 0% | 190 | 0% | 0 |  | 2,983 | +5.07% |
| Render/config_file | 6,807 | 0% | 1,774 | -0.45% | 0 |  | 45,574 | -3.02% |
| Load/dict_ops | 35 | 0% | 24 | 0% | 0 |  | 1,446 | -0.14% |
| Render/dict_ops | 687 | 0% | 395 | 0% | 0 |  | 765 | -1.54% |
| Load/expressions | 34 | 0% | 31 | 0% | 0 |  | 1,427 | +2.81% |
| Render/expressions | 2 | 0% | 1 | 0% | 0 |  | 285 | -15.93% |
| Load/filters | 95 | 0% | 55 | 0% | 0 |  | 1,812 | +5.23% |
| Render/filters | 32 | 0% | 9 | 0% | 0 |  | 732 | +1.67% |
| Load/for_filter_if | 13 | 0% | 6 | 0% | 0 |  | 1,143 | +2.42% |
| Render/for_filter_if | 1,701 | +0.06% | 84 | -1.18% | 0 |  | 151 | +3.42% |
| Load/for_loop_vars | 17 | 0% | 15 | 0% | 0 |  | 1,192 | +2.41% |
| Render/for_loop_vars | 4 | -42.86% | 1 | 0% | 0 |  | 126 | +34.04% |
| Load/for_range | 5 | 0% | 5 | 0% | 0 |  | 773 | +0.26% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 158 | +17.04% |
| Load/hf_deepseek_v31 | 968 | 0% | 979 | 0% | 0 |  | 7,453 | +6.75% |
| Render/hf_deepseek_v31 | 389 | 0% | 83 | 0% | 0 |  | 1,447 | -4.68% |
| Load/hf_gpt_oss | 4,753 | 0% | 3,388 | 0% | 0 |  | 26,223 | +5.81% |
| Render/hf_gpt_oss | 1,310 | 0% | 417 | 0% | 0 |  | 5,085 | +0.47% |
| Load/hf_mistral_small | 1,962 | 0% | 1,671 | 0% | 0 |  | 12,625 | +3.18% |
| Render/hf_mistral_small | 1,017 | 0% | 318 | 0% | 0 |  | 3,772 | -2.05% |
| Load/hf_qwen3 | 1,531 | 0% | 1,319 | 0% | 0 |  | 10,147 | +2.97% |
| Render/hf_qwen3 | 694 | 0% | 227 | 0% | 0 |  | 2,831 | +0.60% |
| Load/html_autoescape | 475 | -0.21% | 550 | 0% | 0 |  | 4,516 | +3.41% |
| Render/html_autoescape | 4,205 | -2.28% | 1,623 | -1.10% | 0 |  | 37,010 | -0.59% |
| Load/inheritance | 5 | 0% | 4 | 0% | 0 |  | 722 | +4.94% |
| Render/inheritance | 561 | 0% | 104 | -2.80% | 0 |  | 769 | +6.36% |
| Load/int_arith | 75 | 0% | 61 | 0% | 0 |  | 2,348 | +7.66% |
| Render/int_arith | 22 | 0% | 8 | 0% | 0 |  | 739 | -1.34% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 455 | -7.14% |
| Module/keep_written | 1,159 | 0% | 570 | 0% | 0 |  | 793 | +2.59% |
| Load/large_static | 1,919 | 0% | 905 | 0% | 0 |  | 297 | +12.08% |
| Render/large_static | 695 | 0% | 572 | 0% | 0 |  | 3 | 0% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 2 | 0% |
| RenderTo/large_static | 675 | 0% | 582 | 0% | 0 |  | 2 | -33.33% |
| Load/macros | 63 | 0% | 50 | 0% | 0 |  | 1,870 | +2.80% |
| Render/macros | 758 | 0% | 262 | 0% | 0 |  | 2,851 | +280.13% |
| Load/many_tags | 29,035 | 0% | 23,017 | 0% | 0 |  | 265,832 | +4.46% |
| Render/many_tags | 6,117 | 0% | 802 | 0% | 0 |  | 88 | -15.38% |
| Load/mitsuhiko_table | 44 | 0% | 54 | 0% | 0 |  | 952 | +2.92% |
| Render/mitsuhiko_table | 10,062 | 0% | 6,352 | 0% | 0 |  | 339 | +3.67% |
| RenderSink/mitsuhiko_table | 9,954 | 0% | 1,186 | 0% | 0 |  | 302 | +6.71% |
| RenderTo/mitsuhiko_table | 10,059 | 0% | 6,287 | 0% | 0 |  | 327 | +9.36% |
| Load/mitsuhiko_table_wide | 90 | 0% | 86 | 0% | 0 |  | 1,070 | -3.25% |
| Render/mitsuhiko_table_wide | 10,170 | 0% | 22,408 | 0% | 0 |  | 345 | +6.81% |
| RenderSink/mitsuhiko_table_wide | 10,040 | 0% | 1,246 | 0% | 0 |  | 278 | 0% |
| RenderTo/mitsuhiko_table_wide | 10,175 | 0% | 22,662 | 0% | 0 |  | 329 | +10.40% |
| Nested/new_template | 2,287 | 0% | 1,698 | 0% | 0 |  | 25,435 | +0.64% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 10 | -9.09% |
| Render/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 3 | -40.00% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +50.00% |
| Load/prompt_budget | 66 | 0% | 47 | 0% | 0 |  | 1,458 | +1.39% |
| Render/prompt_budget | 4,761 | +0.02% | 539 | +0.19% | 0 |  | 1,086 | +33.74% |
| Nested/shared_globals | 319 | 0% | 139 | 0% | 0 |  | 9,714 | +0.02% |
| Load/strings | 139 | 0% | 81 | 0% | 0 |  | 2,934 | +1.84% |
| Render/strings | 431 | 0% | 485 | 0% | 0 |  | 1,624 | +1.69% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 153 | +4.08% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 2 | -33.33% |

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
