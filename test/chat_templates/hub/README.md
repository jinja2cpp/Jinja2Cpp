# Hub chat-template sweep

The corpus one level up checks 72 hand-picked templates byte for byte. The sweep
(`scripts/hub_sweep.py`, workflow `.github/workflows/hub-sweep.yml`, docs/tasks/0614) asks the
question engine users ask: does Jinja2C++ render *my* model's template as transformers does? It
reads the top 500 most-downloaded ungated text-generation models on the Hugging Face Hub, takes each
one's chat templates as transformers loads them, and renders every distinct template with the
corpus' conversations (`../conversations.py`) through both engines:

- transformers' own environment, through `../generate.py` (the corpus oracle, same pins and clock);
- the Python module's `jinja2cpp.integrations.transformers.chat_template_environment()`, which is
  `ConfigureForChatTemplates` with no fallback to Python Jinja2.

Each template renders in a child process, so a crash or a hang is that template's result. Per
unique template the result is **identical** (every render matches), **divergent** (a render's text
or failure differs), **rejected** (Jinja2C++ cannot load what transformers renders) or **crashed**.
The headline is "N of M unique Hub templates byte-identical".

## Running it

GitHub-hosted runners reach the Hub; the cloud agent runners do not. The workflow runs weekly, on
dispatch (input `top`) and on pull requests that change the sweep, and uploads `report.md`,
`report.json` and the fetched templates. Locally:

```bash
pip install -r test/parity/requirements.txt -r test/chat_templates/requirements.txt -r test/chat_templates/hub/requirements.txt
cmake -S . -B build-py -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_PYTHON=ON -DJINJA2CPP_BUILD_TESTS=OFF \
  -DJINJA2CPP_WITH_BIGINT=boost -DJINJA2CPP_WITH_UNICODE_NAMES=ON "-DPython_EXECUTABLE=$(command -v python3)"
cmake --build build-py
PYTHONPATH=build-py/python python3 scripts/hub_sweep.py --top 500 --work /tmp/hub
# without the Hub: every *.jinja in a directory stands for one model
PYTHONPATH=build-py/python python3 scripts/hub_sweep.py --from-dir test/chat_templates/templates --work /tmp/corpus
```

## A new divergence

The workflow fails when a divergent, rejected or crashed template is not in the corpus, and
prints its source in a log group named after the model. Bring it into the corpus, so the C++
suite checks it in narrow and wide mode on every build:

1. save the source as `../templates/<org>-<model>.jinja` and add its entry to `../SOURCES.json`
   with `hf_repo`, `license` (the Hub's `license:` tag), `revision` and `sha256` (the sweep's report
   gives all four);
2. run `../generate.py` and the suite with `JINJA2CPP_CHAT_TEMPLATES_RESULTS` (`../README.md`);
3. fix the engine in the same PR, or add a `../divergences.txt` line per render naming the task
   that owns it (a new task file in `docs/tasks/`), or `deliberate` with the reason.

A template whose sha256 is in `SOURCES.json` counts as known when every render that diverges is a
`divergences.txt` line, so the weekly run stays green until the Hub ships something new.

The sweep does not compare the assistant token mask (`{% generation %}` spans): the module
computes it in transformers' template. The corpus suite checks it for the templates that have one.
