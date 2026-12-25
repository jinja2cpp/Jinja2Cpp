#!/usr/bin/env bash
# Installs the pinned Doxygen that generates the API reference (docs/tasks/0241) into a directory
# and prints the path of its executable. Linux x86_64 only; needs curl, unzip, tar and zstd.
#
#   DOXYGEN="$(scripts/install_doxygen.sh "$RUNNER_TEMP/doxygen")"
#
# The docs workflow's warning baseline (docs/api/doxygen-warnings.txt) belongs to this version:
# change the pin and the baseline in one PR. The packages are conda-forge builds, checked against
# the SHA-256 of their repodata entries; the doxygen build links libiconv.so.2, so that comes too.
set -euo pipefail

DEST="${1:?usage: install_doxygen.sh <directory>}"
BASE=https://conda.anaconda.org/conda-forge/linux-64
PACKAGES=(
    "doxygen-1.18.0-py312h1e2287b_0.conda e56d0e9b37c276c07b8819dfd48ac4cea9aa01dcd7d9fe009c2b12dafaef0deb"
    "libiconv-1.18-h0cb94f2_3.conda f943117edb9cd4d9c61cc972eee5a34291dc55ea7a6e9e38da104995841cbcb6"
)

if [ "$(uname -s)-$(uname -m)" != "Linux-x86_64" ]; then
    echo "install_doxygen.sh: only Linux x86_64 is supported" >&2
    exit 1
fi

mkdir -p "$DEST"
DEST="$(cd "$DEST" && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
for entry in "${PACKAGES[@]}"; do
    read -r file sha <<<"$entry"
    curl --fail --silent --show-error --location --retry 3 -o "$work/$file" "$BASE/$file"
    echo "$sha  $work/$file" | sha256sum --check --quiet
    rm -rf "$work/pkg"
    mkdir "$work/pkg"
    unzip -q "$work/$file" -d "$work/pkg"
    tar --zstd -xf "$work/pkg"/pkg-*.tar.zst -C "$DEST"
done

# A wrapper, so callers need no LD_LIBRARY_PATH
cat >"$DEST/doxygen" <<WRAPPER
#!/bin/sh
LD_LIBRARY_PATH="$DEST/lib\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}" exec "$DEST/bin/doxygen" "\$@"
WRAPPER
chmod +x "$DEST/doxygen"
"$DEST/doxygen" --version >&2
echo "$DEST/doxygen"
