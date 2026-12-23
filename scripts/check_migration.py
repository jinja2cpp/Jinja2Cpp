#!/usr/bin/env python3
"""Upgrade a 1.3.2-era downstream application to Jinja2C++ 2.0 and check every step (docs/tasks/0222).

The application is test/migration/downstream/ (invoice_report): custom map and list accessors,
reflection, user callables (a context-aware one, one used as a filter), a filesystem handler
next to MemoryFileSystem, Settings and Value methods, and templates that render differently in
2.0. The check walks the upgrade a user makes, in a scratch copy:

  1. builds the untouched application against Jinja2C++ 1.3.2 (add_subdirectory of a 1.3.2
     source tree, as the 1.x examples did) and compares its output with
     expected/output-1.3.2.txt;
  2. runs scripts/jinja2cpp_migrate.py --rewrite (the automatic fixes for what no longer
     compiles), then applies manual-compile.patch (the edits the script leaves to a human);
  3. builds against the installed 2.0 package; repeats "build, jinja2cpp_migrate.py --log"
     until the build has no jinja2cpp-2 deprecation (the automatic renames);
  4. runs the application on the unedited templates: expected/output-2.0-unedited-templates.txt
     pins what an upgrade meets at run time before anyone touches a template;
  5. applies manual-behaviour.patch (filter registration, Settings, template edits that
     MIGRATION.md describes), rebuilds without a warning, and compares main.cpp with
     expected/main_2x.cpp and the output with expected/output-2.0.txt.

Output differences between 1.3.2 and 2.0 are expected: the three output files pin them, so a
change in either version's behaviour, in the migration script or in the library's diagnostics
fails here. A step that cannot run fails with what to do; nothing is skipped silently, and the
1.3.2 build runs unless --no-1x says otherwise (it is then reported as not run).

Network: --fetch-1x clones the 1.3.2 tag from GitHub (and checks its commit); building 1.3.2
downloads its pinned dependencies (Boost 1.85, fmt, RapidJSON, the nonstd -lite libraries).

Usage:
  cmake --install build --prefix /tmp/j2       # the 2.0 candidate, any configuration
  scripts/check_migration.py --prefix-2x /tmp/j2 --fetch-1x /tmp/jinja2cpp-1.3.2 --work /tmp/upgrade \\
      [--transcript upgrade.md] [--config Release] [--cmake-arg=-DX=Y ...]
  scripts/check_migration.py --prefix-2x /tmp/j2 --no-1x --work /tmp/upgrade     # 2.0 side only
  ... --update-expected     # rewrite expected/ from this run after a deliberate change
"""

import argparse
import difflib
import os
import shutil
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
FIXTURE = os.path.join(ROOT, "test", "migration", "downstream")
MIGRATE = os.path.join(ROOT, "scripts", "jinja2cpp_migrate.py")
EXPECTED = os.path.join(FIXTURE, "expected")
MARKER = "jinja2cpp-2:"
TAG_1X = "1.3.2"
COMMIT_1X = "e97a54e51336938470eacb4ce261bde903e22e54"
REPO_1X = "https://github.com/jinja2cpp/Jinja2Cpp.git"
APP_FILES = ["main.cpp", "CMakeLists.txt", "templates"]
# MSVC reports one C4996 per source line, so a line with n deprecated calls takes n passes; the
# money callable has four on one line
MAX_LOG_PASSES = 6


class Failure(Exception):
    pass


def run(command, cwd=None):
    return subprocess.run(command, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          universal_newlines=True, errors="replace")


def read(path):
    with open(path, encoding="utf-8", newline="") as f:
        return f.read().replace("\r\n", "\n")


def write(path, text):
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write(text)


