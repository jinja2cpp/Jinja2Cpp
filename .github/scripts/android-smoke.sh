#!/usr/bin/env bash
# Run the footprint smoke program on the running Android emulator (docs/tasks/0700): push it, execute it
# and compare the output with the one the program must print. Called by the android-emulator job of
# cross-build.yml as the emulator-runner's script, so it is a file: the runner executes a multi-line
# script one line at a time.
set -euo pipefail

exe=${1:?usage: android-smoke.sh <program>}
remote=/data/local/tmp/footprint_jinja2cpp

adb push "$exe" "$remote"
adb shell chmod 755 "$remote"
# The exit status of the program is part of the check: adb shell returns it since platform-tools 23
out=$(adb shell "$remote; echo status=\$?" | tr -d '\r')
echo "$out"
test "$out" = $'Hello World!\nstatus=0'
