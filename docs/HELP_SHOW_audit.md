<!-- open-simh-extended/docs/HELP_SHOW_audit.md  v3, 2026-12-01 (v3: case 158 fixed in SCP (patch 35 v2); v2: v2: section 5, Ulli's decisions and patch 35 (branch help-show); case 158; v1: audit of HELP and SHOW for every PDP-11 and VAX simulator, before the fixes of known issues 153 and 154; findings for Ulli's decision) -->
# HELP and SHOW audit: PDP-11 and all VAX simulators

Asked by Ulli on 2026-12-01: before fixing known issues 153 (HELP dev SET) and
154 (DMC corruption in SHOW), check every PDP-11 and VAX simulator and its
devices for missing HELP items and for inconsistencies, and list the findings
for his decision. Nothing has been changed in the code.

## 1. Scope and method

- **Code:** branch `loopback` (commit 53bf3e31, patch 34 on top of the fork).
- **Simulators (22):** pdp11, vax (MicroVAX 3900; microvax3900 is a copy of it),
  microvax1, rtvax1000, microvax2, microvax2000, microvax3100, microvax3100e,
  microvax3100m80, infoserver100, infoserver150vxt, infoserver1000,
  vaxstation3100m30, vaxstation3100m38, vaxstation3100m76, vaxstation4000m60,
  vaxstation4000vlc, vax730, vax750, vax780, vax8200, vax8600.
  Together 527 device entries (one device counted once per simulator).
- **Tools** (`tests/help_audit/`, see its README):
  1. Each simulator is built once more without optimisation and with
     `audit_dump.c` linked in. With `SIM_AUDIT_DUMP=<file>` set, that file
     writes every device's SET/SHOW table (MTAB), its help, attach help and
     description routines, its debug flags and registers as JSON and exits
     before the simulator starts. Without the variable the binary is a normal
     simulator.
  2. `audit_run.py <sim>` runs the simulator once per device: it sets the bus
     (PDP-11: `SET CPU 11/70` for Unibus-only and `SET CPU 11/93` for Qbus-only
     devices), enables the device, prints `HELP dev`, `HELP dev SET`,
     `HELP dev SHOW`, `HELP dev ATTACH`, `SHOW dev` and `SHOW dev <item>` for
     every SHOW item, and compares the output with the tables. Each section is
     introduced by `ECHO @@@tag`; a marker that does not start a new line shows
     output without a line end.
  3. `aggregate.py` merges the simulators: a finding of the same device in
     several simulators is listed once.
- **Checks:** every SET name listed by `HELP dev SET`; every SHOW name listed
  by `HELP dev SHOW`; SET items without a help text; SET and SHOW name of one
  item differing; settings shown only by a named SHOW (`MTAB_NMO`); named
  SHOW without a line end; line breaks inside an item of the plain SHOW;
  devices without a help routine, without attach help (when they can be
  attached), without a description; SET names that the device's own HELP
  text never mentions; SET commands named in a HELP text that the device does
  not accept; debug flags and registers without a description.
- **Not checked:** the video devices LK, VA, VC, VE, VS (MicroVAX 2000,
  VAXstations) cannot be enabled without a display, so only their HELP was
  checked, not their SHOW items. RHB and RHC (PDP-11) stayed disabled in the
  audit, same.
- **False hits removed by hand:** `{NO}name` and `[NO]name` forms in help texts,
  display-only labels with spaces such as "write enabled", option names with
  `{...}`, devices whose plain SHOW prints a value through another item (KDB
  NODE, MCTL NODE/TYPE, TS REEL on the VAX 8200 and PDP-11), and action
  commands (DISCONNECT, NOLOG, STATS).

Origin as in `SIMH_known_issues.md`: **Open SIMH** = vanilla code, **ours** =
code of our patches.

## 2. Bugs

### B1 — HELP dev SET omits the unit settings (known issue 153)

Exactly seven devices are affected, all with several units of which only unit 0
is enabled by default (`LINES=1`). No other device of the 22 simulators has
this pattern. `HELP dev SHOW` is not affected (its unit part has no such
check).

