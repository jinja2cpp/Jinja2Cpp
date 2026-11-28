# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (278 so far, latest [04b0723](https://github.com/jinja2cpp/Jinja2Cpp/commit/04b07237e2944672ebd6884337ebd14ba6f8e173) on 2026-11-28). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,609 | +0.03% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,846 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,857 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,378 | -0.02% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,095 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 496,250 | -0.03% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,030 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 273,904 | -0.01% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,097 | +0.01% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,250,942 | -0.05% |  | 882 | 0% |  | 26,008 | 0% | +9.24% |
| [Load/dict_ops](#loaddict_ops) | 32,226 | +0.03% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 292,314 | -0.01% | -57.69% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,464 | +0.02% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 414,629 | -0.01% | -54.24% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,277 | +0.02% | -75.49% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,047 | -0.05% | -71.75% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,868 | +0.04% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,198 | -0.01% | -69.24% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,651 | +0.03% | -78.61% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 170,805 | -0.01% | -84.08% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | +0.09% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,213 | -0.06% | -59.64% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 387,998 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,418 | -0.05% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,783 | 0% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,293 | +0.03% |  | 153 | 0% |  | 6,128 | +1.32% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,864 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,134 | 0% |  | 97 | 0% |  | 6,176 | -0.26% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,408 | 0% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 117,639 | -0.03% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,275 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,196,521 | +0.02% |  | 674 | 0% |  | 46,272 | 0% | +14.58% |
| [Load/inheritance](#loadinheritance) | 21,566 | +0.05% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 137,218 | -0.01% | -81.65% | 35 | 0% | -94.37% | 8,168 | 0% | +35.77% |
| [Load/int_arith](#loadint_arith) | 65,636 | +0.02% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 824,313 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,228 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,276 | +0.01% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,768 | +0.01% | -83.32% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,320 | -0.10% | -72.96% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,607 | -0.18% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 19,873 | -0.11% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,835 | +0.02% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 644,590 | 0% | -74.85% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,814,284 | 0% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 730,931 | +0.04% | -64.91% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,011 | +0.02% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,130,058 | 0% | -58.48% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,059,832 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,129,615 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,488 | +0.02% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,476,088 | 0% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,301,865 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,475,356 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 455,208 | -0.03% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | +0.37% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 950 | -2.16% | -86.02% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 654 | -3.26% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 751 | -2.72% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,474 | +0.03% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,325,433 | +0.02% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 160,523 | -0.16% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,307 | +0.01% | -76.25% | 29 | 0% | -87.05% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,539 | +0.01% | -72.04% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,694 | +0.16% | -77.58% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,631 | -1.27% | -81.49% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,337 | -1.76% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,436 | -1.44% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 105 | +25.00% | 63 | +12.50% | 0 |  | 2,024 | -2.83% |
| Render/big_int_radix | 364,206 | +0.04% | 350,961 | +0.01% | 0 |  | 4,043 | -15.31% |
| Load/chat_llama | 799 | +2.70% | 784 | +1.42% | 0 |  | 8,069 | +1.46% |
| Render/chat_llama | 1,212 | +0.33% | 548 | +0.18% | 0 |  | 4,429 | +1.98% |
| Load/chat_mistral | 1,158 | +1.94% | 1,104 | -0.36% | 0 |  | 9,376 | +3.59% |
| Render/chat_mistral | 1,995 | +1.37% | 635 | -0.16% | 0 |  | 10,498 | -0.75% |
| Load/chat_qwen | 546 | +1.87% | 652 | +0.15% | 0 |  | 5,151 | +4.89% |
| Render/chat_qwen | 1,076 | -1.91% | 420 | -1.18% | 0 |  | 3,662 | -1.53% |
| Load/config_file | 209 | -0.95% | 192 | +1.05% | 0 |  | 2,890 | +1.08% |
| Render/config_file | 6,330 | +5.39% | 1,666 | +2.59% | 0 |  | 44,220 | -3.67% |
| Load/dict_ops | 33 | -2.94% | 25 | 0% | 0 |  | 1,392 | -1.69% |
| Render/dict_ops | 726 | +1.82% | 401 | +1.01% | 0 |  | 793 | +3.26% |
| Load/expressions | 32 | +6.67% | 31 | +10.71% | 0 |  | 1,344 | -1.10% |
| Render/expressions | 7 | -12.50% | 3 | -25.00% | 0 |  | 292 | -5.81% |
| Load/filters | 81 | +8.00% | 50 | -1.96% | 0 |  | 1,754 | +2.51% |
| Render/filters | 12 | -36.84% | 3 | -50.00% | 0 |  | 693 | -5.33% |
| Load/for_filter_if | 18 | +50.00% | 7 | +75.00% | 0 |  | 1,085 | -1.63% |
| Render/for_filter_if | 1,701 | -0.12% | 89 | -4.30% | 0 |  | 121 | -3.20% |
| Load/for_loop_vars | 20 | -28.57% | 16 | -11.11% | 0 |  | 1,152 | +0.52% |
| Render/for_loop_vars | 3 | -40.00% | 1 |  | 0 |  | 101 | -19.84% |
| Load/for_range | 7 | +16.67% | 7 | +16.67% | 0 |  | 792 | 0% |
| Render/for_range | 1 | 0% | 0 | -100.00% | 0 |  | 165 | +8.55% |
| Load/hf_deepseek_v31 | 986 | +2.07% | 988 | +0.51% | 0 |  | 7,103 | +2.88% |
| Render/hf_deepseek_v31 | 371 | -1.85% | 83 | -7.78% | 0 |  | 1,443 | +3.29% |
| Load/hf_gpt_oss | 4,816 | +0.84% | 3,391 | -0.18% | 0 |  | 25,670 | +5.00% |
| Render/hf_gpt_oss | 1,335 | +1.29% | 434 | +1.64% | 0 |  | 5,048 | +0.44% |
| Load/hf_mistral_small | 1,980 | +3.34% | 1,675 | +0.90% | 0 |  | 12,223 | +2.21% |
| Render/hf_mistral_small | 1,024 | +1.69% | 321 | -2.73% | 0 |  | 3,743 | -1.16% |
| Load/hf_qwen3 | 1,553 | +2.04% | 1,312 | +0.15% | 0 |  | 10,213 | +4.64% |
| Render/hf_qwen3 | 708 | +0.43% | 236 | +2.16% | 0 |  | 2,730 | -0.87% |
| Load/html_autoescape | 492 | +5.35% | 551 | +1.29% | 0 |  | 4,233 | -4.10% |
| Render/html_autoescape | 4,969 | -3.48% | 1,820 | +5.32% | 0 |  | 36,052 | -8.10% |
| Load/inheritance | 10 | +400.00% | 4 | +33.33% | 0 |  | 734 | +1.38% |
| Render/inheritance | 591 | -1.17% | 112 | -8.20% | 0 |  | 1,019 | -2.39% |
| Load/int_arith | 82 | +24.24% | 64 | +1.59% | 0 |  | 2,182 | -2.81% |
| Render/int_arith | 32 | +6.67% | 11 | -8.33% | 0 |  | 755 | -2.33% |
| Module/keep | 3 | +50.00% | 2 | 0% | 0 |  | 497 | +2.69% |
| Module/keep_written | 1,151 | -0.09% | 578 | -0.17% | 0 |  | 783 | +1.16% |
| Load/large_static | 1,921 | +0.16% | 905 | 0% | 0 |  | 272 | -10.53% |
| Render/large_static | 698 | -0.29% | 571 | 0% | 0 |  | 4 | -20.00% |
| RenderSink/large_static | 2 | +100.00% | 0 |  | 0 |  | 2 | -33.33% |
| RenderTo/large_static | 677 | -0.29% | 574 | 0% | 0 |  | 4 | 0% |
| Load/macros | 65 | +10.17% | 47 | +4.44% | 0 |  | 1,795 | -0.77% |
| Render/macros | 770 | +0.79% | 275 | +1.48% | 0 |  | 623 | -47.47% |
| Load/many_tags | 29,676 | +1.97% | 22,860 | +0.33% | 0 |  | 248,097 | +3.91% |
| Render/many_tags | 6,121 | +0.46% | 807 | +0.50% | 0 |  | 74 | -11.90% |
| Load/mitsuhiko_table | 46 | +27.78% | 48 | -2.04% | 0 |  | 911 | +1.33% |
| Render/mitsuhiko_table | 10,046 | +0.04% | 6,133 | -0.24% | 0 |  | 347 | +5.47% |
| RenderSink/mitsuhiko_table | 9,957 | +0.02% | 1,190 | -0.08% | 0 |  | 307 | +16.73% |
| RenderTo/mitsuhiko_table | 10,055 | +0.12% | 6,245 | -0.06% | 0 |  | 333 | +8.12% |
| Load/mitsuhiko_table_wide | 92 | +3.37% | 84 | +13.51% | 0 |  | 1,102 | +3.77% |
| Render/mitsuhiko_table_wide | 10,157 | -0.13% | 22,412 | -0.05% | 0 |  | 366 | +9.58% |
| RenderSink/mitsuhiko_table_wide | 10,032 | -0.06% | 1,251 | +0.08% | 0 |  | 294 | +11.36% |
| RenderTo/mitsuhiko_table_wide | 10,149 | -0.10% | 22,666 | +0.01% | 0 |  | 345 | +10.22% |
| Nested/new_template | 2,242 | -1.58% | 1,774 | +5.28% | 0 |  | 24,597 | -0.57% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 41 | +272.73% |
| Render/plain_text | 1 | 0% | 0 |  | 0 |  | 6 | -14.29% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | -16.67% |
| Load/prompt_budget | 61 | -4.69% | 40 | -9.09% | 0 |  | 1,440 | +1.19% |
| Render/prompt_budget | 4,774 | -0.31% | 538 | -1.28% | 0 |  | 798 | -18.07% |
| Nested/shared_globals | 335 | +25.47% | 142 | +24.56% | 0 |  | 9,328 | -0.02% |
| Load/strings | 137 | +6.20% | 78 | 0% | 0 |  | 2,925 | +0.86% |
| Render/strings | 433 | -0.23% | 484 | +0.21% | 0 |  | 1,611 | -30.68% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 165 | -2.94% |
| Render/substitute | 1 | 0% | 0 |  | 0 |  | 4 | 0% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 3 | -25.00% |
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
