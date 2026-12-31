# 2.0 launch plan

Task [0623](../tasks/0623-release-launch-plan.md). Nothing in this folder has been posted or sent
anywhere. Every external post is approved by Ruslan before it goes out, one approval per post.

| File | What it holds |
|---|---|
| This file | goal, order, channels and their rules, numbers, risks, open decisions |
| [announcement.md](announcement.md) | the long announcement (site and GitHub release) |
| [posts.md](posts.md) | a draft or a fact sheet for each channel |
| [talks.md](talks.md) | conference talk proposals and their deadlines |
| [checklist.md](checklist.md) | what runs before the tag, on the tag day and after, with the links of what was published |

## Goal

2.0 is the first release since 1.3.2 (June 2024), and there is no beta (Ruslan, 2026-11-28). So the
release is the one moment when new users look. The goal is that a C++ or Python developer who needs
Jinja templates hears about it, can install it in one command, and finds the claims true when they
check them.

Three audiences, each with its own first question:

| Audience | First question | What answers it |
|---|---|---|
| C++ developers | Is it better than inja, and what does it cost me? | parity and speed tables, footprint stated openly, CMake install |
| LLM runtime developers | Does it render chat templates as `transformers` does, safely? | Hub sweep, injection probe, C API, [llm-runtimes.md](../llm-runtimes.md) |
| Python developers | Can I speed up Jinja2 without rewriting? | `pip install jinja2cpp`, the fallback, the upstream suite pass rate |

## Order

The tension: attention comes once and is tied to the tag, but some registries review for days or
weeks after it. Waiting for all of them wastes the moment; posting before anything installs wastes
it too. So the launch splits by who controls the step.

1. **Before the tag** (no public posts): the site, the comparison page, the publish jobs, the drafts.
2. **T0, what we control:** tag, GitHub release, PyPI, site. Check every install command.
3. **T0 + 1 to 7 days:** the posts, one channel at a time, each after the previous thread is answered.
4. **When each registry accepts:** ConanCenter, vcpkg, Bazel Central Registry and the recipes of
   [0622](../tasks/0622-more-package-managers.md). One short note on the release page, no new round of posts.
5. **After the first week:** runtime outreach ([0620](../tasks/0620-llm-runtime-integration-kit.md)),
   lists, talks.

One post a day at most. The maintainer has to answer comments, and unanswered threads do more harm
than a late post.

## Channels

Rules were read on 2026-12-28. Read the rules page again on the day of posting.

