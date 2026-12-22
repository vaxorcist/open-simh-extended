open-simh-extended/tests/vax6000_phase8/README.txt  v1

Phase 8 of docs/VAX6000_plan.md: the VAX 6300 (MODEL=6310-6340, KA62B).
Branch vax6000, commit cde3fe9.  Workspace copies of Ulli's VMS V5.5
disk; adapt the paths /tmp/v6k/...

- v63_boot.ini: VMS V5.5 on a VAX 6310: SHOW CPU/FULL gives "CPU type:
  VAX 6000-310", SYSGEN SHOW/ADAPTER, SHUTDOWN COMPLETE.
- SMP: ../vax6000_phase5/smp.ini 6320 and smp.ini 6340: "VAX 6000-320",
  "VAX 6000-340", all CPUs join, STOP/CPU and START/CPU, SHUTDOWN.
- SHOW XMI CONFIG lists KA62B nodes with XDEV 8002 8001; SAVE/RESTORE
  keeps the model (registers KA MODEL and KA62B).

Results of 2026-12-22: all PASSED.  The VAX 6400 (KA64A) is not built:
see docs/VAX6000_plan.md section 17.
