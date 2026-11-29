#!/bin/bash
# open-simh-extended/tests/duv11/run_tests.sh  v1
# DU11/DUV11 tests (pdp11_duv.c, BOOT DUn/DUVn).  Run in this directory:
#   MACRO11=/path/macro11 LOADERS=/dir/with/SECDUV.SYS,TERDUV.SYS \
#   ./run_tests.sh BINDIR [U1 U2 U3 V1 B1 B2 B3 B4 K1]
# BINDIR has pdp11, microvax2 (and microvax3900, microvax1 for V1).
# B2 and B4 need DEC's SECDUV.SYS/TERDUV.SYS (DECnet-11M kit [136,54];
# SKIP without LOADERS).  Prints PASS, FAIL or SKIP per test.
BIN=$(readlink -f "${1:?BINDIR}"); shift
MACRO11=${MACRO11:-macro11}
TESTS=${*:-U1 U2 U3 V1 B1 B2 B3 B4 K1}
fail=0
res() { echo "$1 $2"; if [ "$2" = FAIL ]; then fail=1; fi; return 0; }
# a run passes when it prints its PASS line and no assertion or command error
ok() { grep -q "$2" "$1" && ! grep -q "Assertion failed\|Address space exceeded\|Invalid argument\|Non-existent" "$1"; }
pkill -f "^$BIN/pdp11 " 2>/dev/null     # stale runs (anchored: not this script)
for t in $TESTS; do
    case $t in
    U1) $BIN/pdp11 u1.ini < /dev/null > u1.out 2>&1
        ok u1.out U1-PASS && res U1 PASS || res U1 FAIL ;;
    U2) python3 -I mac2ini.py $MACRO11 u2.mac u2_prog.ini > /dev/null || { res U2 FAIL; continue; }
        timeout 120 $BIN/pdp11 u2.ini < /dev/null > u2.out 2>&1
        ok u2.out U2-PASS && grep -q "dropped=2, received=1" u2.out && res U2 PASS || res U2 FAIL ;;
    U3) python3 -I mac2ini.py $MACRO11 u3.mac u3_prog.ini > /dev/null || { res U3 FAIL; continue; }
        timeout 120 $BIN/pdp11 u3.ini < /dev/null > u3.out 2>&1
        ok u3.out U3-PASS && res U3 PASS || res U3 FAIL ;;
    V1) r=PASS
        for s in microvax2 microvax3900 microvax1; do
            [ -x $BIN/$s ] || continue
            $BIN/$s v1.ini < /dev/null > v1_$s.out 2>&1
            ok v1_$s.out V1-PASS || r=FAIL
        done
        res V1 $r ;;
    B1) python3 -I ../dmv11_boot/mopctl.py 21421 --listen --ignorefirst --devtype 2 --text "DUV BOOT OK" > b1.mop 2>&1 &
        timeout 120 $BIN/pdp11 b1.ini < /dev/null > b1.out 2>&1; wait
        ok b1.out B1-PASS && grep -q "DUV BOOT OK" b1.out && grep -q "^PASS" b1.mop && res B1 PASS || res B1 FAIL ;;
    B3) python3 -I ../dmv11_boot/mopctl.py 21423 --listen --ignorefirst --devtype 2 --text "DU BOOT OK" > b3.mop 2>&1 &
        timeout 120 $BIN/pdp11 b3.ini < /dev/null > b3.out 2>&1; wait
        ok b3.out B3-PASS && grep -q "DU BOOT OK" b3.out && grep -q "^PASS" b3.mop && res B3 PASS || res B3 FAIL ;;
    B2|B4)
        if [ -z "$LOADERS" ] || [ ! -f "$LOADERS/SECDUV.SYS" ]; then res $t SKIP; continue; fi
        $MACRO11 -ysl 8 ../dmc_boot/hello.mac -o hello.obj -l hello.lst > /dev/null &&
            python3 -I ../dmv11_vmsload/obj2tsk.py hello.obj HELLO > /dev/null || { res $t FAIL; continue; }
        port=21422; ini=b2.ini; [ $t = B4 ] && { port=21424; ini=b4.ini; }
        lt=$(echo $t | tr A-Z a-z)
        python3 -I mophost.py $port "$LOADERS/SECDUV.SYS" "$LOADERS/TERDUV.SYS" hello.tsk > $lt.mop 2>&1 &
        timeout 120 $BIN/pdp11 $ini < /dev/null > $lt.out 2>&1; wait
        grep -q "HELLO from the VMS load host" $lt.out && grep -q "^PASS" $lt.mop && res $t PASS || res $t FAIL ;;
    K1) $BIN/pdp11 k1.ini < /dev/null > k1.out 2>&1
        ok k1.out K1-PASS && grep -q "DUP .*DUP11 bit synchronous" k1.out && res K1 PASS || res K1 FAIL ;;
    *)  echo "unknown test $t"; fail=1 ;;
    esac
done
exit $fail
