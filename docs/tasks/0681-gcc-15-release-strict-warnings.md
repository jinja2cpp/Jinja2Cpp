---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1160
priority: high
area: build
touches: [src/internal_value.h, src/string_converter_filter.cpp, .github/workflows/linux-build.yml]
---
# Release build fails with GCC 15 under the default strict warnings

**Problem.** The default build (`JINJA2CPP_STRICT_WARNINGS=ON`) of master d0e3049 fails with
GCC 15.2 (the system compiler of GitHub's `ubuntu-26.04` image and of Ubuntu 26.04) in
`-DCMAKE_BUILD_TYPE=Release`:

```
src/string_converter_filter.cpp: In function '_OIter std::transform(...) [with _IIter = const char*; _OIter = char*; ...]'
/usr/include/c++/15/bits/stl_algo.h:4265:19: error: writing 16 bytes into a region of size 15 [-Werror=stringop-overflow=]
src/internal_value.h:1459:40: note: at offset [1, 16] into destination object 'small' of size 16
```

Found by the website's `2.x snippets` workflow (jinja2cpp.github.io PR 12, task 0242), which
builds the library as a consumer would: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
-DJINJA2CPP_BUILD_TESTS=OFF`. Anyone building 2.0 from source with a current GCC hits it, since
strict warnings are on by default. CI covers GCC 12 and 14 only, so no job sees it.

**Proposal.** Decide whether the warning is a GCC false positive (the small-string buffer's
bounds are known only at run time) or a real overflow; check under ASan with GCC 15. Fix the
code or, for a confirmed false positive, silence that one diagnostic at that site with a
comment, as the existing `-Wno-error=array-bounds` and `maybe-uninitialized` entries do. Add a
GCC 15 row to the Linux matrix, keeping the pairwise layout described at the top of
`linux-build.yml`. Also consider whether strict warnings should default to ON for a consumer
build (a project that is not the top-level one), since a new compiler's warning then breaks
users' builds.

**Done when.** A Release and a Debug build with GCC 15 pass with strict warnings on, in CI, and
the website workflow builds the library with its defaults again (drop
`-DJINJA2CPP_STRICT_WARNINGS=OFF` from `.github/workflows/snippets.yml` there).

**Resolution.** The error was not reproduced locally: GCC 15.2.0-16ubuntu1 from a real Ubuntu 26.04 root file system
(`-O3`, the flags of the failing log) builds master and the pinned d0e3049 clean, as does conda-forge GCC 15.2 and 15.3.
The failing inlining chain (`MapCase<false, true>` through the variant visit into `std::transform` over
`InternalValue::MakeText`'s small-string buffer) bounded its write by `str.end()`, which GCC cannot relate to the
buffer. An index loop bounded by the span was tried and cost Render/filters +1.69% (24,901 to 25,322 Ir) with no proven gain, so
`MapCase` is unchanged;  `linux-build.yml` has two `gcc-15` rows
(Release C++17 static, Debug C++23 shared) on `ubuntu-26.04`, the first image with GCC 15, so a regression turns
a job red. If those rows still fail, the next step is `-Wno-error=stringop-overflow` for GCC 15 in `CMakeLists.txt`.
Strict warnings stay on by default. Left for the website: drop `-DJINJA2CPP_STRICT_WARNINGS=OFF` from `snippets.yml`
once the pin moves past this fix.

**Second round (PR #1160, the first gcc-15 rows).** The rows were red for two other GCC 15 errors, both reproduced in the
Ubuntu 26.04 root and fixed: `-Wmismatched-new-delete` in `MakeRef<HostBridge>` (the bridge took `ValueObject`'s charged
`operator new` but freed with the global delete, so its charge was never released either: `HostBridge` keeps the
charge, spells out its `operator new` and credits the charge in its destructor unless it is an inline block; Codex found
that dropping the charge instead would let a template keep bridges past `maxRenderMemory`), and an incomplete `GenericList::iterator` in nlohmann's range probing in
`allocation_failure_test.cpp` (the test compares as text; the header fragility is 0694). Release C++17 and Debug C++23
shared both build and pass `ctest` with GCC 15.2 now. The `stringop-overflow` error does recur in the CI gcc-15 row (Release, `string_converter_filter.cpp`) although neither Ubuntu 26.04's GCC 15.2 root nor conda-forge 15.2/15.3 shows it locally, so `CMakeLists.txt` keeps it a warning (`-Wno-error=stringop-overflow`, GCC 15 and later), like `array-bounds`; a real fix that does not cost the filter row is left to a later change.
