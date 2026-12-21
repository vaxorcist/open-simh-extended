open-simh-extended/tests/ssc_shared/README.txt  v1

Phase 1 of docs/VAX6000_plan.md: the SSC registers and timers moved from
VAX/vax_sysdev.c to the shared VAX/vax_ssc.c (MicroVAX 3900 regression).
Results of 2026-12-21 (branch ssc-shared):

- vax-diag (VAX/tests/vax-diag_test.ini): EHKAA passed.
- rom.ini: old and new build alternately; old 14 of 21 "Tests completed",
  new 11 of 19; every failure "?53 2 0A" on both (known issue 22).
- v55_3900.ini: VMS V5.5 boots (also after a failed self-test) and
  SHUTDOWN completes. SECURESHRP/SHUTDOWN.TMP messages come from the
  minimal startup (SET/STARTUP OPA0:).
- save_old.ini (old build) + restore_new.ini (new build): the 18 SSC
  registers of SYSD are identical after RESTORE.
- gcc -Wall on the changed files: no warnings.
