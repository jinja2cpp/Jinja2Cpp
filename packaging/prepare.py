#!/usr/bin/env python3
"""Check and stage the package recipes in packaging/ (docs/tasks/0622).

    python3 packaging/prepare.py --check
    python3 packaging/prepare.py --stage DIR

--check compares the versions and hashes the recipes carry with the build files. --stage writes a
copy of packaging/ into DIR whose jinja2cpp source is an archive of HEAD (DIR/Jinja2Cpp-<v>.tar.gz)
instead of the release archive, which does not exist before the tag.
"""
import argparse
import hashlib
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGING = ROOT / "packaging"
# The hash of a release archive that does not exist yet; the RC replaces it
NO_HASH = "0" * 64
RELEASE_URL = re.compile(r"https://github\.com/jinja2cpp/Jinja2Cpp/archive/refs/tags/[^\"'\n]*?\.tar\.gz")
RECIPES = [
    "homebrew/jinja2cpp.rb",
    "xrepo/packages/j/jinja2cpp/xmake.lua",
    "conda-forge/jinja2cpp/recipe.yaml",
    "spack/spack_repo/jinja2cpp/packages/jinja2cpp/package.py",
    "msys2/jinja2cpp/PKGBUILD",
]
EXPECTED_LITE_RECIPES = [
    "homebrew/expected-lite.rb",
    "xrepo/packages/e/expected-lite/xmake.lua",
    "conda-forge/expected-lite/recipe.yaml",
    "spack/spack_repo/jinja2cpp/packages/expected_lite/package.py",
    "msys2/expected-lite/PKGBUILD",
]


def find(path, pattern, what):
    match = re.search(pattern, (ROOT / path).read_text(encoding="utf-8"), re.S)
    if not match:
        sys.exit(f"{path}: no {what}")
    return match.group(1)


def project_version():
    return find("CMakeLists.txt", r"project\(Jinja2Cpp VERSION ([0-9.]+)\)", "project version")


def check():
    version = project_version()
    lite_version, lite_hash = (
        find("thirdparty/internal_deps.cmake", r"expected-lite/archive/refs/tags/v([0-9.]+)\.tar\.gz", "expected-lite pin"),
        find("thirdparty/internal_deps.cmake", r"expected-lite/archive.*?SHA256=([0-9a-f]{64})", "expected-lite hash"),
    )
    nanobind = find("pyproject.toml", r"\"nanobind==([0-9.]+)\"", "nanobind pin")
    problems = []
    for rel in RECIPES:
        text = (PACKAGING / rel).read_text(encoding="utf-8")
        if version not in text:
            problems.append(f"packaging/{rel}: does not name version {version}")
        if NO_HASH not in text:
            problems.append(f"packaging/{rel}: the release hash is no longer the placeholder; update this check with it")
        if not RELEASE_URL.search(text):
            problems.append(f"packaging/{rel}: no release archive URL")
    for rel in EXPECTED_LITE_RECIPES:
        text = (PACKAGING / rel).read_text(encoding="utf-8")
        for needle in (lite_version, lite_hash):
            if needle not in text:
                problems.append(f"packaging/{rel}: does not carry {needle}, the pin of thirdparty/internal_deps.cmake")
    if f"nanobind =={nanobind}" not in (PACKAGING / "conda-forge/jinja2cpp/recipe.yaml").read_text(encoding="utf-8"):
        problems.append(f"packaging/conda-forge/jinja2cpp/recipe.yaml: nanobind must be =={nanobind}, as pyproject.toml requires")
    for problem in problems:
        print(problem, file=sys.stderr)
    return 1 if problems else 0


def stage(out):
    version = project_version()
    out = out.resolve()
    if out.exists() and any(out.iterdir()):
        sys.exit(f"{out} is not empty")
    shutil.copytree(PACKAGING, out, dirs_exist_ok=True, ignore=shutil.ignore_patterns("__pycache__"))
    archive = out / f"Jinja2Cpp-{version}.tar.gz"
    subprocess.run(["git", "archive", "--format=tar.gz", f"--prefix=Jinja2Cpp-{version}/", "-o", str(archive), "HEAD"],
                   cwd=ROOT, check=True)
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    for rel in RECIPES:
        recipe = out / rel
        text = recipe.read_text(encoding="utf-8").replace(NO_HASH, digest)
        if rel.startswith("msys2/"):
            # makepkg takes a file of the source's name beside the PKGBUILD instead of downloading it
            shutil.copy(archive, recipe.parent / f"jinja2cpp-{version}.tar.gz")
        elif rel.startswith("xrepo/"):
            text = RELEASE_URL.sub(lambda _: f"{out.as_posix()}/Jinja2Cpp-$(version).tar.gz", text)
        else:
            text = RELEASE_URL.sub(lambda _: archive.as_uri(), text)
        recipe.write_text(text, encoding="utf-8", newline="\n")
    print(f"{archive} sha256 {digest}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--check", action="store_true")
    group.add_argument("--stage", type=Path, metavar="DIR")
    args = parser.parse_args()
    if args.check:
        return check()
    stage(args.stage)
    return 0


if __name__ == "__main__":
    sys.exit(main())
