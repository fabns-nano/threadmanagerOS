#!/usr/bin/env bash
# fwrun.sh: Execute the Release ELF and log its output.

set -euo pipefail

usage() {
  echo "Usage: $0 <ELF_NAME> [-- <program_args>]"
  echo
  echo "Arguments:" 
  echo "  ELF_NAME     Name of the executable in build/release"
  echo "  program_args (Optional) Arguments to pass to the executable"
  #exit 1
}

target="ThreadManager"
# usage

# if [[ "$#" -eq 1 ]]; then
#   # target=$1
# fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
RELEASE_DIR="$PROJECT_ROOT/build-release"
DEBUG_DIR="$PROJECT_ROOT/build-debug"
LOG_FILE="$PROJECT_ROOT/scripts/build_release_execution.log"
PID_FILE="$PROJECT_ROOT/scripts/process.pid"

# /shift
PROGRAM_ARGS=("$@") # use in "[*] Running $EXECUTABLE with args: ${PROGRAM_ARGS[*]}"

# check if ELF is either in build-release or build-debug
if [[ -x "$RELEASE_DIR/$target" ]]; then
  :
elif [[ -x "$DEBUG_DIR/$target" ]]; then
  RELEASE_DIR="$DEBUG_DIR"
else
  echo "Error: Executable '$target' not found in build-release or build-debug." >&2
  exit 1
fi

EXECUTABLE="$RELEASE_DIR/$target"
start_time="$(date '+%Y-%m-%d %H:%M:%S')"
echo "[*] Starting execution at $start_time" | tee -a "$LOG_FILE"

if [[ ${#PROGRAM_ARGS[@]} -gt 0 ]]; then
echo "[*] Running $EXECUTABLE with args: ${PROGRAM_ARGS[*]}" | tee "$LOG_FILE"
else
echo "[*] Running $EXECUTABLE with no arguments" | tee "$LOG_FILE"
fi

nohup "$EXECUTABLE" "${PROGRAM_ARGS[@]}" >> "$LOG_FILE" 2>&1 & pid=$!

set fwpid

disown $pid
echo "[*] Detached PID: $pid" | tee -a "$LOG_FILE"

echo "$pid" > "$PID_FILE"

echo "[*] Launched execution. See launch log at $LOG_FILE"
exit 0
