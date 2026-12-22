open-simh-extended/tests/vax6000_phase6/README.txt  v1

Phase 6 of docs/VAX6000_plan.md: the VAXBI and Unibus options of the VAX
6000.  Branch vax6000: shared commits 3439b04 (vax_stddev.c STD_VEC) and
fae04ba (vax_dmb.c allows the VAX 6000), merges f974cee, 58d3c13, 4827e34,
commit 953828b.  The tests use workspace copies of Ulli's VMS V5.5 disk
(RA82); the disk is the argument:  vax6000 <test>.ini <disk>

- opts.ini: a VAX 6210 with DMB32 and DEBNA on VAXBI 0, DZ, LP, TS, DHU,
  DELUA behind the DWBUA.  SYSGEN AUTOCONFIGURE ALL configures DMA (RK611),
  LPA, DLA, MSA, DYA, PUA/DUA, PTA/MUA, XEA, TTA-TTD (DZ), TXA-TXD (DHU),
  SIA/TXE/LIA (DMB32) and ETA (DEBNA); SHOW/CONFIGURATION and SHOW DEVICE
  list them; SHUTDOWN COMPLETE.
- xbi3.ini: three DWMBAs (XMI nodes D, E, C): KDB50, DWBUA and KLESI-B on
  VAXBI 0, DMB32 on VAXBI 1, DEBNA on VAXBI 2.  SHOW/ADAPTER lists three
  DWMBA/A and three DWMBA/B adapters and the devices on each VAXBI;
  AUTOCONFIGURE finds them all (PTB/MUB0 the KLESI-B); SHUTDOWN COMPLETE.

Results of 2026-12-22: both PASSED with the final binary.  Seen, not
fixed: "Unknown0" in SHOW/ADAPTER (known issue 221).  Not done: BOOT from
RK/RL behind the DWBUA (tried, known issue 222), tape and network boot
(known issue 223), DECnet and DMB32 DDCMP tests (no DECnet license on the
V5.5 disk).
