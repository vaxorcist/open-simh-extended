open-simh-extended/tests/vax6000_phase3/README.txt  v1

Phase 3 of docs/VAX6000_plan.md: the DWMBA XMI-to-VAXBI adapter (XBI
device), VAXBI 0-3 with the KDB50, the DWBUA (with RQ, RQB-RQD, TQ) and
the KLESI-B (disabled by default).  Branch vax6000: commit a64beee (shared
hooks, also on ssc-shared), merge e215f0f, b40e6d4 and f13a1eb (license
header); patches opensimh_42_ssc_shared_v3.patch and
opensimh_43_vax6000_v3.patch.  Run each test with

    vax6000 <test>.ini

Every test prints PASSED or FAILED per step and a summary line.  The
programs put one instruction in each 16-byte slot with NOPs between, so
that a changed operand length cannot overlap the next instruction.
Results of 2026-12-22, all PASSED:

- probe.ini (7 steps): DTYPE of the DWMBA/B (0007 2107, VAXBI node 1),
  the DWBUA (node 2) and the KDB50 (node 4) through the adapter space
  3A00 0000 (XMI node D); empty VAXBI node 3: read error response
  (machine check 80, KA62A XBER RER, XFADR 7A00 6000) and the DWMBA/B
  BIIC's BER NEX and BICSR hard error summary, cleared by W1C; adapter
  space of XMI node E without a DWMBA: command NO ACK; with the KDB50 on
  VAXBI 1 (SET KDB BI=1) the DWMBA at node E answers; node window space
  without a node: read error response.
- intr.ini (6 checks): the KDB50's MSCP step 2 interrupt (IPL 15) through
  the DWMBA: none with BCSR <31> clear (BESR 0200: pending at IPL 15),
  none with BIDR naming node 2 only (BESR 4200), taken with BIDR node 1:
  vector 150 + BVOR 200 = SCB 350; a vector 1150 (<13:9> not 0) without
  BVOR.
- we.ini (6 checks): write to an empty VAXBI node: AESR 8047 0040 (cable
  OK, commander 04, command 7, I/O write failure), AREAR 7A00 6010,
  status locked, AESR W1C; with AIMR <31> and AIVINTR node 1: WE IVINTR,
  KA62A XBER WEI, MEMERR (SCB 60); with AIVINTR node 2: nothing; a write
  to the DWMBA/B's GPR0 is taken.
- regs.ini (14 checks): XDEV 0001 2001, AESR 8000 0000 after reset; the
  R/W masks with all ones written (AIMR 88FF800B, AIVINTR FFFFFFFF, ADG1
  8000007C, BCSR 80000025, BIDR FFFFFFFF, BTIM 0, BVOR FE00, BVR FFFC,
  BDCR1 5C, +5C reads 0); +20 command NO ACK; XBER NRST resets the DWMBA
  and the KDB50's BIIC (UINTRCSR 150 -> 0), NRST reads 0.
- save.ini: SAVE/RESTORE keeps BCSR, BIDR and BVOR of two DWMBAs and the
  KDB50 on VAXBI 1.
- Regressions: tests/vax6000_phase2 all PASSED (nodes.ini v3: one XMI
  node more, the DWMBA at D); vax-diag EHKAA PASSED on the vax6000;
  vax, vax8200 diagnostics PASSED; SHOW BI NODES (vax8200) and SHOW NBI
  NODES (vax8800) as before.  Build with -Werror and with CMake.
- Not tested: VMS's own probing of the DWMBA (SYSLOA9CC); it needs the
  console and BOOT (phase 4).  KDB50 DMA through the DWMBA (phase 4,
  with a VMS boot).
