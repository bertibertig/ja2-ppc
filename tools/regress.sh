#!/usr/bin/env bash
set -uo pipefail

# The automatic regression suite on the 32-bit Linux host build (from
# Siedler 4 PPC): runs the cases of tests/regress.txt one after the other.
# A case passes when the autotest script ends with result=pass (and the
# case's extra regex matches). Screenshots are PPM files in the case's
# folder; compare them with tools/compare_screens.py where it matters.
#
#   tools/regress.sh [quick|full] [--emu] [name...]   default: quick
#
# --emu also runs every case's script on the Mac build in the QEMU VM with
# MacDbgAgent (tools/os9-emu.sh agent-start; macdbg target qemu-os9), so
# byte-order and Toolbox errors show up without the PowerBook.
#
# Output per case in .regress/<name>/ (run.log, *.ppm), summary in
# .regress/summary.txt. Exit code 0 only when nothing failed. The host
# build finds logic errors; acceptance stays on the PowerBook
# (tools/machw.py autotest, docs/playtest.md).

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT="$ROOT_DIR/.regress"
TIER=quick
EMU=0
NAMES=()
for argument in "$@"; do
    case "$argument" in
        quick|full) TIER=$argument ;;
        --emu) EMU=1 ;;
        *) NAMES+=("$argument") ;;
    esac
done

cd "$ROOT_DIR"
mkdir -p "$OUT"
printf 'building the host build\n'
tools/host_run.sh --build-only >"$OUT/build.log" 2>&1 || { tail -n 20 "$OUT/build.log"; exit 1; }
if (( EMU )); then
    printf 'building the Mac build\n'
    cmake --build retro68/build-german-debug >"$OUT/build-mac.log" 2>&1 ||
        { tail -n 20 "$OUT/build-mac.log"; exit 1; }
    python3 tools/machw.py --target qemu-os9 call status '{}' 2>/dev/null | grep -q '"version"' ||
        { printf 'no agent VM: tools/os9-emu.sh agent-start\n'; exit 1; }
fi

pass=0 fail=0
summary="$OUT/summary.txt"
printf 'regress %s  %s  %s\n' "$TIER" "$(git rev-parse --short HEAD)" "$(date '+%Y-%m-%d %H:%M')" >"$summary"

while read -r tier name script timeout regex; do
    [[ -z "$tier" || "$tier" == \#* ]] && continue
    if (( ${#NAMES[@]} )); then
        [[ " ${NAMES[*]} " == *" $name "* ]] || continue
    elif [[ "$TIER" == quick && "$tier" != quick ]]; then
        continue
    fi
    dir="$OUT/$name"
    rm -rf "$dir"
    mkdir -p "$dir"
    printf '%-16s ' "$name"
    start=$SECONDS
    (cd "$dir" && SGP_HOST_AUTOTEST="$ROOT_DIR/tests/autotest/$script" SGP_HOST_OUT=. \
        timeout "$timeout" "$ROOT_DIR/tools/host_run.sh" >run.log 2>&1)
    status=$?
    result=$(grep -o 'result=[a-z]*' "$dir/run.log" | tail -n 1)
    verdict=FAIL
    if [[ "$result" == result=pass ]] && { [[ -z "$regex" ]] || grep -qE "$regex" "$dir/run.log"; }; then
        verdict=pass
    fi
    [[ $status == 124 ]] && result="killed after ${timeout}s"
    line=$(printf '%-16s %-5s %4ss  %s' "$name" "$verdict" $((SECONDS - start)) "${result:-no result (exit $status)}")
    printf '%s\n' "${line#"$name"}" | sed 's/^ *//'
    printf '%s\n' "$line" >>"$summary"
    if [[ $verdict == pass ]]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        grep -E 'Autotest: .*FAIL' "$dir/run.log" | head -n 5 | sed 's/^/    /'
    fi
    if (( EMU )); then
        printf '%-16s ' "$name/emu"
        start=$SECONDS
        python3 tools/machw.py --target qemu-os9 autotest "tests/autotest/$script" \
            --out "$dir/emu" --max-wait "$((timeout * 3))" >"$dir/emu.log" 2>&1
        result=$(grep -o '^result: [a-z]*' "$dir/emu.log" | tail -n 1)
        verdict=FAIL
        [[ "$result" == "result: pass" ]] && verdict=pass
        line=$(printf '%-16s %-5s %4ss  %s' "$name/emu" "$verdict" $((SECONDS - start)) "${result:-no result}")
        printf '%s\n' "${line#"$name/emu"}" | sed 's/^ *//'
        printf '%s\n' "$line" >>"$summary"
        if [[ $verdict == pass ]]; then pass=$((pass + 1)); else fail=$((fail + 1)); fi
    fi
done <"$ROOT_DIR/tests/regress.txt"

printf '%d passed, %d failed\n' "$pass" "$fail" | tee -a "$summary"
(( fail == 0 ))
