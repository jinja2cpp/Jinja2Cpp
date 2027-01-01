#!/usr/bin/env bash
# Run, before a push, the pull-request checks that a cloud session can run itself, in the
# form CI runs them: clang-format (whole src/ and include/ files, changed lines in test/ and
# python/src/), clang-tidy on the whole changed files (a header on its own), the null-comparison query on
# changed lines, the task files, a pattern CodeQL flags, and with --perf the instruction-count gate.
# Twelve of the 19 red-push causes in PRs #346-#445 were one of these checks run locally
# in a narrower form (docs/tasks/0157). What stays out: MSVC, Apple Clang, sanitizers and
# the test suite itself (the verifier and CI cover those).
#
# Usage: scripts/preflight.sh [--perf] [--build DIR] [--python-build DIR] [BASE]
#   BASE     ref to compare with (default: merge base with origin/master)
#   --build  build directory with compile_commands.json (default: build); configured if needed
#   --python-build
#            the same for python/src, which needs -DJINJA2CPP_BUILD_PYTHON=ON (default: the
#            --build directory if it has it, else build-py); used when python/src changed
#   --perf   also build Release benchmarks of HEAD and BASE and run the CI gate
#            (bench/count.py --threshold 0.03); takes several minutes
set -uo pipefail

cd "$(git rev-parse --show-toplevel)"
perf=0 build=build pybuild= base=
# Logs per run, so that two checkouts running preflight at once do not overwrite each other's
logs=$(mktemp -d "${TMPDIR:-/tmp}/preflight.XXXXXX")
while [ $# -gt 0 ]; do
  case "$1" in
    --perf) perf=1 ;;
    --build) build=$2; shift ;;
    --python-build) pybuild=$2; shift ;;
    -h|--help) sed -n '/^# Run,/,/^set /p' "$0" | sed '$d'; exit 0 ;;
    *) base=$1 ;;
  esac
  shift
done
base=$(git merge-base HEAD "${base:-origin/master}") || exit 2

results=() failed=0
record() { results+=("$1  $2"); [ "$1" = FAIL ] && failed=1; }
changed() { git diff --name-only --diff-filter=d "$base" -- "$@"; }
have() { command -v "$1" >/dev/null 2>&1; }

