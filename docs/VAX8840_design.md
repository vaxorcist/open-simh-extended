<!-- open-simh-extended/docs/VAX8840_design.md  v1, 2026-12-18 (v1: phase 8 of docs/VAX8800_plan.md: what VMS V5.5 and the VAX 8820/8830/8840 Hardware User's Guide show of the 8820-8840 ("Polaris"); the plan for the simulator; questions for Ulli) -->
# VAX 8820/8830/8840 in the vax8800 simulator: facts and plan (phase 8, v1)

Phase 8 of `docs/VAX8800_plan.md`, Ulli's choice of 2026-12-18. This first
version collects what the available sources show and plans the work; nothing
is implemented yet. DEC's software and manuals are used for facts only, in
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
- So the VAX side of the console protocol looks unchanged; what the MicroVAX II console answers (the configuration word's bits for 2-4 CPUs) still has to be read from VMS.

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
