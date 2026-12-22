#!/bin/sh
# open-simh-extended/tests/vax6000_phase5/smp_rep.sh  v2
# Runs smp_rep.ini N times (two at a time) on fresh copies of the V5.5 disk
# and prints PASSED/FAILED per run; each run's console log is kept in
# /tmp/v6k/repN.log.  Usage: smp_rep.sh N   (paths: adapt)
# v2: SIM and PAR (runs at a time) from the environment; logs kept.
N=${1:-6}; SIM=${SIM:-/home/claude/open-simh-extended/BIN/vax6000}; SRC=/home/claude/disk/v55.raw
i=1
while [ $i -le $N ]; do
  for j in $(seq 0 $((${PAR:-2}-1))); do
    k=$((i+j)); [ $k -gt $N ] && break
    cp $SRC /tmp/v6k/rep$k.dsk
    ( timeout 1000 $SIM smp_rep.ini /tmp/v6k/rep$k.dsk </dev/null > /tmp/v6k/rep$k.log 2>&1
      tr -d '\000' < /tmp/v6k/rep$k.log | grep -a "\*\*\*" | sed "s/^/run $k: /"
      rm -f /tmp/v6k/rep$k.dsk ) &
  done
  wait; i=$((i+${PAR:-2}))
done
