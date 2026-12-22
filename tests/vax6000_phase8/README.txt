open-simh-extended/tests/vax6000_phase8/README.txt  v3
v3: five and six CPUs (VAX 6350/6360, 6450/6460, commit 30970c1), six.ini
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

Five and six CPUs (EK-624EA-MG-001: up to six KA62Bs or KA64As):
- six.ini [model] [disk] [cpu]: VMS V5.5 SMP, default MODEL=6460; waits
  30 s for the secondaries, SHOW CPU, STOP/CPU and START/CPU of the CPU
  named by the third argument (default 6), SHOW CPU, SHUTDOWN.
  Run: "six.ini 6460 <disk>" ("VAX 6000-460", CPUs 01-06 active, CPU 06
  stopped and joined again), "six.ini 6350 <disk> 5" ("VAX 6000-350",
  CPUs 01-05, CPU 05 stopped and joined again), "six.ini 6410 <disk> 1"
  (uniprocessor boot and SHUTDOWN).  All SHUTDOWN COMPLETE.
- Memory placement: MODEL=6460 puts the MS62A modules at nodes A, 9, 8, 7,
  B, C (SHOW XMI CONFIG); SET CPU 224M is refused with six CPUs, SET CPU
  MODEL=6360 refused with 224M; MODEL=6450 takes 224M (nodes A-6, B, C);
  MODEL=6250 is refused (KA62As stay at four).
  Regressions with that build: phase2 and phase3 tests (restore.ini of the
  stored SAVE file too), ../vax6000_phase5/smp.ini 6240, vax-diag EHKAA.

Results of 2026-12-22: all PASSED.  Regressions with the same build:
tests/vax6000_phase2, phase3, phase4 rpb.ini and v55_boot.ini (6210),
phase5 smp4.ini (6240) and smp.ini 6320, vax-diag EHKAA.
