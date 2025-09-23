#!/usr/bin/env bash
# fwdebug.sh: Automate debugging Firmware execution using core dumps, GDB thread analysis, and Valgrind memory leak checks.

set -euo pipefail

usage() {
  echo "Usage: $0 <ELF_BINARY> <CORE_DUMP> [-- <program_args>]"
  echo
  echo "Arguments:" 
  echo "  ELF_BINARY   Path to the compiled ELF executable."
  echo "  CORE_DUMP     Path to the core dump file."
  echo "  program_args  (Optional) Arguments to pass when running under Valgrind."
  exit 1
}

if [[ $# -lt 2 ]]; then
  usage
fi

debug_log="debug.log"
# Truncate or create log file
echo "[*] Debug session started at $(date)" > "$debug_log"
\# Check and set core dump size limit
current_limit=$(ulimit -c)
if [[ "$current_limit" != "unlimited" ]]; then
  echo "[*] ulimit -c is set to $current_limit. Setting to unlimited." | tee -a "$debug_log"
  ulimit -c unlimited
fi

ELF_BINARY=$1
CORE_DUMP=$2
shift 2
PROGRAM_ARGS=("$@")

if [[ ! -x "$ELF_BINARY" ]]; then
  echo "Error: ELF binary '$ELF_BINARY' not found or not executable." | tee -a "$debug_log" >&2
  exit 2
fi
if [[ ! -f "$CORE_DUMP" ]]; then
  echo "Error: Core dump '$CORE_DUMP' not found." | tee -a "$debug_log" >&2
  exit 3
fi

# GDB thread backtrace analysis
echo "[*] Running GDB thread analysis on core dump..." | tee -a "$debug_log"
gdb -q --batch \
    -ex "set pagination off" \
    -ex "thread apply all bt full" \
    -ex "quit" \
    "$ELF_BINARY" "$CORE_DUMP" 2>&1 | tee -a "$debug_log"

# Valgrind memory leak detection
echo "[*] Running Valgrind memory leak check..." | tee -a "$debug_log"
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes \
         --threads=yes "$ELF_BINARY" "${PROGRAM_ARGS[@]}" 2>&1 | tee -a "$debug_log"

echo "[*] Debugging session complete at $(date)" | tee -a "$debug_log"
