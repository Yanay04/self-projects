#!/usr/bin/env bash
#**********************************************
# Written by: Yanay Shem Tov
#
# Description: one-shot CloudOnUs integration run (needs sudo + the nbd module).
#  Builds the server and test_plugin.so, starts the server in the background,
#  drives a real ext4 filesystem on the device while the log is shown live,
#  hot-loads the plugin, stops the server through its stdin (Enter) and
#  prints a PASS / FAIL summary.
#
# usage: app/test/run_integration.sh [device] [sizeMiB]
#**********************************************

set -u

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
DEVICE="${1:-/dev/nbd0}"
SIZE_MIB="${2:-128}"
DEVICE_NAME="$(basename "$DEVICE")"

BIN="$ROOT/app/bin/cloudonus_integration"
PLUGIN="$ROOT/app/bin/test_plugin.so"
WATCHED="$ROOT/app/bin/plugins"
LOG="$ROOT/log/integration.txt"
MNT="/mnt/cloud"

WORK="$(mktemp -d)"
FIFO="$WORK/server_stdin"
SERVER_OUT="$WORK/server_out.txt"
BIG_FILE="$WORK/big.bin"
EXPECTED_NOTES=$'hello CloudOnUs\nline 2, written live'

PASSED=0
FAILED=0
SERVER_PID=""
TAIL_PID=""

# ======== helpers ========
Step()
{
    printf '\n\033[1;34m== %s\033[0m\n' "$1"
}

Pass()
{
    printf '\033[1;32mPASS\033[0m %s\n' "$1"
    PASSED=$((PASSED + 1))
}

Fail()
{
    printf '\033[1;31mFAIL\033[0m %s\n' "$1"
    FAILED=$((FAILED + 1))
}

# Check "<description>" <command...>
Check()
{
    local description="$1"
    shift

    if "$@"; then
        Pass "$description"
    else
        Fail "$description"
    fi
}

# WaitFor <seconds> <command...>: polls every 0.1s
WaitFor()
{
    local seconds="$1"
    shift

    for ((i = 0; i < seconds * 10; ++i)); do
        if "$@"; then
            return 0
        fi
        sleep 0.1
    done

    return 1
}

IsServerAlive()
{
    [[ -n "$SERVER_PID" ]] && ps -p "$SERVER_PID" > /dev/null
}

IsServerDown()
{
    ! IsServerAlive
}

IsDeviceUp()
{
    [[ "$(cat "/sys/block/$DEVICE_NAME/size")" != "0" ]]
}

CountInLog()
{
    grep -c -- "$1" "$LOG" 2> /dev/null || true
}

# ======== steps ========
MakeFilesystem()
{
    sudo mkfs.ext4 -q -F "$DEVICE"
}

Mount()
{
    sudo mkdir -p "$MNT" && sudo mount "$DEVICE" "$MNT"
}

Remount()
{
    # after umount the page cache is gone: every read below hits the server
    sudo umount "$MNT" && sudo mount "$DEVICE" "$MNT"
}

WriteNotes()
{
    echo "hello CloudOnUs" | sudo tee "$MNT/notes.txt" > /dev/null && sync
}

AppendNotes()
{
    echo "line 2, written live" | sudo tee -a "$MNT/notes.txt" > /dev/null && sync
}

CopyBigFile()
{
    head -c 20M /dev/urandom > "$BIG_FILE" && sudo cp "$BIG_FILE" "$MNT/big.bin" && sync
}

WritesReachedServer()
{
    [[ "$(CountInLog 'WRITE (HIGH)')" -gt 0 ]]
}

NotesMatch()
{
    [[ "$(cat "$MNT/notes.txt")" == "$EXPECTED_NOTES" ]]
}

BigFileMatches()
{
    cmp -s "$BIG_FILE" "$MNT/big.bin"
}

