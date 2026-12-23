<!-- open-simh-extended/docs/VAX6000_KDM70_design.md  v2, 2026-12-23 (v2: the tape side (section 7: KDMT-KDMDT, TA81/TA90, hosted TQ context), the KDB50/KDM70 SET lists and HELP; v1: the KDM70 XMI disk controller on the vax6000: facts from the KDM70 User Guide, the VAX 6000 installation guide and VMS V5.5 (PUDRIVER, SYSLOA1202, VMB.EXE, STARLET definitions), decisions, tests) -->
# VAX 6000: the KDM70 XMI disk and tape controller (design, v2)

Ulli asked on 2026-12-22 to continue with the XMI I/O options, beginning
with the KDM70.  No register-level manual of the KDM70 is available: the
"KDM70 Controller User Guide" (EK-KDM70-UG-003, Ulli's upload) covers
installation and acceptance only.  The register interface below comes from
VMS V5.5 on Ulli's disk (facts only, in our own words; nothing of it is in
the fork) and is marked with where each value was read.

## 1. Sources

| Source | What it gives |
|---|---|
| EK-KDM70-UG-003 (KDM70 Controller User Guide, Jan 1991) | one XMI node, two modules (T2022 processor in the node's slot, T2023 SI module in the next slot, reversed order allowed in some slots); 8 SDI/STI ports, at most 2 tape formatters; disk units 0-4094, tape 0-9999; max. 4 per VAX 6000; self-test at power-up and node reset, about 10 s, red LED code 0000 = passed; on a 6000-400 the T2022 does not work in slots 5-A; the code update utility's errors name an SA register and a "step bit"; VMS port PUA0, ULTRIX `uq` |
| EK-6234A-UP-001 (VAX 6000 installing 200/300/400 processors, manx-docs) | SHOW ALL example "B+ KDM70 (0C22) 1811"; boot primitive DU covers KDB50 (010E) and KDM70 (0C22); BOOT /XMI:B DU0 |
| DEC field service notes (Datadoc, VAX 7000) | minimum KDM70 firmware 3.00 [1E11] |
| VMS V5.5 STARLET definitions (on the system disk) | NDT$_KDM70 = 3106 (0C22), AT$_KDM70 = 29 (1D; same value as AT$_HSX50), DT$_KDM70 = 31, MSCP$K_CM_KDM70 = 27, BTD$K_KDM70 = 43, BTD$K_KDM70TAPE = 44 |
| SYSLOA1202 (VMS V5.5, VAX 6000-200/300 support) | device type table at 3D2B with 0C22; the KDM70's adapter initialization at 27F0 (ADP type 1D, SCB vectors) |
| PUDRIVER (VMS V5.5) | register offsets for ADP type 1D, reset sequence, step words, buffer descriptors |
| VMB.EXE (VMS V5.5) | boot driver table at 4C73 (device 43 = KDM70 driver at 3DB4), node address from R1<7:4>, the boot driver's reset and step sequence |

## 2. Facts from VMS V5.5

**SYSLOA1202, adapter initialization for 0C22 (27F0):**
- an ADP of type 1D (AT$_KDM70) for the node; ADP+20 holds a CPU mask,
  1 << the primary CPU's ID;
- four SCB entries for the node in SCB page 0: 100 + 4n, 140 + 4n,
  180 + 4n, 1C0 + 4n (n = node), all with the same handler; the device's
  SCB offset (100 + 4n) is kept in the vector block;
- nothing is written to the node.

**PUDRIVER (port driver of UDA50, KDB50 and KDM70; ADP type 1D = KDM70):**
- CSR = node base + 40; IP is at CSR (+40), SA read and write at CSR + 4
  (+44); for the KDB50 (BI) CSR = base + F2, SA read +F4, SA write +F6;
- polling: a word write of 0 to IP (also for the KDB50);
- reset, first try: word 1 to IP, XBER = 2000 0000 (NHALT), wait 2 s;
  later tries: XBER = 4000 0000 (NRST), wait 10 s; then XBER is read until
  STF (bit 10) is clear; XBER is written with 0FFF A000 (clears NHALT and
  the W1C error bits);
- then +48 is written with ADP+20 (the primary CPU's mask) in <15:0> and
  2 in <19:16>; an XBER with STF set fails the controller;
- step 1 word: ring lengths (log2 5 for ADP type 1D, 4 otherwise), IE,
  vector field = (SCB offset & 1FF) / 4 = 40 + n; for type 1D <15> is
  cleared and the step 3 word gets <15> (purge/poll test); after it the
  driver waits for SA = 0, writes 0 to SA and reads IP;
- step 4 response: <10:4> model, looked up in the driver's table: model 27
  gives device type 1F (DT$_KDM70), minimum version 0;
- mapped buffer descriptors as for the KDB50: <31> set, byte offset, the
  physical address of the PTE list in the second longword;
- error log for type 1D: reads +0, +4, +8, +10, +2C, +4C (word) and SA;
- a word write of 0 to +42 (CSR + 2) after a purge request (UNIBUS
  purges; never seen on the XMI).

**VMB.EXE, boot driver for device 43 (3DB4):**
- node base = 2180 0000 + 8 0000 * R1<7:4> (766B; a DWMBA would use
  R1<3:0> for the BI node);
- word 1 to IP, XBER = NHALT, 0.2 s wait, then XBER is polled for STF
  clear; only if STF stays set: NRST, 0.7 s, STF polled again;
- XBER written back with its own value (NHALT stays set);
- steps 1-4 with words 8000 (no IE), comm area address low/high, 0401;
  it writes step 1 without waiting for S1 and then waits for S2, S3, S4.

## 3. The simulated KDM70

Devices KDM, KDMB, KDMC, KDMD (controller indexes 5-8 of `pdp11_rq.c`),
disabled by default, default XMI nodes B, 3, 5, 7 (the SI module in the
next slot, which must be free: checked in `kdm_build_tab`).

| Offset | Register | Simulation |
|---|---|---|
| +00 | XDEV | 1E11 0C22 |
| +04 | XBER | NRST: node reset, self-test passes at once (STF stays clear), step 1; NHALT kept, no effect; STF, ETF, commander errors W1C |
| +08 | XFADR | commander (kept) |
| +10, +2C, +4C | ? | read 0, writes ignored |
| +40 | IP | read or write of 0: poll (and the purge/poll test's step 4); write of another value: port initialization (step 1); +42 ignored |
| +44 | SA | <15:0> |
| +48 | IDEST | <15:0> CPU mask, <19:16> level mask (R/W) |

Interrupts: an XMI INTR at the IPL of IDEST<19:16> (highest bit set,
bit 0 = IPL 14) to every CPU in IDEST<15:0>; the IDENT returns the step 1
vector (SCB offset 100 + 4n).  The KDM70s are asked after the DWMBAs, in
the order of their nodes.  Memory: physical, as the KDB50.  MSCP model 27,
versions 30 (firmware 3.0) and 11, eight SDI ports in the realism rules.

BOOT KDMn: R0 = 43, R1 = node << 4, R2 = 0, R3 = unit; only with SET CPU
VMB=file (SIMH's built-in VMB has no KDM70 code).

## 4. Decisions (Claude, for review)

1. **IDEST (+48):** name chosen here; <19:16> taken as a one-hot level
   mask, so PUDRIVER's 2 is IPL 15 (BR5, as UDA50 and KDB50).  The DWMBA's
   BIDR at the same offset is the interrupt destination register too.
2. **IP write of a non-zero value initializes the port.**  VMB and
   PUDRIVER both write 1 together with NHALT and then expect step 1
   without a self-test; NHALT alone has no visible effect (VMB keeps it set
   during its handshake).
3. **Step 1 accepted with <15> clear** on a KDM70 (PUDRIVER), as well as
   with it set (VMB).
4. **Self-test passes at once** after NRST (as the KDB50 in SIMH).
5. **TMSCP connection:** the real KDM70 serves tapes on it; VMS V5.5
   connects to it for model 27.  Since v2 the tape side is simulated
   (section 7); with the tape device disabled the old answer stays: SET
   CONTROLLER CHARACTERISTICS succeeds, every unit command ends "unit
   offline", the credit is the command's own.
6. **XDEV revision 1E11** after DEC's firmware table (3.00 [1E11]).
7. **Default nodes** B (DEC's SHOW ALL example), 3, 5, 7; the reversed
   module order and the 6000-400 slot rule (T2022 not in 5-A) are not
   checked.
8. **IDEST is cleared** by a node reset and a device reset.

## 5. Code

- `PDP11/pdp11_rq.c`: `RQ_KDM` (VAX_6000), KDM70_CTYPE 12 (model 27),
  `RQ_IS_KDM`, `RQ_IS_NAT` (KDB50 or KDM70: physical memory, 30-bit ring
  addresses, versions), `rq_sdi_ports`, step 1 rule, `rq_tmscp_none`, the
  KDM70 section at the end (XMI node, registers, interrupts, node table,
  SET NODE, help).
- `VAX/vax6000_ka.c`: `kdm_int_levels`/`kdm_vector` in eval_int and
  get_vector, `kdm_build_tab` in build_dib_tab.
- `VAX/vax6000_con.c`: BOOT KDMn.
- `VAX/vax6000_defs.h`, `VAX/vax6000_syslist.c`: declarations, devices.

## 6. Tests (tests/vax6000_kdm70)

| Test | Result (2026-12-22) |
|---|---|
| boot.ini: 6210, VMS V5.5 conversational boot from KDM0 (node B), KDB50 disabled | DUA0 mounted, SYSGEN SHOW/ADAPTER "XMI - Disk/Tape Adapter (KDM70)", SHUTDOWN complete |
| data.ini: 6220 SMP, full startup from KDM (node B), KDMB (node 7) data disk | INITIALIZE, MOUNT, COPY, DIFFERENCES (0 differences), ANALYZE/DISK, BACKUP/VERIFY, DISMOUNT; IDEST 20002 on both; SHUTDOWN complete |
| save1.ini / save2.ini: SAVE while VMS runs from a KDM70 at node 3, RESTORE in a new simulator | node 3, vector 10C, CSTA 7, IDEST 20002 restored; DIRECTORY and SHUTDOWN after RESTORE |
| 6510 and 6610 (VMS VMB) conversational boot from KDM0 | DUA0 mounted, KDM70 listed, SHUTDOWN complete |
| SET errors: SI slot used by memory or another KDM70, NODE=E, SET KDM RQDX3, BOOT without VMB file | refused with messages |
| Regressions: 6210 KDB50 boot (phase 4 v55_vmb), 500_600 save.ini and mem.ini, VAX 8200 KDB50 data test (kdb50/v55_1), VAX 8800 V5.5 boot from the KDB50 | pass |

VMS names: the port of the KDM70 at the lower node is PUA (DUA), the next
PUB (DUB); each port shows error count 1 after its initialization, as the
KDB50's does in the same run (probably the initialization event that the
User Guide mentions in 3.4.1; not checked with ANALYZE/ERROR_LOG).

## 7. The tape side (v2, 2026-12-23)

Ulli asked why the tapes were left out (I had deferred them to get disk
booting first, without saying so plainly) and: "Please add the tape side
to the KDM70 next".

**Facts.**
- EK-KDM70-UG-003: eight SDI/STI ports, any mix of RA disks, TA tapes and
  ESE disks, at most two ports for tape formatters (1.1); with integral
  formatter drives (TA81) at most two tape drives, with formatter-slave
  drives (TA90) eight (two formatter masters, six slaves) (1.2); tape unit
  numbers 0-255 for the TA78, TA79 and TA81, 0-9999 for the TA90
  (Table 1-3).
- VMS V5.5 TUDRIVER: a table of media identifiers and device types; TA81
  = media ID 6D681051 (MU TA81), DT$_TA81 9; TA90 = 6D68105A, DT$_TA90 21.
  VMS takes the drive type from the media identifier.
- Unit models: a VMS V5.5 error log formatter image holds the tape names
  in the order TA78, TU81, TK50, TA81, TA79, (blank), TA90, RV60, SVS00,
  TF85, TF70, TA91, (blank), TK70, RV20, TM32.  Read as unit models 1-16
  this matches what SIMH already uses (TU81 2, TK50 3, TK70 14), so the
  TA81 is 4 and the TA90 7 (derived, not stated anywhere I found).
- BTD$K_KDM70TAPE (44) is defined, but VMS V5.5's VMB has no entry for
  it: no tape boot.

**The simulation.**
- Devices KDMT, KDMBT, KDMCT, KDMDT (the tape sides of KDM, KDMB, KDMC,
  KDMD), in `pdp11_tq.c`, disabled by default, four units each, TA81
  (default) or TA90 for all four.  A tape device needs its KDM70 enabled
  (`kdm_build_tab` refuses otherwise).
- A *hosted* TQ context (`TQ_CTX` with hput, hfatal, hxfer): no rings, no
  init steps (CST_UP with the port), no host timer of its own.  The
  KDM70's port (`rq_quesvc`) copies each TMSCP command packet, frees its
  own packet and calls `tq_kdm_cmd`; the TQ code runs it as on any TMSCP
  controller; each response or attention message goes back through
  `kdm_tape_put`, which takes a port packet and calls `rq_putpkt`.
  `rq_putpkt` keeps the credit field the tape server set (its own credit
  count) on the TMSCP connection.
- Data: `kdm_tape_xfer`, physical or mapped (bit 31; the map field of the
  command, `xma`, has the physical address of the PTEs), split at pages
  as `rq_readb`.
- Fatal errors of the tape server (e.g. no free packet) stop the port
  (`rq_fatal`); every port reset (IP write, NRST, fatal error, RESET)
  resets the tape server.
- SCC: controller model 27, version 11/30 (the KDM70's).  Unit numbers:
  SET KDMTn UNIT=n refuses more than 255 (TA81) or 9999 (TA90).
- Realism mode: at most two enabled TA81s; disks plus tape formatter
  ports (TA81: one per drive; TA90: one for the four drives) at most
  eight; checked at BOOT/RUN (`kdm_build_tab`).
- Realism streams of the TQ code are now one row per context
  (`tq_strm_tab[6]`, `sidx`), for TQ, TB and the four tape sides.

**Decisions (Claude, for review).**
1. Device names KDMT, KDMBT, KDMCT, KDMDT.
2. TA81 and TA90 only (the two types the guide names with their port
   rules); TA78, TA79, TA91 not offered (port rules unknown).
3. The four units are one formatter's (no second TA90 formatter, so at
   most four TA90s instead of eight).
4. Credits on the TMSCP connection: 3 initially, then as the TQ code (up
   to 4 commands outstanding), because the port's 32 packets are shared
   with the disks.
5. Capacities 180 MB (TA81, as the TU81) and 200 MB (TA90); TA90 format
   code TF_3480 | 1.
6. A response while the port is not up is dropped.
7. No BOOT.

**HELP and SET lists (Ulli, 2026-12-23).**  The KDB50 and KDM70 used
RQ's SET list, so HELP KDM listed SET KDM RQDX1 ... RUX50 (refused) and
the non-SDI drive types.  Now `rq_nat_mod_build` makes their own lists
from `rq_mod` at the first reset: no controller types, SDI drive types
only (RA60-RA92, ESE20-ESE58, RAUSER/RA8U), the NODE help of the device,
no BI on the KDM70; HELP KDB and HELP KDM have their own text after the
introduction (`rq_help_nat`).  Known issue 234.

**Tests (2026-12-23, tests/vax6000_kdm70).**

| Test | Result |
|---|---|
| tape.ini: 6210, full startup from KDM0, two TA81s | MUA0 "device type TA81"; INITIALIZE, BACKUP to MUA0, BACKUP/LIST (33 files), restore, DIFFERENCES 0, BACKUP/VERIFY to MUA1; error counts 0; SHUTDOWN complete |
| tape90.ini: KDM70 at node 3, two TA90s, unit 1234 | "device type TA90", MUA0 and MUA1234, same steps; SHUTDOWN complete |
| tqtb.ini: KDMT (MUA0), TQ (MUB0), TB (MUC0) in one VMS | INITIALIZE, BACKUP/VERIFY, BACKUP/LIST on each; SHUTDOWN complete |
| boot, data (6220 SMP), save1/save2 | pass (data: 0 differences, IDEST 20002) |
| Console: KDMT without KDM, realism with 3 TA81s, 8 disks + TA90, unit 300 on a TA81, SET KDM RQDX3, SET KDM0 RD54 | refused with messages |
| Regressions: phase 4 v55_vmb (KDB50), klesib/tu81_rule.ini (vax8200), builds of vax6000, vax8200, vax8800, microvax3900, pdp11, vax780 | pass |