fmt=clang-format-18; have $fmt || fmt=clang-format
# 1. clang-format, as .github/workflows/format-check.yml
mapfile -t whole < <(changed 'src/**.h' 'src/**.cpp' 'include/**.h' 'bindings/**.h')
if [ ${#whole[@]} -gt 0 ] && ! $fmt --dry-run --Werror "${whole[@]}" > "$logs/preflight-format.log" 2>&1; then
  head -20 "$logs/preflight-format.log"
  record FAIL "clang-format: src/include files (run: $fmt -i <file>)"
else
  out=$(git clang-format --binary "$fmt" --diff --extensions cpp,h,hpp "$base" -- test python/src 2>&1)
  if [ -n "$out" ] && ! grep -q -e 'no modified files to format' -e 'did not modify any files' <<<"$out"; then
    echo "$out" | head -40
    record FAIL "clang-format: changed lines in test/ or python/src/ (run: git clang-format $base)"
  else
    record PASS "clang-format"
  fi
fi

# 2. clang-tidy on the whole changed files, as .github/workflows/clang-tidy.yml (docs/tasks/0601)
tidy_dir=$(python3 -c 'import clang_tidy, os; print(os.path.join(os.path.dirname(clang_tidy.__file__), "data", "bin"))' 2>/dev/null)
# Configure only, as CI does. A build directory configured before the last CMake change has a
# stale compile database (missing definitions read as errors in headers), so an existing one
# is reconfigured too. Fails, naming the directory, when there is still no database.
configure() { # DIR, extra cmake arguments
  local dir=$1 init=(); shift
  [ -n "${JINJA2CPP_CMAKE_INIT:-}" ] && [ ! -f "$dir/CMakeCache.txt" ] && init=(-C "$JINJA2CPP_CMAKE_INIT")
  local log="$logs/preflight-configure-$(basename "$dir").log"
  cmake -S . -B "$dir" -G Ninja "${init[@]}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON "$@" > "$log" 2>&1 \
    || record WARN "cmake configure of $dir failed: see $log"
  [ -f "$dir/compile_commands.json" ] && return 0
  record FAIL "clang-tidy: no $dir/compile_commands.json (configure that directory or name another; see $log)"
  return 1
}
tidy() { # label, log name, tidy_changed.sh arguments
  local label=$1 log="$logs/$2"; shift 2
  scripts/tidy_changed.sh --base "$base" --clang-tidy "$tidy_dir/clang-tidy" --log "$log" "$@" > /dev/null 2>&1
  local status=$?
  grep -E ': (warning|error): ' "$log" | sort -u | head -30
  # CI fails on the exit status (errors and WarningsAsErrors checks), not on plain warnings
  if [ $status = 0 ]; then
    record PASS "$label"
  else
    record FAIL "$label: see $log"
  fi
}
core=$(changed src include bindings test fuzz)
python=$(changed 'python/src/*.cpp' 'python/src/*.h')
if [ -z "$core$python" ]; then
  record SKIP "clang-tidy: no C++ changes"
elif [ -z "$tidy_dir" ]; then
  record FAIL "clang-tidy: needs 'pip install clang-tidy==22.1.8'"
else
  if [ -n "$core" ] && configure "$build"; then
    tidy "clang-tidy (whole changed files)" preflight-tidy.log --build "$build"
    query=clang-query-18; have $query || query=clang-query
    if python3 scripts/null_compare.py -p "$build" --changed "$base" --fail --clang-query "$query"; then
      record PASS "null comparisons in conditions"
    else
      record FAIL "null comparisons: scripts/null_compare.py --fix"
    fi
    if python3 scripts/use_count_check.py -p "$build" --fail --clang-query "$query"; then
      record PASS "use_count() calls"
    else
      record FAIL "use_count() or fence calls: use SharedValue::Edit, docs/tasks/0770 (or mark a correct one with a 'use_count: <reason>' comment)"
    fi
  fi
  if [ -n "$python" ]; then
    if [ -z "$pybuild" ]; then
      pybuild=build-py
      grep -q '^JINJA2CPP_BUILD_PYTHON:[A-Z]*=ON' "$build/CMakeCache.txt" 2>/dev/null && pybuild=$build
    fi
    if configure "$pybuild" -DJINJA2CPP_BUILD_PYTHON=ON; then
      tidy "clang-tidy (python/src)" preflight-tidy-py.log --python --build "$pybuild"
    fi
  fi
fi

if python3 scripts/stale_nolint.py; then
  record PASS "NOLINT comments name enabled checks"
else
  record FAIL "NOLINT comments: scripts/stale_nolint.py (drop the comment)"
fi

# 3. CodeQL cpp/suspicious-add-sizeof: pointer + sizeof(...) on added lines. A heuristic;
# CodeQL flags it unless the pointer is char-sized, so name the byte offset instead.
hits=$(git diff -U0 "$base" -- src include bindings | grep -E '^\+[^+]' \
  | grep -nE '[]A-Za-z0-9_)] *[-+] *sizeof *\(|sizeof *\([^)]*\) *[-+] *[A-Za-z0-9_(]|[-+] *[A-Za-z0-9_.]+ *\* *sizeof *\(' || true)
if [ -n "$hits" ]; then
  echo "$hits"
  record WARN "CodeQL suspicious-add-sizeof pattern on added lines (check pointer types)"
else
  record PASS "CodeQL sizeof pattern"
fi

# 4. Task files
if [ -n "$(changed docs/tasks)" ]; then
  if python3 scripts/task_batches.py >/dev/null; then record PASS "task files parse"
  else record FAIL "task files: scripts/task_batches.py fails"; fi
  if [ -n "$(changed docs/tasks/README.md)" ] && [ -n "$(changed 'docs/tasks/0*.md')" ] \
     && [ -n "$(changed src include bindings test)" ]; then
    record WARN "code PR edits docs/tasks/README.md: leave the index to scripts/task_index.py"
  fi
fi

# 5. Instruction-count gate, as the instructions job of .github/workflows/benchmark.yml
if [ "$perf" = 1 ]; then
  if [ -z "$(changed src include bench CMakeLists.txt thirdparty)" ]; then
    record SKIP "instruction gate: no src/include/bench changes"
  else
    init=(); [ -n "${JINJA2CPP_CMAKE_INIT:-}" ] && init=(-C "$JINJA2CPP_CMAKE_INIT")
    wt=$(mktemp -d)/base
    git worktree add -f --detach "$wt" "$base" >/dev/null 2>&1
    ok=1
    for side in head base; do
      src=$PWD dir=build-preflight-head
      [ $side = base ] && src=$wt dir=build-preflight-base
      # The base worktree is a new temp dir every run, and CMake refuses a cache made for another source
      [ $side = base ] && rm -rf "${dir:?}"
      cmake -S "$src" -B "$dir" -G Ninja "${init[@]}" -DCMAKE_BUILD_TYPE=Release \
        -DJINJA2CPP_BUILD_BENCHMARKS=ON \
        "-DCMAKE_CXX_FLAGS=-ffile-prefix-map=$src=S -ffile-prefix-map=$PWD/$dir=B -DJINJA2CPP_NAME_HASH_KEY=0x2545F4914F6CDD1D" >/dev/null \
        && cmake --build "$dir" --target jinja2cpp_bench --parallel 2 >/dev/null || ok=0
    done
    # As CI: a base driver that does not know a newer settings.json key counts its own cases
    base_cases=bench/cases
    grep -q '"transformers"' "$wt/bench/jinja2cpp_bench.cpp" || base_cases=$wt/bench/cases
    grep -q '"prompt_specials"' "$wt/bench/jinja2cpp_bench.cpp" || base_cases=$wt/bench/cases
    if [ $ok = 1 ] \
       && python3 bench/count.py --bench build-preflight-base/bench/jinja2cpp_bench --cases-dir "$base_cases" --out "$logs/preflight-base.json" >/dev/null \
       && python3 bench/count.py --bench build-preflight-head/bench/jinja2cpp_bench \
            --baseline "$logs/preflight-base.json" --threshold 0.03; then
      record PASS "instruction gate (+3% per benchmark)"
    else
      record FAIL "instruction gate or bench build"
    fi
    git worktree remove -f -f "$wt" >/dev/null 2>&1
  fi
fi

echo
echo "preflight against $(git rev-parse --short "$base"):"
printf '  %s\n' "${results[@]}"
exit $failed
