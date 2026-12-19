<!-- open-simh-extended/docs/VAX8840_design.md  v5, 2026-12-19 (v5: section 8: console block storage on the 8810-8840 - VMS uses only CSA3 (commit d45cd0d, patch 40 v7); v4: section 7: SET CPU PRIMARY, another CPU as the primary (commit b9f3c0b, patch 40 v6); v3: section 6: the second generation is called Polarstar (8810-8840); MODEL=8810 with one CPU, 8820N/8810N for the Nautilus 8800/8700; v2: implemented (commit 61d6c20, patch 40 v4): section 5 with the results, decisions by Claude and what is still open; console comm function 14 + n and the configuration word from SYSLOA8PS; v1: phase 8 of docs/VAX8800_plan.md: what VMS V5.5 and the VAX 8820/8830/8840 Hardware User's Guide show of the 8820-8840 (Polarstar); the plan for the simulator; questions for Ulli) -->
# VAX 8810/8820/8830/8840 (Polarstar) in the vax8800 simulator (phase 8)

Phase 8 of `docs/VAX8800_plan.md`, Ulli's choice of 2026-12-18. This first
version collected what the available sources show and planned the work; v2
reports the implementation (section 5). DEC's software and manuals are used for facts only, in
our own words; nothing of them goes into the fork or the project. VMS V5.5
facts come from Ulli's confidential VMS055.R82 (a copy in the workspace;
no license data is involved or quoted).

## 1. Sources and how far they go

| Source | What it gave | Read |
|---|---|---|
| EK-8840H-UG-001, VAX 8820/8830/8840 System Hardware User's Guide (Mar 88) | configuration (MPS cabinet, 2 to 4 CPUs, NMI Bus Window, PMCL, MAR64, up to 3 PBIAs with 6 VAXBIs), console (MicroVAX II, CIM), the console's SYSINIT/DEFBOO/BCIBOO/BDABOO command files, PBIA and NBIB register addresses | the text layer completely in phase 0; the system operation and functional description chapters again now. No register bit layouts in it |
| VMS V5.5 SYS.STB (VMS055.R82) | CPU type codes | the PR$_SID_TYP* and PR$_XSID* symbols |
| VMS V5.5 SYSBOOT.EXE | how VMS picks the CPU-specific loadable image | the SYSLOAxxx name table |
| VMS V5.5 SYSLOA8PS.EXE (27 KB) | the 8820-8840's own code: SID, CPU numbers, model codes, NBW registers, interprocessor interrupt, console | disassembled with SIMH; only the parts below read so far |
| VMS V5.5 VMB.EXE, the 8800 console's VMB.EXE (BL-FI48H) | whether VMB knows the third PBIA | constants only |

Not available: a technical description or maintenance guide of the
8820-8840 (register bit layouts of the NBW, PBIA, PMCL, CIM), the
8820-8840 console software (MicroVAX II "POLARIS" console on an RD53).

## 2. Facts found

### 2.1 CPU type and model (SYS.STB, SYSBOOT, SYSLOA8PS)
- SID <31:24> = 17 (hex 11): `PR$_SID_TYP8PS`. The 8800 family is 6 (`PR$_SID_TYP8NN`).
- SYSBOOT picks the loadable image by the SID type from a table of three-letter codes (1 780, 2 750, 3 730, 4 790, 5 8SS, 6 8NN, ... 17 8PS, ...): type 17 loads `SYSLOA8PS.EXE`. VMS V5.5's SYSLOA8NN is only for the 8800 family (`CPU$C_8NN_CPUS` = 2).
- SID <23:22> = the CPU's number, 0-3 (SYSLOA8PS: `EXTZV #22,#2` of the SID, five places). The 8800 family uses <23> alone (left/right).
- SYSLOA8PS counts the bits <3:0> of a system longword (a CPU-present mask; where VMS fills it from is not traced yet) and stores a model code by the count: 1 CPU 54 (hex), 2 CPUs 55, 3 CPUs 56, 4 or more 1F (as read from its table; what the codes are called is not established).
- SYSLOA8PS compares fields of the other CPUs' SID (<21:15>) and REVR2 (<31:24>, <23:16>) with the primary's at secondary start, as SYSLOA8NN does.

