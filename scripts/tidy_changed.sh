#!/usr/bin/env bash
# clang-tidy on every C++ file a change touches, the whole file (docs/tasks/0601).
#
# The pull-request job and scripts/preflight.sh both run this, so they cannot drift apart.
# Changed lines were not enough: cognitive complexity and include-cleaner report a function's
# or an #include's own line, and a type change moves hits into callers nobody edited. A file
# a change touches has to be clean as a whole; master is clean (docs/tasks/0600).
#
# Usage: scripts/tidy_changed.sh (--base REF | --all) [--bindings | --python] [--build DIR]
#                                [--clang-tidy PATH] [--log FILE]
#   --base        ref the change is measured against
#   --all         every tracked file in scope instead of the changed ones (the nightly bindings run)
#   --bindings    the configuration of the bindings job (bindings.yml): the JSON bindings and their
#                 tests only, with the Boost.JSON binding included, which that job gives its
#                 include path (docs/tasks/0606)
#   --python      the Python module, python/src, which needs a build directory configured with
#                 -DJINJA2CPP_BUILD_PYTHON=ON (docs/tasks/0602)
#   --build       configured build directory with compile_commands.json (default: build)
#   --clang-tidy  the clang-tidy binary (default: clang-tidy)
#   --log         file for the output (default: tidy.log); the output is printed too
#
# A translation unit is analysed with its own flags; a header on its own, borrowing the flags of
# the most similar file in the database, as the whole-tree job in clang-tidy.yml does. The
# generated include directory (jinja2cpp/version.h) is passed explicitly. A database configured with GCC has
# options clang does not know (--param, task 0709), which -Werror would turn into errors. Exit status: 0 clean,
# non-zero when clang-tidy reports an error (every enabled check is one, see .clang-tidy).
set -uo pipefail

base="" all=false bindings=false python=false build=build tidy=clang-tidy log=tidy.log
while [ $# -gt 0 ]; do
  case "$1" in
    --base) base=$2; shift 2 ;;
    --all) all=true; shift ;;
    --bindings) bindings=true; shift ;;
    --python) python=true; shift ;;
    --build) build=$2; shift 2 ;;
    --clang-tidy) tidy=$2; shift 2 ;;
    --log) log=$2; shift 2 ;;
    *) echo "unknown argument: $1" >&2; exit 2 ;;
  esac
done
$all || [ -n "$base" ] || { echo "--base or --all is required" >&2; exit 2; }

# Out: the Boost components and the Boost.JSON binding test, which this configuration gives no
# include path (docs/tasks/0311; the big-integer adapter is analysed through
# test/big_int_test.cpp, 0272); vendored files; generated test data (included by a test); the
# installed-package consumers, built outside this compile database; the 1.x migration fixture,
# which compiles only once migrated (0077); the C API's header, whose C89 the C++ checks would
# modernise (0618). --bindings is the bindings job's configuration:
# Boost.JSON has its include path there, the big-integer adapter still goes through
# test/big_int_test.cpp.
if $bindings; then
  scope=(bindings test/binding ':!bindings/boost_multiprecision/*')
elif $python; then
  scope=(python/src)
else
  scope=(src include bindings test fuzz ':!bindings/boost_*' ':!test/binding/boost_json*'
         ':!include/jinja2cpp/polymorphic_value/*' ':!src/ankerl/*' ':!src/lexertk.h'
         ':!src/unicode_tables.h' ':!include/jinja2cpp/c/*' ':!test/*.inc' ':!test/package/*' ':!test/migration/*')
fi
# The README snippets (docs/tasks/0227) build against an installed package, outside this database
$bindings || $python || scope+=(':!test/docs/*')
if $all; then
  listing=(git ls-files -- "${scope[@]}")
else
  listing=(git diff --name-only --diff-filter=d "$base" -- "${scope[@]}")
fi
mapfile -t files < <("${listing[@]}" | grep -E '\.(cpp|h)$' || true)

: > "$log"
if [ ${#files[@]} -eq 0 ]; then
  echo "clang-tidy: no changed C++ files"
  exit 0
fi
echo "clang-tidy on ${#files[@]} file(s), whole files"
printf '%s\n' "${files[@]}" \
  | xargs -P "$(nproc)" -n 1 "$tidy" -p "$build" --quiet \
      --extra-arg=-Wno-unknown-warning-option \
      --extra-arg=-Wno-unused-command-line-argument \
      --extra-arg=-I"$(realpath "$build")/generated/include" \
  > "$log" 2>&1
status=$?
cat "$log"
exit "$status"
