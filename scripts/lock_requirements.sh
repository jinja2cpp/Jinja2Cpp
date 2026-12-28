#!/usr/bin/env bash
# Regenerates every hash-locked requirements.txt from the requirements.in next to it (docs/dependencies.md).
# Dependabot's uv ecosystem does the same for one pin at a time (.github/dependabot.yml). The options are
# recorded in each lock's header, which Dependabot reads. Needs uv (https://docs.astral.sh/uv).
# Usage: scripts/lock_requirements.sh [uv options, e.g. --upgrade-package conan]
set -euo pipefail
cd "$(dirname "$0")/.."
for src in $(git ls-files --cached --others --exclude-standard -- 'requirements.in' '*/requirements.in' '.github/requirements/*.in'); do
    (cd "$(dirname "$src")" && uv pip compile --universal --generate-hashes --python-version=3.12 --quiet "$@" \
        "$(basename "$src")" -o "$(basename "${src%.in}.txt")")
done
