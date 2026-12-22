open-simh-extended/tests/vax6000_phase8/README.txt  v2
v2: the VAX 6400 (KA64A) tests

Phase 8 of docs/VAX6000_plan.md: the VAX 6300 (MODEL=6310-6340, KA62B,
commit cde3fe9) and the VAX 6400 (MODEL=6410-6440, KA64A, commit 1a78e80).
Workspace copies of Ulli's VMS V5.5 disk; adapt the paths /tmp/v6k/...

VAX 6300:
- v63_boot.ini: VMS V5.5 on a VAX 6310: SHOW CPU/FULL gives "CPU type:
  VAX 6000-310", SYSGEN SHOW/ADAPTER, SHUTDOWN COMPLETE.
- SMP: ../vax6000_phase5/smp.ini 6320 and smp.ini 6340: "VAX 6000-320",
  "VAX 6000-340", all CPUs join, STOP/CPU and START/CPU, SHUTDOWN.
- SHOW XMI CONFIG lists KA62B nodes with XDEV 8002 8001; SAVE/RESTORE
  keeps the model (registers KA MODEL and KA62B).

VAX 6400:
- v64_boot.ini: VMS V5.5 on a VAX 6410 with SIMH's built-in VMB: "EEPROM
  VMS data area written by XRP @ 21880000", "CPU type: VAX 6000-410",
  SHOW CPU/FULL (Pchip microcode 1, KA64A module revision A1),
  SYSGEN SHOW/ADAPTER, SHUTDOWN COMPLETE.  The same with VMS's own
  VMB.EXE (SET CPU VMB=file) passed too.
- v64_opts.ini <disk>: the phase 6 options on a 6410: AUTOCONFIGURE finds
  the DMB32 (TXA, TXE), DEBNA (ETA), DELUA (XEA), LP, TS etc.; SHUTDOWN.
- SMP: ../vax6000_phase5/smp.ini 6440: "VAX 6000-440", CPUs 02-04 join
  (about ten seconds after the boot, known issue 225), STOP/CPU and
  START/CPU, SHUTDOWN COMPLETE.
- EEPROM kept: with ATTACH EEPROM <file> before BOOT, the first boot
  writes VMS's data area, the second does not ("written" not shown).

Results of 2026-12-22: all PASSED.  Regressions with the same build:
tests/vax6000_phase2, phase3, phase4 rpb.ini and v55_boot.ini (6210),
phase5 smp4.ini (6240) and smp.ini 6320, vax-diag EHKAA.
