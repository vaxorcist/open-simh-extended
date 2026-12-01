#!/bin/bash
# open-simh-extended/tests/help_audit/build.sh - v1
#
# Builds the audit binaries: for each simulator named on the command line,
# take the compiler command the makefile would run (make -n -B <sim>), build
# with -O0 instead of -O2, link audit_dump.c in, and write the binary to
# /tmp/audit/bin/<sim> (the fork's BIN directory is not touched).
#
# Usage: build.sh pdp11 vax vax780 ...
# Needs: the fork checked out in $SRC (default /home/claude/kmcvec).
SRC=${SRC:-/home/claude/kmcvec}
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p /tmp/audit/bin
cd "$SRC" || exit 1
for s in "$@"; do
  # the makefile's gcc line for this simulator (microvax3900 is a copy of vax)
  cmd=$(make -n -B "$s" 2>/dev/null | grep -E "^gcc .* -o BIN/$s " | head -1)
  [ -z "$cmd" ] && { echo "SKIP $s (no compiler line)"; continue; }
  cmd=$(echo "$cmd" | sed -e 's/ -O2 / -O0 /' \
        -e "s| -o BIN/$s | $HERE/audit_dump.c -o /tmp/audit/bin/$s |")
  eval "$cmd" > /tmp/audit/build_$s.log 2>&1 && echo "OK $s" || echo "FAIL $s"
done
