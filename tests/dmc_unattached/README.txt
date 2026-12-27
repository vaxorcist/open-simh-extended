open-simh-extended/tests/dmc_unattached/README.txt  v1, 2026-12-27

Known issue 256: a DMC11 that is not attached stopped VMS V1 completely
(patch 51, branch dmc-unattached).

port.ini    PDP-11 simulator, no operating system:  BIN/pdp11 port.ini
            Master clear and one port request on an unattached DMC11 and
            DMR11.  Expected: DMC11 PASS, DMR11 PASS.  Before the fix both
            fail: RDI (200) stays on after RQI is taken back.

Guest tests (2026-12-27; the VMS disks are not in this repository), vax780,
VMS V1.0 with DECnet-VAX V1, partner VMS V1.5:
- DMC11 not attached, SET STATE LINE DMC11_0 ON: the line stays in the start
  phase, VMS goes on; OFF and ON again work.  ATTACH afterwards: the line
  comes up by itself, 20 LOOP messages without error.
- DETACH while the line runs: both nodes report HAD A DSR ON-TO-OFF
  TRANSITION.  After a new ATTACH V1 needs the line switched OFF and ON on
  both nodes.  If a LOOP was waiting on the dead line, the line did not come
  up again; the same with the old simulator, so it is V1's behaviour.
- DMR11 not attached: "FAILED TO START DUE TO ERROR 0054", VMS goes on.
- tests/dmv11_boot: T1-T6, P1-P4, R1-R5, R8-R10, D1-D3 PASS (R6, R7 skipped,
  no DEC ROM image).
Not tested: later VMS versions with an unattached line (no DECnet license on
the V4.7 test disk), ULTRIX, RSX.
