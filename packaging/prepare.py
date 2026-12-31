#!/usr/bin/env python3
"""Check, stage and release the package recipes in packaging/ and .bcr/ (docs/tasks/0622, 0742).

    python3 packaging/prepare.py --check
    python3 packaging/prepare.py --stage DIR
    python3 packaging/prepare.py --release [TAG] [--out DIR] [--archive FILE]

--check compares the versions and hashes the recipes carry with the build files. --stage writes a
copy of packaging/ into DIR whose jinja2cpp source is an archive of HEAD (DIR/Jinja2Cpp-<v>.tar.gz)
instead of the release archive, which does not exist before the tag, and a Bazel registry
(DIR/bcr-registry) made from .bcr/. --release is the tag-day step: it downloads the archive of TAG
(default: v<project version>) and writes its hashes into every recipe, in place, or into a copy
with --out.
"""
import argparse
import base64
import hashlib
import json
import re
import shutil
import subprocess
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGING = ROOT / "packaging"
BCR = ROOT / ".bcr"
REPOSITORY = "jinja2cpp/Jinja2Cpp"
# The hashes of a release archive that does not exist yet; --release replaces them
NO_HASH = {"sha256": "0" * 64, "sha512": "0" * 128}
RELEASE_URL = re.compile(r"https://github\.com/jinja2cpp/Jinja2Cpp/archive/refs/tags/[^\"'\n]*?\.tar\.gz")
VCPKG_PORT = "vcpkg/ports/jinja2cpp/portfile.cmake"
CONAN_DATA = "conan/all/conandata.yml"
# recipe -> the hash of the source archive it carries
RECIPES = {
    "homebrew/jinja2cpp.rb": "sha256",
    "xrepo/packages/j/jinja2cpp/xmake.lua": "sha256",
    "conda-forge/jinja2cpp/recipe.yaml": "sha256",
    "spack/spack_repo/jinja2cpp/packages/jinja2cpp/package.py": "sha256",
    "msys2/jinja2cpp/PKGBUILD": "sha256",
    CONAN_DATA: "sha256",
    VCPKG_PORT: "sha512",
}
EXPECTED_LITE_RECIPES = [
    "homebrew/expected-lite.rb",
    "xrepo/packages/e/expected-lite/xmake.lua",
    "conda-forge/expected-lite/recipe.yaml",
    "spack/spack_repo/jinja2cpp/packages/expected_lite/package.py",
    "msys2/expected-lite/PKGBUILD",
]


def read(path):
    return path.read_text(encoding="utf-8")


def write(path, text):
    path.write_text(text, encoding="utf-8", newline="\n")


def find(path, pattern, what):
    match = re.search(pattern, read(ROOT / path), re.S)
    if not match:
        sys.exit(f"{path}: no {what}")
    return match.group(1)


def project_version():
    return find("CMakeLists.txt", r"project\(Jinja2Cpp VERSION ([0-9.]+)\)", "project version")


def release_tag(version):
    """The tag of docs/release-2.0.md section 7; the PyPI, WebAssembly and comparison workflows run on v* tags."""
    return f"v{version}"


def source_hashes(rel, kind):
    """The hashes of the given kind in a recipe (a jinja2cpp recipe carries its source's alone)."""
    return re.findall(rf"(?<![0-9a-f])[0-9a-f]{{{len(NO_HASH[kind])}}}(?![0-9a-f])", read(PACKAGING / rel))


def check_hashes():
    problems = []
    seen = {}
    for rel, kind in RECIPES.items():
        hashes = source_hashes(rel, kind)
        if len(hashes) != 1:
            problems.append(f"packaging/{rel}: expected one {kind} of the source archive, found {len(hashes)}")
            continue
        seen.setdefault(kind, set()).add(hashes[0])
        seen.setdefault("filled", set()).add(hashes[0] != NO_HASH[kind])
    for kind in NO_HASH:
        if len(seen.get(kind, ())) > 1:
            problems.append(f"the recipes carry different {kind} hashes of the source archive")
    if len(seen.get("filled", ())) > 1:
        problems.append("some recipes carry the release hash and some the placeholder: run --release")
    return problems


def check_conan(version):
    """The ConanCenter recipe asks for the versions conanfile.txt does, which check_conan_pins.py keeps."""
    problems = []
    recipe = read(PACKAGING / "conan/all/conanfile.py")
    pins = dict(re.findall(r"^([A-Za-z0-9_\-]+)/([0-9.]+)$", read(ROOT / "conanfile.txt"), re.M))
    asked = re.findall(r"self\.requires\(\"([A-Za-z0-9_\-]+)/([0-9.]+)\"", recipe)
    for name, asked_version in asked:
        if pins.get(name) != asked_version:
            problems.append(f"packaging/conan/all/conanfile.py: {name}/{asked_version}, conanfile.txt has {pins.get(name)}")
    if not asked:
        problems.append("packaging/conan/all/conanfile.py: no requirements found")
    for rel in ("conan/config.yml", CONAN_DATA):
        if f'"{version}"' not in read(PACKAGING / rel):
            problems.append(f"packaging/{rel}: does not name version {version}")
    return problems


