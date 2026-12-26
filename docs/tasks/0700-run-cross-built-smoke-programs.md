---
status: in-progress
priority: low
area: ci
depends: [0615]
touches: [.github/workflows/cross-build.yml, .github/scripts/android-smoke.sh]
---
# Run the Android and iOS smoke programs, not only build them

**Problem.** `cross-build.yml` (0615) builds the library and the smoke program of
`bench/footprint/hello_jinja2cpp.cpp` for Android arm64 and the iOS simulator, but runs only the
Emscripten one under Node. A link success says nothing about the runtime: a missing symbol from the
NDK's libc++, a locale or `std::filesystem` call that aborts on the device, or an ABI mismatch
shows only when the program runs. Running needs an emulator or a booted simulator on the runner.

**Proposal.** iOS: boot a simulator with `xcrun simctl`, `simctl spawn` the program, compare the
output. Android: the `reactivecircus/android-emulator-runner` action pinned by SHA (a KVM Linux
runner) with `adb push` and `adb shell`, or run the unit tests the same way. Keep each as a
separate job so a flaky emulator does not hide the build result.

**Done when.** Both jobs run the program and fail on a wrong output, green on master for two
weekly runs.
