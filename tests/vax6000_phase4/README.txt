open-simh-extended/tests/vax6000_phase4/README.txt  v1

Phase 4 of docs/VAX6000_plan.md: the native console (vax6000_con.c):
BOOT, CCA and memory bitmap, console halts, RPB restart, reboot.  Branch
vax6000, commits 741dfac (shared hooks, also on ssc-shared), merge 41d7928
and 32edb72.  The VMS tests use workspace copies of Ulli's VMS V5.5 disk
(RA82): the paths /tmp/v6k/... must be adapted.  Run each with

    vax6000 <test>.ini

Results of 2026-12-22, all PASSED:

- v55_boot.ini: BOOT KDB0/R5:1, SYSBOOT> SET/STARTUP OPA0:, DCL: SHOW
  CPU/FULL ("CPU type: VAX 6000-210", revisions from the CCA), SHOW
  MEMORY/PHYSICAL (64 MB, 131072 pages), SHOW DEVICE D (DUB0 mounted),
  SYSGEN SHOW/ADAPTER, SHOW TIME (TODR), SHUTDOWN: SYSTEM SHUTDOWN
  COMPLETE.
- v55_vmb.ini: the same with VMS V5.5's own VMB.EXE (SET CPU VMB=file).
- v55_reboot.ini: SHUTDOWN with automatic reboot: VMS sets CCA HFLAG
  REBOOT and halts; the console boots again with the last BOOT command;
  the second boot reaches DCL.
- v55_ctrlp.ini: CTRL/P at the DCL prompt: console halt (SAVPSL halt code
  02), the simulator stops; CONTINUE resumes VMS, which answers SHOW TIME.
- rq_boot.ini: BOOT RQ0/R5:1, a UDA50 disk behind the DWBUA (Unibus window
  through the DWMBA): VMS boots, DUA0 mounted.
- rpb.ini (no disk): a HALT with SET CPU CONHALT restarts through the RPB
  (R10 halt PC, R11 halt PSL, AP 6, SP RPB + 200); the restart routine sets
  the RPB's restart-in-progress flag and halts: the second restart fails,
  and with no BOOT command the simulator stops.
- Regressions: tests/vax6000_phase2 (nodes.ini v4: SYSTYPE 0240 0101;
  xmi_nxm.ini v2: unanswered private space now 2018 0000, as CSR1 answers
  in 2000 0000-2003 FFFF) and tests/vax6000_phase3 all PASSED; vax-diag
  EHKAA (vax6000), vax and vax8200 diagnostics PASSED.
- Seen, not fixed: "Secondary cache disabled for XCP @ XMI node 21880000"
  at every boot (known issue 219).
