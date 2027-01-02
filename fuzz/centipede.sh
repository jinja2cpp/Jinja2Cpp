#!/usr/bin/env bash
# Centipede, FuzzTest's engine, on the fuzz targets (docs/tasks/0754; the `engine` input of .github/workflows/fuzz.yml).
#
#   centipede.sh build DIR
#       builds the engine at the commit pinned below with Bazel: DIR/centipede and DIR/libcentipede_runner_static.a, which
#       -DJINJA2CPP_FUZZ_ENGINE links into the targets (once without sanitizers and once with them)
#   centipede.sh run TARGET CORPUS SECONDS
#       fuzzes from CORPUS, adds the inputs that reach something new to it and writes the reproducers to artifacts/
#   centipede.sh compare TARGET CORPUS SECONDS
#       runs libFuzzer beside it on the same corpus, half of the processes each, and counts the edges both reached with the
#       libFuzzer build
#
# run and compare read ENGINE (the DIR of build), PLAIN and SANITIZED (the build directories of the targets linked with it),
# DICTIONARY, and for compare LIBFUZZER (the build directory of the targets linked with libFuzzer). Writes fuzz.log.
set -euo pipefail

FUZZTEST_COMMIT=fbeeaca2d806857ec32a21c6d4824f3f20cc1622
JOBS=${JOBS:-4}

if [ "$1" = build ]; then
    mkdir -p "$2"
    out=$(realpath "$2")
    src=$(mktemp -d)
    git clone --quiet --filter=blob:none https://github.com/google/fuzztest "$src"
    cd "$src"
    git checkout --quiet "$FUZZTEST_COMMIT"
    # Clang 18 has sized deallocation off by default, and the engine's code calls it
    bazel build -c opt --cxxopt=-fsized-deallocation centipede:centipede centipede:centipede_runner_static
    cp -L bazel-bin/centipede/centipede bazel-bin/centipede/libcentipede_runner_static.a "$out/"
    chmod u+w "$out"/*
    exit 0
fi

mode=$1 target=$2 corpus=$3 seconds=$4
binary=fuzz/jinja2cpp_fuzz_$target
mkdir -p artifacts centipede-work centipede-new
centipede_jobs=$JOBS
if [ "$mode" = compare ]; then centipede_jobs=$((JOBS / 2)); fi

# The build without sanitizers gives the feedback; what is new there also runs in the one with them.
# The batch limit Centipede works out itself (about 19 minutes for 1000 inputs) ends a batch of slow inputs that each
# stay within the limit per input, and keeps none of them. Here a batch takes as long as its inputs may
timeout=25 batch=200
"$ENGINE/centipede" --binary="$PLAIN/$binary" --extra_binaries="$SANITIZED/$binary" \
    --workdir=centipede-work --corpus_dir="centipede-new,$corpus" --j="$centipede_jobs" --stop_after="${seconds}s" \
    --timeout_per_input=$timeout --batch_size=$batch --timeout_per_batch=$((batch * timeout)) --rss_limit_mb=2560 --address_space_limit_mb=0 --max_len=4096 --dictionary="$DICTIONARY" \
    --max_num_crash_reports=100 > fuzz.log 2>&1 &
centipede=$!
if [ "$mode" = compare ]; then
    mkdir -p libfuzzer-new libfuzzer-artifacts
    # The first directory gets the new inputs
    "$LIBFUZZER/$binary" libfuzzer-new "$corpus" -dict="$DICTIONARY" -max_len=4096 -timeout=25 -rss_limit_mb=2560 \
        -fork=$((JOBS - centipede_jobs)) -ignore_crashes=1 -ignore_timeouts=1 -ignore_ooms=1 -max_total_time="$seconds" \
        -artifact_prefix=libfuzzer-artifacts/ > libfuzzer.log 2>&1 || true
fi
status=0
wait "$centipede" || status=$?

# Named as libFuzzer names its reproducers, by what Centipede says of each. When no input fails alone it keeps the batch
# up to the failure: a directory, whose description has no suffix
for input in centipede-work/crashes.*/*; do
    [ -e "$input" ] || continue
    metadata=centipede-work/crash-metadata.${input#centipede-work/crashes.}
    what=$(cat "$metadata.desc" 2>/dev/null || cat "$metadata" 2>/dev/null || true)
    case $what in
        rss-limit-exceeded) kind=oom ;;
        *timeout*) kind=timeout ;;
        *) kind=crash ;;
    esac
    echo "finding: $kind ($what) $(basename "$input")"
    cp -rT "$input" "artifacts/$kind-$(basename "$input")"
done
# A failure of which nothing was kept (a batch past its limit) is still one
failures=$(grep -c 'ReportCrash\[[0-9]*\]: Batch execution failed' fuzz.log || true)
kept=$(grep -cE 'Saving (input|used inputs from batch) to: ' fuzz.log || true)
if [ "$failures" -gt "$kept" ]; then
    echo "finding: $((failures - kept)) of $failures failures left no input; the log says what each was:"
    grep -A 7 'ReportCrash\[[0-9]*\]: Batch execution failed' fuzz.log | head -n 80
    if [ "$status" -eq 0 ]; then status=1; fi
fi
echo "Centipede exit status: $status"

if [ "$mode" = compare ]; then
    # What the same binary reaches with the seeds, then with what each engine added. A merge into an empty directory goes
    # on after an input that fails, which a plain run over a corpus does not
    edges() {
        local name=$1
        shift
        mkdir -p "measure/$name"
        "$LIBFUZZER/$binary" -merge=1 -timeout=25 -rss_limit_mb=3000 "measure/$name" "$@" > "measure-$name.log" 2>&1 || true
        sed -n 's/^MERGE-OUTER: [0-9]* new files with \([0-9]*\) new features added; \([0-9]*\) new coverage edges.*/\2 edges, \1 features/p' \
            "measure-$name.log" > "measure-$name.txt"
    }
    edges seeds "$corpus" &
    edges centipede "$corpus" centipede-new &
    edges libfuzzer "$corpus" libfuzzer-new &
    edges both "$corpus" centipede-new libfuzzer-new &
    wait
    {
        echo "| corpus | new inputs | reached |"
        echo "|---|---|---|"
        echo "| seeds | | $(cat measure-seeds.txt) |"
        echo "| seeds and Centipede's | $(find centipede-new -type f | wc -l) | $(cat measure-centipede.txt) |"
        echo "| seeds and libFuzzer's | $(find libfuzzer-new -type f | wc -l) | $(cat measure-libfuzzer.txt) |"
        echo "| seeds and both | | $(cat measure-both.txt) |"
        echo
        echo "Findings of libFuzzer: $(find libfuzzer-artifacts -type f | wc -l)"
    } | tee comparison.md
    find libfuzzer-artifacts -type f -exec sh -c 'cp "$1" "artifacts/$(basename "$1")-libfuzzer"' _ {} \;
    find libfuzzer-new -type f -exec cp -t "$corpus" {} +
fi
# Both engines name an input by its hash
find centipede-new -type f -exec cp -t "$corpus" {} +
exit "$status"
