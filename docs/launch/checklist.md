# Launch checklist

The release procedure itself is [release-2.0.md](../release-2.0.md) section 7. This list is what the
launch adds. Tick a line with the date and a link.

## Before the release candidate

- [ ] PyPI publish job merged, trusted publisher set up on PyPI ([0712](../tasks/0712-pypi-publish-job.md))
- [ ] Recipes for every package manager tested, submission texts ready ([0742](../tasks/0742-package-managers-ready-for-the-tag.md))
- [ ] Decisions 1 to 4 of [README.md](README.md#open-decisions-ruslan) answered
- [ ] The module's slow case fixed or stated ([0713](../tasks/0713-module-map-items-slower-than-jinja2.md))
- [ ] GitHub repository description and topics mention chat templates and the Python module
      (description today: "almost full-conformance"; topics lack `llm`, `chat-template`, `python`)
- [ ] GitHub account for posting, Reddit accounts with history in r/LocalLLaMA (comment there first)
- [ ] Badges and branch protection: OpenSSF Best Practices ([openssf-best-practices.md](../openssf-best-practices.md))

## On the candidate

- [ ] `comparison` workflow run and `docs/comparison.md` committed (release-2.0.md section 7)
- [ ] Numbers table in [README.md](README.md#numbers) refreshed, drafts updated to match
- [ ] Every command in [announcement.md](announcement.md) run from a clean machine against the candidate
- [ ] `CHANGELOG.md` and `docs/python.md` no longer say wheels are unpublished (in the tag's commit)
- [ ] Site pin moved to the candidate, `/docs/comparison/` and versioned docs live
- [ ] Each channel's rules read again

## Tag day (T0)

- [ ] Tag on the validated SHA; publish the draft GitHub release with `announcement.md` as its text
- [ ] Wheels and sdist on PyPI; `pip install jinja2cpp` in a clean environment renders a template
- [ ] Release archive and CLI binaries attached; `gh attestation verify` passes
- [ ] Announcement live on the site; links in it open
- [ ] `packaging/prepare.py --release`, then submit to the registries of [SUBMISSIONS.md](../../packaging/SUBMISSIONS.md)

## Posts (each approved by Ruslan first)

| Channel | Approved | Posted (link) | Comments answered |
|---|---|---|---|
| r/cpp | | | |
| Hacker News | | | |
| r/LocalLLaMA | | | |
| Hugging Face forum | | | |
| r/Python | | | |
| isocpp.org | | | |
| awesome-cpp PR | | | |
| awesome LLM list | | | |

## After

- [ ] Registry acceptances noted on the release page and on the website ([0743](../tasks/0743-site-install-pages-after-the-tag.md))
- [ ] Runtime outreach, one row of [0620](../tasks/0620-llm-runtime-integration-kit.md) at a time
- [ ] Talks submitted
- [ ] Issues from launch week triaged; 2.0.1 if a crash or wrong output was reported
- [ ] Tracker close list posted ([0234](../tasks/0234-github-tracker-cleanup.md))
