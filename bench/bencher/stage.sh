#!/usr/bin/env bash
# Fill a directory with everything the speed comparison needs and build the image from it.
#
# The interpreter that `python` names (with its packages: jinja2 and markupsafe) and the shared
# libraries come from this machine, not from the image's distribution. C library: the image has
# Ubuntu 24.04's, so the programs must be built on Ubuntu 24.04 too.
#
# Usage: bench/bencher/stage.sh RELEASE_BUILD PYTHON_MODULE_BUILD IMAGE
set -euo pipefail

build=$1 module=$2 image=$3
repo=$(cd "$(dirname "$0")/../.." && pwd)
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
root=$stage/root/jinja2cpp
mkdir -p "$root/bin" "$root/lib" "$root/python"

cp "$build/bench/jinja2cpp_bench" "$build/bench/engines_bench" "$build/bench/rust/release/rust_engines_bench" "$root/bin/"
mkdir "$root/module"
cp -r "$module/python/jinja2cpp" "$module/python/"_jinja2cpp*.so "$root/module/"
cp -r "$repo/python/bench" "$root/python/bench"
cp -r "$repo/bench" "$root/bench"

# The interpreter at the path it was built for
prefix=$(python -c 'import sys; print(sys.base_prefix)')
version=$(python -c 'import sys; print("%d.%d" % sys.version_info[:2])')
if [ "$prefix" = /usr ]; then
    echo "stage.sh: use an interpreter with a prefix of its own, not the system's" >&2
    exit 1
fi
mkdir -p "$stage/root$prefix/bin" "$stage/root$prefix/lib"
cp "$prefix/bin/python$version" "$stage/root$prefix/bin/"
cp -r "$prefix/lib/python$version" "$stage/root$prefix/lib/"
find "$prefix/lib" -maxdepth 1 -name 'libpython*.so*' -exec cp -P {} "$stage/root$prefix/lib/" \;
rm -rf "$stage/root$prefix/lib/python$version/test"
ln -s "$prefix/bin/python$version" "$root/interpreter"

# The libraries they load, except the C library's own
{
    ldd "$root/bin/"* "$prefix/bin/python$version"
    find "$root/module" "$prefix/lib/python$version/lib-dynload" -name '*.so' -exec ldd {} +
} | awk '$2 == "=>" && $3 ~ /^\// { print $3 }' | sort -u |
    grep -vE '/(libc|libm|libdl|libpthread|librt|libutil|libresolv)\.so' |
    xargs -I{} cp -L {} "$root/lib/"

docker build --provenance=false -t "$image" -f "$repo/bench/bencher/Dockerfile" "$stage"
