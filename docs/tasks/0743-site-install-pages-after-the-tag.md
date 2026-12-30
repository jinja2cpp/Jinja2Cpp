---
status: open
priority: high
area: docs
depends: [0742]
touches: ["site:docs/build_and_install.md", "site:docs/package_managers.md", "site:docs/getting_started.md", "site:docs/examples/", "site:index.md"]
shares: [README.md, docs/project-support.md]
---
# Website: how to install 2.0 from each package manager

Paths prefixed `site:` are in jinja2cpp/jinja2cpp.github.io.

**Problem.** The site tells the truth of today: 2.0 is not released, ConanCenter has 1.3.2, the Python module is built from
source, FetchContent takes `master`. All of that becomes wrong with the 2.0 tag, but not on one day: PyPI and the
release archive are there at once, and each registry follows when its reviewers accept the package. A page that promises a
package too early costs a new user their first ten minutes, and one that comes too late hides it.

**Proposal.** Ruslan asked for this on 2026-12-30. Start after the tag, when the packages are being set up.

1. **With the tag.** Move the site's pins (`_data/library.yml` and `JINJA2CPP_2X_REF` in `bin/build-reference`) to the tag, replace
   `GIT_TAG master` with it, make 2.x the released version (the banner, the version list, the home page's version table), and change
   the Python page to `pip install jinja2cpp`.
2. **A page "Package managers"** in the Start group of the menu: for each published one, the command and the smallest project
   that uses it (vcpkg manifest, `conanfile`, `MODULE.bazel`, `brew`, `conda`, `spack`, `xmake.lua`, `pacman`, `pip`). The
   Conan section of the install page moves there.
3. **Only what is published.** A manager gets its section when the registry has the package. Until then it is one line
   in a short "on the way" list with a link to the open pull request.
4. **Checked, not remembered.** A weekly site job installs the package from each registry its runner supports, builds the
   page's project and runs it. A registry that lags behind the latest release shows up there.
5. The library's README and `docs/project-support.md` say the same as the page.

**Done when.** Every registry of 0742's submission sheet is on the page as published, or recorded there as declined with the
reason; each command on the page was run against the published package; and no page of 2.x says that 2.0 is unreleased.

**Next.** Each later release has to reach all registries again, so the weekly job's result becomes a step of the release
procedure.
