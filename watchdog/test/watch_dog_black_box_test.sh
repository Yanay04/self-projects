#!/bin/bash

BUILD_TYPE="$1"
APP="./bin/$BUILD_TYPE/watch_dog_black_box_test"
LOG_FILE="./bin/$BUILD_TYPE/watch_dog.log"

START_WAIT=8
RECOVERY_WAIT=15
STOP_WAIT=8
POLL_INTERVAL=1

TEMP_DIR=""
INITIAL_PID=""
RECOVERED_PID=""
TESTS_PASSED=0
TESTS_FAILED=0
START_MS="N/A"
STOP_MS="N/A"

GREEN='\033[0;32m'
RED='\033[0;31m'
CYAN='\033[0;36m'
RESET='\033[0m'

print_summary()
{
    printf '\n%s\n' "===================================================="
    printf ' WATCHDOG BLACK-BOX TEST SUMMARY\n'
    printf '%s\n' "===================================================="
    printf '%-34s %s\n' "Build type:" "$BUILD_TYPE"
    printf '%-34s %s\n' "Tests passed:" "$TESTS_PASSED"
    printf '%-34s %s\n' "Tests failed:" "$TESTS_FAILED"
    printf '%-34s %s ms\n' "WDStart blocking time:" "$START_MS"
    printf '%-34s %s ms\n' "WDStop blocking time:" "$STOP_MS"

    if [ "$TESTS_FAILED" -eq 0 ]
    then
        printf '%-34s %b[PASS]%b\n' "Final result:" "$GREEN" "$RESET"
    else
        printf '%-34s %b[FAIL]%b\n' "Final result:" "$RED" "$RESET"
    fi

    printf '%s\n' "===================================================="
}

pass_test()
{
    TEST_NUMBER="$1"
    TEST_NAME="$2"
    TESTS_PASSED=$((TESTS_PASSED + 1))
    printf '%b[PASS]%b Test %s passed - %s\n' "$GREEN" "$RESET" "$TEST_NUMBER" "$TEST_NAME"
}

fail_test()
{
    TEST_NUMBER="$1"
    TEST_NAME="$2"
    TESTS_FAILED=$((TESTS_FAILED + 1))
    printf '%b[FAIL]%b Test %s failed - %s\n' "$RED" "$RESET" "$TEST_NUMBER" "$TEST_NAME"
    print_summary
    exit 1
}

cleanup()
{
    if [ -n "$RECOVERED_PID" ]
    then
        kill -TERM "$RECOVERED_PID" 2>/dev/null
    fi

    if [ -n "$INITIAL_PID" ]
    then
        kill -KILL "$INITIAL_PID" 2>/dev/null
    fi

    if [ -n "$TEMP_DIR" ] && [ -d "$TEMP_DIR" ]
    then
        rm -rf "$TEMP_DIR"
    fi
}

wait_for_pid_count()
{
    RESULT_FILE="$1"
    EXPECTED_COUNT="$2"
    MAX_WAIT="$3"
    ELAPSED=0

    while [ "$ELAPSED" -lt "$MAX_WAIT" ]
    do
        ACTUAL_COUNT=$(awk 'NF {count++} END {print count + 0}' "$RESULT_FILE" 2>/dev/null)
        ACTUAL_COUNT=${ACTUAL_COUNT:-0}
        if [ "$ACTUAL_COUNT" -ge "$EXPECTED_COUNT" ]
        then
            return 0
        fi

        sleep "$POLL_INTERVAL"
        ELAPSED=$((ELAPSED + POLL_INTERVAL))
    done

    return 1
}

wait_for_exit()
{
    PID="$1"
    MAX_WAIT="$2"
    ELAPSED=0

    while [ "$ELAPSED" -lt "$MAX_WAIT" ]
    do
        if ! kill -0 "$PID" 2>/dev/null
        then
            return 0
        fi

        sleep "$POLL_INTERVAL"
        ELAPSED=$((ELAPSED + POLL_INTERVAL))
    done

    return 1
}

if [ "$BUILD_TYPE" != "debug" ] && [ "$BUILD_TYPE" != "release" ]
then
    echo "Usage: $0 <debug|release>"
    exit 1
fi

trap cleanup EXIT INT TERM

printf '%bRunning Watchdog black-box tests - %s%b\n\n' "$CYAN" "$BUILD_TYPE" "$RESET"

rm -f "$LOG_FILE"

if ! WD_TEST_MODE=invalid "$APP"
then
    fail_test 1 "Public argument validation and stop-before-start"
fi
pass_test 1 "Public argument validation and stop-before-start"

if ! WD_TEST_MODE=start_stop "$APP"
then
    fail_test 2 "Concurrent WDStart and WDStop"
fi
pass_test 2 "Concurrent WDStart and WDStop"

if ! WD_TEST_MODE=repeat "$APP"
then
    fail_test 3 "Repeated public lifecycle"
fi
pass_test 3 "Repeated public lifecycle"

if ! WD_TEST_MODE=signal_restore "$APP"
then
    fail_test 4 "SIGUSR1 restoration after WDStop"
fi
pass_test 4 "SIGUSR1 restoration after WDStop"

MEASURE_OUTPUT=$(WD_TEST_MODE=measure "$APP")
if [ $? -ne 0 ]
then
    fail_test 5 "Public lifecycle and timing"
fi
START_MS=$(printf '%s\n' "$MEASURE_OUTPUT" | awk -F= '$1 == "WDSTART_MS" {print $2}')
STOP_MS=$(printf '%s\n' "$MEASURE_OUTPUT" | awk -F= '$1 == "WDSTOP_MS" {print $2}')
if [ -z "$START_MS" ] || [ -z "$STOP_MS" ]
then
    fail_test 5 "Public lifecycle and timing"
fi
pass_test 5 "Public lifecycle and timing"

if [ ! -s "$LOG_FILE" ]
then
    fail_test 6 "User-provided log path"
fi
pass_test 6 "User-provided log path"

TEMP_DIR=$(mktemp -d /tmp/watch_dog_black_box.XXXXXX)
RESULT_FILE="$TEMP_DIR/pids"
WD_TEST_MODE=protect WD_TEST_RESULT_PATH="$RESULT_FILE" "$APP" &
INITIAL_PID=$!

if ! wait_for_pid_count "$RESULT_FILE" 1 "$START_WAIT" || ! kill -0 "$INITIAL_PID" 2>/dev/null
then
    fail_test 7 "Protected application startup"
fi
pass_test 7 "Protected application startup"

kill -KILL "$INITIAL_PID" 2>/dev/null
wait "$INITIAL_PID" 2>/dev/null

if ! wait_for_pid_count "$RESULT_FILE" 2 "$RECOVERY_WAIT"
then
    fail_test 8 "User application recovery"
fi

RECOVERED_PID=$(awk 'NF {pid=$1} END {print pid}' "$RESULT_FILE")
if [ -z "$RECOVERED_PID" ] || [ "$RECOVERED_PID" = "$INITIAL_PID" ] || \
   ! kill -0 "$RECOVERED_PID" 2>/dev/null
then
    fail_test 8 "User application recovery"
fi
pass_test 8 "User application recovery with a new PID"

kill -TERM "$RECOVERED_PID" 2>/dev/null
if ! wait_for_exit "$RECOVERED_PID" "$STOP_WAIT"
then
    fail_test 9 "Public shutdown after recovery"
fi
RECOVERED_PID=""
pass_test 9 "Public shutdown after recovery"

print_summary