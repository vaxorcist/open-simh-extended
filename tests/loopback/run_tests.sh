#!/bin/sh
# open-simh-extended/tests/loopback/run_tests.sh  v1 (2026-12-01)
#
# Loopback connectors (ATTACH ... LOOPBACK) and the boards' maintenance
# loops (known issues 146-151).  Usage, from this directory:
#
#   ./run_tests.sh BINDIR      (needs pdp11 and vax780; L5 needs pexpect)
#
# L1-L4: the scripts print "EXPECT n" before each EXAMINE; the value
# examined must be n.  L5: Python test of the DHU11 modes.  L6, L7: count
# the "attached to Loopback" lines and look for errors.

B=${1:?usage: run_tests.sh BINDIR}
OUT=${OUT:-/tmp/loopback_tests}
mkdir -p "$OUT"

# compare: each "EXPECT n" with the value of the next "addr:<tab>value" line
check_expect () {   # $1 test name, $2 output file
    awk -v t="$1" '
        /^EXPECT / { want = $2; next }
        want != "" && /^[0-7]+:[ \t]+[0-7]+/ { n++
            if ($2 == want) ok++; else { bad++; print t ": got " $2 ", expected " want }
            want = "" }
        END { if (n == 0) print t " FAIL (no checks)"
              else if (bad) print t " FAIL (" ok " of " n ")"
              else print t " PASS (" n " checks)" }' "$2"
}

for t in l1_dz l2_du l3_dl l4_dh; do
    timeout -s KILL 60 "$B/pdp11" $t.ini < /dev/null > "$OUT/$t.out" 2>&1
    check_expect "$(echo $t | cut -c1-2 | tr a-z A-Z)" "$OUT/$t.out"
done

if python3 -I l5_vh.py "$B" > "$OUT/l5_vh.out" 2>&1 && grep -q "ALL PASS" "$OUT/l5_vh.out"; then
    echo "L5 PASS"
else
    echo "L5 FAIL"; cat "$OUT/l5_vh.out"
fi

timeout -s KILL 60 "$B/pdp11" l6_attach.ini < /dev/null > "$OUT/l6.out" 2>&1
n=$(grep -c -i 'attached to .*Loopback' "$OUT/l6.out")
e=$(grep -c -i 'error\|invalid\|must be specified\|ambiguous' "$OUT/l6.out")
[ "$n" = 6 ] && [ "$e" = 0 ] && echo "L6 PASS" || echo "L6 FAIL ($n attached, $e errors)"

timeout -s KILL 60 "$B/vax780" l7_dmf.ini < /dev/null > "$OUT/l7.out" 2>&1
n=$(grep -c -i 'attached to Loopback' "$OUT/l7.out")
[ "$n" = 1 ] && echo "L7 PASS" || echo "L7 FAIL"
