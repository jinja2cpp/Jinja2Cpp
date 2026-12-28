---
status: open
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