def check_bcr():
    problems = []
    source = json.loads(read(BCR / "source.template.json"))
    if source["url"] != "https://github.com/{OWNER}/{REPO}/releases/download/{TAG}/jinja2cpp-{VERSION}.tar.gz":
        problems.append(".bcr/source.template.json: the URL is not the release asset of release.yml")
    if source["strip_prefix"] != "jinja2cpp-{VERSION}":
        problems.append(".bcr/source.template.json: strip_prefix is not the one of the release archive")
    if "--prefix=jinja2cpp-{version}/" not in read(ROOT / "scripts/check_release_artifact.py"):
        problems.append("scripts/check_release_artifact.py: the release archive's prefix changed; update .bcr/")
    metadata = json.loads(read(BCR / "metadata.template.json"))
    if metadata["repository"] != [f"github:{REPOSITORY}"]:
        problems.append(f".bcr/metadata.template.json: the repository is not github:{REPOSITORY}")
    return problems


def check():
    version = project_version()
    lite_version, lite_hash = (
        find("thirdparty/internal_deps.cmake", r"expected-lite/archive/refs/tags/v([0-9.]+)\.tar\.gz", "expected-lite pin"),
        find("thirdparty/internal_deps.cmake", r"expected-lite/archive.*?SHA256=([0-9a-f]{64})", "expected-lite hash"),
    )
    nanobind = find("pyproject.toml", r"\"nanobind==([0-9.]+)\"", "nanobind pin")
    problems = check_hashes() + check_conan(version) + check_bcr()
    for rel in RECIPES:
        if rel in (CONAN_DATA, VCPKG_PORT):
            continue
        text = read(PACKAGING / rel)
        if version not in text:
            problems.append(f"packaging/{rel}: does not name version {version}")
        if not RELEASE_URL.search(text):
            problems.append(f"packaging/{rel}: no release archive URL")
        elif any("/tags/v" not in url for url in RELEASE_URL.findall(text)):
            problems.append(f"packaging/{rel}: the release URL does not name the tag {release_tag('<version>')}")
    if 'REF "v${VERSION}"' not in read(PACKAGING / VCPKG_PORT):
        problems.append(f"packaging/{VCPKG_PORT}: REF is not the release tag")
    if not RELEASE_URL.search(read(PACKAGING / CONAN_DATA)):
        problems.append(f"packaging/{CONAN_DATA}: no release archive URL")
    if json.loads(read(PACKAGING / "vcpkg/ports/jinja2cpp/vcpkg.json"))["version"] != version:
        problems.append(f"packaging/vcpkg/ports/jinja2cpp/vcpkg.json: the version is not {version}")
    for rel in EXPECTED_LITE_RECIPES:
        text = read(PACKAGING / rel)
        for needle in (lite_version, lite_hash):
            if needle not in text:
                problems.append(f"packaging/{rel}: does not carry {needle}, the pin of thirdparty/internal_deps.cmake")
    if f"nanobind =={nanobind}" not in read(PACKAGING / "conda-forge/jinja2cpp/recipe.yaml"):
        problems.append(f"packaging/conda-forge/jinja2cpp/recipe.yaml: nanobind must be =={nanobind}, as pyproject.toml requires")
    for problem in problems:
        print(problem, file=sys.stderr)
    return 1 if problems else 0


def copy_packaging(out):
    out = out.resolve()
    if out.exists() and any(out.iterdir()):
        sys.exit(f"{out} is not empty")
    shutil.copytree(PACKAGING, out, dirs_exist_ok=True, ignore=shutil.ignore_patterns("__pycache__"))
    return out


def git_archive(out, prefix):
    archive = out / f"{prefix}.tar.gz"
    subprocess.run(["git", "archive", "--format=tar.gz", f"--prefix={prefix}/", "-o", str(archive), "HEAD"],
                   cwd=ROOT, check=True)
    return archive


def digest(path, kind):
    return hashlib.new(kind, path.read_bytes()).hexdigest()


