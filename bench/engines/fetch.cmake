# The rival engines of the benchmarks, the robustness column and the footprint table: pinned sources,
# fetched but not configured (docs/tasks/0120, 0613, 0615). Included by bench/CMakeLists.txt.
include(FetchContent)
# Header-only; SOURCE_SUBDIR points nowhere so their own CMake projects (tests, installs)
# stay out of this build
FetchContent_Declare(inja
    GIT_REPOSITORY https://github.com/pantor/inja.git
    GIT_TAG 7d1b4600b68595085a949743331c2e5673f511ea # v3.5.0
    SOURCE_SUBDIR do-not-configure)
# ochafik/minja: the maintained fork of google/minja, by its author
FetchContent_Declare(minja
    GIT_REPOSITORY https://github.com/ochafik/minja.git
    GIT_TAG 143465ab2f924f7729a8ca5313a12fb83a106d6d # 2026-05-09
    SOURCE_SUBDIR do-not-configure)
# llama.cpp's own engine (common/jinja, after it dropped minja in release b7756) and
# wangzhaode/jinja.cpp, the single-header engine MNN ships (docs/tasks/0613). Only
# their sources are used. llama.cpp is shallow-cloned at the pinned commit.
FetchContent_Declare(llamacpp
    GIT_REPOSITORY https://github.com/ggml-org/llama.cpp.git
    GIT_TAG c15395f73c42805d9609a55749a1d4b5b2251379 # b7756
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR do-not-configure)
FetchContent_Declare(jinjacpp
    GIT_REPOSITORY https://github.com/wangzhaode/jinja.cpp.git
    GIT_TAG a1d18d5979b3582a17883aac9c2bed2e26c7a578 # 2026-03-04
    SOURCE_SUBDIR do-not-configure)
FetchContent_MakeAvailable(inja minja llamacpp jinjacpp)