### 2.2 Console
- SYSLOA8PS asks the console for its configuration exactly as SYSLOA8NN does: TXDB F0D, then waits for an RXDB word with ID 9, keeps it in the per-CPU database (+58) and stores 11 (hex, its CPU type) in that longword's top byte. The other comm codes seen (F03, F07) are the 8800's. The console terminal and console storage use the same IPRs (14 accesses of TXDB/RXDB in both images).
- So the VAX side of the console protocol looks unchanged. The configuration word as SYSLOA8PS reads it: <3:0> one bit per CPU there, <7:6> the primary's CPU number (compared with its SID <23:22>; SMP only when they match and more than one CPU is there).
- START/CPU: SYSLOA8PS sends the comm function 14 + n (hex) to start CPU n (the 8800's F05 "boot the other CPU" is not used).

### 2.3 NMI Bus Window (NBW) and interprocessor interrupts
The 8820-8840 has two NMIs (CPUs and memory) joined by two NBW modules.
The console's boot command files and SYSINIT (UG examples 2-2, 2-4, 2-5)
and SYSLOA8PS agree on these addresses:

| Address | Use |
|---|---|
| 3800 0000 | NBW 0 FSR: write 2000 (hex) clears "interlock busy" |
| 3800 0008 | NBW 0 control: SYSLOA8PS sets <10> and clears <8> at start-up |
| 3800 0808 | NBW 0 CLR: reading it clears interrupts |
| 3A00 0000, 3A00 0008, 3A00 0808 | the same for NBW 1 |
| 3808 0000 | interprocessor interrupt: SYSLOA8PS writes a mask of CPUs (one bit per CPU from a table) |
| 3A08 0800 | mapped with it (use not read yet) |

SYSLOA8PS has **no** MTPR to IPR 81 (INOP): the 8800's "interrupt the
other processor" is replaced by the register at 3808 0000. (SYSLOA8NN
writes IPR 81 in its interprocessor interrupt routine; SYSLOA8PS's routine
at the same place writes the CPU mask.) IPRs 80 (NICTRL), 82-88 and 92
are used as on the 8800.

### 2.4 Memory, VAXBI
- Memory controller PMCL: CSRs at 3E00 0000 as the 8800's MCL (the boot files clear CSR0, read CSR4 and CSR5, write CSR2); 1-8 MAR64 boards of 64 MB, up to 512 MB.
- Up to three PBIAs at 2008 0000, 2408 0000, 2808 0000 with CSR0, CSR1 and a VAXBI 0 stop register (+08); six VAXBIs with node space 2000 0000, 2200 0000, 2400 0000, 2600 0000, 2800 0000, 2A00 0000; boot R1 <6:4> = VAXBI, <3:0> = node.
- VMB: VMS V5.5's VMB.EXE and the 8800 console's VMB.EXE both contain 2808 0000 (third PBIA): both should boot an 8820-8840 (to be tested).

## 3. Plan for the simulator

The 8820-8840 become models of `vax8800` (`SET CPU MODEL=8820|8830|8840`), as the family shares most hardware:

| Step | Work | Test |
|---|---|---|
| 8a | SID type 17 with the CPU number in <23:22>; up to 4 CPUs (KA_NUM 4, the VAX_MP machinery); `MODEL=8820/8830/8840` with 2/3/4 CPUs | VMB from the V5.5 disk reaches SYSBOOT; SYSBOOT loads SYSLOA8PS |
| 8b | NBW 0/1 registers (FSR, control, CLR), interprocessor interrupt register 3808 0000 instead of INOP | V5.5 boots on one CPU |
| 8c | console configuration word for 2-4 CPUs; secondary start (F05) for CPU 1-3 | V5.5 SMP with 2, 3, 4 CPUs, SHUTDOWN |
| 8d | third PBIA, six VAXBIs (nexus 0-95; the interrupt request words need more than 64 bits) | a KDB50 on VAXBI 4/5 |
| 8e | PMCL with MAR64 boards (memory up to 512 MB as VMS sizes it) | V5.5 with 256/512 MB |
| 8f | HELP, SHOW, regressions (8800 family, 8200) | |