def stage_bcr(out, version):
    """A registry holding the module as .bcr/ and the Publish to BCR app would add it, from HEAD."""
    owner, repo = REPOSITORY.split("/")
    values = {"{OWNER}": owner, "{REPO}": repo, "{VERSION}": version, "{TAG}": release_tag(version)}

    def fill(name):
        text = read(BCR / name)
        for key, value in values.items():
            text = text.replace(key, value)
        return text

    registry = out / "bcr-registry"
    module = registry / "modules" / "jinja2cpp" / version
    module.mkdir(parents=True)
    # named and laid out as the release asset (scripts/check_release_artifact.py). In a directory of its own: macOS
    # and Windows file names ignore case, so beside the recipes' Jinja2Cpp-<v>.tar.gz it would replace that one
    archive = git_archive(registry, f"jinja2cpp-{version}")
    source = json.loads(fill("source.template.json"))
    source["url"] = archive.as_uri()
    source["integrity"] = "sha256-" + base64.b64encode(bytes.fromhex(digest(archive, "sha256"))).decode()
    write(module / "source.json", json.dumps(source, indent=4) + "\n")
    shutil.copy(ROOT / "MODULE.bazel", module / "MODULE.bazel")
    write(module / "presubmit.yml", fill("presubmit.yml"))
    metadata = json.loads(fill("metadata.template.json"))
    metadata["versions"] = [version]
    write(module.parent / "metadata.json", json.dumps(metadata, indent=4) + "\n")
    write(registry / "bazel_registry.json", "{}\n")


def stage(out):
    version = project_version()
    out = copy_packaging(out)
    archive = git_archive(out, f"Jinja2Cpp-{version}")
    digests = {kind: digest(archive, kind) for kind in NO_HASH}
    for rel, kind in RECIPES.items():
        recipe = out / rel
        text = read(recipe)
        if rel == VCPKG_PORT:
            # vcpkg_from_github downloads from GitHub alone; the same steps on the local archive
            fetch = (f'vcpkg_download_distfile(ARCHIVE\n    URLS "{archive.as_uri()}"\n'
                     f'    FILENAME "jinja2cpp-{digests[kind][:16]}.tar.gz"\n    SHA512 {digests[kind]}\n)\n'
                     'vcpkg_extract_source_archive(SOURCE_PATH ARCHIVE "${ARCHIVE}")')
            text, count = re.subn(r"vcpkg_from_github\([^)]*\)", lambda _: fetch, text)
            if count != 1:
                sys.exit(f"packaging/{rel}: no vcpkg_from_github call")
        else:
            text = text.replace(source_hashes(rel, kind)[0], digests[kind])
            if rel.startswith("msys2/"):
                # makepkg takes a file of the source's name beside the PKGBUILD instead of downloading it
                shutil.copy(archive, recipe.parent / f"jinja2cpp-{version}.tar.gz")
            elif rel.startswith("xrepo/"):
                text = RELEASE_URL.sub(lambda _: f"{out.as_posix()}/Jinja2Cpp-$(version).tar.gz", text)
            else:
                text = RELEASE_URL.sub(lambda _: archive.as_uri(), text)
        write(recipe, text)
    stage_bcr(out, version)
    print(f"{archive} sha256 {digests['sha256']}")


def release(tag, out, archive):
    version = project_version()
    tag = tag or release_tag(version)
    # recipes name their version; another tag's hashes belong in a copy only (a rehearsal)
    if tag != release_tag(version) and not out:
        sys.exit(f"the recipes are for {release_tag(version)}, not {tag}: give --out to rehearse with another tag")
    if archive:
        data = archive.read_bytes()
    else:
        # the bytes every recipe's URL serves, vcpkg_from_github's .../archive/<tag>.tar.gz too
        url = f"https://github.com/{REPOSITORY}/archive/refs/tags/{tag}.tar.gz"
        print(f"downloading {url}")
        with urllib.request.urlopen(url, timeout=120) as response:
            data = response.read()
    digests = {kind: hashlib.new(kind, data).hexdigest() for kind in NO_HASH}
    target = copy_packaging(out) if out else PACKAGING
    for rel, kind in RECIPES.items():
        hashes = source_hashes(rel, kind)
        if len(hashes) != 1:
            sys.exit(f"packaging/{rel}: expected one {kind}, found {len(hashes)}")
        write(target / rel, read(target / rel).replace(hashes[0], digests[kind]))
    for kind, value in digests.items():
        print(f"{kind} {value}")
    print(f"written to {len(RECIPES)} recipes under {target}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--check", action="store_true")
    group.add_argument("--stage", type=Path, metavar="DIR")
    group.add_argument("--release", nargs="?", const="", metavar="TAG")
    parser.add_argument("--out", type=Path, metavar="DIR", help="with --release: write into a copy of packaging/")
    parser.add_argument("--archive", type=Path, help="with --release: the tag's archive, already downloaded")
    args = parser.parse_args()
    if args.release is None and (args.out or args.archive):
        parser.error("--out and --archive go with --release")
    if args.check:
        return check()
    if args.stage:
        stage(args.stage)
    else:
        release(args.release, args.out, args.archive)
    return 0


if __name__ == "__main__":
    sys.exit(main())
