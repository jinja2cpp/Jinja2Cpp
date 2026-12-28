---
status: in-progress
priority: high
area: release
depends: [0356]
touches: [.github/workflows/python-wheels.yml, .github/workflows/release.yml]
---
# Publish the Python wheels to PyPI on a tag

**Problem.** The 2.0 launch leads with `pip install jinja2cpp` (0623), and docs/release-2.0.md puts
PyPI publication right after the tag. `python-wheels.yml` builds and tests the wheels but nothing
uploads them, and no workflow builds or checks an sdist for upload. Found by 0623.

**Proposal.** A publish job on tags, after the wheel jobs, using PyPI trusted publishing (no stored
token) behind a GitHub environment that needs Ruslan's approval. Build and check the sdist too. A
manual dry run against TestPyPI. Ruslan registers the pending publisher on PyPI; it does not reserve
the name (docs/launch/README.md, decision 1).

**Done when.** A dry run uploads the wheels and sdist to TestPyPI, `pip install` from there renders a
template, and a tag would publish to PyPI after approval.

**As built.** `python-wheels.yml` has three new jobs next to the six wheel jobs: `sdist` (build, `twine check --strict`,
install it and render), `publish-testpypi` (manual run with `testpypi` ticked, environment `testpypi`) and `publish-pypi`
(tag `v*` only, environment `pypi`). Both publish jobs use `pypa/gh-action-pypi-publish` with an OIDC token and no stored secret;
only they have `id-token: write`. `skip-existing` is on for TestPyPI so a dry run can repeat.

**What Ruslan sets up once** (nothing publishes until he does):
1. GitHub, Settings, Environments: create `testpypi` and `pypi`; on `pypi` add himself as a required reviewer and limit it to `v*` tags.
2. test.pypi.org, Publishing, add a pending publisher: project `jinja2cpp`, owner `jinja2cpp`, repository `Jinja2Cpp`, workflow
   `python-wheels.yml`, environment `testpypi`. Later the same on pypi.org with environment `pypi`.
3. Run the workflow by hand from master with `testpypi` ticked; then `pip install -i https://test.pypi.org/simple/ jinja2cpp
   --extra-index-url https://pypi.org/simple` and render a template.

The task stays in-progress until the dry run has passed and the PyPI publisher exists.