class Upgrade:
    def __init__(self, args):
        self.args = args
        self.work = os.path.abspath(args.work)
        self.app = os.path.join(self.work, "app")
        self.transcript = []  # (title, text) in the order they happened
        self.results = []  # (step, status)

    # ------------------------------------------------------------------------------------------
    def note(self, title, text):
        self.transcript.append((title, text.rstrip("\n")))

    def passed(self, step):
        print("PASS: " + step)
        self.results.append((step, "passed"))

    def cmake_configure(self, build_dir, extra):
        command = ["cmake", "-S", self.app, "-B", build_dir] + list(extra) + list(self.args.cmake_arg)
        if self.args.config:
            command.append("-DCMAKE_BUILD_TYPE=" + self.args.config)
        step = run(command)
        if step.returncode:
            raise Failure("configuring %s failed:\n%s" % (build_dir, step.stdout))
        return step.stdout

    def cmake_build(self, build_dir):
        command = ["cmake", "--build", build_dir]
        if self.args.config:
            command += ["--config", self.args.config]
        if self.args.parallel:
            command += ["--parallel", str(self.args.parallel)]
        return run(command)

    def executable(self, build_dir):
        names = ["invoice_report.exe", "invoice_report"]
        dirs = [os.path.join(build_dir, self.args.config)] if self.args.config else []
        dirs.append(build_dir)
        for d in dirs:
            for n in names:
                if os.path.isfile(os.path.join(d, n)):
                    return os.path.join(d, n)
        raise Failure("no invoice_report executable under %s" % build_dir)

    def render(self, build_dir, expected_name, title):
        step = run([self.executable(build_dir), os.path.join(self.app, "templates")])
        output = step.stdout.replace("\r\n", "\n")
        if step.returncode:
            raise Failure("invoice_report exited with %d (%s):\n%s" % (step.returncode, title, output))
        self.note("Output: " + title, output)
        self.compare(output, expected_name, title)

    def compare(self, actual, expected_name, title):
        path = os.path.join(EXPECTED, expected_name)
        if self.args.update_expected:
            write(path, actual)
            print("UPDATED: " + os.path.relpath(path, ROOT))
            return
        expected = read(path)
        if actual != expected:
            diff = "".join(difflib.unified_diff(expected.splitlines(True), actual.splitlines(True),
                                                "expected/" + expected_name, "actual"))
            raise Failure("%s differs from expected/%s:\n%s\nIf the change is deliberate, record it in "
                          "MIGRATION.md and rerun with --update-expected." % (title, expected_name, diff))
        self.passed(title)

    def migrate(self, args, title):
        step = run([sys.executable, MIGRATE] + args, cwd=self.app)
        self.note("jinja2cpp_migrate.py " + title, step.stdout)
        if step.returncode:
            raise Failure("jinja2cpp_migrate.py %s exited with %d:\n%s" % (title, step.returncode, step.stdout))
        return step.stdout

    def apply_patch(self, name):
        patch = os.path.join(FIXTURE, name)
        # git apply works outside a repository, like patch(1), and is on every CI runner
        step = run(["git", "apply", "--verbose", "--whitespace=nowarn", patch], cwd=self.app)
        if step.returncode:
            raise Failure("%s no longer applies to the migrated copy (%s):\n%s\nThe automatic edits or the "
                          "fixture changed: redo the manual edits on the copy in %s and regenerate the patch "
                          "against it." % (name, self.app, step.stdout, self.app))
        with open(patch, encoding="utf-8") as f:
            self.note("Manual edits: " + name, f.read())

    # ------------------------------------------------------------------------------------------
    def fresh_copy(self):
        if os.path.exists(self.work):
            shutil.rmtree(self.work)
        os.makedirs(self.app)
        for name in APP_FILES:
            src = os.path.join(FIXTURE, name)
            dst = os.path.join(self.app, name)
            (shutil.copytree if os.path.isdir(src) else shutil.copyfile)(src, dst)

    def source_1x(self):
        if self.args.source_1x:
            return os.path.abspath(self.args.source_1x)
        target = os.path.abspath(self.args.fetch_1x)
        if not os.path.isdir(os.path.join(target, ".git")):
            step = run(["git", "clone", "--quiet", "--depth", "1", "--branch", TAG_1X, REPO_1X, target])
            if step.returncode:
                raise Failure("cloning %s at %s failed:\n%s\nPass --source-1x with a 1.3.2 checkout instead."
                              % (REPO_1X, TAG_1X, step.stdout))
        head = run(["git", "-C", target, "rev-parse", "HEAD"]).stdout.strip()
        if head != COMMIT_1X:
            raise Failure("%s is at %s, not the 1.3.2 commit %s" % (target, head, COMMIT_1X))
        return target

    def step_1x(self):
        if self.args.no_1x:
            print("NOT RUN: the 1.3.2 build (--no-1x)")
            self.results.append(("1.3.2 build and output", "not run (--no-1x)"))
            return
        build = os.path.join(self.work, "build-1.3.2")
        self.cmake_configure(build, ["-DJINJA2CPP_SOURCE_DIR=" + self.source_1x()])
        step = self.cmake_build(build)
        if step.returncode:
            raise Failure("the unmodified application does not build against 1.3.2:\n%s" % step.stdout[-20000:])
        self.render(build, "output-1.3.2.txt", "1.3.2 output")

    def step_compile(self):
        self.migrate(["--rewrite", "main.cpp", "CMakeLists.txt"], "--rewrite")
        self.apply_patch("manual-compile.patch")
        build = os.path.join(self.work, "build-2.0")
        self.cmake_configure(build, ["-DCMAKE_PREFIX_PATH=" + os.path.abspath(self.args.prefix_2x)])
        fixture = os.path.join(self.app, "main.cpp")
        for attempt in range(MAX_LOG_PASSES + 1):
            os.utime(fixture, None)  # a rewrite can keep the old mtime: force the recompile
            step = self.cmake_build(build)
            if step.returncode:
                raise Failure("the migrated application does not build against 2.0 (pass %d):\n%s\nA break the "
                              "script does not fix and manual-compile.patch does not cover: add a --rewrite row or "
                              "a reported row to jinja2cpp_migrate.py if it is mechanical, otherwise extend the "
                              "patch, and document it in MIGRATION.md." % (attempt + 1, step.stdout[-20000:]))
            if attempt == 0 and MARKER not in step.stdout:
                raise Failure("the first 2.0 build reported no '%s' deprecation: the compiler hid the warnings, "
                              "so the --log step would pass vacuously (keep deprecation warnings on, not -Werror)"
                              % MARKER)
            if MARKER not in step.stdout:
                break
            if attempt == MAX_LOG_PASSES:
                left = [line for line in step.stdout.splitlines() if MARKER in line]
                raise Failure("still deprecated after %d --log passes:\n%s" % (MAX_LOG_PASSES, "\n".join(left)))
            log = os.path.join(self.work, "build-2.0-pass%d.log" % (attempt + 1))
            write(log, step.stdout)
            self.migrate(["--log", log, "--root", self.app], "--log (pass %d)" % (attempt + 1))
        self.passed("2.0 build after the automatic and manual edits, no jinja2cpp-2 deprecation left")
        self.render(build, "output-2.0-unedited-templates.txt", "2.0 output before template edits")
        return build

    def step_behaviour(self, build):
        self.apply_patch("manual-behaviour.patch")
        os.utime(os.path.join(self.app, "main.cpp"), None)
        step = self.cmake_build(build)
        if step.returncode:
            raise Failure("the application does not build after manual-behaviour.patch:\n%s" % step.stdout[-20000:])
        warnings = [line for line in step.stdout.splitlines()
                    if "main.cpp" in line and ("warning" in line.lower() or MARKER in line)]
        if warnings:
            raise Failure("the migrated application builds with warnings:\n" + "\n".join(warnings))
        self.compare(read(os.path.join(self.app, "main.cpp")), "main_2x.cpp", "migrated main.cpp")
        self.render(build, "output-2.0.txt", "2.0 output after the manual edits")

    def write_transcript(self):
        if not self.args.transcript:
            return
        lines = ["# Jinja2C++ 1.3.2 to 2.0 upgrade transcript (scripts/check_migration.py)", ""]
        lines += ["| Step | Result |", "|---|---|"] + ["| %s | %s |" % r for r in self.results] + [""]
        for title, text in self.transcript:
            lines += ["## " + title, "", "```", text, "```", ""]
        write(self.args.transcript, "\n".join(lines))

    def main(self):
        try:
            self.fresh_copy()
            self.step_1x()
            build = self.step_compile()
            self.step_behaviour(build)
        except Failure as e:
            print("FAIL: %s" % e)
            self.results.append(("stopped", "failed"))
            self.write_transcript()
            return 1
        self.write_transcript()
        print("OK: the 1.3.2-era application upgraded to 2.0 with the recorded automatic and manual edits")
        return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--prefix-2x", required=True, help="install prefix of the 2.0 candidate")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--source-1x", help="a Jinja2C++ 1.3.2 source tree")
    group.add_argument("--fetch-1x", metavar="DIR", help="clone 1.3.2 into DIR unless it is there already")
    group.add_argument("--no-1x", action="store_true", help="skip the 1.3.2 build (reported as not run)")
    parser.add_argument("--work", required=True, help="scratch directory, emptied first")
    parser.add_argument("--config", default="", help="build type, or configuration of a multi-config generator")
    parser.add_argument("--parallel", type=int, default=0)
    parser.add_argument("--cmake-arg", action="append", default=[], help="passed to both configure steps")
    parser.add_argument("--transcript", help="write the upgrade transcript (Markdown) here")
    parser.add_argument("--update-expected", action="store_true", help="rewrite expected/ from this run")
    return Upgrade(parser.parse_args()).main()


if __name__ == "__main__":
    sys.exit(main())
