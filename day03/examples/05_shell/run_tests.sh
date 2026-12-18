#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)

cd "$script_dir"

source_file="../02_fsm/fsm.c"
program="./fsm_test"

passed=0
failed=0

echo "[BUILD] compiling fsm.c"

gcc -std=c11 -Wall -Wextra -Wpedantic -g -O0 \
    "$source_file" -o "$program"

run_case()
{
    local name="$1"
    local expected_status="$2"
    local expected_output="$3"

    shift 3

    local actual
    local status

    if actual=$("$program" "$@" 2>&1); then
        status=0
    else
        status=$?
    fi

    if [[ "$status" -eq "$expected_status" &&
          "$actual" == "$expected_output" ]]; then
        printf '[PASS] %s\n' "$name"
        passed=$((passed + 1))
    else
        printf '[FAIL] %s\n' "$name"

        printf 'Expected exit: %s\n' "$expected_status"
        printf 'Actual exit:   %s\n' "$status"

        printf 'Expected output:\n%s\n' "$expected_output"
        printf 'Actual output:\n%s\n' "$actual"

        failed=$((failed + 1))
    fi
}

run_case \
    "initial state" \
    0 \
    $'INITIAL IDLE\nFINAL IDLE'

run_case \
    "start and stop" \
    0 \
    $'INITIAL IDLE\nIDLE -> RUNNING\nRUNNING -> IDLE\nFINAL IDLE' \
    START STOP

run_case \
    "fault and recovery" \
    0 \
    $'INITIAL IDLE\nIDLE -> RUNNING\nRUNNING -> FAULT\nFAULT -> RECOVERY\nRECOVERY -> IDLE\nFINAL IDLE' \
    START ERROR RESET READY

run_case \
    "reject start in fault" \
    0 \
    $'INITIAL IDLE\nIDLE -> RUNNING\nRUNNING -> FAULT\nREJECT START at FAULT\nFINAL FAULT' \
    START ERROR START

run_case \
    "fault during recovery" \
    0 \
    $'INITIAL IDLE\nIDLE -> FAULT\nFAULT -> RECOVERY\nRECOVERY -> FAULT\nFINAL FAULT' \
    ERROR RESET ERROR

run_case \
    "reject duplicate start" \
    0 \
    $'INITIAL IDLE\nIDLE -> RUNNING\nREJECT START at RUNNING\nFINAL RUNNING' \
    START START

if unknown_output=$("$program" JUMP 2>&1 >/dev/null); then
    unknown_status=0
else
    unknown_status=$?
fi

if [[ "$unknown_status" -eq 2 &&
      "$unknown_output" == "UNKNOWN JUMP" ]]; then
    echo "[PASS] unknown event"
    passed=$((passed + 1))
else
    echo "[FAIL] unknown event"
    printf 'Exit: %s\n' "$unknown_status"
    printf 'Error: %s\n' "$unknown_output"
    failed=$((failed + 1))
fi

printf 'SUMMARY passed=%d failed=%d\n' "$passed" "$failed"

if [[ "$failed" -ne 0 ]]; then
    exit 1
fi

exit 0
