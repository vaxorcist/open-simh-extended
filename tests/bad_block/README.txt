open-simh-extended/tests/bad_block/README.txt  v1, 2026-12-25

Known issue 249: the DEC standard 144 bad block table has to fill the whole
last track (patch 45, branch bad-block).

lasttrack.py  checks the last track of a new image of every disk type:
              python3 lasttrack.py <BIN directory of open-simh-extended>
              PASS after the fix; without it only 10 sectors of each track
              are valid: FAIL.

Guest tests (2026-12-25; DEC software, not in this repository):
- stand-alone DSC of VMS V1 (DSCSYS.EXE), genuine V1.5 tape, TM03, /VE and
  /RW, to a new RK07 and a new RM03 on the vax780: before the fix "OUTPUT
  DISK ... IS NOT BOOTABLE" and %BOOT-F-Unable to locate BOOT file; with it
  no warning, VMS V1.5 boots, logs in and shuts down (RM03: see case 252).
- stand-alone DSC of VMS V2.0, genuine V2.0 tape, TS11, to a new RK07
  (vax780) and a new RM03 (vax750): boots, shuts down.
- VMS V2.0: INITIALIZE, MOUNT, COPY, DIFFERENCES on a new RK07, RK06 and
  RL02: the same output as before the fix, BADBLK.SYS of the same size.
Not tested in a guest: RM05, RM80, RP07, RL01, RB02, RB80, the console RL02
of the VAX 8600, PDP-11 operating systems.
