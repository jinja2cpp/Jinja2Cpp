#!/usr/bin/env python3
"""Check that the C++ snippets of the README and its reference pages work (docs/tasks/0227).

Every ```c++ block of README.md, docs/building.md and docs/memory.md must occur in test/docs/readme_intro.cpp or
test/docs/readme_snippets.cpp: each run of non-blank lines of the block, with indentation
ignored, has to appear there as consecutive lines, so editing a snippet in one place and not
the other fails. Then test/docs/ is configured against an installed Jinja2C++ (find_package,
with the nlohmann_json and boost_multiprecision components), built with warnings as errors, and
run: readme_snippets checks its own output, and readme_intro must print the README's text.

Usage:
  scripts/check_readme_snippets.py --prefix /tmp/j2 --work /tmp/snippets [--config Release]
      [--cmake-arg=-DX=Y ...]
  scripts/check_readme_snippets.py --text-only      # only the README-to-source check
"""

import argparse
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
README = os.path.join(ROOT, "README.md")
PAGES = ["README.md", "docs/building.md", "docs/memory.md"]
SNIPPETS = os.path.join(ROOT, "test", "docs")
SOURCES = ["readme_intro.cpp", "readme_snippets.cpp"]


def read(path):
    with open(path, encoding="utf-8", newline="") as f:
        return f.read().replace("\r\n", "\n")


def chunks(block):
    """Runs of non-blank lines, stripped."""
    run = []
    for line in block.split("\n") + [""]:
        if line.strip():
            run.append(line.strip())
        elif run:
            yield run
            run = []


def check_text():
    blocks, missing = [], []
    sources = {name: [line.strip() for line in read(os.path.join(SNIPPETS, name)).split("\n")] for name in SOURCES}
    for page in PAGES:
        found_here = re.findall(r"```c\+\+\n(.*?)```", read(os.path.join(ROOT, page)), re.S)
        blocks += found_here
        for index, block in enumerate(found_here):
            for run in chunks(block):
                found = any(lines[i:i + len(run)] == run for lines in sources.values() for i in range(len(lines)))
                if not found:
                    missing.append("%s C++ block %d, lines starting %r" % (page, index + 1, run[0]))
        if not found_here:
            missing.append("%s has no ```c++ block: the check would pass vacuously" % page)
    return blocks, missing


def intro_output(readme):
    """The text after the quick start's snippet, in the ``` block that follows 'prints:'."""
    m = re.search(r"prints:\n\n```\n(.*?)```", readme, re.S)
    return m.group(1) if m else None


def run(command):
    return subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True,
                          errors="replace")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--prefix", help="install prefix of the Jinja2C++ to build against")
    parser.add_argument("--work", help="scratch build directory, emptied first")
    parser.add_argument("--config", default="Release")
    parser.add_argument("--cmake-arg", action="append", default=[])
    parser.add_argument("--text-only", action="store_true")
    args = parser.parse_args()

    blocks, missing = check_text()
    if missing:
        print("FAIL: snippets not found in test/docs/ (edit both together):\n  " + "\n  ".join(missing))
        return 1
    print("PASS: all %d C++ blocks of the README, docs/building.md and docs/memory.md are in test/docs/" % len(blocks))
    if args.text_only:
        return 0
    if not args.prefix or not args.work:
        parser.error("--prefix and --work are needed unless --text-only")

    work = os.path.abspath(args.work)
    if os.path.exists(work):
        shutil.rmtree(work)
    werror = "/W4 /WX /EHsc" if os.name == "nt" else "-Wall -Wextra -Werror"
    step = run(["cmake", "-S", SNIPPETS, "-B", work, "-DCMAKE_BUILD_TYPE=" + args.config,
                "-DCMAKE_PREFIX_PATH=" + os.path.abspath(args.prefix), "-DCMAKE_CXX_FLAGS=" + werror]
               + args.cmake_arg)
    if step.returncode:
        print("FAIL: configuring test/docs against %s:\n%s" % (args.prefix, step.stdout))
        return 1
    step = run(["cmake", "--build", work, "--config", args.config])
    if step.returncode:
        print("FAIL: a README snippet does not compile against the install:\n%s" % step.stdout)
        return 1

    def exe(name):
        for d in (os.path.join(work, args.config), work):
            for n in (name + ".exe", name):
                if os.path.isfile(os.path.join(d, n)):
                    return os.path.join(d, n)
        raise SystemExit("FAIL: no %s under %s" % (name, work))

    status = 0
    step = run([exe("readme_snippets")])
    print(step.stdout.rstrip())
    if step.returncode:
        print("FAIL: a README snippet printed something else")
        status = 1
    expected = intro_output(read(README))
    step = run([exe("readme_intro")])
    printed = step.stdout.replace("\r\n", "\n").strip("\n")
    if expected is None or step.returncode or printed != expected.strip("\n"):
        print("FAIL: the quick start's example printed\n%s\ninstead of the README's\n%s" % (printed, expected))
        status = 1
    else:
        print("PASS quick start")
    if not status:
        print("OK: the README's C++ snippets build against the install and print what it says")
    return status


if __name__ == "__main__":
    sys.exit(main())
