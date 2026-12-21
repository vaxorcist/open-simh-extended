<!-- open-simh-extended/docs/VAX8800_plan.md  v17, 2026-12-21 (v17: section 16, ULTRIX V2.0 and V3.0 on the 8800 tested by Ulli, V3.0 with both CPUs; v16: 8810-8840 console block storage: VMS uses only CSA3; v15: SET CPU PRIMARY, another CPU as the primary; v14: phase 8 test by Ulli: VMS V5.5 STOP/CPU and START/CPU on the 8840; v13: the second generation is named Polarstar (8810-8840); Polaris is its console program; VAX 8810, 8820N/8810N; v12: phase 8 VAX 8820-8840 implemented, see docs/VAX8840_design.md v2; v11: phase 8 continues in docs/VAX8840_design.md; v10: section 15: second VAXBI and second NBI, the DECnet pair test (blocked: no DECnet license on the V4.7 disk), integration branch, SYSLOA8PS for phase 8; v9: CS sizes (known issue 209), patch 40 v2; v8: phases 4-7: section 14 (what was built, tests, findings, decisions by Claude for review, what is still open); v7: phases 2 and 3 done, section 13: what was built, tests, findings (CSR1 decode RAM, IPR 88, EVKAA, VMB LBN length), decisions by Claude for review; v6: v6: phase 0 results, section 12: values of section 3 checked on the page images, NBIA registers, MCSTS/REVR1 conflicts, memory controller CSRs; v5: phase 1 written up in docs/VAX8800_console_design.md v1 (section 6 here updated), Ulli's multiprocessing key tape for phase 6; v4: known issue 206 (the number 186 was taken by the CI-Mulligan cases in the project copy); notes branch known issues brought up to the project's v116; v3: section 11 readiness check (material, tools, push access) and Ulli's answers on the V4.7 disk, patches and absence; v2: Ulli's decisions D-1..D-9 recorded in section 9; v1: first plan for a VAX 8800 family simulator, from the four DEC manuals, DTJ Vol. 1 No. 4 and Ulli's eight console/diagnostic RX50 images) -->
# VAX 8800 simulator: implementation plan (v1)

Plan for a new simulator of the VAX 8800 family ("Nautilus": 8500, 8550, 8700, 8800; later the second generation "Polarstar": 8810/8820/8830/8840) in `vaxorcist/open-simh-extended`. Nothing is implemented yet. Every decision marked **D-n** is Ulli's (section 9).

## 1. Material used, and how far it was read

| Material | What it gives | Read |
|---|---|---|
| EK-KA881-TD-PRE, VAX 8800 System Technical Description Vol. 1 (Jul 86, 540 pp.) | system overview, system control, address space, interrupts, SCB, machine check stack, NMI bus, VAXBI, VBus, console subsystem (TRIC, CSM), power, clock | text layer (OCR, poor in places): Section 1 ch. 2-4, Section 2 ch. 1, Section 3 ch. 1-2 in parts. **Not read:** Sections 4 (power), 5 (clock), Section 2 ch. 2-3, most of Section 3 ch. 3 |
| EK-KA882-TD-PRE, Vol. 2 (456 pp.) | IBox, EBox, CBox | only the IPR tables (EBox 1.4, IBox 1.4) and the interrupt ID table (IBox 3.7). Microarchitecture not needed for an ISP-level model |
| EK-KA883-TD-PRE, Vol. 3 (513 pp.) | MBox (MCL, MAR4 arrays), NBI (NBIA/NBIB) | only located: MCL CSR descriptions around pp. 170-200, NBIA CSR0/CSR1 tables pp. 317-323. **Must be read completely in phases 3 and 4** |
| EK-8840H-UG-001, VAX 8820/8830/8840 Hardware User's Guide (Mar 88, 84 pp.) | Polarstar configuration, console (MicroVAX II), console command files, PBIA/NBIB register addresses | completely (text layer) |
| Digital Technical Journal Vol. 1 No. 4 (Feb 87) | family overview, I/O system (NBI), VMS multiprocessing on the 8800 | the VMS multiprocessing article completely; overview and I/O articles searched |
| Ulli's RX50 images (8): BL-FH05J, FH39K, FH40D, FH41K, FH42J, FH43H, FH67K, FI48H | 8800 console software (P/OS PRO-380 console) | directories listed; console command files read (DEFBOO, BCIBOO, CSABOO, SECBOO); strings of LBS.TSK and CONSOLE1.TSK searched (section 6) |

The OCR text of the TDs is mangled in many tables. Every value taken into code must be checked on the page image (Ulli's rule). The values in sections 2-5 below are as read from the text layer; the ones marked (img) still need that check.

DEC copyright: the manuals, DTJ and floppy contents are used for facts only, in our own words; no file from them goes into the fork or the project.

## 2. The machines

| Model | CPUs | I/O adapters | Memory | Console |
|---|---|---|---|---|
| VAX 8500 | 1 | NBI, up to 2 BIs | up to 80 MB | PRO-380 (P/OS) |
| VAX 8550 | 1 | NBI | up to 80 MB | PRO-380 |
| VAX 8700 | 1 (left), upgradable to 8800 | 2 NBIs, up to 4 BIs | up to 128 MB (DTJ) / 512 MB address space | PRO-380 |
| VAX 8800 | 2 (left, right) | 2 NBIs, up to 4 BIs | as 8700 | PRO-380 |
| VAX 8820/8830/8840 | 2/3/4 | up to 3 PBIAs, up to 6 BIs | PMCL with 1-8 MAR64 (64 MB), 512 MB | MicroVAX II (POLARIS console program) |

All share: 45 ns cycle, 64 KB write-through cache per CPU, NMI bus, VAXBI I/O only (no Unibus/Massbus except through a DWBUA on the BI).

## 3. Facts the simulator must reproduce (software-visible)

### 3.1 Address space (Vol. 1 I-3-9, II-1-19..1-22)
- 0000 0000-1FFF FFFF memory (512 MB).
- 2000 0000-21FF FFFF NBI 0 / VAXBI 0; 2200 0000-23FF FFFF NBI 0 / VAXBI 1; 2400 0000-25FF FFFF NBI 1 / VAXBI 0; 2600 0000-27FF FFFF NBI 1 / VAXBI 1 (8820-8840: a third PBIA at 28xx/2Axx per the HW UG table 3-8, X = 8, A).
- BI node space per BI: base + 2000 * node (the usual VAXBI layout).
- NBI nexus registers (in VAXBI 0's private space of each NBI): 2x08 0000 CSR0, 0004 CSR1, 0008 (8820: VAXBI 0 stop register), 0010/0014/0018/001C BR4-BR7 vector registers.
- 2800 0000-3DFF FFFF reserved (352 MB); 3E00 0000 memory controller CSR0-CSR6 (3E00 0000-0018).
- Address bit 29 selects I/O; bits 28:26 the adapter; bit 25 the BI.

### 3.2 IPRs (Vol. 2 VII-1-12, VI-1-13; Vol. 1 I-4-19..22; console III-2-17)
- Architectural IPRs as usual, plus PME (3D).
- SID (3E, R/O): <31:24> CPU type 6, <23> 1 = left CPU / 0 = right CPU, <22:16> hardware revision, <15:0> system serial number (same for both CPUs). (8820-8840 SID still to be checked: D-1.)
- MCSTS (26, R/W per Vol. 2): <0> abort, <1> machine check microcode entered, <2> Vol. 2: VMS handler entered (VMS clears it) / Vol. 1: machine check entered from an interrupt (conflict, section 12).
- NICTRL (80, W/O): <7> NMI device 0 (NBI 0) interrupt enable, <6> device 1 (NBI 1), <5> memory interrupt and NMI fault enable (checked on the images of I 3-20 and I 4-19; NetBSD the same).
- INOP (81, W/O): <0> interrupt the other processor (IPL 14, SCB 80).
- NMIFSR (82, R/O), NMISILO (83, R/O, 256-entry LIFO of bus cycles), NMIEAR (84, R/O), COR (85, R/W, cache on), REVR1 (86), REVR2 (87).
- Console: RXCS, RXDB, TXCS, TXDB (standard numbers 20-23) with ID fields in RXDB/TXDB <11:8> (ID3, ID2, ID1, ID0) (img); per CPU.
- Interval clock per CPU (on the console interface, TRIC): ICCS, NICR, ICR (standard 18-1A), IPL 16, SCB C0.
- No TODR register in hardware: the console keeps the TODR (section 3.6).

### 3.3 Interrupts and SCB (Vol. 1 I-3-20..3-24, Vol. 2 VI-3-156)
IPLs: power fail 1E, machine check 1D, NMI fault 1C, NBI BR7 17, interval timer 16, NBI BR6 16, NBI BR5 and memory 15, NBI BR4 14, console receive/transmit 14, other processor 14. Only the primary CPU takes NMI interrupts (by NICTRL). SCB page 0: 80 interrupt other processor, C0 interval timer, F8/FC console, 120 NBI 0 (adapter-local), 130 NBI 1, 148 memory, 5C NMI fault. Device vectors come from the NBI's BR4-BR7 vector registers; VAXBI nodes that give a vector with <13:9> = 0 get the NBI's vector offset ORed in (one SCB page per BI), offsetable devices (DWBUA) use their own page.

### 3.4 Machine check (Vol. 1 I-4-17)
Stack: byte count 20 (hex), MCSTS, micro-PC, VA/VIBA, IBER, CBER, EBER, NMIFSR, NMIEAR, then PC and PSL. Bit layouts of CBER/IBER/EBER/NMIFSR on I-4-18..4-20 (img).

### 3.5 Memory controller (MCL / PMCL)
CSR0-CSR6 at 3E00 0000; known so far: reading CSR4 clears memory interrupts, reading CSR5 clears the NMI fault, CSR0 holds the interlock timeout and RDS error bits (the boot command files write 020F00F0 and F0000000). Full layout: Vol. 3 Section 9 ch. 2 (to be read, phase 3). VMS sizes memory from the console's memory configuration (DTJ: the console knows the configuration), not by probing; the exact interface is in the console/VMS code (section 6).

### 3.6 Console (PRO-380 with P/OS on the 8800 family; Vol. 1 Section 3, floppies)
- The console talks to each CPU through its TRIC registers; VMS uses RXDB/TXDB in program mode with ID codes for the console terminal and for console services.
- Services known to exist: console terminal (OPA0), the Logical Block Server LBS (VMS/VMB read/write the console's "virtual floppies" CSA1: and CSA2:, boot device code 40 hex in R0 for CSABOO), TODR kept by the console (saved with the date it was written), reboot/restart requests (AUTO_BOOT/AUTO_RESTART, RESTART_FLAGS, "NMI reset received -- rebooting system"), secondary start: VMS `$ START/CPU` makes the console run `SECBOO.COM` (halt code 6 in AP, PC from SDF 0CB, the RPB wait loop at RPB+100).
- The ID codes and message formats are **not** in the TDs. Sources: the console task images on BL-FH41K (CONTROL.TSK, LBS.TSK, CONSOLE1.TSK, CONSOLE2.TSK, RTDRV.TSK: PDP-11 code; LBS.TSK has "Invalid TXDB ID received from CSM", "Non-CSM RXDB data received") and the VMS side (SYS$LOADABLE_IMAGES SYSLOA8NN.EXE and the console/CS driver on Ulli's VMS V4.7/V5.5 disks). Disassembly needs Ulli's go-ahead (D-4).

### 3.7 Booting (floppy BL-FH43H, HW UG 2.2.3.3)
The console's BOOT runs `ddBOO.COM`: halt both CPUs, INITIALIZE, UNJAM, clear the memory CSRs, R0 = device type (20 CI/BCI, 21 BDA/KDB50, 40 console block storage), R1 = <3:0> BI node, <5:4> (8820: <6:4>) BI number, R2 = CI port(s) of the HSC, R3 = unit, R5 = boot flags, FIND/MEM (64 KB of good memory, cold start bit), `LOAD/MAINMEMORY/START=@ VMB.EXE` at the found address + 200, START. The console's VMB.EXE (BL-FI48H, with CIBCA.BIN/CIBCB.BIN/CI780.BIN microcode files) supports the 8800 family; SIMH's built-in VMB (from the 780 world) may not (D-3).

## 4. What SIMH already has (fork, integration branch)

- VAX CPU core with an MP context switch (`VAX_MP`, `CPU_CTX cpu_ctx[KA_NUM]`, `cpu_mp_switch`) from the VAX 8300 work (patch 7), used by `vax820_ka.c`.
- VAXBI: `vax_bi.h`, `vax820_bi.c` (BIIC, node space, IPINTR, VMB boot through BI), `vax_bi_dma.c`, `vax820_mem.c` (MS820), `vax820_uba.c` (DWBUA), `vax820_klesib.c` (KLESI-B), `vax_debna.c` (DEBNA), `vax_dmb.c` (DMB32), KDB50 in `pdp11_rq.c`. These are written for the KA820 (BI CPU node); on the 8800 the BI master is the NBIB, not a CPU node.
- CI: CIBCA-A/B and HSC70 exist only in the friend's repository (pocketprobe/open-simh, CI-Mulligan), not in the fork (D-7).
- Console models: the 8600 (`vax860_stddev.c`, TXDB ID protocol with the console floppy) is the closest pattern for a console that serves the CPU through RXDB/TXDB IDs.

## 5. Architecture of the new simulator

New simulator `vax8800` (name: D-5), built like `vax8200`:

| File | Content |
|---|---|
| `VAX/vax8800_defs.h` | address map, IPR numbers, IPLs, SCB offsets, model table (8500/8550/8700/8800[/88x0]) |
| `VAX/vax8800_sysdev.c` | IPRs (SID, MCSTS, NICTRL, INOP, NMIFSR, NMISILO, NMIEAR, COR, REVR1/2), machine check frame, interrupt evaluation per CPU (primary only for NMI interrupts), CPU device options (MODEL, CPUS, SERIAL, PRIMARY) |
| `VAX/vax8800_nmi.c` | NMI bus: dispatch of physical I/O addresses to NBI/memory controller, NMI errors (no response → timeout status in NMIFSR, NMIEAR, interrupt), NMI fault |
| `VAX/vax8800_mem.c` | MCL (8800) / PMCL (88x0) CSR0-CSR6, ECC/CRD reporting, array configuration (`SET MEM ARRAYS=n`, sizes from the model) |
| `VAX/vax8800_nbi.c` | NBIA nexus registers (CSR0/1, BR4-7 vector registers) and NBIB as a VAXBI node (BIIC registers, DMA window into memory, INTR/IDENT → NMI interrupt, IPINTR) for up to 2 NBIs x 2 BIs (88x0: 3 x 2) |
| `VAX/vax8800_stddev.c` | per-CPU TRIC: console terminal RXDB/TXDB, interval clock, the console service protocol (LBS for CSA1/CSA2 as attached image files, TODR, reboot/restart, secondary start), boot (section 7) |
| `VAX/vax8800_syslist.c` | device list, `BOOT` |

Refactoring needed for DRY: the BI node code of `vax820_bi.c` (BIIC model, node space, device table) must serve both the KA820 world and the NBIB. Plan: move the BI bus model into `vax_bi.c` with a "BI master" interface (KA820 node or NBIB), keep `vax820_bi.c` for the KA820 specifics, and make every BI device (`vax820_mem` excluded: no MS820 on the 8800) compile in both simulators. Several BIs: the BI devices get a BI number besides the node (`SET KDB50 BI=1 NODE=4`), `SHOW BI` lists all BIs.

Two (four) CPUs: the existing `CPU_CTX` switch, round-robin per instruction slice as on the 8300; one primary (NICTRL enabled) by `SET CPU PRIMARY=LEFT|RIGHT`; INOP sets the other CPU's IPL 14 request; both CPUs share memory, no cache model (COR only stored), interlocked instructions as on the 8300.

## 6. Console protocol work (the critical path)

VMS will not run without the console services (terminal at least; TODR, LBS, secondary start for SMP). Steps:
1. Extract BL-FH41K's task images and disassemble the RXDB/TXDB handling of CONTROL/LBS/CONSOLE1/2 (PDP-11 tasks, task header + overlays; macro11-style disassembly in a scratch tool, not in the fork).
2. Cross-check with the VMS side on Ulli's disks: SYSLOA8NN.EXE (V4.7, V5.5) and the CS driver for CSA1:/CSA2: (expected to use the same IDs).
3. Write the protocol down in `docs/VAX8800_console_design.md` in our own words (ID values, packet formats, responses, timing), then implement it in `vax8800_stddev.c`.
**Done (v1, 2026-12-17): `docs/VAX8800_console_design.md`** — IDs, communication channel codes, the console block storage protocol (from DEC's console VMB), TOY, configuration word, console messages, halt/boot/secondary start. Open there: the meaning of F07 and the codes of UNJAM/toggle primary/disable secondary, the LBN length of the PRO's LBS, the TODR value format and VMS's CS path (traced in the VMS run of phase 5).

## 7. Booting in SIMH (D-2, D-3)

Proposal: SIMH's `BOOT` does what `ddBOO.COM` does: `BOOT CPU` with R0-R5 from `DEPOSIT` or switches (`BOOT KDB0`, `BOOT CS1`, later `BOOT CI0`), FIND/MEM equivalent (first 64 KB, cold start bit), load VMB at that address + 200 and start it on the primary. VMB either SIMH's built-in one (if it handles CPU type 6) or a `VMB.EXE` file the user attaches (`ATTACH VMB file`, e.g. the console's copy from BL-FI48H; DEC software, never in the fork). Optionally a console command emulation (`@SYSINIT`, prompts PS-CIO-n>) as a later phase.

## 8. Phases and tests

| Phase | Work | Test |
|---|---|---|
| 0 | Decisions D-1..D-9; read Vol. 3 (MBox, NBI) completely; image check of all values of section 3 | design doc v2 |
| 1 | Console protocol from the floppies and VMS (section 6) | `docs/VAX8800_console_design.md` |
| 2 | Skeleton simulator, single CPU 8700: IPRs, SID, TRIC terminal and interval clock, memory, machine check, makefile/CMake entries | SIMH's VAX instruction diagnostics as for the other VAXen; `EXAMINE/DEPOSIT`, HALT/CONTINUE |
| 3 | MCL/PMCL CSRs, NMI errors (non-existent addresses → NMIFSR/NMIEAR/machine check as VMS expects) | VMB probing; reads of 3E00 00xx as in BCIBOO |
| 4 | BI refactoring + NBI (1 NBI, 1 BI), KDB50 on the BI, interrupts through the NBI vector registers | `BOOT` from KDB50 with VMS V4.7 and V5.5 (Ulli's images): boot to login, **SHUTDOWN** |
| 5 | Console services: TODR, LBS (CSA1/CSA2 images), reboot/restart, power fail/restart flags | `BOOT CSA1` standalone kit, VMS `SET TIME` kept, `SHUTDOWN/REBOOT` |
| 6 | Second CPU (8800): INOP, primary/secondary, SECBOO path for `START/CPU`; V4.7 needs MP_8NN.EXE from Ulli's key tape BB-HP74A-BE (VMSINSTAL kit VMSMPN044, unmasks MP_8NN.MSKEXE) | V4.7 asymmetric MP (`START/CPU`), V5.5 SMP; tests at host speed and THROTTLE 400K, repeated runs |
| 7 | Second NBI and BIs, DWBUA, DEBNA, DMB32, KLESI-B on the 8800; HELP for every new command | regressions of the BI devices (existing tests adapted), DECnet pair 8800 ↔ MicroVAX II |
| 8 | Optional: 8820/8830/8840 (PBIA, PMCL/MAR64, 4 CPUs, SID), CIBCA from CI-Mulligan (BOOT CI via HSC70), console command emulation, sound | per option |

Every phase: known issues into `docs/SIMH_known_issues.md`, HELP checked, `git show --stat`/remote checks, patch file `opensimh_<n>_vax8800_v<k>.patch`.

## 9. Decisions for Ulli

**Ulli's answers (2026-12-17):** D-1 the 8800 family first, 8820-8840 later. D-2 SIMH-native `BOOT` with R0-R5. D-3 both: an attached `VMB.EXE` if present, else the built-in VMB (only if it handles CPU type 6). D-4 yes: disassemble the console tasks of BL-FH41K and VMS's SYSLOA8NN.EXE / console storage driver (facts only). D-5 `vax8800`. D-6 shared `vax_bi.c`, with full 8200 regressions. D-7 CI later, from CI-Mulligan. D-8 Ulli provides VMS047_1.R81 (V4.7) and VMS055.R82 (V5.5, confidential: copies in the workspace only). D-9 no cache model.

The questions as asked:

- **D-1** Model scope: the 1986 8800 family (8500/8550/8700/8800) first, 8820-8840 later; or 8820-8840 from the start.
- **D-2** Console: SIMH-native `BOOT` with R0-R5 (proposal), or also an emulation of the console command language (`PS-CIO-0>`, `@SYSINIT`, `BOOT BCI`).
- **D-3** VMB: SIMH's built-in VMB, or the console's VMB.EXE attached from a file (DEC software, stays with Ulli).
- **D-4** Go-ahead to disassemble the console tasks of BL-FH41K and VMS's SYSLOA8NN.EXE/CS driver from Ulli's V4.7/V5.5 disks for the console protocol (facts only, nothing from them in the fork).
- **D-5** Simulator name: `vax8800` (proposal) or another.
- **D-6** BI refactoring: shared `vax_bi.c` for the 8200 and the 8800 (proposal, with full 8200 regressions), or a separate copy for the 8800.
- **D-7** CI: bring CIBCA/HSC70 from CI-Mulligan into the 8800 (later phase), or leave CI out.
- **D-8** Test material: which VMS versions are meant for the 8800 (V4.7 and V5.5 images; are Ulli's disks with SYSLOA8NN available again), and is there an RD53 image of an 8820-8840 MicroVAX II console disk.
- **D-9** Cache: no cache model (COR stored, as now on the KA820 apart from what EBKAX needed), or a cache model for the diagnostics on BL-FH05J (microdiagnostics run on microcode and cannot run in SIMH at all).

## 10. Found on the way

- `tools/rx50/f11dir.py` (ours, known issue 206, fixed in v3): lists unused file headers with garbage (e.g. `61M61M61M.61M;58853` on BL-FH41K, `QVFQVFQVF.QVF;28086` many times on BL-FI48H), because it does not check the header (checksum, file number); on BL-FH67K it stops with `struct.error` (identification area offset 510 read from a garbage header). Entered as case 206 (the project's copy of the known issues was at v116 with cases 186-205 from the CI-Mulligan work, the notes branch at v105; the notes branch now carries v117).
- The boot command files exist in two versions on BL-FH43H (`;1` old, `;35` 1987); the 8800 directories `[8500]`, `[8550]`, `[8700]`, `[8800]` hold per-model files (not yet compared).

## 11. Readiness check (2026-12-17, evening)

Ulli asked whether everything is at hand to go on while he is away. Checked in the workspace:

| Need | State |
|---|---|
| Manuals, DTJ, 8 console floppies | uploaded; floppies list and extract with `tools/rx50/f11dir.py` v4 (known issue 206) |
| VMS V4.7 disk | `VMS047_1.R81`: a SIMH VHD (RA82 size, 622932480 bytes), not the RA81 of the 8200 handover; roots SYS0 (MODPARAMS SCSNODE "VAX1", SCSSYSTEMID 1025) and SYS3: the CI cluster disk. Has SYSLOA8NN.EXE;3, MP_8NN.MSKEXE/.STB (V4.7 multiprocessing for the 8800), VMB.EXE;2, CONINTERR.EXE. No CSDRIVER |
| VMS V5.5 disk | `VMS055.R82` (confidential: workspace copies only): SYSLOA8NN.EXE, SYSLOA8SS.EXE, CSDRIVER.EXE, VMB.EXE, TERTIARY_VMB.EXE; MODPARAMS VAXCLUSTER=0 |
| Reading the VHD disks | `tools/vhd2raw.py` (new), then `f11dir.py` |
| VAX disassembly (SYSLOA8NN, CSDRIVER, VMB) | SIMH itself: `LOAD file 0` and `EXAMINE -m` in a VAX simulator (tried); binutils of this workspace have no VAX/PDP-11 target |
| PDP-11 disassembly (console tasks) | SIMH's PDP-11 simulator with DEPOSIT scripts generated from the task image, `EXAMINE -m` |
| Build | gcc, make, libSDL2, libpcap, libpcre2 installed; vax8200 and pdp11 build, the 8200 diagnostics pass |
| Push to `vaxorcist/open-simh-extended` | push access added to the session (add_repo), dry runs fine |

Ulli's answers (AskUserQuestion, 2026-12-17):
- **V4.7 disk:** boot root SYS0 and change SYSGEN parameters on the copy (conversational boot R5=1, e.g. VAXCLUSTER=0); his file stays untouched.
- **Patches:** two: 39 shared `vax_bi.c` refactoring (8200 regressions), 40 `vax8800`; topic branches `bi-shared` and `vax8800` on `ka820-toy`.
- **While he is away:** a decision of his is taken with the recommended option and marked here as "decided by Claude, for review"; irreversible things wait.
- **Tools:** `f11dir.py` v3 and `tools/vhd2raw.py` into the fork.

Work only goes on while a turn runs: when a reply ends, the work stops until Ulli writes again. Long work is therefore saved (commit, push) step by step.

## 12. Phase 0 results (2026-12-17)

Checked on the page images (Vol. 1 I 3-20..3-22, I 4-16..4-22, II 1-22; Vol. 2 VI 1-13, VII 1-12..1-15; Vol. 3 X 1-15..1-23):

| Item | Result |
|---|---|
| IPR numbers | as section 3.2; EBox: MCSTS 26 R/W, SID 3E, REVR1 86, REVR2 87; IBox: IPL 12, PME 3D, NICTRL 80, INOP 81; NMIFSR 82, NMISILO 83, NMIEAR 84, COR 85 |
| SID | <31:24> 6, <23> 1 = left / 0 = right CPU, <22:16> hardware revision, <15:0> system serial number (the same on both CPUs) |
| NICTRL | bits 7, 6, 5 (section 3.2); the earlier "bit <00>" came from garbled OCR |
| MCSTS | <0> abort (instruction aborted), <1> machine check microcode entered, <2>: **conflict** — Vol. 2 (EBox chapter) "Enter VMS: the VMS handler was entered but did not complete; VMS resets it", Vol. 1 (figure 4-14) "machine check entered from interrupt". The simulator follows Vol. 2 (the EBox chapter describes the microcode's use) and keeps the bit writable (decided by Claude, for review); VMS's handler will show which reading it uses |
| Machine check frame | count 20 (hex), MCSTS, micro-PC, VA/VIBA, IBER, CBER, EBER, NMIFSR, NMIEAR, PC, PSL |
| NMIFSR | <28> NMI fault, <27:26> buffer ID (01 write timeout, 10 read timeout, 11 PIBA timeout), <25> address/data parity, <24> control parity, <20> read sequence error, <19> transmit, <18:16> timeout code (010 interlock timeout, 011 no return read data, 100 no access - no response, 101 no access to bus, 110 no access - interlocked, 111 no access busy) |
| NMIEAR | <29:0> NMI address |
| COR | <0> cache on |
| REVR1/REVR2 | REVR1 4-bit fields (decimal revisions) SHR, SLC1, SLC0, ADP, CCS, DEC and WCS/SEQ: the order of the last two **differs** between Vol. 1 (SEQ <7:4>, WCS <3:0>) and Vol. 2 (WCS <7:4>, SEQ <3:0>); REVR2 UCODE TOP REV <31:24>, USER UCODE REV <23:16>, CONSOLE TOP REV <15:8>, BACKPLN <7:4>, CLK <3:0>. VMS only stores them (V5.5 keeps REVR2 in `CPU$L_8NN_REVR2`) |
| IPLs, SCB page 0 | as section 3.3 (Table 3-4, 3-5); "CBox error" (machine check) 1D |
| NBIA registers | 2x08 0000 CSR0, 0004 CSR1, 0008/000C reserved, 0010-001C BR4VR-BR7VR (read only), x = 0 NBIA 0, 4 NBIA 1. CSR0: <31> data parity fault, <30> control parity fault, <29> read data sequence fault, <28> write data sequence fault, <27> transmitter during fault (all RO), <26:24> timeout interrupt (R/W1C, writing any bit clears all; 011 read data, 100 no response, 101 bus access, 110 interlock busy, 111 busy timeout), <21> NBI interrupt enable, <19> FLIP 29/22, <18> force DMA busy, <17> force NBIA parity error, <16> BIIC loopback, <15> NBIA data parity error (R/W1C), <14:9> NBI vector offset (bit 9 must be 0), <7:0> adapter code 10 (hex). CSR1: <15:12> NBIA module revision, <10> force NBIB parity error, <9> NBIA wraparound, <7> BI1 power up, <6> BI0 power up (R/W1C, interrupt), <5> NBIA function parity error, <4>/<3> NBIB BI1/BI0 parity error, <2> BI1 present, <1> BI0 present, <0> adapter init (W, self-clearing) |
| Vectors (X 1-15, 1-16) | NBI local interrupts (BR4): vector 120 (NBI 0) or 130 (NBI 1) in SCB page 0. Device vectors: a device that supplies bits <13:9> ≠ 0 (an adapter with its own offset, e.g. the DWBUA) is used as it is; otherwise the NBIA puts its vector offset (CSR0 <14:10>) into <14:10> and the VAXBI number into <9>, so each BI gets its own SCB page. A VAXBI IPINTR to the NBIB becomes a BR4 INTR of the NBIB's own BIIC |
| NBIB | a BIIC (Vol. 3 table 1-4: the standard BIIC registers) in slot 1 of its VAXBI; DMA through it into memory within its starting/ending address registers; a quadword read becomes an octaword NMI read |
| Memory controller | CSR0-CSR6 at 3E00 0000-0018 (II 1-22). The TD describes them only inside the logic chapters (Vol. 3 IX 2.3.12, 2.4.7, 2.8.4): CSR0 holds the lock timeout and fault bits, CSR2 the error status (FDBE, SBE, DBE, HERR in <31:28>, cleared by writing them as 1s), diagnostic bits <23:18>, check bit select <15>, substitute check bits <14:8>, syndrome <6:0>; CSR3 four interrupt enables and two internal error bits (cleared by writing <25>/<26>); reading CSR4 clears a locked-up memory interrupt; reading CSR5 clears the NMI fault. **No complete bit table in these manuals**: the simulator returns "no error" values and logs every access (`SET MEM DEBUG`); the VMS boot of phase 3/4 shows which bits VMS reads and writes, which then get their meaning from the logic chapters |

Not read completely (and not needed for an ISP-level model): Vol. 2 IBox/EBox/CBox logic, Vol. 3 MBox logic apart from the CSR parts, NBI chapters 2-3 (VAXBI and data bus timing), Vol. 1 power and clock sections.

## 13. Phases 2 and 3: results (2026-12-17)

Fork branch `vax8800` (from `ka820-toy`), commit d6e5dd7; files `VAX/vax8800_defs.h`, `vax8800_sysdev.c` (IPRs, interrupts, NMI errors, machine check, BOOT, model/serial/VMB settings), `vax8800_mem.c` (memory controller), `vax8800_stddev.c` (console interface, LBS device CS, interval timer, TODR), `vax8800_syslist.c`; `make vax8800`. Planned split of section 5 changed slightly: the NMI dispatch lives in `vax8800_sysdev.c` (no separate `vax8800_nmi.c` before the NBI exists); the NBI comes as `vax8800_nbi.c` in phase 4.

**Tests (all passed):** SID 068304D2 (8700, rev 3, serial 1234); read of an empty NMI address: machine check, frame 20 / MCSTS 3 / micro-PC 100 / VA / 0 / 0 / 0 / NMIFSR 08040000 / NMIEAR / PC / PSL; write: NMI fault interrupt at IPL 1C through SCB 5C (with NICTRL<5>), NMIFSR 14040000, cleared by reading CSR5; F0D configuration word 0A (8700) / 09 (8550); TOY written with F09 + 4 bytes and read back with F08; the console's VMB.EXE (Ulli's copy from BL-FI48H, workspace only) with `SET CPU VMB=`: sizes memory through CSR1 without errors (32 MB), probes NBIA CSR0 of NBI 1 (2408 0000) then NBI 0 (2008 0000) and takes the machine checks, then reads CSA3 through the LBS (commands 920, LBN bytes, status 850, 512 data bytes with ID 2). The VMS V4.7 disk image as CSA3 is too big for the boot (see below), so no SYSBOOT yet: the VMS boots come with the KDB50 in phase 4.

**Findings:**
- Memory controller **CSR1** is the decode-RAM access (Vol. 3 IX 2.2.6): the VMB writes the 4 MB block number into <28:22> and reads back the entry's low byte; bit <3> set = memory in that block. The VMB's descriptors (RPB memory bitmap) come from these 128 reads. Implemented; the entries follow `SET CPU nM` (writes to the decode RAM are not modelled).
- **IPR 88** (hex), not in the TDs' IPR tables: the VMB writes 0 to it in its machine check handler after the memory test, NetBSD's ka88.c writes 1 after an NMI fault (citing the 8800 System Maintenance Guide 7.9). The simulator accepts it and clears NMIFSR (decided by Claude, for review).
- **EVKAA V8.0** does not know CPU type 6: its SID dispatch handles types 1, 3, 4 and takes the generic path for others, where it writes CADR (IPR 25), which the KA88 does not have (Vol. 2 VII-1-12 lists no CADR) — reserved operand fault, test 9. The vax-diag test skips EVKAA for the VAX 8800 (as for the 8200, for another reason); the Diagnostic Supervisor tests need a disk (phase 4).
- **LBN length:** DEC's console VMB sends 2 LBN bytes (open point 2 of the console design: the VMB side answered); so CSA1-CSA3 reach 65536 blocks (32 MB) in VMB. The simulator still accepts 4 bytes.
- `cmake/generate.py` cannot regenerate the CMake files (known issue 207); the CMake entry and the makefile's `ALL` list get `vax8800` once it boots VMS (phase 4).

**Decided by Claude, for review:** default model 8700 (single CPU) until phase 6; the one CPU of an 8700 is a left CPU (SID<23> = 1), that of an 8550/8500 a right CPU; a read timeout's NMIFSR has no <28> fault bit, a write timeout's has it; IPR 88 clears NMIFSR; no TODR IPR (MFPR/MTPR TODR reserved operand: the console keeps the TODR); machine check micro-PC values are this simulator's own (100 = NMI read timeout); F01 stops the simulator (as on the 780), F02 reboots at once (as on the 780; VMS halts right after sending it); no realism throttle for the 8800 models yet (no measured VUP values at hand).

## 14. Phases 4-7: results (2026-12-18)

Fork branches: `bi-shared` (ab6f60b: shared `VAX/vax_bi.c`, the VAX 8200 adapted) and `vax8800` on top of it: phase 2/3 872a5e0, phase 4 cf27240, phase 5 d8ddc84, phase 6 4d03684, phase 7 928a519 and 60039e5, the secondary start fix 19e4306.

### What was built
- **Phase 4:** `VAX/vax8800_nbi.c` (NBIA registers, NBIB as BI node 0, BI interrupts through the NBI vector registers), the KDB50 on the BI, CMake entry, `ALL` list, packaging.
- **Phase 5:** console services: TODR (F08/F09), LBS for CSA1-CSA3, warm/cold flags (F03/F04), reboot (F02 waits for VMS's HALT, then reboots).
- **Phase 6:** second CPU (`MODEL=8800`): per-CPU MCSTS/NICTRL/COR, INOP (IPL 14, SCB 80), the secondary's own console registers, F05 (secondary start as SECBOO.COM), a second interval timer (TMR1), VAX_MP machinery of `vax_cpu.c`.
- **Phase 7:** the DWBUA with the Unibus devices of the VAX 8200 (RQ, TQ, TS, RL, HK, RK, DZ, VH, LPT, CR, RY, TD, TC, XU, DMC/DMP, DUP, CH, UW, DMF), the DMB32, the DEBNA and the KLESI-B on VAXBI 0; `VAX_BI` in `vax_defs.h` (8200 and 8800) for the shared BI parts of `pdp11_tq.c`, `pdp11_rq.c`, `vax_dmb.c`; HELP NBI lists the BI devices.

### Tests (all passed, on workspace copies of Ulli's disks)
- V4.7 (built-in VMB and the console's VMB.EXE) and V5.5: boot from the KDB50 to login, SHUTDOWN, on 8700 and 8800; reboot through F02 reaches SYSBOOT again; VMS mounts and lists a console floppy on CSA1.
- V5.5 SMP: the secondary joins, both CPUs RUN, SHUTDOWN stops the secondary; also with THROTTLE 400K.
- Phase 7, V4.7: SYSGEN SHOW/ADAPTER lists NBIB, UB0, KDB50, DMB32, LESI adapter, DEBNA; AUTOCONFIGURE ALL finds the Unibus devices and SIA0, TXA0-7, LIA0, PTB0/MUB0, ETA0.
- **V4.7 multiprocessing:** the key VMSMPN044 installed with VMSINSTAL from Ulli's tape on the KLESI-B (MUB0) - the first data transfer through the KLESI-B on the 8800. `START/CPU`: attached processor IDLE; two DCL loops: attached processor EXECUTE, each loop ~10 s CPU in 10 s; `STOP/CPU`, `START/CPU` again; SHUTDOWN stops the secondary and completes.
- Regressions: vax8200 vax-diag (EVKAB, EVKAC) after the shared BI and `VAX_BI` changes; MicroVAX 3900 EHKAA; V4.7 on the 8200.

### Findings
- **Secondary entry RPB+100** (known issue 208, fixed): VMS keeps the attached processor's entry at RPB+100 (`JMP @RPB+FC`, RPB$L_WAIT; RPB+FC the SMP boot page). Phase 6 started the secondary at the RPB restart address; V5.5 coped, V4.7 bug-checked.
- **V4.7 multiprocessing on the 8800 needs MP_8NN.EXE as the image of START/STOP/SHOW CPU:** the DCL verbs run `SYS$SYSTEM:MP.EXE`, which in V4.7 is the 11/782 version (CPU type 1 only, else DEVOFFLINE). The key kit only unmasks `MP_8NN.EXE`. The test used `DEFINE/SYSTEM/EXECUTIVE_MODE MP SYS$SYSTEM:MP_8NN.EXE`; how DEC meant the site to do it is not documented in the kit.
- MP_8NN checks CPU type 6 and three bits of a CPU data longword VMS fills from the console's configuration (EXE$GB_CPUDATA+0C: <0> and <1> set, <3> clear); the 8800 configuration word C7 meets it.
- TMSCP tape units (MUA0, MUB0) appear only some 30 s after their ports are configured (as on the 8200); VMSINSTAL called earlier says the device is not a disk or tape.
- VMS's SYSLOA8NN probes empty BI nodes and expects NEX in the NBIB's BER, not a machine check.

### Decided by Claude, for review
NBIB device type FFFF at power-up (VMS writes 0106); a BI access to an empty node sets NEX and completes; the lowest-numbered node is served first at IDENT; DWBUA as node 1 with TR_UBA_DEF 1; configuration words 8800 C7, 8700 8A, 8550 09, 8500 89 (VMS calls the last one "VAX 8530": no word made it say "VAX 8500"); TMR1 uncalibrated; IPR 88 clears NMIFSR; reboot only after VMS's HALT; secondary start at RPB+100.

### Not done in phase 7 (open)
- **Second NBI and second VAXBI** (NBI 1 at 2408 0000, BI 1's node space, nexus numbers above 15): not built. VMB and VMS probe NBI 1 and handle its absence; everything tested runs on one NBI with one BI. It touches the shared `vax_bi.c` (one BI per simulator) and the 8200 regressions; proposed as its own step.
- **DECnet pair 8800 - MicroVAX II** over the DEBNA: not run (DEBNA only autoconfigured on the 8800 so far); DMB32 lines not exercised.
- Patch files `patches/opensimh_39_bi_shared_v1.patch` (1 commit) and `patches/opensimh_40_vax8800_v2.patch` (8 commits; v2 adds commit 3d52894: SHOW CS2 "size of the attached file", DETACH restores the CS sizes, known issue 209), from `git format-patch`; they apply to `ka820-toy` with `git am --keep-cr` (CRLF sources) and give exactly the branch `vax8800`.

## 15. Phase 7 completed: second VAXBI and second NBI (2026-12-18)

Ulli's choice (2026-12-18): finish phase 7, then phase 8 with the 8820/8830/8840.

### What was built (commit 0f7a593, patch 40 v3)
- Four VAXBIs as VMS and the boot number them: VAXBI 0 = NBI 0 BI 0 (node space 2000 0000), 1 = NBI 0 BI 1 (2200 0000), 2 = NBI 1 BI 0 (2400 0000), 3 = NBI 1 BI 1 (2600 0000). A BI device's DIB base address is its nexus, VAXBI * 16 + node: the same number as VMB's R1 (<5:4> BI, <3:0> node) and VMS's nexus in SYSGEN SHOW/ADAPTER.
- `SET dev BI=b` for KDB, UBA, DMB, ET, TB (`BI_MTAB_BI` in `vax_bi.h`, carried out by the device's own SET NODE routine); `SET dev NODE=n` keeps the device's VAXBI. The VAX 8200 has no BI setting (one VAXBI).
- A VAXBI is there when a device is on it (VAXBI 0 always), NBI 1 when one of its VAXBIs is; no separate SET command (decided by Claude, for review). An address of a VAXBI or NBI that is not there gets no NMI response (NMI timeout), as before.
- NBIA 1 at 2408 0000; NBIA CSR1 shows the VAXBIs present; NICTRL<6> enables NBI 1; the IDENT's vector gets the NBIA's offset and the VAXBI's number on its NBI in bit 9; with requests from both NBIs at one level NBI 0 is served first (decided by Claude, for review); an NBIB at node 0 of every VAXBI there; CSR1 adapter init resets that NBI only (before: all NBI state and every BI request).
- Shared code: the configuration rules (KLESI-B, DEBNA, storage options, realism) per VAXBI; SHOW NBI NODES lists every VAXBI there; known issue 210 (a missing line end) fixed on the way.

### Tests (workspace copies of Ulli's disks)
- V4.7 boots from a KDB50 on VAXBI 0, 1 and 2 (console VMB and built-in VMB), SHUTDOWN completes.
- V4.7, MODEL=8800, KDB50 and DMB32 on VAXBI 1, DEBNA on VAXBI 2, KLESI-B on VAXBI 3: SYSGEN SHOW/ADAPTER lists NBIB adapters at nexus 0, 16, 32, 48, KDB50 20, DMB32 21, DEBNA 39, LESI 54; AUTOCONFIGURE ALL finds DUB0, TXA0-7, ETA0, PTB0/MUB0 and the Unibus devices.
- V5.5 SMP with the KDB50 on VAXBI 3: both CPUs RUN, SHUTDOWN completes.
- Regressions: vax8200 vax-diag (EVKAB, EVKAC) and V4.7 boot/SHUTDOWN, MicroVAX 3900 EHKAA, VAX-11/780 diagnostics.

### DECnet pair 8800 - MicroVAX II: blocked
`tests/debna/p2_8800.sh` (with `p2_8800.ini`, `p2_mv2_8800.ini`) runs VMS V4.7 on the 8800 (DEBNA, optionally on another VAXBI) and on a MicroVAX II (DELQA) from two copies of Ulli's VMS047_1.R81, linked by UDP. DECnet starts on both sides, but `SET CIRCUIT ... STATE ON` ends with `%SYSTEM-F-NOLICENSE, operation requires software license` on both, the MicroVAX II included: this disk (the RA82 CI cluster disk) has no DECnet license. (Also found: STARTNET insists that the DECnet node name is the VAXcluster node name, VAX1 = 1.1 on this disk; the MicroVAX II copy is booted with SCSNODE MV2, SCSSYSTEMID 1026.) The 8200 DEBNA tests of November used the other disks (VMS047_1.R81 as RA81, VMS047.R81); needed from Ulli: one of those, or the DECnet license for this disk.

### Integration branch
`integration` (the default branch) carries the VAX 8800 since 2026-12-18 (all commits of `bi-shared` and `vax8800`, README v16/v17), checked there with vax8800/vax8200 boot and SHUTDOWN and the diagnostics of the 8200, 780 and 3900. Ulli asked only why it was not there; the merge was done without his asking for it.

### Phase 8 (VAX 8820/8830/8840): first facts
- VMS V5.5 has a separate SYSLOA8PS.EXE for these machines; its SYSLOA8NN is for the 8800 family with CPU$C_8NN_CPUS = 2. VMS's model codes (SYS.STB): PR$_SID_TYP8NN 6, PR$_XSID_N8800 0, N8700 1, N2 2, N3 3, N4 4, N5 5, N8550 6, N8500 7, N8NNN -1.
- HW User's Guide: up to 3 PBIAs (2x08 0000, x = 0, 4, 8) with 6 VAXBIs, PMCL with 1-8 MAR64, 4 CPUs, a MicroVAX II console through the CIM.
- Next: SYSLOA8PS (V5.5, facts only) for the console, the SID, the PBIA and the PMCL as VMS sees them.
- Continued in `docs/VAX8840_design.md` (v1, 2026-12-18): SID type 17 (SYSLOA8PS), CPU number in SID <23:22>, NBW registers and the interprocessor interrupt register at 3808 0000 instead of INOP, the plan in steps 8a-8f and the questions for Ulli.
- Implemented 2026-12-18 (commit 61d6c20, patch 40 v4, also on `integration`): models 8820/8830/8840; VMS V5.5 runs SMP on 2, 3 and 4 CPUs and boots from a KDB50 on the third NBI. Details, decisions and open points in `docs/VAX8840_design.md` v2 section 5.
- Added 2026-12-18 on Ulli's request (commit cb1f7a5, patch 40 v5): `MODEL=8810` (Polarstar, 1 CPU; VMS V5.5: "VAX 8810"), `MODEL=8820N`/`8810N` (the later names of the Nautilus 8800/8700), and the names Nautilus/Polarstar in comments and HELP (the machines had been called Polaris by mistake; Polaris is the name of the Polarstar console program). Details in `docs/VAX8840_design.md` v3 section 6.
- Tested by Ulli 2026-12-18 (his build of `vax8800` with the 8840 model, VMS V5.5, node VAXCI1, "a VAX 8840"): `STOP/CPU 02`, `03`, `01` one after the other until only the primary was active (`SHOW CPU` after each: active CPUs 00 01 03, then 00 01, then 00; configured CPUs 00 01 02 03 throughout); `STOP/CPU 00` refused by VMS (`%SYSTEM-W-PRIMNOSTP`, as it must be); then `START/CPU 03`, `02`, `01`: each CPU started and joined the primary (`%SMP-I-CPUBOOTED`), and `SHOW CPU` showed all four active again. **Pass.** This covers the stop and restart of every secondary on a running system (the console start command 14+n and the interprocessor interrupt for each CPU), which the earlier tests (boot and SHUTDOWN) did not.
- Added 2026-12-19 on Ulli's request (commit b9f3c0b, patch 40 v6, also on `integration`): `SET CPU PRIMARY=n` (8820-8840) and `PRIMARY=LEFT|RIGHT` (8800) make another CPU the primary; VMS V5.5 on the 8840 with primary CPU 1 and 3 and on the 8800 with the right CPU, V4.7 multiprocessing on the 8800 with the right CPU: boot, STOP/CPU and START/CPU of a secondary, SHUTDOWN. Details in `docs/VAX8840_design.md` v4 section 7.
- 2026-12-19: on the 8810-8840 VMS V5.5 connects only CSA3 (its SYSGEN, by CPU type); HELP CS and SHOW CS say so (commit d45cd0d, patch 40 v7). Details in `docs/VAX8840_design.md` v5 section 8.

## 16. ULTRIX on the 8800 family (tests by Ulli, 2026-12-21)

- **ULTRIX V2.0 on the 8840: not supported by ULTRIX, not a SIMH bug.** After "Starting at 0x3485" the kernel prints `trap type 0, code = 0, pc = 80003c38` without end, fills the error log and halts. Traced on a workspace copy of the disk: the kernel's CPU-type dispatch at 80003C1E is a `CASEL` on its CPU-type variable (8007AC3E) with base 1 and limit 8, so it covers SID CPU types 1-9 only. The 8810-8840 report type 17 (Polarstar), which is out of range; the fall-through lands at 80003C38, inside the next instruction, whose bytes decode as `REMQHI #0,#0`, a reserved addressing mode fault (ULTRIX trap type 0). ULTRIX V2.0 is booted with `SET CPU MODEL=8800`.
- **ULTRIX V2.0 on the 8800: boots** (Ulli). Its kernel holds master/slave code (`_slavestart`, `_slavehold`, `_activecpu`, `_maxcpu`), and its `BINARY.vax` template sets `processors 2`; not tested with two CPUs yet.
- **ULTRIX V3.0 on the 8800: boots** (Ulli).
- **ULTRIX V3.0 with both CPUs: pass** (Ulli). `sizer -n GEMINI` wrote a configuration file with `processors 2`; `doconfig` built a new kernel; after booting it, `iostat -c` lists `cpu 0` and `cpu 1`. Load test with two shell loops (`sh -c 'while :; do :; done' &`, twice) and `iostat -c 5 4`: cpu 0 94-96 % user, 4-6 % system, 0 % idle; cpu 1 100 % user, 0 % system, 0 % idle. Both CPUs run user processes, and only cpu 0 runs the kernel: asymmetric (master/slave) multiprocessing, as 1988 reports describe for ULTRIX before V4.0. The summary `cpu` column showed 6-10 % idle while neither CPU showed any; the reason is not known.
- ULTRIX V2.0 and V3.0 have no `startcpu`, `stopcpu` or `cpustat` (Ulli); those belong to ULTRIX V4.x, which brought symmetric multiprocessing.