| Device | Simulators | Missing from HELP dev SET | Origin |
|---|---|---|---|
| DMC | pdp11, vax730, vax750, vax780, vax8200, vax8600 | PEER, NOPEER, SPEED, MICRODIAG, TYPE, STATS, QUEUES, DDCMP, CORRUPTION; BOOTOFFSET, PASSWORD, PROGRAM | Open SIMH; the last three ours |
| DMP | pdp11, UBA VAXen | PEER, NOPEER, SPEED, STATS, QUEUES, DDCMP, CORRUPTION, MODE; TRIBUTARY, BOOTUNIT, {NO}POWERONBOOT, {NO}REMOTELOAD, PROGRAM | Open SIMH; the last five ours |
| DMV | pdp11, vax, microvax1, microvax2 | as DMP (BOOTUNIT 0 or 1) | as DMP |
| DUP | pdp11, UBA VAXen | SPEED, CORRUPTION, {NO}W3, {NO}W5, {NO}W6; PROGRAM (PDP-11) | Open SIMH; PROGRAM ours |
| DPV | pdp11, vax, microvax2 | SPEED, CORRUPTION | Open SIMH |
| DU | pdp11 | SPEED, CORRUPTION, {NO}CLEAR, ONESYNC/TWOSYNC, {NO}SYSCLOCK, CONNECTOR, PROGRAM | ours (shared DUP code) |
| DUV | pdp11, vax, microvax1, microvax2 | as DU (PROGRAM on the PDP-11 only) | ours |

(UBA VAXen = vax730, vax750, vax780, vax8200, vax8600.)

**Proposed fix (as before):** in `scp.c` `fprint_set_help_ex`, list the unit
settings also when only unit 0 is enabled, as `set DMC0 ...`. Changes the HELP
output of these seven devices only (no other device has the pattern).

### B2 — DMC/DMP/DMV corruption factor in SHOW (known issue 154)