PluginLoaded()
{
    [[ "$(CountInLog 'Entered SOLoader::Load')" -gt 0 ]] &&
        [[ "$(CountInLog 'load failed')" -eq 0 ]]
}

HotLoadPlugin()
{
    cp "$PLUGIN" "$WATCHED/" && WaitFor 3 PluginLoaded
}

StopServer()
{
    echo >&3                       # Enter -> StdinInputSource -> StopTask -> CPF::Stop
    WaitFor 10 IsServerDown
}

StoppedCleanly()
{
    [[ "$(CountInLog 'stopped successfully')" -gt 0 ]]
}

NoErrorsInLog()
{
    [[ "$(CountInLog '\[ERROR\]')" -eq 0 ]]
}

Cleanup()
{
    if mountpoint -q "$MNT"; then
        sudo umount "$MNT"
    fi

    if IsServerAlive; then
        echo >&3 2> /dev/null
        WaitFor 5 IsServerDown || sudo kill -INT "$SERVER_PID" 2> /dev/null
    fi

    if [[ -n "$TAIL_PID" ]]; then
        kill "$TAIL_PID" 2> /dev/null
    fi

    exec 3>&- 2> /dev/null
    rm -rf "$WORK"
}

trap Cleanup EXIT

# ======== run ========
Step "sudo and the nbd module"
sudo -v || exit 1
lsmod | grep -q '^nbd ' || sudo modprobe nbd || exit 1

if [[ ! -b "$DEVICE" ]]; then
    echo "no block device $DEVICE"
    exit 1
fi

if IsDeviceUp; then
    echo "$DEVICE is already in use"
    exit 1
fi

Step "build"
make -C "$ROOT" clean_app app/bin/cloudonus_integration app/bin/test_plugin.so || exit 1
mkdir -p "$WATCHED" "$ROOT/log"
sudo rm -f "$LOG"

Step "start the server (stdin is a fifo the script writes Enter to)"
mkfifo "$FIFO"
exec 3<> "$FIFO"                   # keep a writer open: the server's stdin never sees EOF
sudo "$BIN" "$DEVICE" "$SIZE_MIB" "$WATCHED" "$LOG" < "$FIFO" > "$SERVER_OUT" 2>&1 &
SERVER_PID=$!

Check "device $DEVICE is up" WaitFor 10 IsDeviceUp

# live view of the tasks while the steps run
tail -n0 -F "$LOG" 2> /dev/null > >(grep --line-buffered -E 'WRITE|READ|plugin|SOLoader::Load|ERROR' |
                                    sed -u 's/^/    log| /') &
TAIL_PID=$!

Step "filesystem on the device"
Check "mkfs.ext4" MakeFilesystem
Check "mount on $MNT" Mount

Step "write files live (watch the WRITE lines)"
Check "write notes.txt + sync" WriteNotes
sleep 1
Check "append to notes.txt + sync" AppendNotes
sleep 1
Check "copy a 20 MiB random file + sync" CopyBigFile
Check "WRITE requests reached the server" WritesReachedServer

Step "read back through the server"
Check "umount + mount (drops the page cache)" Remount
Check "notes.txt content is exact" NotesMatch
Check "big.bin is identical (cmp)" BigFileMatches

Step "plug & play: hot load"
Check "test_plugin.so loaded while the server runs" HotLoadPlugin

Step "stop"
sudo umount "$MNT"
Check "server stops on Enter" StopServer
sleep 0.5
Check "clean shutdown in the log" StoppedCleanly
Check "no ERROR lines in the log" NoErrorsInLog

# ======== summary ========
kill "$TAIL_PID" 2> /dev/null
TAIL_PID=""

printf '\n\033[1m%d passed, %d failed\033[0m\n' "$PASSED" "$FAILED"

if [[ 0 -ne "$FAILED" ]]; then
    printf '\nserver output:\n'
    cat "$SERVER_OUT"
    printf '\nfull log: %s\n' "$LOG"
    exit 1
fi

exit 0