## 4. Open questions (for Ulli)
1. Do you have a technical description, maintenance guide or field guide of the VAX 8820/8830/8840 (the NBW, PBIA, PMCL and CIM registers)? Without it every register comes from VMS's code alone.
2. Do you have the 8820-8840 console software (the MicroVAX II console's RD53 disk, or its files)? It holds the console side of the configuration word and the secondary start for 3-4 CPUs.
3. VMS version: VMS V5.5 (VMS055.R82) is the test system for the 8820-8840 (V4.7 has no SYSLOA8PS). Is there another VMS version you want on these models?

## 5. Implemented (v2, 2026-12-18; commit 61d6c20 on `vax8800`, patch 40 v4; on `integration`)

Ulli said to go on without answers to the questions of section 4 (they stay open). Steps 8a-8d and 8f are done; 8e (PMCL, MAR64) needed nothing new so far (see below).

| Item | Simulator |
|---|---|
| Models | `SET CPU MODEL=8820/8830/8840`: 2/3/4 CPUs (KA_NUM 4) |
| SID | type 17, CPU number <23:22>, revision <21:16> (decided by Claude, for review: VMS compares <21:15> of the CPUs; the field's real layout is not known), serial <15:0> |
| Console | per-CPU console registers and interval timers for CPUs 1-3 (TMR1 units 0-2); comm function 14 + n starts CPU n the way F05 starts the 8800's secondary (FIND/RPB, PC = RPB+100, SP = RPB+200, AP 6); configuration word <3:0> = the model's CPUs, <7:6> = 0 (CPU 0 primary) |
| NBW | 3800 0000 / 3A00 0000: FSR (writing 2000 clears it), +8 control, +800 kept, +808 CLR (reads 0); 3808 0000: the interprocessor interrupt (byte n <7> = CPU n) sets that CPU's IPL 14 / SCB 80 request, as INOP does on the 8800 (decided by Claude, for review: VMS's handler for it is at SCB 80); 3A08 0800 kept. Not answered on the 8800 family |
| Third NBI | PBIA 2 at 2808 0000 with VAXBI 4, 5 (2800 0000, 2A00 0000) on the 8820-8840 only; NICTRL<2> enables it (decided by Claude, for review: VMS V5.5 writes E4 to NICTRL on an 8840, E0 on an 8800) |
| VAXBI code | interrupt requests one 32-bit word per NBI and level (BI_REQ_SET/CLR/TST); a device can be put on VAXBI 0-5 (8800 family 0-3); a device on a VAXBI the model lacks breaks the configuration rules |

Tests (workspace copies of Ulli's VMS V5.5 and V4.7 disks):
- VMS V5.5 as VAX 8820, 8830, 8840: SHOW CPU gives "VAX 8820/8830/8840", all 2/3/4 CPUs join (%SMP-I-CPUBOOTED), SHUTDOWN stops them and completes; with the 8800 console's VMB.EXE, V5.5's own VMB.EXE (512 MB: VMS sees 511.50 MB) and SIMH's built-in VMB (256 MB).
- VMS V5.5 on an 8840 booted from a KDB50 on VAXBI 4, a DEBNA on VAXBI 5, a DMB32 on VAXBI 3: SYSGEN SHOW/ADAPTER lists NBIB adapters at nexus 0, 48, 64, 80 and the devices at 53, 68, 87; AUTOCONFIGURE finds TXA0-7, DUB0, ETA0.
- Regressions: 8800 V5.5 SMP, 8800 V4.7 multiprocessing, 8700 V4.7, 8800 V4.7 with devices on VAXBI 1-3; VAX 8200 diagnostics and V4.7; MicroVAX 3900 and VAX-11/780 diagnostics.

Still open:
- The questions of section 4 (no 8820-8840 technical description or console software at hand): the NBW and PBIA register meanings beyond what VMS uses, the real SID revision field, NICTRL<2>, the interprocessor interrupt's IPL.
- PMCL/MAR64: the 8800's MCL model (decode RAM in CSR1 with 4 MB blocks) sizes up to 512 MB for VMB and VMS on these models too; the PMCL's own CSR layout (MAR64 boards) is not known and not modelled.
- PBIA differences from the NBIA (e.g. its VAXBI 0 stop register at +08) are not modelled; the third NBI answers like an NBIA.
- Ulli's DEBNA DECnet pair test stays blocked by the DECnet license (VAX8800_plan.md section 15).

## 6. Nautilus and Polarstar (v3, 2026-12-18)

Ulli asked whether the simulator distinguishes the first generation of the VAX 8800 family (code name Nautilus: 8500, 8530, 8550, 8700, 8800; SID type 6, PRO-380 console) from the second (Polarstar: 8810, 8820, 8830, 8840; SID type 17, MicroVAX II console). It did, by the models of section 5, with three gaps, now closed (commit cb1f7a5, patch 40 v5):
- `MODEL=8810`: Polarstar with one CPU (configuration word <3:0> = 1); VMS V5.5 shows "CPU type: VAX 8810".
- `MODEL=8820N`, `MODEL=8810N`: the names the Nautilus 8800 and 8700 got when Polarstar came out; they set MODEL=8800 and 8700 (SHOW CPU says 8800, 8700).
- The machines were called Polaris here by mistake: that is the name of the Polarstar console program (HW User's Guide: "POLARIS - VAX-xxxx Console Program"); comments, HELP and these docs now say Polarstar, and "8810-8840" where the generation is meant.

Tests: V5.5 on 8810 (1 CPU), 8840 (4 CPUs) and 8820N (2 CPUs, "VAX 8800"), SHUTDOWN completes; V4.7 on 8810N (= 8700) boot and SHUTDOWN; vax8200 diagnostics.

## 7. Another CPU as the primary: SET CPU PRIMARY (v4, 2026-12-19)

Ulli asked how to make another CPU than CPU 0 the primary. On the real machines the console chose it before the boot; VMS V5.5 cannot move the primary of a running system (`STOP/CPU` of the primary: `%SYSTEM-W-PRIMNOSTP`).

### What was built (commit b9f3c0b on `vax8800`, 137d92a on `integration`, patch 40 v6)
- `SET CPU PRIMARY=n` (8820-8840: 0 to the number of CPUs - 1) and `SET CPU PRIMARY=LEFT|RIGHT` (8800). Default: Polarstar CPU 0, Nautilus the left CPU (SID<23> = 1; the 8700's one CPU), the right CPU of an 8550/8500. One-CPU models accept only their one CPU. `SHOW CPU` shows `primary=CPU n` or `primary=LEFT|RIGHT`; `HELP CPU` and `HELP SET CPU` describe it.
- `SET CPU MODEL` sets the model's default again (so PRIMARY comes after MODEL); no change while a secondary runs.
- The console names the primary in the configuration word: Polarstar <7:6>, the 8800's left-primary bit 6 (C7 with the left CPU, 87 with the right one). BOOT starts VMB on the primary; VMS's `START/CPU` starts the others.
- How: the simulator's CPU context 0 (the one that runs the clock, the console terminal and BOOT) stays the primary. `cpu_phys (c)` gives the CPU number context c has for the software: context 0 the primary's number, contexts 1, 2, ... the other numbers in increasing order; `cpu_ctx_of (p)` the inverse. It is used for the SID (Polarstar <23:22>, Nautilus <23>), START/CPU n (comm function 14 + n), the NBW interprocessor interrupt mask (byte n = CPU n) and the debug messages. With the default primary, contexts and numbers are the same as before on Polarstar, and the 8800's context 1 is its right CPU, as before. The device TMR1 (the secondaries' interval timers) counts contexts: unit k serves the (k+1)th context.
- The setting is the NMI register `PRIMARY` (hidden), kept relative to the model's default (Polarstar: the primary's number; 8800: 0 left, 1 right), so SAVE/RESTORE keeps it (the model is the CPU register MODEL) and a save file without it gives the default. A first version kept the absolute number and restored a VAX 8840 saved with PRIMARY=2 as primary CPU 1: found in the SAVE/RESTORE check before the commit.

### Tests (workspace copies of Ulli's disks)
| Test | Result |
|---|---|
| SCP: SET/SHOW for each model, wrong values refused with a message, SAVE/RESTORE (8840 PRIMARY=2, 8800 RIGHT, a save file without the register) | pass |
| VMS V5.5, 8840, PRIMARY=3 and PRIMARY=1 | CPUs 00-02 (00, 02, 03) join; `SHOW CPU`: PRIMARY CPU = 03 (01); `STOP/CPU 3` (1) refused; `STOP/CPU 0` stops CPU 0, `START/CPU 0` starts it again; SHUTDOWN stops the three secondaries and completes; PRIMARY=3 also with the `integration` build |
| VMS V5.5, 8800, PRIMARY=RIGHT | PRIMARY CPU = 00, CPU 01 (left) joins; `STOP/CPU 1` stops it, `STOP/CPU 0` refused; SHUTDOWN completes |
| VMS V4.7 multiprocessing, 8800, PRIMARY=RIGHT | `START/CPU`: attached processor IDLE; `STOP/CPU`, `START/CPU` again; SHUTDOWN stops the attached processor and completes |
| Regression: V5.5 on the 8840 and the 8800 with the default primary | PRIMARY CPU = 00 (8840) and 01 (8800, the left CPU), as before; stop/start of a secondary; SHUTDOWN completes |
| vax-diag of vax8800 | as before |

### Decided by Claude, for review
- The real consoles' ways of choosing the primary (the 8800 console's "toggle next primary", the Polarstar console's setting) are not modelled as console commands: the choice is a SIMH setting before BOOT.
- `SET CPU MODEL` resets PRIMARY to the model's default.

## 8. Console block storage on the 8810-8840: only CSA3 (v5, 2026-12-19)

Ulli found that on the 8840 VMS shows only CSA3: after `MC SYSGEN CONNECT CONSOLE`, while SIMH has CS0-CS2.

- **Cause, in VMS (not a simulator bug):** VMS V5.5's SYSGEN.EXE chooses the console units by the CPU type (a CASE on it in the CONNECT CONSOLE code): type 6 (8800 family) three units from unit 1, CSA1-CSA3; type 17 (Polarstar) one unit, unit 3, CSA3 alone. This fits the hardware: the 8800's PRO-380 has two RX50s (CSA1, CSA2) and a hard disk (CSA3); the Polarstar console is a MicroVAX II.
- **Checked** (workspace copies of the V5.5 disk and the 8800 console floppy BL-FH41K): `MODEL=8800`: CSA1, CSA2, CSA3; `MODEL=8840`: CSA3 only. On the 8840, a floppy image attached to CS2 is read as CSA3 (MOUNT of CSA3; the CS debug shows the CSA3 read of LBN 1).
- **Use** (Ulli: the 8810-8840 console floppy is an ODS-2 volume): `ATTACH CS2 <image>`, `MC SYSGEN CONNECT CONSOLE`, `MOUNT/OVERRIDE=IDENTIFICATION CSA3:`.
- **Changed (commit d45cd0d on `vax8800`, on `integration`, patch 40 v7):** HELP CS says this, with the commands; `HELP CS ATTACH` points to it; SHOW CS marks CS0 and CS1 "not used by VMS on this model" on the 8810-8840. Only HELP/SHOW text changed (nothing VMS sees), so no new VMS run beyond the checks above.

