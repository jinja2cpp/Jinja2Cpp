---
status: open
priority: low
area: perf
depends: []
touches: [src/generic_adapters.h, src/internal_value.h, src/python_format.cpp, src/filters.cpp]
---
# Win back the list-walk, `%d` and list-copy costs the week's parity work added

**Problem.** Found by the 2026-11-30 perf scout (`/mnt/project-files/perf-track/2026-11-30-scout.md`).
From 5e3c63f (2026-11-23) to 42ead1f (= master 1095a70's engine) on the CI trend:
`Render/hf_gpt_oss` +1.29%, `Render/strings` +0.94%, `Render/chat_mistral` +0.71%,
`Render/dict_ops` +0.56%, every step under the bar. Callgrind of 784eab1 against 1095a70, per
render, finds four parity changes behind them, each cheap to undo without changing behaviour:

1. **Every list walk pays the set's size check** (0561, c111887e, train #1013).
   `IndexedListAccessorImpl<T>::Enumerator` now overrides `MoveNext` for every `T`, and the
   `if constexpr (HasCheckStep<T>)` body is empty for all but the engine's set; the override is an
   out-of-line frame on each step. `Enumerator::MoveNext` +2,400 / +2,616 / +3,138 against the old
   `IndexedEnumeratorImpl::MoveNext` -1,800 / -1,962 / -2,532 (chat_mistral / strings / dict_ops),
   and `GetCurrent` +560 / +756. Override `MoveNext` only in an enumerator for adapters that have
   `CheckStep` (a derived class picked by the trait), so plain lists keep the old frame.
2. **`%d` goes through an out-of-line `Formatter::ConvertInteger`** (0582, 062b6666, train #1027,
   host numbers in `%`). `Render/strings` (`'%s:%d' | format(w, loop.index)`): `ConvertInteger`
   +4,320 against `Formatter::Directive` -864, net +3,456 a render (+0.6% of the row; CI #1027
   +0.63%). Keep the plain-int case inline in `Directive` and call out only for host numbers.
3. **`ListRef::ToAdapter` builds an adapter and copies it** (0582, 062b6666). The copy
   constructor clones a generator, so `ToAdapter` constructs a shared adapter and then copies it,
   two owner reference counts and two constructions for every list: +1,073 a render on
   chat_mistral, +259 on hf_gpt_oss. Construct directly unless the accessor is a generator.
4. **`dictsort` changed shape with no change to its source** (translation-unit drift in
   src/filters.cpp, which 0582 grew with host `abs`/`round`; dict_ops steps #1013 +0.86%, accepted,
   #1024 +0.55%). GCC now inlines the sort into `DictSort::Filter` (self +38,135, the merge-sort
   frames -33,000) and a `vector::_M_range_insert` frame appears (+6,334): net +2,000 a render on
   dict_ops. Find which call the insert is, and keep the sort out of line if that is cheaper
   (the #865/#881 remedy: force the hot helper's inlining, or move cold code to its own file).

Not in scope: `_int_malloc` +1,606 and `malloc_consolidate` +333 on hf_gpt_oss with the same
allocation count (bytes 12,105 to 12,185), a heap-layout shift; recheck after the items above.

**Done when.** `Render/strings`, `chat_mistral` and `dict_ops` are within +0.2% of 5e3c63f in
`bench/count.py`, `hf_gpt_oss` gives back at least -0.4%, no row above +0.1%, no new allocation,
and the 0561 set-walk and 0582 host-number parity cases still pass.
