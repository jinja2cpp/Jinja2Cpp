# Benchmark trend

Instruction and allocation counts per iteration on master, one record per commit (287 so far, latest [8a80d25](https://github.com/jinja2cpp/Jinja2Cpp/commit/8a80d25537481e4ceb5a2f25276252fcfbb106f3) on 2026-12-18). Written by the `trend` job of `.github/workflows/benchmark.yml` with `bench/trend.py`; the data is `history.jsonl`.

Memory is the bytes a loaded template keeps for `Load/*` and the peak heap use of one render for `Render/*`; vs first compares with the first record that has it.

| Benchmark | Instructions | vs previous | vs first | Allocations | vs previous | vs first | Memory | vs previous | vs first |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| [Load/big_int_radix](#loadbig_int_radix) | 43,592 | 0% |  | 14 | 0% |  | 2,688 | 0% | 0% |
| [Render/big_int_radix](#renderbig_int_radix) | 146,579,983 | 0% |  | 123 | 0% |  | 1,540,760 | 0% | -39.13% |
| [Load/chat_llama](#loadchat_llama) | 338,909 | 0% |  | 54 | 0% |  | 18,536 | 0% | -52.57% |
| [Render/chat_llama](#renderchat_llama) | 291,954 | +0.01% |  | 224 | 0% |  | 11,624 | 0% | -19.05% |
| [Load/chat_mistral](#loadchat_mistral) | 390,126 | 0% |  | 52 | 0% |  | 21,024 | 0% | -52.91% |
| [Render/chat_mistral](#renderchat_mistral) | 497,052 | +0.01% |  | 392 | 0% |  | 9,912 | 0% | -24.95% |
| [Load/chat_qwen](#loadchat_qwen) | 264,126 | 0% |  | 43 | 0% |  | 14,472 | 0% | -47.04% |
| [Render/chat_qwen](#renderchat_qwen) | 274,152 | 0% |  | 211 | 0% |  | 8,280 | 0% | -2.63% |
| [Load/config_file](#loadconfig_file) | 95,093 | 0% |  | 24 | 0% |  | 5,520 | 0% | -47.73% |
| [Render/config_file](#renderconfig_file) | 1,253,641 | 0% |  | 882 | 0% |  | 26,088 | 0% | +9.58% |
| [Load/dict_ops](#loaddict_ops) | 32,228 | 0% | -78.19% | 8 | 0% | -93.89% | 2,216 | 0% | -47.93% |
| [Render/dict_ops](#renderdict_ops) | 293,061 | 0% | -57.58% | 112 | 0% | -75.11% | 24,440 | 0% | -29.56% |
| [Load/expressions](#loadexpressions) | 44,465 | 0% | -78.43% | 15 | 0% | -89.73% | 2,752 | 0% | -55.15% |
| [Render/expressions](#renderexpressions) | 416,039 | 0% | -54.09% | 3 | 0% | -90.00% | 2,440 | 0% | -31.15% |
| [Load/filters](#loadfilters) | 67,193 | 0% | -75.52% | 26 | 0% | -88.60% | 3,856 | 0% | -66.22% |
| [Render/filters](#renderfilters) | 25,068 | 0% | -71.73% | 22 | 0% | -70.27% | 816 | 0% | -83.39% |
| [Load/for_filter_if](#loadfor_filter_if) | 28,871 | 0% | -78.68% | 6 | 0% | -95.12% | 1,928 | 0% | -44.08% |
| [Render/for_filter_if](#renderfor_filter_if) | 266,825 | 0% | -69.17% | 4 | 0% | -98.23% | 16,560 | 0% | +354.95% |
| [Load/for_loop_vars](#loadfor_loop_vars) | 38,663 | 0% | -78.60% | 9 | 0% | -94.27% | 2,392 | 0% | -47.08% |
| [Render/for_loop_vars](#renderfor_loop_vars) | 171,408 | 0% | -84.02% | 2 | 0% | -99.62% | 1,568 | 0% | -43.35% |
| [Load/for_range](#loadfor_range) | 12,717 | 0% | -77.56% | 6 | 0% | -89.29% | 1,128 | 0% | -43.60% |
| [Render/for_range](#renderfor_range) | 37,205 | 0% | -59.65% | 3 | 0% | -88.89% | 408 | 0% | -73.02% |
| [Load/hf_deepseek_v31](#loadhf_deepseek_v31) | 388,038 | 0% |  | 54 | 0% |  | 22,064 | 0% | +1.14% |
| [Render/hf_deepseek_v31](#renderhf_deepseek_v31) | 90,704 | 0% |  | 42 | 0% |  | 2,472 | 0% | -0.32% |
| [Load/hf_gpt_oss](#loadhf_gpt_oss) | 1,539,949 | 0% |  | 282 | 0% |  | 75,224 | 0% | +1.35% |
| [Render/hf_gpt_oss](#renderhf_gpt_oss) | 171,566 | 0% |  | 153 | 0% |  | 6,128 | 0% | +24.15% |
| [Load/hf_mistral_small](#loadhf_mistral_small) | 596,870 | 0% |  | 87 | 0% |  | 33,168 | 0% | +0.70% |
| [Render/hf_mistral_small](#renderhf_mistral_small) | 141,359 | 0% |  | 97 | 0% |  | 6,176 | 0% | +0.65% |
| [Load/hf_qwen3](#loadhf_qwen3) | 485,547 | 0% |  | 81 | 0% |  | 25,744 | 0% | +1.04% |
| [Render/hf_qwen3](#renderhf_qwen3) | 118,108 | 0% |  | 99 | 0% |  | 3,224 | 0% | -0.74% |
| [Load/html_autoescape](#loadhtml_autoescape) | 190,313 | 0% |  | 42 | 0% |  | 12,728 | 0% | -48.43% |
| [Render/html_autoescape](#renderhtml_autoescape) | 1,198,128 | 0% |  | 674 | 0% |  | 46,352 | 0% | +14.78% |
| [Load/inheritance](#loadinheritance) | 21,565 | 0% | -81.10% | 6 | 0% | -94.39% | 1,368 | 0% | -52.37% |
| [Render/inheritance](#renderinheritance) | 131,108 | +0.01% | -82.47% | 18 | 0% | -97.11% | 6,736 | 0% | +11.97% |
| [Load/int_arith](#loadint_arith) | 65,645 | 0% |  | 19 | 0% |  | 3,896 | 0% | +1.04% |
| [Render/int_arith](#renderint_arith) | 825,930 | 0% |  | 12 | 0% |  | 3,320 | 0% | +0.97% |
| [Module/keep](#modulekeep) | 7,239 | 0% |  | 6 | 0% |  |  |  |  |
| [Module/keep_written](#modulekeep_written) | 29,286 | 0% |  | 10 | 0% |  |  |  |  |
| [Load/large_static](#loadlarge_static) | 147,718 | 0% | -83.33% | 13 | 0% | -97.05% | 43,128 | 0% | -19.21% |
| [Render/large_static](#renderlarge_static) | 20,515 | 0% | -72.70% | 1 | 0% | -94.44% | 36,552 | 0% | -1.83% |
| [RenderSink/large_static](#rendersinklarge_static) | 12,650 | -0.01% |  | 0 |  |  | 0 |  |  |
| [RenderTo/large_static](#rendertolarge_static) | 20,018 | 0% |  | 0 |  |  | 0 |  |  |
| [Load/macros](#loadmacros) | 54,837 | 0% | -75.94% | 25 | 0% | -86.56% | 4,504 | 0% | -27.54% |
| [Render/macros](#rendermacros) | 646,287 | 0% | -74.78% | 308 | 0% | -88.71% | 20,608 | 0% | +40.00% |
| [Load/many_tags](#loadmany_tags) | 8,813,379 | 0% | -80.04% | 950 | 0% | -97.23% | 438,136 | 0% | -58.48% |
| [Render/many_tags](#rendermany_tags) | 733,076 | 0% | -64.81% | 2 | 0% | -90.48% | 5,648 | 0% | -10.52% |
| [Load/mitsuhiko_table](#loadmitsuhiko_table) | 45,018 | 0% | -81.05% | 18 | 0% | -90.22% | 3,416 | 0% | -43.67% |
| [Render/mitsuhiko_table](#rendermitsuhiko_table) | 5,135,710 | 0% | -58.44% | 33 | 0% | -99.19% | 381,536 | 0% | +9.95% |
| [RenderSink/mitsuhiko_table](#rendersinkmitsuhiko_table) | 5,062,836 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table](#rendertomitsuhiko_table) | 5,135,266 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Load/mitsuhiko_table_wide](#loadmitsuhiko_table_wide) | 52,500 | 0% |  | 34 | 0% |  | 5,744 | 0% | -30.49% |
| [Render/mitsuhiko_table_wide](#rendermitsuhiko_table_wide) | 5,481,823 | 0% |  | 33 | 0% |  | 1,414,928 | 0% | +2.46% |
| [RenderSink/mitsuhiko_table_wide](#rendersinkmitsuhiko_table_wide) | 5,304,862 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [RenderTo/mitsuhiko_table_wide](#rendertomitsuhiko_table_wide) | 5,481,107 | 0% |  | 32 | 0% |  | 37,064 | 0% | +28.59% |
| [Nested/new_template](#nestednew_template) | 458,128 | 0% |  | 323 | 0% |  |  |  |  |
| [Load/plain_text](#loadplain_text) | 2,954 | 0% | -69.47% | 3 | 0% | -83.33% | 680 | 0% | -39.29% |
| [Render/plain_text](#renderplain_text) | 944 | -0.11% | -86.10% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/plain_text](#rendersinkplain_text) | 646 | -0.15% |  | 0 |  |  | 0 |  |  |
| [RenderTo/plain_text](#rendertoplain_text) | 745 | -0.13% |  | 0 |  |  | 0 |  |  |
| [Load/prompt_budget](#loadprompt_budget) | 34,425 | 0% |  | 17 | 0% |  | 2,248 | 0% | +1.08% |
| [Render/prompt_budget](#renderprompt_budget) | 1,326,452 | 0% |  | 76 | 0% |  | 36,640 | 0% | +0.62% |
| [Nested/shared_globals](#nestedshared_globals) | 163,368 | -0.01% |  | 160 | 0% |  |  |  |  |
| [Load/strings](#loadstrings) | 69,015 | 0% | -76.35% | 28 | 0% | -87.50% | 4,384 | 0% | -51.50% |
| [Render/strings](#renderstrings) | 586,701 | 0% | -72.03% | 344 | 0% | -83.73% | 9,168 | 0% | -48.86% |
| [Load/substitute](#loadsubstitute) | 6,698 | 0% | -77.57% | 5 | 0% | -86.49% | 840 | 0% | -44.74% |
| [Render/substitute](#rendersubstitute) | 1,629 | -0.06% | -81.52% | 1 | 0% | -91.67% | 40 | 0% | -94.44% |
| [RenderSink/substitute](#rendersinksubstitute) | 1,334 | -0.07% |  | 0 |  |  | 0 |  |  |
| [RenderTo/substitute](#rendertosubstitute) | 1,434 | -0.07% |  | 0 |  |  | 0 |  |  |

## Cache misses

Misses per iteration in callgrind's cache model (`count.py --cache-sim`: 32 KB 8-way L1, 8 MB 16-way last level, no prefetcher); reported, not gated.

| Benchmark | D1 read misses | vs previous | D1 write misses | vs previous | LL data read misses | vs previous | I1 misses | vs previous |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Load/big_int_radix | 92 | 0% | 61 | 0% | 0 |  | 2,060 | -2.55% |
| Render/big_int_radix | 363,939 | -0.01% | 350,971 | +0.01% | 0 |  | 4,305 | +8.58% |
| Load/chat_llama | 794 | 0% | 775 | 0% | 0 |  | 8,316 | -4.17% |
| Render/chat_llama | 1,189 | +0.17% | 532 | -0.56% | 0 |  | 4,242 | -7.74% |
| Load/chat_mistral | 1,158 | 0% | 1,109 | -0.09% | 0 |  | 9,530 | -5.32% |
| Render/chat_mistral | 2,026 | -0.73% | 634 | -1.71% | 0 |  | 11,563 | -3.93% |
| Load/chat_qwen | 553 | 0% | 647 | 0% | 0 |  | 5,299 | -4.56% |
| Render/chat_qwen | 1,098 | +1.39% | 437 | +1.16% | 0 |  | 3,641 | -1.78% |
| Load/config_file | 211 | -0.47% | 189 | -0.53% | 0 |  | 2,981 | -1.81% |
| Render/config_file | 6,649 | +0.05% | 1,800 | +2.04% | 0 |  | 46,044 | +0.57% |
| Load/dict_ops | 40 | 0% | 27 | 0% | 0 |  | 1,449 | 0% |
| Render/dict_ops | 692 | +0.14% | 396 | -0.25% | 0 |  | 807 | +2.93% |
| Load/expressions | 30 | 0% | 30 | 0% | 0 |  | 1,409 | +0.07% |
| Render/expressions | 6 | 0% | 5 | +25.00% | 0 |  | 260 | -14.47% |
| Load/filters | 93 | 0% | 52 | 0% | 0 |  | 1,779 | -11.05% |
| Render/filters | 30 | 0% | 8 | -11.11% | 0 |  | 732 | +2.09% |
| Load/for_filter_if | 5 | 0% | 3 | 0% | 0 |  | 1,192 | +2.14% |
| Render/for_filter_if | 1,705 | +0.12% | 81 | -3.57% | 0 |  | 132 | +33.33% |
| Load/for_loop_vars | 16 | 0% | 13 | 0% | 0 |  | 1,228 | +0.24% |
| Render/for_loop_vars | 3 | 0% | 1 | 0% | 0 |  | 100 | -15.25% |
| Load/for_range | 2 | 0% | 5 | 0% | 0 |  | 776 | -1.02% |
| Render/for_range | 1 | 0% | 0 |  | 0 |  | 120 | +13.21% |
| Load/hf_deepseek_v31 | 961 | 0% | 977 | 0% | 0 |  | 6,969 | -11.27% |
| Render/hf_deepseek_v31 | 393 | +0.51% | 84 | +1.20% | 0 |  | 1,593 | +1.72% |
| Load/hf_gpt_oss | 4,750 | 0% | 3,372 | 0% | 0 |  | 25,777 | -4.33% |
| Render/hf_gpt_oss | 1,326 | -0.15% | 413 | -1.67% | 0 |  | 5,189 | -0.97% |
| Load/hf_mistral_small | 1,934 | 0% | 1,653 | 0% | 0 |  | 12,287 | -5.83% |
| Render/hf_mistral_small | 1,014 | +0.20% | 320 | -0.31% | 0 |  | 3,994 | +2.36% |
| Load/hf_qwen3 | 1,527 | 0% | 1,312 | 0% | 0 |  | 10,338 | -3.16% |
| Render/hf_qwen3 | 695 | +0.29% | 232 | +3.57% | 0 |  | 2,847 | -0.84% |
| Load/html_autoescape | 464 | +0.22% | 547 | +0.18% | 0 |  | 4,733 | +0.49% |
| Render/html_autoescape | 4,127 | -0.70% | 1,651 | -1.61% | 0 |  | 38,692 | +8.33% |
| Load/inheritance | 2 | 0% | 3 | 0% | 0 |  | 736 | -0.81% |
| Render/inheritance | 563 | +0.18% | 101 | -5.61% | 0 |  | 742 | -17.28% |
| Load/int_arith | 73 | 0% | 65 | 0% | 0 |  | 2,335 | +4.10% |
| Render/int_arith | 18 | -5.26% | 9 | 0% | 0 |  | 796 | -54.04% |
| Module/keep | 3 | 0% | 3 | 0% | 0 |  | 479 | -1.64% |
| Module/keep_written | 1,157 | 0% | 572 | 0% | 0 |  | 757 | -0.53% |
| Load/large_static | 1,917 | 0% | 905 | 0% | 0 |  | 289 | +4.33% |
| Render/large_static | 696 | +0.14% | 571 | -0.17% | 0 |  | 3 | -25.00% |
| RenderSink/large_static | 1 | 0% | 0 |  | 0 |  | 2 | +100.00% |
| RenderTo/large_static | 676 | +0.15% | 581 | -0.17% | 0 |  | 3 | 0% |
| Load/macros | 59 | 0% | 51 | 0% | 0 |  | 1,907 | +0.95% |
| Render/macros | 760 | -0.26% | 283 | -0.70% | 0 |  | 1,114 | +54.29% |
| Load/many_tags | 28,476 | 0% | 22,896 | 0% | 0 |  | 269,122 | +2.00% |
| Render/many_tags | 6,103 | 0% | 802 | 0% | 0 |  | 92 | +41.54% |
| Load/mitsuhiko_table | 36 | 0% | 53 | 0% | 0 |  | 947 | -1.46% |
| Render/mitsuhiko_table | 10,066 | -0.02% | 6,346 | -0.27% | 0 |  | 318 | -0.62% |
| RenderSink/mitsuhiko_table | 9,952 | -0.04% | 1,182 | +0.17% | 0 |  | 289 | +19.42% |
| RenderTo/mitsuhiko_table | 10,064 | 0% | 6,285 | -0.03% | 0 |  | 313 | +7.93% |
| Load/mitsuhiko_table_wide | 84 | 0% | 80 | 0% | 0 |  | 1,125 | -1.57% |
| Render/mitsuhiko_table_wide | 10,178 | -0.03% | 22,413 | -0.04% | 0 |  | 319 | +0.31% |
| RenderSink/mitsuhiko_table_wide | 10,048 | -0.02% | 1,247 | +0.32% | 0 |  | 284 | +16.87% |
| RenderTo/mitsuhiko_table_wide | 10,187 | -0.02% | 22,660 | -0.02% | 0 |  | 311 | +4.01% |
| Nested/new_template | 2,304 | +1.36% | 1,675 | -1.93% | 0 |  | 25,684 | +0.88% |
| Load/plain_text | 0 |  | 1 | 0% | 0 |  | 3 | -72.73% |
| Render/plain_text | 1 | 0% | 1 | 0% | 0 |  | 5 | 0% |
| RenderSink/plain_text | 1 | 0% | 0 |  | 0 |  | 3 | 0% |
| RenderTo/plain_text | 1 | 0% | 0 |  | 0 |  | 5 | 0% |
| Load/prompt_budget | 66 | 0% | 42 | 0% | 0 |  | 1,430 | -4.41% |
| Render/prompt_budget | 4,789 | +0.08% | 540 | -0.18% | 0 |  | 801 | -2.32% |
| Nested/shared_globals | 380 | -3.55% | 143 | -6.54% | 0 |  | 9,859 | +2.22% |
| Load/strings | 128 | 0% | 72 | 0% | 0 |  | 2,915 | -2.74% |
| Render/strings | 433 | 0% | 486 | 0% | 0 |  | 1,634 | -36.05% |
| Load/substitute | 1 | 0% | 3 | 0% | 0 |  | 153 | +7.75% |
| Render/substitute | 1 | 0% | 1 | 0% | 0 |  | 3 | -25.00% |
| RenderSink/substitute | 1 | 0% | 0 |  | 0 |  | 2 | 0% |
| RenderTo/substitute | 1 | 0% | 0 |  | 0 |  | 3 | 0% |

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
