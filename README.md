# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (280 so far, latest [42ead1f](https://github.com/jinja2cpp/Jinja2Cpp/commit/42ead1fefea93d684a0bde456f6ee18dd32d7b4e) on 2026-11-29). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,614 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,846 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,904 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,344 | 0% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,153 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 496,404 | -0.02% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,065 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 273,852 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,113 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,253,020 | 0% |  | 882 | 0% |  | 26,072 | 0% | +9.51% |
| [Load/dict_ops](#loaddict_ops) | 32,231 | 0% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,314 | 0% | -57.69% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,468 | 0% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 414,629 | 0% | -54.24% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,285 | 0% | -75.48% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,047 | 0% | -71.75% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,871 | 0% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,198 | 0% | -69.24% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,656 | 0% | -78.60% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 170,805 | 0% | -84.08% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,213 | 0% | -59.64% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,059 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,410 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,937 | 0% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,422 | 0% |  | 153 | 0% |  | 6,128 | 0% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,922 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,106 | -0.01% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,476 | 0% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,607 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,325 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,197,549 | 0% |  | 674 | 0% |  | 46,336 | 0% | +14.74% |
| [Load/inheritance](#loadinheritance) | 21,565 | 0% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 130,342 | 0% | -82.57% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,645 | 0% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,311 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,243 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,290 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,718 | 0% | -83.33% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,320 | 0% | -72.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,607 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,873 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,837 | 0% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 647,991 | 0% | -74.72% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,816,979 | 0% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 730,334 | 0% | -64.94% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,018 | 0% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,130,106 | 0% | -58.48% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,059,880 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,129,663 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,495 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,476,136 | 0% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,301,913 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,475,404 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 458,520 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 950 | 0% | -86.02% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 654 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 751 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,478 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,325,281 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,633 | +0.01% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,311 | 0% | -76.25% | 29 | 0% | -87.05% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,535 | 0% | -72.04% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,698 | 0% | -77.57% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,631 | 0% | -81.49% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,337 | 0% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,436 | 0% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 96 | -1.03% | 67 | -2.90% | 0 |  | 2,123 | +0.76% |
| Render/big_int_radix | 364,046 | -0.02% | 350,972 | 0% | 0 |  | 5,059 | +16.14% |
| Load/chat_llama | 807 | +1.00% | 779 | -0.26% | 0 |  | 8,329 | -0.60% |
| Render/chat_llama | 1,214 | -1.22% | 535 | -1.47% | 0 |  | 4,854 | -2.02% |
| Load/chat_mistral | 1,160 | +1.22% | 1,116 | +0.27% | 0 |  | 9,598 | -0.59% |
| Render/chat_mistral | 2,009 | -0.25% | 626 | -1.88% | 0 |  | 11,973 | +1.61% |
| Load/chat_qwen | 552 | +2.79% | 649 | 0% | 0 |  | 5,102 | -0.02% |
| Render/chat_qwen | 1,106 | +0.45% | 434 | -0.91% | 0 |  | 4,045 | +0.12% |
| Load/config_file | 203 | +2.53% | 178 | -2.73% | 0 |  | 2,998 | -0.13% |
| Render/config_file | 6,622 | -1.98% | 1,711 | +1.00% | 0 |  | 46,226 | -1.47% |
| Load/dict_ops | 36 | -2.70% | 24 | -22.58% | 0 |  | 1,477 | 0% |
| Render/dict_ops | 711 | -1.80% | 398 | -0.75% | 0 |  | 796 | +1.66% |
| Load/expressions | 34 | +3.03% | 27 | -20.59% | 0 |  | 1,417 | +1.36% |
| Render/expressions | 3 | 0% | 2 | 0% | 0 |  | 312 | +10.25% |
| Load/filters | 97 | +12.79% | 55 | 0% | 0 |  | 1,797 | -1.05% |
| Render/filters | 27 | +42.11% | 7 | +75.00% | 0 |  | 716 | +0.28% |
| Load/for_filter_if | 13 | -7.14% | 6 | -14.29% | 0 |  | 1,127 | -0.79% |
| Render/for_filter_if | 1,700 | -0.23% | 88 | -4.35% | 0 |  | 185 | -3.14% |
| Load/for_loop_vars | 20 | +17.65% | 16 | 0% | 0 |  | 1,190 | +2.23% |
| Render/for_loop_vars | 7 | 0% | 1 | 0% | 0 |  | 147 | -1.34% |
| Load/for_range | 5 | +25.00% | 7 | 0% | 0 |  | 786 | +2.21% |
| Render/for_range | 2 | 0% | 0 |  | 0 |  | 124 | -22.01% |
| Load/hf_deepseek_v31 | 976 | -0.10% | 984 | -0.40% | 0 |  | 7,198 | +0.32% |
| Render/hf_deepseek_v31 | 376 | 0% | 87 | 0% | 0 |  | 1,564 | -6.29% |
| Load/hf_gpt_oss | 4,786 | -0.02% | 3,394 | +0.18% | 0 |  | 25,650 | +1.01% |
| Render/hf_gpt_oss | 1,336 | +0.15% | 412 | -3.74% | 0 |  | 5,243 | -0.32% |
| Load/hf_mistral_small | 1,980 | +0.46% | 1,683 | +0.30% | 0 |  | 12,535 | -0.31% |
| Render/hf_mistral_small | 1,033 | -0.10% | 316 | -1.25% | 0 |  | 3,943 | -0.90% |
| Load/hf_qwen3 | 1,534 | +0.20% | 1,312 | -0.08% | 0 |  | 10,289 | -0.30% |
| Render/hf_qwen3 | 706 | -0.42% | 237 | -2.07% | 0 |  | 2,915 | +0.97% |
| Load/html_autoescape | 495 | +1.02% | 550 | -0.18% | 0 |  | 4,693 | +1.25% |
| Render/html_autoescape | 4,266 | -5.58% | 1,647 | -4.47% | 0 |  | 37,581 | -0.60% |
| Load/inheritance | 8 | 0% | 4 | 0% | 0 |  | 724 | +1.40% |
| Render/inheritance | 565 | +0.36% | 107 | +0.94% | 0 |  | 701 | 0% |
| Load/int_arith | 77 | +4.05% | 59 | -1.67% | 0 |  | 2,272 | -3.20% |
| Render/int_arith | 25 | -7.41% | 9 | -25.00% | 0 |  | 760 | -3.55% |
| Module/keep | 6 | 0% | 4 | 0% | 0 |  | 497 | +7.11% |
| Module/keep_written | 1,155 | 0% | 572 | 0% | 0 |  | 813 | +2.78% |
| Load/large_static | 1,918 | -0.05% | 905 | 0% | 0 |  | 296 | +26.50% |
| Render/large_static | 699 | 0% | 571 | 0% | 0 |  | 6 | -53.85% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/large_static | 679 | +0.15% | 574 | 0% | 0 |  | 5 | +25.00% |
| Load/macros | 61 | 0% | 49 | -5.77% | 0 |  | 1,842 | -0.54% |
| Render/macros | 777 | +1.30% | 279 | +3.72% | 0 |  | 1,248 | -56.61% |
| Load/many_tags | 29,233 | +0.98% | 23,012 | +0.82% | 0 |  | 263,265 | +2.04% |
| Render/many_tags | 6,123 | -0.05% | 798 | -0.99% | 0 |  | 129 | +19.44% |
| Load/mitsuhiko_table | 46 | -4.17% | 55 | +5.77% | 0 |  | 948 | +0.85% |
| Render/mitsuhiko_table | 10,069 | -0.03% | 6,141 | -0.02% | 0 |  | 351 | +14.33% |
| RenderSink/mitsuhiko_table | 9,977 | -0.04% | 1,190 | +0.08% | 0 |  | 302 | +26.89% |
| RenderTo/mitsuhiko_table | 10,075 | -0.08% | 6,250 | -0.06% | 0 |  | 340 | +21.86% |
| Load/mitsuhiko_table_wide | 89 | -1.11% | 81 | +2.53% | 0 |  | 1,119 | +3.61% |
| Render/mitsuhiko_table_wide | 10,173 | -0.06% | 22,405 | -0.04% | 0 |  | 353 | +9.97% |
| RenderSink/mitsuhiko_table_wide | 10,048 | -0.12% | 1,244 | -0.96% | 0 |  | 271 | +9.27% |
| RenderTo/mitsuhiko_table_wide | 10,179 | -0.12% | 22,648 | -0.05% | 0 |  | 336 | +10.53% |
| Nested/new_template | 2,288 | +2.97% | 1,631 | -0.73% | 0 |  | 25,400 | +0.41% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 10 | +11.11% |
| Render/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | +20.00% |
| Load/prompt_budget | 56 | +3.70% | 41 | +2.50% | 0 |  | 1,444 | 0% |
| Render/prompt_budget | 4,765 | -0.10% | 540 | -0.55% | 0 |  | 1,010 | +12.72% |
| Nested/shared_globals | 257 | +1.18% | 97 | -6.73% | 0 |  | 9,692 | +0.66% |
| Load/strings | 136 | -0.73% | 84 | 0% | 0 |  | 2,911 | -1.99% |
| Render/strings | 428 | -0.93% | 484 | +0.41% | 0 |  | 2,483 | -11.13% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 140 | +38.61% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 4 | +33.33% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 5 | +25.00% |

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
