#!/bin/bash
# open-simh-extended/tests/debna/p2_8800.sh  v1
# DECnet pair VAX 8800 <-> MicroVAX II (docs/VAX8800_plan.md phase 7): VMS
# V4.7 on a VAX 8800 with the DEBNA (p2_8800.ini) and on a MicroVAX II with
# its DELQA (p2_mv2_8800.ini), both from copies of Ulli's VMS047_1.R81,
# connected by a SIMH UDP link (ports 5101/5102 on localhost).
#
# Usage:  p2_8800.sh <BIN directory> <VMS047_1.R81 or a raw copy> [work dir] [DEBNA's VAXBI 0-3]
#
# Both copies of the disk are made in the work directory (default
# ./p2run8800); the original is not written.  The 8800 drives the test and
# the MicroVAX II ends when the 8800 has copied DONE.TMP to it.  At the end
# the script checks the 8800's console and prints PASS or FAIL with the
# failed checks.
set -u
BIN=${1:?BIN directory}; DISK=${2:?VMS047_1.R81}
W=${3:-./p2run8800}
export DEBNA_BI=${4:-0}
T=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$W" && cd "$W" || exit 1
cp "$DISK" v47_8800.dsk && cp "$DISK" v47_mv2.dsk || exit 1
cp "$T/p2_8800.ini" "$T/p2_mv2_8800.ini" .
rm -f p2_8800.out p2_mv2_8800.out
SDL_AUDIODRIVER=dummy timeout 2500 "$BIN/microvax2" p2_mv2_8800.ini > p2_mv2_8800.out 2>&1 < /dev/null &
PMV2=$!
sleep 1
SDL_AUDIODRIVER=dummy timeout 2500 "$BIN/vax8800" p2_8800.ini > p2_8800.out 2>&1 < /dev/null &
P8800=$!
wait $P8800
for i in $(seq 1 60); do                        # the partner ends by itself
    kill -0 $PMV2 2>/dev/null || break
    sleep 2
done
kill $PMV2 2>/dev/null
tr -d '\r' < p2_8800.out | grep -av "_eth_" > p2_8800.txt
tr -d '\r' < p2_mv2_8800.out | grep -av "_eth_" > p2_mv2_8800.txt
fail=""
chk() { grep -aq "$2" "$3" || fail="$fail $1"; }
chk adjacency   "adjacency up"                         p2_8800.txt
chk reachable   "1\.2 .*reachable"                     p2_8800.txt
chk copy        "Number of difference sections found: 0" p2_8800.txt
chk directory   "Total of 1 file, [0-9][0-9]* blocks"  p2_8800.txt
chk sethost     "on node MV2"                          p2_8800.txt
chk logout      "control returned to node"             p2_8800.txt
chk done8800    "\*\*\* 8800 done"                     p2_8800.txt
chk donemv2     "\*\*\* MV2 done"                      p2_mv2_8800.txt
grep -aq "circuit fault" p2_8800.txt && fail="$fail circuitfault"
grep -aq "Messages not looped" p2_8800.txt && fail="$fail loop"
if [ -z "$fail" ]; then echo "RESULT: PASS (DEBNA on VAXBI $DEBNA_BI)"; else echo "RESULT: FAIL (DEBNA on VAXBI $DEBNA_BI):$fail"; fi
