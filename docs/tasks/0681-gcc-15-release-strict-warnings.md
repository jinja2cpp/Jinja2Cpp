---
status: open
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
