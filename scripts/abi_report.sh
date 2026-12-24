#!/usr/bin/env bash
# Compares the library's ABI with the previous one for one C++ standard (docs/tasks/0076).
#   scripts/abi_report.sh <std>      # after abidw wrote .abi/libjinja2cpp.so.2.cxx<std>.abi
#   scripts/abi_report.sh c          # the C API's library (docs/tasks/0618), .abi/libjinja2cpp_c.so.1.abi
# Run by the abidiff steps of .github/workflows/linux-build.yml.
#
# Until the 2.0 RC no baseline is committed and the dump of the last master build
# (.abi-base/, restored from the Actions cache) is the reference: the report shows what a
# pull request changes and never fails. From the RC on, abi/libjinja2cpp.so.<N>.cxx<std>.abi
# is the reference and the gate fails
# - on an incompatible change: any change left once added symbols are ignored (removed or
#   changed functions and variables, changed layouts of the types they use). The way out is
#   to bump SOVERSION and replace the baseline with the new dump in the same pull request;
# - when the baseline's SONAME differs from the library's, so that a SOVERSION bump cannot
#   land without its baseline.
set -uo pipefail

std=${1:?usage: abi_report.sh <std>|c}
if [ "$std" = c ]; then
    what="the C API"
    pattern='libjinja2cpp_c.so.*.abi'
    bump='JINJA2CPP_C_SOVERSION in cmake/c_api.cmake and J2_ABI_VERSION'
    artifact='abi-cxx23'
else
    what="C++$std"
    pattern="libjinja2cpp.so.*.cxx$std.abi"
    bump='SOVERSION in CMakeLists.txt'
    artifact="abi-cxx$std"
fi
first() { find "$1" -maxdepth 1 -name "$pattern" 2>/dev/null | sort | head -n 1; }
current=$(first .abi)
baseline=$(first abi)
mode=gate
if [ -z "$baseline" ]; then
    mode=report
    baseline=$(first .abi-base)
fi
summary=${GITHUB_STEP_SUMMARY:-/dev/null}
report=.abi/abidiff.txt
if [ "$std" = c ]; then report=.abi/abidiff-c.txt; fi

if [ -z "$current" ]; then
    echo "::error::no ABI dump for $what in .abi/"
    exit 1
fi
if [ -z "$baseline" ]; then
    echo "No previous ABI dump for $what yet: nothing to compare." | tee -a "$summary"
    exit 0
fi

abidiff --suppressions abi/suppressions.ini --no-show-locs "$baseline" "$current" > "$report" 2>&1
rc=$?
cat "$report"
# Without the added symbols, any remaining change is a break: abidiff sets bit 8 only for
# removed symbols and vtable changes, and reports a changed layout (a new Settings field, a
# Value alternative, a widened member) with bit 4 alone
abidiff --suppressions abi/suppressions.ini --no-show-locs --no-added-syms "$baseline" "$current" > /dev/null 2>&1
break_rc=$?

soname() { grep -o -m 1 "soname='[^']*'" "$1" | cut -d"'" -f2; }
verdict="no ABI change"
if (( (rc | break_rc) & 3 )); then
    verdict="abidiff failed (exit $rc, $break_rc)"
elif (( break_rc & 12 )); then
    verdict="incompatible ABI change"
elif (( rc & 4 )); then
    verdict="compatible ABI change (additions)"
fi

{
    echo "### ABI, $what: $verdict"
    echo
    echo "Compared with \`$baseline\` ($mode mode)."
    if (( rc != 0 )); then
        echo
        echo '<details><summary>abidiff report</summary>'
        echo
        echo '```'
        head -n 400 "$report"
        echo '```'
        echo '</details>'
    fi
} >> "$summary"

if [ "$mode" = report ]; then
    if (( (rc | break_rc) & 3 )); then
        echo "::warning::$verdict; report mode does not fail"
    elif (( break_rc & 12 )); then
        echo "::notice::$what: $verdict against the last master build (report only until the 2.0 RC)"
    fi
    exit 0
fi
if (( (rc | break_rc) & 3 )); then
    echo "::error::$verdict"
    exit 1
fi
# A SOVERSION bump is only complete with its baseline: until the committed dump carries the
# new SONAME, every later break would pass as "SONAME differs"
if [ "$(soname "$baseline")" != "$(soname "$current")" ]; then
    echo "::error::$what: the library's SONAME is $(soname "$current") but $baseline is for $(soname "$baseline"). Replace the baseline with the job's dump (artifact $artifact) in the same pull request as the SOVERSION bump (docs/tasks/0076)."
    exit 1
fi
if (( break_rc & 12 )); then
    echo "::error::$what: $verdict without a SOVERSION bump. Bump $bump and replace abi/ with the job's dump (artifact $artifact), or keep the ABI (docs/tasks/0076)."
    exit 1
fi
exit 0