Confirmed: `SHOW DMC0 CORRUPT` (the DMC's SHOW name; SET takes CORRUPTION),
`SHOW DMP0 CORRUPTION` and `SHOW DMV0 CORRUPTION` print "No Corruption" without
a line end; plain `SHOW DMC0`/`DMP0`/`DMV0` never show it. Open SIMH.

### B3 — SHOW RLn OPEN and SHOW RLn LOAD print no line end (new, known issue 155)

pdp11 and every VAX with an RL (vax, microvax1, rtvax1000, microvax2, UBA
VAXen). `SHOW RL0 OPEN` prints "cover closed", `SHOW RL0 LOAD` "load reset",
both without a line end, so the prompt follows on the same line. Both items are
`MTAB_NMO`, for which SCP adds no line end. Same kind as case 15 (SHOW RLn
SPINDLE). Open SIMH (`PDP11/pdp11_rl.c`).

### B4 — SHOW CPU AUTOBOOT and NOAUTOBOOT print no line end (new, known issue 156)

vax (MicroVAX 3900), rtvax1000, microvax2: `SHOW CPU NOAUTOBOOT` and
`SHOW CPU AUTOBOOT` print "NOAUTOBOOT" or "AUTOBOOT" without a line end.
Open SIMH (`VAX/vax_sysdev.c`, `VAX/vax630_sysdev.c`).

### B5 — HELP VH offers DHV mode where there is none (new, known issue 157)

On the Unibus VAXen (vax730, vax750, vax780, vax8200, vax8600) the VH is
built without the DHV mode (`#if !UNIBUS` around the DHV entry, DHU mode is
the default and the only mode). HELP VH still says "By default, the DHV11 mode
is selected" and shows `sim> SET VHn DHV`, which gives "Non-existent parameter
- DHV". Open SIMH (`PDP11/pdp11_vh.c` `vh_help`).

## 3. Inconsistencies for decision

### D1 — settings shown only by a named SHOW

These settings exist in SET but plain `SHOW dev`/`SHOW devn` does not list
them (`MTAB_NMO`):

| Device | Settings | Origin |
|---|---|---|
| DMC | CORRUPTION; BOOTOFFSET, PASSWORD, PROGRAM | Open SIMH; ours |
| DMP, DMV | CORRUPTION, MODE; TRIBUTARY, BOOTUNIT, POWERONBOOT, REMOTELOAD, PROGRAM | Open SIMH; ours |
| KDP | SPEED (`SET KDP SPEED=dup=bps`) | Open SIMH |
| SYSTEM (pdp11) | JCLK_DFLT | Open SIMH |
| CPU | HISTORY (shows the history buffer, not a setting: correct as is) | Open SIMH |

The DUP, DU and DUV list all their settings in plain SHOW (`No Corruption`,
`program=SECONDARY`, `connector=H325 (default)`), so the DMC/DMP/DMV are the
odd ones; our own PROGRAM is shown on the DUP/DU/DUV and hidden on the
DMC/DMP/DMV. Options: (a) DMC/DMP/DMV show all settings in plain SHOW like
the DUP (longer SHOW output, two or three more lines per unit); (b) only
CORRUPTION as proposed in B2; (c) leave as is.

### D2 — SET items without a help text in HELP dev SET

The line appears with an empty description:

| Device | Items | Simulators |
|---|---|---|
| CPU | the memory sizes (2M ... 104M) | the KA4x simulators (microvax2000 ... vaxstation4000vlc) |
| CLK, PCLK | 50HZ, 60HZ (PCLK also VECTOR) | pdp11 |
| DCO | NOPARITY, ODDPARITY, EVENPARITY, NODATASET, DATASET | pdp11 |
| DLI | AUTOCONFIGURE, DISCONNECT, LINES | pdp11 |
| RHA, RHB, RHC | ADDRESS, VECTOR | pdp11 |
| RX, XU, XUB | ADDRESS, AUTOCONFIGURE, VECTOR | pdp11 |
| RQ, RQB, RQC, RQD, KDB | RA8U | pdp11, QBA and UBA VAXen; KDB vax8200 |
| DZ | LOG=n=file | the KA4x simulators |

All Open SIMH (KDB inherits the RQ table).

### D3 — device help texts that do not mention some SET items

Devices with their own HELP text that does not include the generated SET list
and does not name these items at all (they are in `HELP dev SET`):
DZ and VH VECTOR, AUTOCONFIGURE (pdp11, QBA and UBA VAXen); DLI ADDRESS,
VECTOR, AUTOCONFIGURE; DLO DATASET/NODATASET; DCO ODDPARITY/EVENPARITY; DCI
VECTOR (pdp11); CR ADDRESS (VAXen); CPU MODEL (MicroVAX I/II/3900, KA4x);
CPU AUTOBOOT/NOAUTOBOOT (vax, rtvax1000, microvax2), DIAG (rtvax1000,
microvax2), BOOTDEV (vax750). All Open SIMH.

### D4 — devices without a help routine

HELP dev shows only the generated SET/SHOW/REGISTER lists:
ABUS (8600), BI (8200), CLK (pdp11, MicroVAX I/II, KA4x), CMI (750), CSI and
CSO (vax), DH (pdp11), KA0 (8200), LK and VS (KA4x video), MB (pdp11), MCTL
(microvax1, 730, 750), MCTL0/MCTL1 (780), PCLK (pdp11), QBUS (microvax1), RC
(pdp11), SBI (780), SBIA (8600), SYSB (730), SYSD (MicroVAXen, KA4x), TD (730,
750), TLB (all VAX), TMR (UBA VAXen), TTI and TTO (pdp11), UBA (730, 750), UW
(UBA VAXen), XQB (pdp11, QBA VAXen), XUB (pdp11, UBA VAXen). All Open SIMH.
The second controllers XQB and XUB are notable: XQ and XU have full help.

### D5 — attachable devices without ATTACH help

`HELP dev ATTACH` says nothing for: CLK (vax), CR, LPT, TDC (pdp11, QBA and UBA
VAXen), CS (780, 8200, 8600), NVR (vax, rtvax1000, microvax2, KA4x), PTP, PTR,
RF, RS, RX (pdp11), RY and TC (pdp11, UBA VAXen), RD (microvax2000,
vaxstation3100m30/m38), TODR and UW (UBA VAXen). All Open SIMH.

### D6 — devices without a description

`SHOW DEVICES` and HELP give no title: BI, KA0 (8200), CSI, CSO (vax), RZB
(KA4x with a second SCSI bus), TTI, TTO (pdp11). All Open SIMH.

### D7 — debug flags and registers without a description (low)

- Debug flags without a description (the `*dev device DEBUG settings` list is
  missing): DUP and DPV (all 10), KDP (11), TC (3), MBA0/MBA1, MCTL (730, 750),
  NVR, QBA (rtvax1000, microvax2), RB (730), UBA (UBA VAXen), WTC. Open SIMH.
- Registers without a description (`HELP dev REGISTERS` shows an empty
  text): 70 device entries, from 1 register (e.g. QBA, TMR) to all of them
  (LPT, RC, RHA-RHC, SBI, SBIA, XU, XUB; CPU on the PDP-11: 100 of 163). Open
  SIMH. List in `tests/help_audit/summary.txt`.

### D8 — CPU INSTRUCTIONS breaks the plain SHOW CPU line (cosmetic)

MicroVAX I/II, vax, rtvax1000, KA4x: `SHOW CPU` prints "Implementing: Base
Instruction Group" and, after a line break and a tab, "Emulating: ..." in the
middle of the comma-separated list. Open SIMH.

## 4. Decisions asked of Ulli

1. B1 (153): fix in `scp.c` as proposed?
2. B2 (154): fix as proposed, together with D1 option (a), (b) or (c)?
3. B3-B5 (155-157): fix them (line ends in `pdp11_rl.c` and the VAX sysdev
   files, HELP VH text on the Unibus VAXen)?
4. D2-D7: which to fill in: help texts (D2), help mentions (D3), help routines
   (D4), attach help (D5), descriptions (D6), debug flag and register
   descriptions (D7)? They are all upstream; my suggestion: D2, D5 and D6
   (short texts, no behaviour change), and from D4 the XQB/XUB (point them to
   the XQ/XU help). D7 and D8 left as they are.

## 5. Decisions and result (patch 35)

Ulli's decisions (2026-12-01):

- B1, B2: fix both; the DMC/DMP/DMV show **all** their settings in plain
  SHOW (D1 option a).
- B3-B5: fix all three.
- D2, D5, D6: fill in. D3, D4, D7, D8: left as they are.
- Still open from the loopback work: the DU11 keeps H315 as its default
  connector.

Done in patch 35 (`opensimh_35_help_show_v1.patch`, branch `help-show` on
`loopback`, integration):

| Item | Change |
|---|---|
| B1 (153) | `scp.c` `fprint_set_help_ex`: `set DMC0 ...` lines for a device of several units with only unit 0 enabled |
| B2 (154), D1 | `pdp11_dmc.c`: SHOW name CORRUPTION on the DMC; CORRUPTION, MODE, TRIBUTARY, BOOTUNIT, POWERONBOOT, REMOTELOAD, PROGRAM, BOOTOFFSET, PASSWORD in plain SHOW (lower case keys as the other items: `mode=FDXPOINT`, `nopoweronboot`, `password=377`); HELP says where they are shown |
| B3 (155) | `pdp11_rl.c`: SHOW RLn OPEN/LOAD end their line |
| B4 (156) | `vax_sysdev.c`, `vax630_sysdev.c`: SHOW CPU NOAUTOBOOT ends its line |
| B5 (157) | `pdp11_vh.c`: HELP VH on the Unibus VAXen describes the DHU mode only |
| D2 | help texts: KA4x memory sizes (`vax410/420/43/440_defs.h`, `is1000_defs.h`), CLK and PCLK 50HZ/60HZ (PCLK also VECTOR, ADDRESS, FREQUENCY), DCO parity and dataset, DLI DISCONNECT/AUTOCONFIGURE/LINES, RHA-RHC/RX/XU ADDRESS, VECTOR, AUTOCONFIGURE, RA8U (RQ, KDB), DZ LOG (KA4x) |
| D5 | attach help: CLK (MicroVAX 3900), TODR (730, 750, 780, 8200, 8600), NVR (KA630, KA655, KA4x), CS (780 RX01, 8200 RX50, 8600 RL02), LPT, PTR, PTP, CR, RF, RS, RX, RY, TC, TDC; RD uses the disk library's, UW the multiplexer library's attach help |
| D6 | descriptions: BI, KA0 (8200), CSI, CSO (MicroVAX 3900; the routines existed but were not in the device), RZB, TTI, TTO (PDP-11) |

Tests: builds of all 22 simulators (diagnostics of the makefile: all
PASSED); `tests/dmv11_boot` 21 PASS (R6, R7 SKIP: no ROM image; R3 with
run_tests.sh v11), `tests/duv11` 9 of 9, `tests/loopback` L1-L7, `tests/nopeer`
4 of 4. The audit run again (`tests/help_audit/summary_after.txt`): no
SET item missing from HELP SET, no SET item without text, no SHOW without a
line end, no attachable device without attach help, no device without a
description.

What the run after the fix still lists, and why it stays:

- `help_set_missing` DMC/DMP/DMV QUEUES and DDCMP: show-only reports with a
  SET name that did nothing; known issue 158, fixed afterwards in patch 35 v2
  (Ulli: in SCP): SET of such an item says "Non-settable parameter" and HELP
  SET no longer lists it (also MicroVAX I `SET MCTL ADDRESS`, which HELP MCTL
  SET had listed).
- `setting_hidden_from_show`: named-only reports and states (STATS, CPU
  HISTORY, RL OPEN/LOAD, CPU NOAUTOBOOT, TS REEL), and settings that plain SHOW
  prints through another item (KDB/RQ/MCTL NODE, MCTL TYPE); KDP SPEED and
  SYSTEM JCLK_DFLT (upstream, D1 covered only the DMC/DMP/DMV).
- `set_show_name_differ` CPU IDLE: a false hit (the SET name has `{...}`).
- `no_device_help`, `not_in_device_help`, `debug_no_desc`, `reg_no_desc`,
  `multiline_in_plain_show`: D3, D4, D7, D8, left as they are.

