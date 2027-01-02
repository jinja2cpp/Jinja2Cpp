---
status: open
priority: medium
area: release
depends: [0245]
touches: [docs/release-2.0.md, .bcr/]
---
# Publish the Jinja2C++ module to the Bazel Central Registry

**Problem.** 0245 makes the checkout a Bzlmod module (`MODULE.bazel`, `BUILD.bazel`), but a project can only write
`bazel_dep(name = "jinja2cpp", version = "2.0.0")` once the Bazel Central Registry has that version. The Registry publishes
a tagged release, and a maintainer of the Registry reviews each submission: a submission is not a publication, so the status
has to be recorded as it is (docs/release-2.0.md, section 5).

**Proposal.** After the 2.0.0 tag: add `.bcr/metadata.template.json`, `source.template.json` and `presubmit.yml` (the Registry's
"Publish to BCR" app fills the release archive and its hash in; the presubmit builds `//:jinja2cpp` and runs
`//:jinja2cpp_tests` on Linux, macOS and Windows with the current Bazel), submit the version, and record the pull request to
`bazelbuild/bazel-central-registry` in docs/release-2.0.md with its status (open, merged, changes requested). Check that
`fast_float` 9.0.1 and expected-lite, which `MODULE.bazel` takes as `http_archive`, are either in the Registry by then or
accepted there as module-owned archives; if not, vendor their headers under `bazel/`.

**Done when.** The Registry has `jinja2cpp` 2.0.0 (or the open pull request is linked with its state) and the downstream
example `examples/bazel` builds with the Registry's copy, not `local_path_override`.

**Note (0742, 2026-12-31).** `.bcr/` exists. Its presubmit builds `//:jinja2cpp` and `//:nlohmann_json` and tests
`examples/bazel`, not `//:jinja2cpp_tests`: googletest is a dev dependency, which a registry build of the module
does not see.