| Day | Channel | Kind | Rules that shape the post |
|---|---|---|---|
| T+1 | r/cpp | release post | Sidebar rules **not verified** from here; read them first |
| T+2 | Hacker News | Show HN | No generated or AI-edited text in posts or comments; no asking for votes; something people can run; a routine version bump usually does not qualify, a major overhaul may ([Show HN](https://news.ycombinator.com/showhn.html), [guidelines](https://news.ycombinator.com/newsguidelines.html)) |
| T+3 | r/LocalLLaMA | Resources post | Third-party summary, **not verified** against the sidebar: 5 comment karma earned there, self-promotion at most 10% of an account's activity, flair Resources ([summary](https://spacestationlabs.ai/subreddits/localllama)) |
| T+3 | Hugging Face forum | [Show and Tell](https://discuss.huggingface.co/t/about-the-show-and-tell-category/30513) | |
| T+4 | r/Python | showcase post | Showcase format **not verified**; read the sidebar |
| T+4 | isocpp.org | [Suggest an article](https://isocpp.org/blog/suggest) | link to the announcement |
| T+7 | awesome-cpp | update the entry | Jinja2Cpp is already listed under a "almost full-conformance" line; one PR with a new line ([rules](https://github.com/fffaraz/awesome-cpp/blob/master/CONTRIBUTING.md): spam means a block) |
| T+7 | [awesome-local-llm](https://github.com/rafska/awesome-local-llm) or [Awesome-LLM-Inference-Engine](https://github.com/sihyeong/Awesome-LLM-Inference-Engine) | new entry | Low value for a template library; submit only if a section fits |
| T+7 on | runtimes | issue or discussion each | the table in [0620](../tasks/0620-llm-runtime-integration-kit.md) |

**Write the Hacker News text yourself.** The guidelines forbid generated or AI-edited text there, so
[posts.md](posts.md) gives only facts for it. Treat the other drafts as raw material too: readers
spot a generated post quickly, and it costs more trust than it saves time.

## Numbers

Every number in the drafts comes from this table. Refresh the table from the candidate commit's
[comparison.md](../comparison.md), then search the drafts for the old values.

Source: `docs/comparison.md` as regenerated on commit `ae9f88b86` (PR #1185), except where noted.

| Claim | Value | Say with it |
|---|---|---|
| Corpus parity, C++ | 2600 of 2623 (99.1%) | our own corpus, Python Jinja2 3.1.6 as reference |
| Corpus parity, Python module | 4382 of 4424 (99.0%) | same |
| Upstream Jinja2 test suite, module | 651 of 856 (76.1%); 651 of 654 (99.5%) within the supported subset | from the CI-python log of `4cd0466`; always give both |
| HF chat templates, C++ preset | 106 of 106 unique (245 of 245 models) byte-identical to `transformers` | most-downloaded models, fetched 2026-12-21, fixed test conversations; not measured through the Python module |
| Special-token injection | 0 leaked tokens over 704 renders | only with prompt autoescape turned on; the preset and the module's `patch()` leave it off |
| Render, C++ vs Python Jinja2 | 8.27x geometric mean, faster on 41 of 41 | our cases; 7.36x on bare metal for the same cases. `big_int_radix` is 0.90x to 1.33x by CPU, so say "about 7x", not "every case" ([0758](../tasks/0758-speed-claims-on-bare-metal.md)) |
| Load, C++ vs Python Jinja2 | 354x | 299x on bare metal: say "about 300x" |
| Render, Python module vs Jinja2 | 3.19x geometric mean, faster on 40 of 41 | one case is 0.39x ([0713](../tasks/0713-module-map-items-slower-than-jinja2.md)) |
| Load, Python module vs Jinja2 | 147x, faster on 41 of 41 | |
| Render vs other engines | inja 6.91x, minja 12.27x, MiniJinja 2.70x, Tera 1.52x | only cases both render as Jinja2 does; MiniJinja and inja beat us on some Load cases |
| Robustness | 0 crashes, hangs or memory blow-ups on 4787 inputs under AddressSanitizer | inputs are our own corpus |
| Cost: size and build | adds 6.1 MiB static (header-only rivals 0.26-0.56 MiB), 163 s clean build | always in the same post as the speed claims |
| License | MPL-2.0 | rivals are MIT or Apache-2.0 |

Do not say "fastest", "fully compatible" or "secure". Each is false in some row above. Say the
number and link the page.

## Risks

| Risk | What we do |
|---|---|
| Someone registers `jinja2cpp` on PyPI before the tag. It was free on 2026-12-28, and a [pending publisher does not reserve a name](https://docs.pypi.org/trusted-publishers/creating-a-project-through-oidc/) | decision 1 |
| No job publishes the wheels to PyPI yet | [0712](../tasks/0712-pypi-publish-job.md), before the RC |
| "Is this AI-written?" Much of the 2.0 work was done by coding agents under review, and Show HN expects the author to have built what they show | answer plainly: who decided what, and how it is checked (differential corpus, sanitizers, fuzzing, review) |
| A reader reproduces a slower case | the comparison page lists them; link it first |
| Rival crash counts read as an attack, or point people at unfixed bugs | decision 2 |
| A crash report arrives during launch week | [SECURITY.md](../../SECURITY.md); keep the week free for a 2.0.1 |

## Open decisions (Ruslan)

None of these blocks the drafts. Each has a recommendation.

1. **PyPI name.** a) Upload `2.0.0.dev0` once the publish job exists: `pip` prefers any final
   release over it, but it is the only release until the tag. b) Accept the risk until the tag.
   *Recommended: b while the tag is weeks away, a if it slips to months.* "No beta" may rule out a.
2. **Rival crash counts.** a) Report the crashes to those projects privately before launch, and keep
   the counts out of post headlines. b) Publish as the comparison page does now, with no report.
   *Recommended: a.*
3. **C++Now 2027.** Submissions close 2027-02-01, maybe before the tag. a) Submit anyway. b) Skip.
   *Recommended: a*, the talk stands without the release ([talks.md](talks.md)).
4. **Who posts.** The accounts are yours; nobody else posts for the project.
