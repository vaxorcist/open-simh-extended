<!-- open-simh-extended/docs/VAX6000_plan.md  v17, 2026-12-23 (v17: section 23: up to six DEMNAs; section 24: no DWMBA without VAXBI devices, SET XBI DISABLED; known issues 235, 236; v16: section 23, the DEMNA (device EX, LAT tested); known issue 235; v15: section 22, the KDM70's tape side (KDMT-KDMDT), plain SHOW XMI/XBI/KA, KDB50/KDM70 HELP; known issues 232 FIXED, 233, 234; v14: the KDM70 XMI disk controller (devices KDM-KDMD), section 21 and docs/VAX6000_KDM70_design.md, from VMS V5.5's PUDRIVER, SYSLOA1202 and VMB; known issues 231, 232; DEMNA next, its technical manual (EK-DEMNA-TM-001) uploaded and OCRed; v13: Ulli's answers E-1..E-9; phases 10-15 done: VAX 6510-6560 (KA65A) and 6610-6660 (KA66A, NVAX) with MS65A memory and DWMBBs, section 20 and docs/VAX6000_500_600_design.md; known issues 228 (SAVE crash) and 229 (RESTORE layout) fixed; patches 42 v6 and 43 v8; v12: plan for the VAX 6000-500 (KA65A) and -600 (KA66A), section 19, phases 10-16, decisions E-1..E-9 for Ulli; v11: the FV64A vector processor (VAX 6400), section 18 and docs/VAX6000_vector_design.md; patches 42 v5 and 43 v7; v10: five and six CPUs on the 6300 and 6400 (6350/6360, 6450/6460), section 17; patch 43 v6; v9: the VAX 6400 (KA64A) built from EK-624EA-MG-001 and SYSLOA9RR, section 17; patch 43 v5; v8: phases 4, 5, 6 and 8 (VAX 6300) done, sections 14-17; 6400 deferred (section 17); patches 42 v4 and 43 v4; v7: phase 3 done, section 13: DWMBA (vax6000_xbi.c), VAXBI 0-3 with KDB50, DWBUA, KLESI-B; shared hooks on ssc-shared (a64beee); patches 42 v3 and 43 v3; decisions for review; v6: Ulli sent 12 more manuals, 13 files (section 1); MS62A slot order from EK-620AA-MG-001 (commit 47d3c44, patch 43 v2); KA62B facts; review item 1 settled; v5: phase 2 done, section 12: skeleton vax6000, shared XMI module, patches 42 v2 and 43 v1; decisions taken by Claude listed for review; v4: phase 1 done, section 11: shared SSC, branch ssc-shared, patch 42 v1; v3: phase 0 done, section 10; details in docs/VAX6000_console_design.md v1; branches and the notes branch decided by Claude on Ulli's request; v2: Ulli's decisions D-1..D-11 recorded in section 9; v1: first plan for the VAX 6000 XMI-1 family, beginning with the VAX 6200; from EK-620AA-TM-001, EK-600EA-TM-001, EK-660EA-TM-001 and the fork's integration branch) -->
# VAX 6000 simulator: implementation plan (v17)

Plan for a new simulator of the VAX 6000 family on the XMI bus in `vaxorcist/open-simh-extended`, beginning with the VAX 6200 (KA62A, "Calypso"). Phases 0-6 and 8 are done (sections 10-17): the `vax6000` simulator runs the VAX 6210-6240, 6310-6360 and 6410-6460 (one to four KA62As, one to six KA62Bs or KA64As) with MS62A memory on the XMI, VAXBI 0-3 through DWMBAs with the 8800's VAXBI and Unibus options, a SIMH-native console with BOOT, and VMS V5.5 SMP; the VAX 6400 can have FV64A vector processors (section 18). Section 19 plans the VAX 6000-500 and -600 (XMI-2); phases 10-15 built them (section 20): the 6510-6560 (KA65A, also with FV64As) and 6610-6660 (KA66A, NVAX) with MS65A memory and DWMBB adapters run VMS V5.5 SMP. Decisions **D-n** (section 9) are Ulli's.

## 1. Material used, and how far it was read

| Material | Read |
|---|---|
| EK-620AA-TM-001, VAX 6200 System Technical User's Guide (May 1988, 363 pp.) | Text layer (good quality; only a few figures garbled). **Completely:** ch. 1-6, including the DWMBA register pages 5-14..5-54 (read in phase 0). **Not read:** the index |
| EK-600EA-TM-001, VAX 6000 Platform Technical User's Guide (May 1991, 275 pp.) | ch. 1 (PDF pp. 17-30), contents, the start of ch. 2 (cache protocols) and 2.2 (30-/32-bit addressing, PDF pp. 42-48). **Not read:** the rest of ch. 2 (XMI-2 transactions), ch. 3 (DWMBB), ch. 4 |
| EK-660EA-TM-001, VAX 6000 Model 600 System Technical User's Guide (Jan 1992, 414 pp.) | contents, ch. 1 (PDF pp. 18-28), 2.1.3, the start of 2.6 (XMI interface); searched for platform/protocol terms. **Not read otherwise** |

Sent by Ulli on 2026-12-21 evening (D-9), text layers extracted with page marks; **so far only searched** (SHOW CONFIGURATION examples, KA62B, configuration rules), read: EK-620AA-MG-001 sections 2.2 (self-test display), 3.2 and 3.4 (KA62A placement, boot processor), 4.2 and 4.5-4.6 (MS62A placement, interleave), 5.3 (DWMBA placement), page images of 2-4, 4-4, 4-5, 5-9:

| Material | Pages | Note |
|---|---|---|
| EK-620AA-MG-001, VAX 6200 Options and Maintenance (May 1988) | 292 | two copies: one with a text layer (`_O`), one scanned only |
| EK-620AC-OM-003, VAX 6300 / VAX Fileserver 6300 Owner's Manual (May 1989) | 202 | console commands, SHOW CONFIGURATION examples with the KA62B |
| EK-600EB-OM-002, VAX 6000 Series Owner's Manual | 241 | console commands (Model 500 era) |
| EK-624EA-MG-001, VAX 6000 Models 300 and 400 Service Manual | 299 | KA64A; XMI-1/XMI-2 configurations |
| EK-650EA-MG-001, VAX 6000 Model 500 Service Manual; EK-650EA-HR-001, Model 500 Mini-Reference | 249, 169 | KA65A |
| EK-660EA-MG-001, Model 600 Service Manual; EK-660EA-HR-001, Model 600 Mini-Reference | 295, 147 | KA66A (not XMI-1) |
| EK-600EA-MG-001, VAX 6000 Platform Service Manual | 170 | |
| EK-600EB-IN-002, VAX 6000 Series Installation Guide; EK-60BIA-IN-001, Installing the VAXBI Option | 199, 59 | |
| EK-650EB-UP-002, VAX 6000 XMI Conversion Manual | 91 | XMI-1 to XMI-2 |

Not in the set: a technical user's guide for the KA62B, KA64A or KA65A (the register-level manuals), and the VAX 6200 Owner's Manual (EK-620AA-OM); the 6300 Owner's Manual covers the same console.

Before any value goes into code it is checked on the page image (Ulli's rule); the values the first phases need were checked in phase 0 (`docs/VAX6000_console_design.md` section 8). DEC copyright: facts only, in our own words; nothing from the manuals goes into the fork.

## 2. Which models are "XMI-1"

| Model | CPU module | XMI protocol / caches | Address mode | VAXBI adapter | Platform |
|---|---|---|---|---|---|
| 6200 (6210-6240) | KA62A (CVAX, 1 KB I-cache + 256 KB write-through) | write-through | 30-bit | DWMBA | XMI-1 cabinet |
| 6300 | KA62B: module T2011-YA (the KA62A is T2011), XDEV type 8001 as the KA62A, revision 8002 in every SHOW CONFIGURATION of EK-620AC-OM-003; with MS62A and DWMBA (no register-level manual) | ? (not read yet) | 30-bit | DWMBA | XMI-1 |
| 6400 | KA64A (Rigel; XDEV 8082; service manual EK-624EA-MG-001 here, **no register-level manual**) | ? | 30-bit | DWMBA | XMI-1; also XMI-2 with the H7242 inhibit cable (platform guide 1-8) |
| 6500 | KA65A (XDEV 8080; service manual EK-650EA-MG-001 here, **no register-level manual**) | ? | 30-bit (platform guide 2-12) | ? | needs +3.3 V? (platform guide 1-2: "required voltage for later model processors") |
| 6600 | KA66A (NVAX, write-back B-cache) | **write-back** ("two XMI protocols ... cannot be mixed", 600 guide 2-54; platform guide 2-2) | 32-bit (I/O at E000 0000) | DWMBB, DWMVA | XMI-2 |

So the 6600 is **not** an XMI-1 model: it uses the ownership-read/disown-write protocol, MS65A memory and 32-bit addresses. It is left out of this plan (D-1). The 6300/6400/6500 need their own manuals (D-9).

## 3. The VAX 6200: facts the simulator must reproduce

All from EK-620AA-TM-001; page numbers are the manual's.

### 3.1 XMI bus and address space (2-12..2-15)
- 30-bit physical addresses: memory 0000 0000-1FFF FFFF (512 MB), I/O 2000 0000-3FFF FFFF.
- I/O space: XMI private space 2000 0000-217F FFFF (24 MB, local to each node, never on the bus); XMI node space 2180 0000 + node * 80000 (512 KB per node, nodes 1-E: 2188 0000-21F7 FFFF); I/O adapter space 32 MB per adapter for XMI nodes 1-4 (2200 0000, 2400 0000, 2600 0000, 2800 0000) and B-E (3600 0000, 3800 0000, 3A00 0000, 3C00 0000).
- In adapter space, VAXBI address = 2000 0000 + offset; VAXBI node n at offset n * 2000 (e.g. XMI node D, VAXBI node 6: 3A00 C000).
- 14 slots = node IDs 1-E. Slot rules (table 1-2): CPU anywhere; memory in 2-D; I/O (DWMBA) in 1-4 and B-E. Up to 4 CPUs, 8 memories (256 MB), 6 DWMBAs (figure 1-6).
- Every node: XDEV at +0 (<31:16> revision, <15:0> type: KA62A 8001, MS62A 4001, DWMBA/A 2001), XBER at +4 (error bits, NRST <30>, NHALT <29>, XBAD <28>, STF <10>, ETF <11>, FCID/FCMD), XFADR at +8 (commanders).
- Transactions the model needs: longword I/O read/write (byte/word through D<1:0> on the VAXBI), interlock read/unlock write (memory: interlock flags with LOC response; I/O: as read/write), INTR with destination mask and IPL 4-7 (CPU IPL 14-17), IDENT (first CPU wins, the others clear their pending bit; passive release), IVINTR: interprocessor (vector 80) and write error (IPL 1D, vector 60, sets XBER WEI).
- Error recovery: a command NO ACK (non-existent address) after the retries → XBER CNAK, XFADR; demand read → machine check, write → MEMERR (IPL 1D, SCB 60).

### 3.2 KA62A CPU module (ch. 3)
- CVAX + CFPA (MicroVAX instruction subset, as SIMH's MicroVAX 3900), SSC, 1 KB first-level I-cache (CADR), 256 KB second-level cache (CSR1 FMISS/FCI/...), octaword write buffer, duplicate tag store. No cache model is needed for VMS (D-8 of the 8800: same choice proposed), but CADR, MSER, CSR1 and CSR2 must keep and return their bits.
- SID (IPR 3E): <31:24> 0A (CVAX), <7:0> microcode revision.
- SYSTYPE at 2004 0004 (in the console ROM): <31:24> 02 (KA62A), <23:16> console revision x.y, <7:0> license ID.
- Private space (figure 3-2, table 3-9): CSR1 2000 0000; console ROM 2004 0000-2007 FFFF (two 128 KB PROMs), double mapped at 200C 0000 (not halt protected); EEPROM 2008 0000-2008 7FFF (32 KB); SSC registers 2014 0000 (SSCBR, SSCCR +10, CBTCR +20, CONSEL +30, timers +100..+11C, CSR1BADR/ADMR +130/134, EEBADR/ADMR +140/144), SSC battery RAM 2014 0400-07FF (1 KB); IP IVINTR generation 2101 0000-2101 FFFF and WE IVINTR generation 2102 0000-2102 FFFF (a byte write; A<15:0> = destination node mask).
- Node space: XDEV 8001, XBER, XFADR, XGPR +0C, CSR2 +10 (errors <31:26>, lockout <22:21>, UWP, CNAKR, BP <18> boot processor, BPD <17>, WS <16> warm start, CCID, CRDID, TOS, ERUP, ESI, ARD, WBD, force parity, gate array revision).
- CSR1: <31> console not secure, <30> LATHIT, <25> LCKOUTDIS, cache control <23:17>, LEDs, <10> DLCKOUTEN, <9:8> EEPROM write address, <7> STL, <6> XMI AC LO, <5> EEPROM update enable (front panel), <4> boot disable, <3:0> node ID.
- IPRs (table 3-7): the architectural ones; ICCS (CVAX interval timer, IPL 16, SCB C0; NICR/ICR not implemented); TODR (SSC TOY); RXCS/RXDB/TXCS/TXDB (SSC, IPL 15, SCB F8/FC; RXDB <11> break = CTRL/P); CADR, MSER, SAVPC, SAVPSL, IORESET (IPR 37 = 55 dec.: asserts XMI RESET, a system reset); SBI registers read 0; MCESR, TBDR not implemented.
- Interrupts (table 3-1): CTRL/P and NHALT halt (non-maskable); 1E XMI AC LO; 1D hard errors; 1A soft errors (CRD); 17 XMI level 7; 16 interval timer, interprocessor IVINTR, XMI level 6; 15 console, SSC timers, XMI level 5; 14 XMI level 4. SCB (table 3-4): 54 CRD, 60 memory error, 78/7C SSC timers, 80 interprocessor, C0 interval timer, F8/FC console, 100-FFFC XMI/VAXBI devices.
- Machine check frame (table 3-3): byte count 10, code (1-4 FPA, 5-8 PTE, 9/A, 80 read error, 81 SCB/PCB/SPTE read, 82 write, 83 SCB/PCB/SPTE write), VAP, state 1 (opcode, CADR, MSER), state 2, PC, PSL. The CVAX frame SIMH already builds for the KA655.
- Halt: the microcode saves PC in SAVPC, PSL/MAPEN/restart code in SAVPSL, PSL 041F 0000, enters the console at 2004 0000.

### 3.3 MS62A memory (ch. 4)
32 MB per module; registers XDEV (4001), XBER, SEADR +10 (start/end address on 2 MB boundaries, interleave), MCTL1 +14 (<28:18> size in 256 KB units, error/diagnostic bits), MECER +18, MECEA +1C, MCTL2 +30, TCY +34, interlock flags IFLG0-15 at +20..+10C. The console sets SEADR and the interleave; the simulator gives each module its address range from `SET MEMn` settings or from the console's configuration (phase 2).

### 3.4 DWMBA XMI-to-VAXBI adapter (ch. 5)
- DWMBA/A on the XMI (node space: XDEV 2001, XBER, XFADR, AREAR +0C, AESR +10, AIMR +14, AIVINTR +18, ADG1 +1C) and DWMBA/B on its VAXBI (node space of the XMI node +40..+5C: BCSR, BESR, BIDR, BTIM, BVOR, BVR, BDCR1; plus a normal BIIC on the VAXBI with its device type).
- CPU longword I/O → VAXBI read/IRCI/WMCI/UWMCI; interlock read retried on the VAXBI → LOC to the XMI; writes are disconnected (failure → WE IVINTR to the nodes in AIVINTR).
- DMA: VAXBI transactions between the BIIC's starting and ending address go to XMI memory (two DMA buffers, ordered).
- Interrupts: VAXBI INTR at level 4-7 → XMI INTR at IPL 14-17 (destination BIDR); on IDENT the DWMBA returns the VAXBI vector, ORing its BVOR into <15:9> when the device's vector has <13:9> = 0; its own error interrupt (IPL 17) comes first; IPINTR to the DWMBA becomes an IPL 16 INTR through the BIIC's UINTRCSR vector.
- Registers' bit layouts: pp. 5-14..5-54, read in phase 0 (summary in `docs/VAX6000_console_design.md` section 9). AIVINTR is at + 18 (page image; the text layer's + 78 is an OCR error). The DWMBA/B's VAXBI device type is 2107, written by the console.

### 3.5 Initialization, boot and the console communications area (3.7, 3.8)
- Power-up/system reset: all CPUs self-test, the boot processor (lowest node ID with STF clear and BPD clear) drives the console line (CONSEL), configures memory (SEADR, interleave), builds the CCA and the memory bitmap in the highest good memory, sets CSR2 BP; the secondaries find the CCA and wait in console mode.
- Boot (table 3-11): R0 device type, R1 <7:4> XMI node of the DWMBA, <3:0> VAXBI node (TK: <31:28>/<27:24>), R2 HSC nodes (/NODE), R3 unit, R4 LBN, R5 boot flags, **R7 the CCA's physical address**, R10/R11/AP halt PC/PSL/code, SP = a 256 KB block of good memory + 512. Boot primitives read the boot block; VMB follows. Supported: KDB50, TBK50, DEBNA (also for the TK drive), CIBCA-A/B.
- Restart: RPB search (page with its own address, restart address, checksum of 31 longwords), R10 halt PC, R11 halt PSL, AP halt code, SP = RPB + 512; per-CPU restart-in-progress flags in the CCA.
- CCA (3-139..3-147): base page "CC", size 3200, checksum, NPROC, HFLAGS (BOOTIP, USE_ICACHE, USE_ECACHE, REBOOT, ...), READY/CONSOLE/ENABLED/SECSTART/RESTARTIP/USER_HALTED quadword masks, bitmap address/size, TK50 node, serial number, hardware revisions (incl. MDIE: a non-boot CPU takes interrupts), then 16 buffers of A8 bytes (flags RXRDY/ZDEST/ZSRC/ZALT, TX/RX 80-byte messages, ZRXCD for "Z" character mode). The primary sends complete console commands into a secondary's RX buffer; a secondary answers through its TX buffer, the READY bit and an IP IVINTR to the primary.
- The console commands VMS sends were not in the manual; phase 0 traced them in VMS (section 10).

### 3.6 Conflicts and slips found in EK-620AA-TM-001 (checked on the page images in phase 0)
1. **IPL of the interprocessor IVINTR:** 2.1.4 and 2.5.6 say IPL 14 (hex), vector 80; table 3-1, the SCB table 3-4 and 3.5.5 say IPL 16. Chapter 3 describes the KA62A itself, so the simulator takes 16 (decided by Claude, for review); VMS will confirm.
2. Chapter 4 (table 4-1 footnote) gives the node base as 2180 0000 + node ID x 8000; 2.2.2.2 and table 2-6 give x 80000 (the latter is consistent).
3. SYSTYPE's heading says "2004 0004 (EEPROM)", its text "implemented in the KA62A CPU module ROM"; 2004 0004 is ROM space, and VMS maps the ROM page for it.

## 4. What the fork already has (integration branch, checked 2026-12-21)

- `VAX/vax_cpu.c`: `VAX_MP` with `CPU_CTX cpu_ctx[KA_NUM]`, round-robin CPU switch (VAX 8300, 8800/8840 up to 4 CPUs).
- `VAX/vax_bi.c`, `vax_bi.h`, `vax_bi_dma.c`: shared VAXBI model with several VAXBIs, nexus = BI * 16 + node, `SET dev BI=b` (from the 8800 work); BI devices KDB50 (`pdp11_rq.c`), DWBUA (`vax820_uba.c`), KLESI-B, DEBNA, DMB32.
- `VAX/vax_sysdev.c`: the KA655's SSC (base, configuration, bus timeout, timers, address strobes, battery RAM), CVAX IPRs (CADR, MSER, CONPC/CONPSL, IORESET, TODR) – tied to the MicroVAX 3900 (CMCTL, CQBIC in the same file).
- `VAX/vax8800_*`: the pattern for a SIMH-native console (BOOT with R0-R5, attached or built-in VMB, secondary start, per-CPU console registers).
- `VAX/vax_vmb_exe.h`: SIMH's built-in VMB (X-25) contains VMB_XMI and VMB_9CC.
- The MicroVAX 3900 runs DEC's KA655 ROM (patched, `ka655_patch.com`): the pattern if a real KA62A ROM is ever used (D-2).

## 5. Architecture of the new simulator

Name and model scheme (D-5): `vax6000`, `SET CPU MODEL=6210|6220|6230|6240`, the last digit the number of CPUs, as the 88x0 models; later 63x0/64x0.

| File | Content |
|---|---|
| `VAX/vax_ssc.c`, `vax_ssc.h` (new, shared; **done in phase 1**) | the SSC taken out of `vax_sysdev.c`: base/configuration/bus timeout registers, two timers, address strobes, one context per SSC; the battery RAM (NVR), TOY and console UART stay with the system (section 11) |
| `VAX/vax_xmi.c`, `vax_xmi.h` (new) | XMI bus: node table (1-E), node-space dispatch, common XDEV/XBER/XFADR handling, INTR/IDENT with destination masks and first-IDENT-wins, IVINTR, NXM → CNAK/NRR, system reset (IORESET) and node reset (NRST), NHALT, `SHOW XMI` (like the console's SHOW CONFIGURATION). Written so that later XMI options (DEMNA, KDM70, CIXMI) can be nodes (D-7) |
| `VAX/vax6000_defs.h` | address map, IPRs, IPLs, SCB offsets, model table |
| `VAX/vax6000_ka.c` | KA62A per CPU: private space (CSR1, ROM page with SYSTYPE, EEPROM file, SSC, IVINTR generation), node registers (XDEV, XBER, XFADR, XGPR, CSR2), CVAX IPRs, machine check, interrupt evaluation per CPU |
| `VAX/vax6000_mem.c` | MS62A nodes: SEADR/interleave decode, MCTL1/2, MECER/MECEA, interlock flags, `SET MEMn SIZE`, node placement |
| `VAX/vax6000_xbi.c` | DWMBA: XMI side (A registers, adapter space window), VAXBI side (B registers, BIIC as the VAXBI's node for DMA and interrupts) on top of `vax_bi.c`; several DWMBAs |
| `VAX/vax6000_stddev.c` | console: terminal through the SSC UART of the boot CPU, the native console (BOOT, CCA and bitmap, RPB restart, the secondaries' command interpreter on the CCA, D-2), TODR |
| `VAX/vax6000_syslist.c` | device list, BOOT |

## 6. Booting (D-2, D-3)

SIMH's `BOOT` does what the KA62A console does after its reset: build the CCA and bitmap at the top of memory, set the MS62A address ranges, load VMB (an attached `VMB.EXE`, or SIMH's built-in VMB, which has VMB_9CC) at good memory + 200, set R0-R5 from the device and switches (`BOOT KDB0`, `/R5:n`, `/R2:` for CI later), R7 = CCA, SP = good memory + 512, start the boot CPU. A ROM page at 2004 0000 returns SYSTYPE. DEC's KA62A ROM is not used (Ulli has no images).

## 7. Phases and tests

| Phase | Work | Test |
|---|---|---|
| 0 | **Done 2026-12-21** (section 10) | `docs/VAX6000_console_design.md` v1 |
| 1 | **Done 2026-12-21** (section 11): shared SSC (`vax_ssc.c`), MicroVAX 3900 switched to it | vax-diag, KA655 ROM self-test, VMS V5.5 boot and SHUTDOWN on the 3900, SAVE/RESTORE across builds |
| 2 | **Done 2026-12-21** (section 12): skeleton `vax6000`, one KA62A: XMI bus, private space, node registers, MS62A nodes, CVAX IPRs, SSC console, interval timer, machine check, makefile/CMake | vax-diag EHKAA; EXAMINE of node space; NXM machine check with XBER/XFADR; HALT/CONTINUE; `tests/vax6000_phase2` |
| 3 | **Done 2026-12-22** (section 13): DWMBA (XBI), VAXBI 0-3, KDB50, DWBUA, KLESI-B; INTR/IDENT with BVOR; WE IVINTR; DMA window kept, not enforced | probing of empty adapter/BI nodes as VMS does; `tests/vax6000_phase3` |
| 4 | **Done 2026-12-22** (section 14): native console and BOOT, CCA, RPB restart, reboot, CTRL/P, HELP | VMS V5.5 from the KDB50 and from a UDA50: boot, SHUTDOWN, reboot, CTRL/P and CONTINUE; `tests/vax6000_phase4` |
| 5 | **Done 2026-12-22** (section 15): 6220-6240, up to four KA62As (VAX_MP core), the secondaries' console (CCA commands), NHALT/NRST; spin wait fix (known issue 220) | V5.5 SMP on 2, 3, 4 CPUs; STOP/CPU and START/CPU of every secondary; SHUTDOWN; repeated runs, also with load beside them; `tests/vax6000_phase5` |
| 6 | **Done 2026-12-22** (section 16): DMB32 and DEBNA on any DWMBA's VAXBI, the 8800's Unibus devices behind the DWBUA, three DWMBAs; HELP CPU | SYSGEN AUTOCONFIGURE ALL, SHOW/ADAPTER, SHOW/CONFIGURATION with one and with three DWMBAs; `tests/vax6000_phase6`. Not done: tape and network boot (known issue 223), DECnet pair and DMB32 DDCMP (no DECnet license on the V5.5 disk) |
| 7 | Dropped (no KA62A ROM images); revived only if images turn up | - |
| 8 | **Done 2026-12-22** (section 17): MODEL=6310-6360 (KA62B), MODEL=6410-6460 (KA64A, Rigel, from EK-624EA-MG-001 and VMS's SYSLOA9RR) | VMS V5.5 on a 6310 and 6410, SMP on 6320/6340/6350/6440/6460, options on a 6410; `tests/vax6000_phase8` |
| 9 | Optional: CIBCA from CI-Mulligan (BOOT CI via HSC70), sound | per option |
| 10 | **Done 2026-12-22** (section 20): manuals and SYSLOA1202/1302 as needed, design doc `docs/VAX6000_500_600_design.md` | - |
| 11 | **Done 2026-12-22**: XMI-2 node registers (in `vax6000_ka.c`, see section 20) | phase 2/3 tests unchanged; SYSLOA1202/1302 read them |
| 12 | **Done 2026-12-22**: MS65A memory | VMB sizes memory, 64 MB to 512 MB; `tests/vax6000_500_600/mem.ini` |
| 13 | **Done 2026-12-22**: DWMBB adapter (compatibility mode; translation not needed by VMS V5.5) | VMS boots from the KDB50 through it |
| 14 | **Done 2026-12-22**: VAX 6510-6560 (KA65A), FV64A on the 500 | VMS V5.5 (SYSLOA1202) boot, SMP on 6 CPUs, vector tests on a 6520 |
| 15 | **Done 2026-12-22**: VAX 6610-6660 (KA66A, NVAX) | VMS V5.5 (SYSLOA1302) boot, SMP on 6 CPUs |
| 16 | Optional, later (E-3): 32-bit physical addresses (PAMODE), memory above 512 MB | only with software that uses it |

Every phase: known issues into `docs/SIMH_known_issues.md`, HELP checked, `git show --stat` and remote checks after commits/pushes, patch files.

## 8. Risks

- **Interrupt routing with several CPUs** (destination masks, MDIE, first IDENT wins, passive release) is new for SIMH's VAX_MP; VMS's behaviour under it must be traced.
- **Interprocessor IPL conflict** (section 3.6 item 1).
- No manuals here for the KA62B, KA64A, KA65A (section 2).
- The console protocol risk of v1 is mostly gone: phase 0 traced the secondary start in VMS (section 10).

## 9. Decisions for Ulli

**Ulli's answers (2026-12-21):** D-1 6200, 6300 and 6400; the 6600 a separate project later. D-2 a SIMH-native console first, as for the 8200/8800; Ulli has no KA62A ROM or EEPROM images (phase 7 dropped unless images turn up). D-3 both: an attached VMB.EXE and SIMH's built-in VMB. D-4 yes: disassemble VMS V5.5's 6200 code and its VMB (facts only). D-5 `vax6000` with `MODEL=6210`..`6240`. D-6 shared SSC module, as it is more DRY. D-7 XMI bus general enough for later XMI options (Ulli's answer ended with "?"; taken as yes, to be confirmed). D-8 only the V5.5 disk for now; other VMS versions later. D-9 Ulli will look for the 6300/6400/6500 manuals and the 6200 Owner's Manual and send them. D-10 up to 4 CPUs on the 6200. D-11 two patches: shared SSC/XMI first, then `vax6000`.

Left to Claude by Ulli (2026-12-21): the topic branches `ssc-shared` and `vax6000` start from `integration` (it already carries the 8800 and the shared VAXBI code); the plan and the phase 0 design doc also go into the fork's notes branch (`docs/`).

The questions as asked:

- **D-1 Scope.** "XMI-1 models" = 6200, 6300, 6400 (and 6500 if its manual shows the write-through protocol); the 6600 (write-back XMI protocol, DWMBB, 32-bit) as a separate later project. Proposal: yes.
- **D-2 Console.** (a) SIMH-native console and BOOT (as the 8200/8800), or (b) DEC's KA62A ROM and EEPROM (needs Ulli's images; self-test may need ROM patches). Proposal: (a) now, (b) as phase 7 if images exist. Does Ulli have KA62A (or KA62B/KA64A) ROM/EEPROM images?
- **D-3 VMB.** An attached `VMB.EXE` from the VMS disk, else SIMH's built-in VMB if it handles the KA62A (as the 8800 D-3).
- **D-4 Go-ahead to disassemble** VMS V5.5's loadable image for the 6200 and its VMB (facts only, nothing into the fork), for the CCA protocol and the registers VMS uses.
- **D-5 Name.** `vax6000` with `MODEL=6210..6240` (proposal) or `vax6200`.
- **D-6 Shared SSC module** taken out of `vax_sysdev.c` (MicroVAX 3900 regressions) or a copy for the KA62A. Proposal: shared.
- **D-7 XMI bus module** written for later XMI options (DEMNA, KDM70, CIXMI) or only for what the 6200 has. Proposal: general.
- **D-8 Test material.** VMS V5.5 (VMS055.R82, confidential: workspace copies only) — which other software for the 6200: earlier VMS V5.x, ULTRIX, the VAX 6000 diagnostic kit?
- **D-9 Manuals.** Does Ulli have the TUGs/service manuals for the 6300/6400 (EK-624EA-MG), 6500 (EK-650EA-TM), and the VAX 6200 Owner's Manual (EK-620AA-OM, console commands)?
- **D-10 CPUs.** Up to 4 for the 6200 (figure 1-6); more for later models from their manuals.
- **D-11 Delivery.** Two patches as for the 8800: one for the shared SSC (and XMI) module with the 3900 regressions, one for `vax6000`; topic branches on `integration`. Numbers fixed when the work starts (the project's last is 41).

## 10. Phase 0 results (2026-12-21)

Written up in `docs/VAX6000_console_design.md` v1. In short:
- VMS V5.5 runs the 6200/6300 with `SYSLOA9CC.EXE` (6400: `SYSLOA9RR.EXE`); SID type 0A, system type (ROM 2004 0004 <31:24>) 2 for the KA62A, 5 for "9CI" (presumably the KA62B). VMS maps CSR1, the ROM page, the SSC page and the 64 KB IP IVINTR window.
- **Secondary start is fully traced:** VMS node-resets and node-halts the secondary (XBER NRST+NHALT), waits for XBAD and STF/ETF to clear, sets its CCA$Q_SECSTART bit, turns its own console line off (CONSEL 0), and sends three console commands through the secondary's CCA RX buffer: `D/G C 00000003`, `D/G E <SP>`, `S <address>`; then CONSEL 0D again. The secondary checks SID type, system type, license ID, a microcode table and the CCA COM_GRP (non-zero, equal) before joining.
- **VMB** (V5.5's and SIMH's built-in one, both with VMB_XMI/VMB_9CC) takes R7 = CCA, the CCA bitmap and TK50 node, sizes memory from every XMI node with XDEV 4001 through MCTL1 <28:18>, catches machine checks for empty nodes, finds the boot device through R1 = XMI node <7:4>, BI node <3:0>.
- Page images checked for the values of sections 3.1-3.5 that the first phases need; the IP IVINTR IPL conflict is real in the manual (2-9: 14H; ch. 3: 16), the model takes 16 until VMS's code shows otherwise (decided by Claude, for review).
- Not yet known (traced in the VMS runs): VMS's BI nexus numbering, the exact microcode-revision table of the secondary check, the CCA revision values COM_GRP/COPR/MDIE a real console writes. Also still open from the phase 0 list: which DEC CPU diagnostic suits SID 0A on an XMI system (moved to phase 2).

Phase 1 followed on Ulli's go-ahead (section 11).

## 11. Phase 1 results (2026-12-21)

Branch `ssc-shared` (from `integration` 2b16653), commit 8391d55; patch `patches/opensimh_42_ssc_shared_v1.patch` (applies to `integration` with `git am --keep-cr` and gives the branch exactly). Not merged into `integration` (Ulli's call).

### What was built
- `VAX/vax_ssc.c`, `vax_ssc.h`: the SSC's own registers (base, configuration, bus timeout, output port), its two programmable timers and its two address strobes as a context `SSC_CTX`, one per SSC. The code is the KA655's, with the globals replaced by the context's fields. The system supplies, through `ssc_ctx_init`: the timer interrupt request (`tmr_int`), the SSC registers 1B-23 that mirror the console IPRs (`ipr_rd`/`ipr_wr`: TODR, console storage, RXCS..TXDB), whether the CPU runs ROM code (`in_rom`, for the KA655 self-test's instruction-counted short timer delays; NULL on a system without a ROM). A timer unit finds its SSC through `up7`.
- `VAX/vax_sysdev.c` (MicroVAX 3900): `ka655_ssc` and the KA655's callbacks; SYSD keeps its two timer units, all register names (BASE, CNF, BTO, OTP, TCSRn, TIRn, TNIRn, TIVECn, TINSTn, ADSMn, ADSKn) and its debug flags, so SAVE files of earlier builds restore and `SET SYSD DEBUG` is unchanged. `vax_syslist.c` (LOAD -N clears battery low) and `vax_io.c` (an unused extern) follow.
- makefile, `VAX/CMakeLists.txt`, the Visual Studio projects of `vax`: `vax_ssc.c`/`.h` added.
- Not moved (decided by Claude, for review): the battery RAM (NVR device), the TOY and the console UART. They are already system devices (`vax_sysdev.c`, `vax_stddev.c`); the VAX 6000 links `vax_stddev.c` for the console terminal and TODR, and phase 2 shows whether VMS uses the KA62A's battery RAM at all. The plan's section 5 said "battery RAM, TOY, console UART" for `vax_ssc.c`; this is the change.

### Tests (`tests/ssc_shared`, notes branch)
- vax-diag (EHKAA): passed.
- KA655 ROM self-test, old (`integration`) and new build alternately: old 14 of 21 "Tests completed", new 11 of 19; every failure on both is `?53 2 0A` (known issue 22, timing dependent, new observations added there). Same behaviour.
- VMS V5.5 (a workspace copy of Ulli's disk, RA82 on RQ0): conversational boot with minimal startup, `SHOW TIME` right, SHUTDOWN completes; also after a failed self-test.
- SAVE with the old build at `>>>`, RESTORE with the new: the 18 SSC registers identical.
- `gcc -Wall` on the changed files: no warnings (as before).

### Found on the way
- Known issue 214 (minor, fixed): the timer bitfield table's comments for DON and ERR both said "Xmit Ready".
- Known issue 22: the self-test error also comes on a first self-test on an idle host here (test 0A, r1 = SSC timer 1 CSR).

Next: phase 2 (skeleton `vax6000` with the XMI bus, one KA62A, MS62A memory). The XMI module (`vax_xmi.c`) joins patch 42 as v2 (D-11: shared SSC/XMI first).

Phase 2 followed on Ulli's go-ahead (section 12).

## 12. Phase 2 results (2026-12-21)

Branches: `ssc-shared` gets the XMI module, commit 503441d (on 8391d55); `vax6000` (from `ssc-shared`), commit 6767be8. Patches (each applies with `git am --keep-cr`; together on `integration` 2b16653 they give `vax6000` exactly): `patches/opensimh_42_ssc_shared_v2.patch` (SSC and XMI, two commits; v1 had the SSC only) and `patches/opensimh_43_vax6000_v1.patch`. Nothing merged into `integration` (Ulli's call).

### What was built
- `VAX/vax_xmi.c`, `vax_xmi.h` (shared, D-7): node table 1-E (`XMI_NODE`, registered by the system's devices when the table is built), node space 2180 0000 + node * 8 0000 with XDEV, XBER (ES/NSES computed, NRST/NHALT/XBAD R/W, error and test bits W1C, failing command fields locked until the errors are cleared) and XFADR handled for every node, the other registers by the node's routines; `xmi_cnak` for a command NO ACK (CNAK, FCMD, FCID, XFADR length and address); `SHOW XMI CONFIG`, `EXAMINE/DEPOSIT XMI <address>`.
- `VAX/vax6000_defs.h`: address map, IPRs (64-127 reserved), interrupt levels, MS62A sizes (`SET CPU 32M`..`256M`, default 64M), `MODEL=6210` (6220-6240 come with phase 5). The CVAX instruction set as the KA655 (MicroVAX subset, no compatibility mode).
- `VAX/vax6000_ka.c`: device KA (CSR1, CSR2, XDEV, XBER, XFADR, XGPR, SYSTYPE, CADR, MSER, SAVPC, SAVPSL, the SSC through `vax_ssc.c`), NVR (SSC battery RAM, attachable), EEPROM (32 KB, attachable; byte writes with the low address bits from CSR1 <9:8>). Private space as table 3-9: CSR1, ROM page (SYSTYPE at +4, zeros elsewhere, at 2004 0000 and 200C 0000; a write is a machine check 82), EEPROM (2008 0000 and 2010 0000), SSC, battery RAM, IP IVINTR (IPL 16, SCB 80) and WE IVINTR (XBER WEI and MEMERR) windows; unanswered private space is an SSC bus timeout (BTO, RWT, machine check). IPRs of table 3-7 (class 3 and 5 read 0, write NOP). Interrupts: halt, MEMERR at 1D, int_req at 17-14 (interval timer and IP IVINTR at 16, console and SSC timers at 15). CVAX machine check frame. A read no XMI node answers: CNAK + machine check 80/81 (3-108); a write: CNAK + MEMERR (IPL 1D, SCB 60). Each CPU's data is a `KA_CTX`, so phase 5 only adds contexts; this phase runs context 0.
- `VAX/vax6000_mem.c`: device MEM, MS62A nodes (XDEV 4001, XBER, SEADR, MCTL1 with size 128 * 256 KB and ERRSUM, MECER, MECEA, MCTL2, TCY, the 16 interlock flags), all registers per module in SAVE files; `SHOW CPU MEMORY`.
- `VAX/vax6000_syslist.c`: CPU, TLB, XMI, KA, NVR, EEPROM, MEM, CLK, TTI, TTO; the console terminal, interval timer and TODR are `vax_stddev.c`'s (as on the MicroVAX 3900).
- `VAX/vax_defs.h` (`VAX_6000`), makefile, CMake (regenerated with `cmake/generate.py`; `packaging.py` needed the new entry), `VAX/tests/vax-diag_test.ini`. No Visual Studio project (as for the VAX 8800).

### The CPU diagnostic for SID 0A on an XMI system (open question of phase 0)
EHKAA, the CVAX hardware core test the MicroVAX 3900 uses, passes on the vax6000 and is now its vax-diag test. EVKAA V8.0 fails test 13 (NICR/ICR): the KA62A does not implement these IPRs (table 3-7, class 3), so EVKAA does not suit. The Diagnostic Supervisor tests need BOOT (phase 4).

### Tests (`tests/vax6000_phase2`, notes branch)
All passed: `xmi_nxm.ini` (6 steps), `halt.ini` (5), `nodes.ini` (6: a VMB-like walk of the 16 node spaces with machine checks on the empty ones, at 64 MB 3 nodes, at 256 MB 9), `intr.ini`, `save.ini` + `restore.ini` across processes; vax-diag EHKAA; build with `-Werror`, `gcc -Wall -Wextra` on the new files without warnings; CMake configure and build of vax6000; vax-diag of `vax` (MicroVAX 3900) and `vax8800` unchanged. Not tested: a halt by BREAK on the console (vax_stddev.c's code path, as on the 3900).

### Decided by Claude, for review (the manual does not say; all easy to change)
1. ~~The CPU is XMI node 1; the MS62A modules sit at nodes 9, A, 8, ...~~ **Settled by EK-620AA-MG-001:** processors from slot 1 up (3.2), memory in the order A, 9, 8, 7, 6, 5, B, C (table 4-1; phase 2 had 9 and A swapped, fixed in commit 47d3c44), DWMBAs in the order D, E, C, B, 1, 2 (table 5-4, for phase 3/6).
2. XDEV revisions 0 (the manuals' SHOW CONFIGURATION examples show real values, e.g. MS62A 0001/0002, DWMBA/A 0001/0002, DWMBA/B 0007, KA62B 8002; none for a KA62A yet: to be set in phase 3/4); SYSTYPE 0200 0001 (KA62A, console revision 0, license ID 1; `DEPOSIT KA SYSTYPE` changes it); CSR2 gate array revision 0; MCTL1 RAM type 0.
3. CSR1 reads console not secure (BREAK halts), STL 1 (no self-test loop), XMI AC LO deasserted, EEPROM update enabled, boot not disabled.
4. The commander ID in XBER FCID is the node ID in <5:2> (the manual names the field, not its layout).
5. XFADR length of a NO ACK: memory read hexword (cache fill), memory write octaword (write buffer), I/O longword.
6. IORESET (IPR 37) does nothing and NRST is only logged: both need the console's self-test model (phase 4).
7. Without a console, a console halt stops the simulator (message, SAVPC/SAVPSL loaded); CONTINUE resumes. Phase 4 replaces this with the native console.
8. Each memory module gets its own contiguous range at every reset, without interleave; a write of SEADR is kept but does not move memory.

### Found on the way
- Known issue 215 (Open SIMH, SCP): `IF (a) || (b) command` checks only `(a)`; the phase 2 tests first had that form and were corrected (no other script uses it).
- Known issue 216 (Open SIMH): the common VAX code needs `auto_config` and `show_vec` from the Unibus/Qbus library; the vax6000 supplies its own until its VAXBI/Unibus devices link the library.
- A slip of my own, caught by `intr.ini` before the commit: every KA62A context tied the SSC timer units to itself, so the timers served the last context; now only context 0's SSC owns them (phase 5: a unit pair per CPU).

Next: phase 3 (DWMBA, one VAXBI, KDB50; INTR/IDENT with BVOR; DMA window; WE IVINTR from the adapter).

### After Ulli's new manuals (2026-12-21 evening)
- Memory order fixed (commit 47d3c44, patch `patches/opensimh_43_vax6000_v2.patch`; `tests/vax6000_phase2/nodes.ini` v2, all tests passed again, EHKAA passed).
- The KA62B (6300) shows XDEV type 8001 as the KA62A: the 6300 is probably the same simulator with another SYSTYPE (VMS: system type 5, "9CI", phase 0) and revision; to be confirmed when a manual or VMS's code says more.
- To read before phase 4: the console chapters of EK-620AC-OM-003 (commands, SHOW, SET, BOOT, the self-test display) and EK-620AA-MG-001 ch. 2-3; before phase 8: EK-624EA-MG-001 and EK-650EA-MG-001.

## 13. Phase 3 results (2026-12-22)

Branches: `ssc-shared` gets the shared hooks, commit a64beee (on 503441d); `vax6000` merges it (e215f0f), then commits b40e6d4 (the DWMBA and the VAXBI) and f13a1eb (license header of the new file). Patches (with `git am --keep-cr` on `integration` 2b16653 they give `vax6000` exactly, checked): `patches/opensimh_42_ssc_shared_v3.patch` (SSC, XMI, shared hooks: three commits) and `patches/opensimh_43_vax6000_v3.patch` (four commits; the merge is left out by `format-patch`). Nothing merged into `integration` (Ulli's call).

### What was built
- `VAX/vax6000_xbi.c` (new), device XBI: the DWMBA of each VAXBI. DWMBA/A registers in its XMI node space (XDEV 0001 2001, XBER with NRST, XFADR, AREAR, AESR with "XBI cable OK", AIMR, AIVINTR, ADG1), DWMBA/B registers (BCSR, BESR, BIDR, BTIM, BVOR, BVR, BDCR1, reserved +5C), each with the R/W masks of EK-620AA-TM-001 ch. 5 (register pages 5-29 AIMR, 5-39 BCSR, 5-41 BESR, 5-48 BVOR, 5-49 BVR checked on the page images). The DWMBA/B's BIIC is VAXBI node 1 (DTYPE 0007 2107). All registers per DWMBA in SAVE files. `SHOW XBI ADAPTERS`, `SHOW XBI NODES`, `HELP XBI`.
- Adapter space: XMI node n's 32 MB at 2000 0000 + n * 0200 0000; VAXBI node space at its start (8 KB per node), node windows from + 40 0000 (the DWBUA's Unibus window, as VMB computes it). A read nobody on the VAXBI answers: read error response (KA62A XBER RER with failing command and address, machine check 80; BIIC BER NEX). A write nobody answers: AESR <6> with commander and command, AREAR, and with AIMR <31> a WE IVINTR to the AIVINTR nodes (XBER WEI, MEMERR). An adapter space with no DWMBA: command NO ACK as before.
- Interrupts: VAXBI requests (`nexus_req`, 6 VAXBIs * 16 nodes) become XMI INTRs at IPL 14-17 for the CPUs named in BIDR when BCSR <31> is set; BESR shows them pending (<11:8>) and sent (<16:13>); at the IDENT the lowest requesting node of the first such DWMBA answers, the DWBUA with its Unibus vector, BVOR ORed into a vector with <13:9> = 0, passive release sets BESR <1>. XBER NRST resets the DWMBA and the resets of its VAXBI's devices run.
- `vax6000_ka.c`: the CPU's own requests are now `cpu_int_req` (int_req is the DWBUA's, as on the 8200/8800); eval_int/get_vector take the DWMBAs' levels after the CPU's own sources; ReadReg/WriteReg pass adapter space to the DWMBA; `build_dib_tab` builds the nexus and Unibus tables, then the XMI nodes (KA62A, MS62A, DWMBAs) and checks the VAXBI rules. The phase 2 stubs (ReadIO, show_vec, auto_config) are gone (known issue 216).
- `vax6000_defs.h`: BI_NUM 6 (VAXBI 0-3 usable with one CPU), nexus and window addresses, Unibus definitions as on the 8800, DWBUA default node 2. `vax_defs.h`: VAX_BI for VAX_6000. Devices: XBI, KDB (KDB50, node 4), TB (KLESI-B, node 6, disabled), UBA (DWBUA, node 2) with RQ, RQB-RQD, TQ; files vax_bi.c, vax_bi_dma.c, vax820_uba.c, vax820_klesib.c, pdp11_rq.c, pdp11_tq.c, pdp11_io_lib.c.
- Shared (a64beee, no change for the other simulators): `vax_xmi.c` `xmi_cmdr_err` and `xmi_wr_vmask`, SHOW XMI CONFIG rebuilds the tables (known issue 218); `vax_bi.c` `bi_host.bi_text` (SHOW BI NODES heading "VAXBI b (DWMBA at XMI node D)"), `BI_HELP_BI`, type 2107 in SHOW BI NODES; `vax_stddev.c` STD_INT_REQ/STD_SET_INT/STD_CLR_INT.

### Tests (`tests/vax6000_phase3`, notes branch)
All passed: `probe.ini` (DTYPEs of the DWMBA/B, DWBUA, KDB50; empty VAXBI node: read error response with XBER RER, XFADR, BER NEX; no DWMBA: CNAK; KDB50 moved to VAXBI 1; window space without a node), `intr.ini` (KDB50 MSCP interrupt through the DWMBA: BCSR, BIDR, BVOR, BESR), `we.ini` (write failure, AESR/AREAR locking, WE IVINTR with XBER WEI and MEMERR), `regs.ini` (XDEV, masks, NO ACK on a missing offset, NRST), `save.ini`. Phase 2 tests all passed again (`nodes.ini` v3: the DWMBA is one more XMI node). vax-diag EHKAA (vax6000), vax and vax8200 diagnostics passed; SHOW BI/NBI NODES of the 8200 and 8800 unchanged; `-Werror`, `-Wall -Wextra` clean on the changed files (apart from SIMH's usual partial initializers), CMake build of vax6000.

### Decided by Claude, for review (the manuals do not say; all easy to change)
1. VAXBI b belongs to the DWMBA at XMI node D, E, C, B (DEC's order, table 5-4); with one CPU at node 1 the model offers VAXBI 0-3 (VAXBI 4 and 5 would be at nodes 1 and 2). A DWMBA is there when its VAXBI is (VAXBI 0 always, others with a device). With 256 MB (memory at B and C) a device on VAXBI 2 or 3 gives an XMI node conflict at reset.
2. The DWMBA/B is VAXBI node 1 (every SHOW CONFIGURATION example); the DWBUA's default node moves to 2 (the 8800's default is 1).
3. What the console's self-test leaves is there after reset: XBER STF and AESR BCI AC LO cleared, DTYPE 2107 written. XDEV revision A (0001), DWMBA/B revision 7, as in the manuals' examples.
4. The DMA window (the DWMBA/B BIIC's SADR/EADR) is kept, not enforced: the BI devices' DMA reaches all memory (as with the 8800's NBI).
5. The DWMBA's own error interrupts (BVR, AIMR's error enables) are not generated; parity, sequence and timeout errors do not occur.
6. An IDENT that ends in passive release sets BESR <1> only, no RER to the CPU. Among several requesting nodes on one VAXBI the lowest node number answers first.
7. BESR <16:13> "interrupt sent" is shown for every pending level while BCSR <31> is set, whether or not BIDR names a CPU that is there.
8. AREAR uses the XFADR layout (length <31:30>, address <29:0>) and is set by a write failure only (the manual: it locks on I/O write failure or data NO ACK).
9. A byte or word CPU write to adapter space passes its length to the VAXBI device (the XMI carries a byte mask; the DWMBA does longword VAXBI transactions).

### Found on the way
- Known issue 217 (Open SIMH, SCP): `IF (DEV.REG[n] ...)` is an "Invalid Expression Element" and the ELSE line runs, so such a check always "passes"; caught in `probe.ini` before the commit (that check was taken out; the tests read registers through the simulated CPU).
- Known issue 218 (ours, FIXED): SHOW XMI CONFIG showed the table of the last reset.
- Slips of my own caught by the tests before the commit: operand lengths (short literals, 4-byte immediates) made instructions overlap; the test programs now use 16-byte slots.

Next: phase 4 (native console and BOOT; read the console chapters of EK-620AC-OM-003 and EK-620AA-MG-001 ch. 2-3 first). Phase 4's VMS boot will also be the first check of VMS's own DWMBA probing (SYSLOA9CC) and of KDB50 DMA through the DWMBA.

## 14. Phase 4 results (2026-12-22)

Branches: shared hooks on `ssc-shared` (741dfac: `vax_stddev.c` STD_HALT_CHAR; `vax_bi.h` BI_WINADDR, written into the BIIC SADR/EADR by `vax820_uba.c` and `vax820_klesib.c`), merged into `vax6000` (41d7928), commit 32edb72 (console). Tests: `tests/vax6000_phase4` (README there).

### What was built
- `VAX/vax6000_con.c` (new): BOOT (KDB, RQ, RQB-RQD) with SIMH's built-in VMB or a VMB.EXE copied from a VMS disk (SET CPU VMB=, D-3); the CCA (EK-620AA-TM-001 3.8.2) and the memory bitmap in the top pages of memory; R0-R5 and R7 as table 3-11; console halts: a HALT with SET CPU CONHALT restarts through the RPB, boots again with the last BOOT command when the restart fails or VMS asked for a reboot (CCA HFLAG REBOOT); CTRL/P stops the simulator in console mode ("?02 External halt"), CONTINUE resumes. SET/SHOW CPU SERIAL, HELP CPU "Booting".
- `vax6000_ka.c`: SYSTYPE 0240 0101 (what VMS V5.5's SYSLOA9CC needs for "VAX 6000-210"), CSR1 answers in 2000 0000-2003 FFFF (VMS writes CSR1 with a MOVQ), console halt state saved.
- `vax6000_xbi.c`: a read of VAXBI node 0's BICSR, with no node 0, returns the DWMBA/B's BICSR (VMS learns the DWMBA/B's node there).

### Decided by Claude, for review
1. CCA revision 2 (VMS enables the second-level cache only from 2), HW_REVISION per CPU: CVAX, SSC, FPA revision 10, COM_GRP 41, module revision "A1".
2. The DWBUA's and KLESI-B's BIIC SADR holds the VAXBI address of its window (BI_WINADDR); VMS adds the adapter space to it.
3. No KA62A console commands (D-2): BOOT, EXAMINE, DEPOSIT and CONTINUE are SIMH's.

## 15. Phase 5 results (2026-12-22)

Branches: shared hook 43479c7 (`vax_stddev.c` STD_CLK_TICK), merge 1030afb, commit 923c458; spin wait fix 465e6fa (shared) and 953828b. Tests: `tests/vax6000_phase5`.

### What was built
- MODEL=6210-6240: one to four KA62As (XMI nodes 1-4) on the VAX_MP core of `vax_cpu.c` (as the 8200 and 8800): CPU contexts, round robin with CPU register QUANTUM (100 instructions); each CPU has its own interrupt requests, ICCS, SSC and timer units, CCA node buffer.
- Secondaries' console (`vax6000_con.c`): at every clock tick the console reads the commands VMS puts into a halted secondary's CCA RX buffer: `D/G r v` (deposit a register) and `S a` (start); TXDB console functions F02 (reboot), F03 (clear restart-in-progress), F04 (clear boot-in-progress); a secondary's other TXDB characters go to the console terminal, its TXCS always reads ready.
- NHALT (XBER) halts a secondary into console mode, NRST resets it; IP IVINTR to every CPU named; SHOW KA CPUS.

### Decided by Claude, for review
1. The CPUs run in turns of QUANTUM instructions on one host thread; the simulator clock counts CPU 0's instructions.
2. The secondaries' console polls once per clock tick (10 ms).
3. TIR reads of the SSC timers imply at most 25 instructions per microsecond (SSC_MAX_IPUS, known issue 220): VMS V5.5 multiplies its SSC-calibrated delay loop counts with a spinlock's wait time into a 32-bit count, which overflowed on fast hosts (CPUSPINWAIT bug checks). With the cap UBDELAY is 4C, TENUSEC 4.

### Found on the way
Known issue 220 (FIXED, above). Traced with probes in a scratch build (not committed) and SYS.STB symbols: SMP$GL_CPU_MUTEX, the spinlock wait loop, SMP$CONTROLP_CPUS, EXE$GL_TIME_CONTROL bit 2.

## 16. Phase 6 results (2026-12-22)

Branches: shared commits 3439b04 (`vax_stddev.c` STD_VEC) and fae04ba (`vax_dmb.c` allows the VAX 6000), merges f974cee, 58d3c13, 4827e34, commit 953828b. Tests: `tests/vax6000_phase6`.

### What was built
- DMB32 (DMB) and DEBNA (ET) as VAXBI nodes on any DWMBA's VAXBI (SET dev BI=b NODE=n); behind the DWBUA the Unibus devices of the 8800 (RQ, RQB-RQD, TQ, TS, RL, HK, RK, RY, DZ, VH, DMF, LPT, CR, DT, TDC, XU, XUB, DMC, DMP, DUP, CH, UW; DMF32 interrupts added). VMS V5.5 autoconfigures them with one and with three DWMBAs. HELP CPU lists the options.
- The console and clock DIBs carry no vector on the VAX 6000 (STD_NO_DIB_VEC): the KA62A returns these SCB offsets itself, and Unibus vectors 0C0-0FC (DZ) no longer clash.

### Decided by Claude, for review
1. The device set and defaults are the 8800's; several Unibus devices are enabled by default as there.
2. VAXBI interrupt destinations (IDEST) are checked against the DWMBA/B's node (ka_node), which passes them to the CPUs named in BIDR.
3. BOOT stays with the KDB50 and UDA50s: RK/RL boot through the built-in VMB failed (known issue 222); tape and network boot not offered (known issue 223).

### Not done
DECnet pair 6200 - MicroVAX II and DMB32 DDCMP modes (no DECnet license on the V5.5 disk); "Unknown0" in SHOW/ADAPTER (known issue 221).

## 17. Phase 8 results (2026-12-22)

Branch `vax6000`, commit cde3fe9. Tests: `tests/vax6000_phase8`, `tests/vax6000_phase5/smp.ini 63n0`.

### VAX 6300 (done)
- MODEL=6310-6340: KA62B CPUs. Facts used (EK-620AC-OM-003, SHOW CONFIGURATION examples and table E-1): the KA62B has XMI device type 8001 like the KA62A, revision 8002 in every example; the KA62B-S (VAXserver) has the same type. From SYSLOA9CC (phase 4): SYSTYPE <15:8> = 2 makes VMS's CPU name "VAX 6000-3n0".
- SET CPU MODEL sets SYSTYPE <15:8> (1 or 2) and the XDEV revision; registers KA MODEL and KA62B keep the model in SAVE files. VMS V5.5 runs on the 6310 ("VAX 6000-310") and SMP on the 6320 and 6340.
- Open: phase 0 found a VMS system type 5 ("9CI") next to 2 (KA62A) in SYSTYPE <31:24>, presumably a KA62B. The model keeps <31:24> = 2 and sets <15:8> = 2, which is what SYSLOA9CC uses for the CPU name; VMS V5.5 runs with it. Which value a real KA62B console has in <31:24> is not known (no KA62B register manual); `DEPOSIT KA SYSTYPE` changes it.
- Decided by Claude, for review: up to four KA62Bs (D-10; the 6300 family goes to 6360); the KA62B is modelled as a KA62A (same CVAX/SSC programming model; its faster clock does not matter here); license ID stays 1 (VAX), DEPOSIT KA SYSTYPE 02400202 for a VAXserver 6000-3n0.

### VAX 6400 (done 2026-12-22, commit 1a78e80)
Ulli sent EK-624EA-MG-001 (the only 6400 manual) and asked to work the rest out from VMS V5.5's SYSLOA9RR. Facts used, in our words:
- **Manual:** KA64A = Rigel CPU, XDEV 8082 revision 0007 (SHOW CONFIGURATION examples, also with MS62A and DWMBA/A in an XMI-1 system); IPRs (table 4-11: ACCS 28, SAVPC/SAVPSL, TBTAG, TBDATA, cache registers 70-7F, vector registers 90-9F); XMI registers with RCSR at + 10; private space (table 4-13): CREGWE 2000 0000, ROM, EEPROM, RSSC with timers at + 160, interval counter at + 1F8, IP/WE IVINTR windows; Rigel machine check frame (table 4-9, byte count 18, codes 01-14).
- **SYSBOOT:** SID type 0B with sub-type 2 loads SYSLOA9RR, SID type 0A with sub-type 2 SYSLOA9CC (SYSBOOT's case tables); SYSTYPE <31:24> = 2, as on the KA62A, gives that sub-type on both (checked by booting).
- **SYSLOA9RR:** maps 2000 0000, 2004 0000, 2014 0000, 2101 0000 (64 KB) and 2008 0000 (EEPROM, 32 KB); reads the node ID from RSSC + 40 <3:0>; calibrates its delay loops with RSSC timer 0 (SSC_MAX_IPUS applies); keeps a 2 KB data area in the EEPROM and needs the EEPROM table header (checksum, area list, VMS area type 9, diagnostic area type A); writes EEPROM bytes as longwords with the byte number in data <9:8>; probes nodes with machine-check protection and, for code 11, expects PCSTS <11>, PCERR = the failing address, XBER ES + TTO + CNAK.
- **Model:** as above (HELP KA). Results: VMS V5.5 boots with SIMH's built-in VMB and with VMS's VMB ("CPU type: VAX 6000-410", "EEPROM VMS data area written by XRP @ 21880000" on a blank EEPROM only), the phase 6 options autoconfigure, SMP on 2-4 KA64As with STOP/CPU and START/CPU, SHUTDOWN completes. No "Secondary cache disabled" message (known issue 219 is a 6200 one).
- **Decided by Claude, for review:** the guessed register details of known issue 224; no FV64A vector processor (its IPRs read 0); SYSTYPE <15:8> left at 1 (SYSLOA9RR names the CPU from the SID).
- **Open:** known issue 225 (secondaries join about ten seconds after the boot).

### Five and six CPUs (done 2026-12-22, commit 30970c1, Ulli's request)
- **Manual:** EK-624EA-MG-001 says the 6000-300 and -400 take up to six processors (1.2, 3.2), placed from XMI slot 1 up to slot 6, memory from slot A down and then B and C, VAXBI adapters from slot E (3.2, 5.3); table 6-2 lists the 6350, 6360, 6450 and 6460. The 6200 stays at four KA62As (EK-620AA-TM-001 figure 1-6, D-10).
- **Model:** KA_NUM 6 (KA_NUM_62A 4); MODEL=6350, 6360, 6450, 6460 (CPUs at XMI nodes 1-6). The MS62A modules take the nodes of DEC's order A, 9, 8, 7, 6, 5, B, C that no CPU holds, so five CPUs leave room for 224 MB and six for 192 MB; SET CPU MODEL and SET CPU nnM refuse a combination that does not fit. With memory at B and C only the VAXBIs at nodes D and E remain.
- **Results:** VMS V5.5 on a 6460 ("VAX 6000-460", CPUs 01-06) and a 6350 ("VAX 6000-350"): all secondaries join, STOP/CPU and START/CPU of the last CPU, SHUTDOWN COMPLETE; regressions passed (`tests/vax6000_phase8/README.txt` v3). Known issue 225 seen again: a restarted sixth KA64A took over 20 s to join.
- **Decided by Claude, for review:** the memory modules move past the CPU slots (the manual's convention) rather than the CPUs taking other slots; VAXBI 0-3 keep DEC's 6200 order D, E, C, B (the 300/400 manual starts the VAXBIs at E).

## 18. FV64A vector processor (done 2026-12-22)

Ulli's request ("try to implement the Vector Processor") after sending DEC STD 032 (chapters 13/14, the vector architecture) and EK-640EB-TM-002 (VAX 6000 Model 400 technical user's guide, a poor scan: OCR, values checked on page images). Details: `docs/VAX6000_vector_design.md`; tests: `tests/vax6000_vector`; known issue 227.

- **Branches:** `ssc-shared` e884bd3 (shared: vector opcodes, decode table and names in vax_sys.c, the reserved instruction check and the SCB 68 fault in vax_cpu.c, the generic vector processor `VAX/vax_vector.c/.h`), merged into `vax6000`; `vax6000` e3e4201 (SET CPU VECTOR, nodes, ACCS<0>, IPRs 90-9F, CCA revision 4 with the vector fields, device VEC). `integration` = e3e4201. Patches 42 v5 and 43 v7 (checked with `git am --keep-cr` on 2b16653: identical trees).
- **Model:** SET CPU VECTOR=1 (an FV64A beside the last of up to four KA64As, at the next node) or VECTOR=2 (two pairs on a 6420: nodes 1+2 and 4+5); memory skips the FV64A nodes; the FV64A does not respond on the XMI. Every vector instruction runs to completion inside the scalar instruction; synchronous memory management faults; arithmetic exceptions disable the vector processor until software clears VPSR<AEX>.
- **Results:** VMS V5.5 gives the CPU the VECTOR capability; our MACRO-32 test (19 vector instruction kinds against scalar results) passes on 6410/1, 6420/2 (SMP) and 6440/1 (SMP, the process runs on CPU 04), the vector divide by zero comes back as %SYSTEM-F-VARITH with the right summary and register mask; UETVECTOR ONE-PASS ends without errors on one and two vector processors; without an FV64A vector instructions are reserved (OPCDEC). Regressions passed (phase 2, 5, 8 tests, EHKAA on vax6000 and vax, vax8200 supervisor tests).
- **Decided by Claude, for review:** which CPU gets the FV64A with VECTOR=1 (the last); two pairs only on a 6420; no hard error interrupt for illegal vector instructions; MOD_REV and the load/store chip revision 2; UNPREDICTABLE element bits written as 0; VMS's emulator VVIEF not tried.

## 19. VAX 6000-500 and -600: plan (2026-12-22)

Ulli's request: plan the implementation of the 6000-500 and -600. Both are XMI-2 systems (D-1 had left the 600 for a later project; this section takes both up).

### 19.1 Material and how far it was read
| Manual | Read for this plan |
|---|---|
| EK-650EA-HR-001, Model 500 Mini-Reference (169 pp.) | contents; ch. 3 (address space, completely); 4.1 IPR table; 4.2 private space table; 4.3 XMI register table; 4.4 machine check frame and parameters. **Not yet:** the register bit pages (values only on the page images; the text layer keeps field names, not all values), parse trees, ch. 5-7 bit pages |
| EK-650EA-MG-001, Model 500 Service Manual (249 pp.) | searched (CPU count, vector option, SID). **Not yet read** |
| EK-660EA-TM-001, Model 600 Technical User's Guide (414 pp.) | contents; 2.2.1-2.2.5.1 (data types, instruction set, address space, memory management, interrupts); tables 2-2, 2-25, 2-26 (all IPRs), 2-32, 2-33, the ROM/EEPROM map; 2.8.3.6 boot parameters; table 2-35 (CCA). **Not yet:** NVAX box descriptions, caches, the 140 pages of register bits (2.7), initialization/self-test (2.8), 2.9, error handling (2.10), MS65A ch. 3 |
| EK-660EA-HR-001, EK-660EA-MG-001 (600 mini-reference, service manual) | searched only |
| EK-600EA-TM-001, Platform Technical User's Guide | 2.2 (XMI addressing, 30/32-bit modes), 3.2 start (DWMBB address translation, table 3-1); register lists of 2.8 and 3.11. **Not yet:** the rest of ch. 2 and 3 |
| EK-6500X-IP-001, VAX 6000-500 Illustrated Parts Breakdown | completely: a parts list only, nothing for the simulator |
| VMS V5.5 SYSBOOT (workspace disassembly) | the SID type tables and the SYSLOA choice (19.3) |
| VMS V5.5 SYSLOA1202, SYSLOA1302 (workspace extraction) | strings, the IPRs and I/O addresses they use, their PAMODE accesses |

The other six PDFs sent with the request are the copies of 2026-12-21 (same pages, same text).

### 19.2 Facts so far
| | VAX 6000-500 | VAX 6000-600 |
|---|---|---|
| CPU module | KA65A ("MP-chip", Mariah family), XDEV 8080 | KA66A (NVAX), XDEV 8087 |
| CPUs | up to 6 | up to 6 |
| Memory | MS65A, XDEV 4001 (64 and 128 MB variants named); the middle slots 6-9 take no modules with I/O cables, the examples put memory there | MS65A |
| VAXBI adapter | DWMBB/A (XDEV 2002) + DWMBB/B (DTYPE 2107); SYSLOA1202 also names the DWMBA | DWMBB (one 600 example shows DWMBB/B 210F revision 000A) |
| Vector | FV64A (the 500 manuals describe it; HR ch. 7) | not offered (the 600 manuals mention vectors only in passing; SYSLOA1302 uses VMAC only) |
| Addresses | XMI-2: memory from 0, I/O space E000 0000-FFFF FFFF; the CPU runs in 30-bit mode (platform guide: "30-bit mode used by models 200 through 500"), program addresses 2000 0000-3FFF FFFF reach E000 0000-FFFF FFFF | the same in 30-bit mode (table 2-2) after reset; IPR E7 PAMODE switches to 32-bit mode with 25-bit PFNs in PTEs |
| IPRs | as the KA64A: 70-7F cache, 7B VINTSR, 90-9F vector, MCESR, ACCS, SAVPC/SAVPSL, TBTAG, TBDATA, IORESET | NVAX set: 0-44, 7A INTSYS, 7C PCSCR, 7D ECR, A0-B8 Cbox/NDAL, D0-D7 VIC/Ibox, E7-ED Mbox, F2-F8 P-cache; console and interval timer IPRs also at E100 0000-03FF (I/O space), IAK14-17 at E100 0100-010C, CWB at E100 0110 |
| Private space | CREGWE E000 0000, ROM E004 0000/E00C 0000, EEPROM E00A 0000/E012 0000, MSSC at E014 0000 (timers +160, interval counter +1F8, RAM +400), DCSR/FDAL0-3 E100 0000-0038, IP/WE IVINTR E101 0000/E102 0000 | NCSR E000 0000, ROM E004 0000-E013 FFFF, EEPROM E00C 0000/E016 0000, watch chip TOY and BBU RAM E018 3000, IPORT E018 4000, OPORT0/1 E018 5000/6000, UART E018 7000, IPR space E100 0000, IP/WE IVINTR E101/E102 0000. No SSC: interval timer in the NVAX chip (ICCS with NICR/ICR) |
| XMI node registers | XDEV, XBER0, XFADR0, XGPR, NSCSR +1C, XCR0 +24, XFAER0 +2C, XBEER0 +34, WFADR0/1 +40/+44 | the same set |
| Machine check | frame byte count 18 (as the KA64A) | own frame (table 2-8, not yet read) |
| Instruction set | not stated in the material read so far | MicroVAX set with D, F, G in hardware; H, octaword, POLY/EMOD/ACB F/D/G and compatibility mode emulated by macrocode; microcode assists for MATCHC/MOVTC/MOVTUC, decimal, CRC, EDITPC |
| Console and boot | — | console at E004 0000; boot parameters as the 6200 (R0-R5, R7 = CCA, SP); CCA layout as the KA62A/KA64A, revision field and vector fields reserved |

### 19.3 VMS V5.5 support (from the disk)
- SYSBOOT takes SID types 1-17 (hex); for types 08, 0A, 0B and 14 it reads SYSTYPE at 2004 0004, for 12 and 13 at E004 0004 (with memory management off a 30-bit CPU sends this to 2004 0004).
- SYSLOA choice: type 0A sub-type 2 → SYSLOA9CC, 0B/2 → SYSLOA9RR, **12/2 → SYSLOA1202** (SYSBOOT reads the node ID at E014 0040, the KA65A's MSSC IPORT: so type 12 is the KA65A), **13/2 → SYSLOA1302** (node ID from IPR 0E, CPUID of the KA66A). Both images are on the V5.5 disk.
- SYSLOA1202 handles DWMBA and DWMBB, the cache, the FV64A ("Attached VECTOR processor disabled by EFC"), and logs XDEV, XBER, XFADR0, XGPR, NSCSR0, XCR0, XFAER0, XBEER0, WFADR0/1, SSCBTR, DCSR, FDAL0-3, BCSTS, BCCTL, BCERA, BCERT, PCERR, PCSTS, VINTSR, ACCS on errors. Its IPRs: the KA64A set (70-7F, 7B-7F, 90, 92, 9D-9F).
- SYSLOA1302 uses NVAX IPRs A0-F8, 7D (ECR), 18-1B (ICCS, NICR, ICR, TODR), E7 PAMODE (**read only**), the I/O-space IAK registers E100 0100-010C, an "EEPROM restart history", "XNP" EEPROM table headers.
- No MTPR to IPR E7 was found on the whole V5.5 disk (searched for the immediate-operand form), SYSBOOT and VMB do not write it: VMS V5.5 seems to keep the 600 in 30-bit mode (reset default). SIMH's 30-bit physical addresses (PAWIDTH 30) are then enough for both models (E-3).

### 19.4 What can be reused
- KA64A code (`vax6000_ka.c`): the KA65A is very close (IPR set, cache registers, machine check frame, RSSC/MSSC, CREG); the KA66A shares the console protocol, the CCA, IVINTR windows, BOOT and the secondaries' console.
- `vax_vector.c`: the FV64A for the 500.
- `vax6000_con.c`, `vax_xmi.c`, `vax6000_mem.c`, `vax6000_xbi.c`: extended, not rewritten.
- SIMH's VAX CPU core: the MicroVAX instruction set as on the KA64A. Instructions the real chip emulates (POLY/EMOD/ACB F/D/G on the NVAX) can stay in hardware: VMS's emulator is then simply not called (a CPU diagnostic would notice; the core's NOEXF_VAX option is documented but not implemented).

### 19.5 New work
1. **XMI-2 node registers** (shared): NSCSR, XCR, XFAER, XBEER, WFADR0/1 for the new nodes; XMI-1 nodes unchanged.
2. **MS65A** (`vax6000_mem.c`): its register set (MCTL1-4, MECER/MECEA, BECER/BECEA, STADR, ENADR, INTLV, BSCTL, BSADR, EECTL, TMOER), module sizes 64/128 MB (more from the manuals), 512 MB in 30-bit mode.
3. **DWMBB** (`vax6000_xbi.c`): DWMBB/A registers (AUTLR, ACSR, ARVR, XFAER, ABEAR, the page map RAM of 64 K entries, translation modes of table 3-1), DWMBA compatibility mode (power-up default) first, translation as VMS needs it.
4. **KA65A** (MODEL=6510-6560): SID type 12, the KA64A model with the KA65A's addresses (E-space = 2xxx xxxx in 30-bit mode), DCSR/FDAL0-3, XMI-2 node registers, its SYSTYPE, FV64A (SET CPU VECTOR).
5. **KA66A** (MODEL=6610-6660; new file `vax6000_ka66.c`): the NVAX IPRs (MT_MAX up to FF), IPRs in I/O space at E100 0000, IAK and CWB, ICCS/NICR/ICR and ECR, the console UART and watch chip (TOY, BBU RAM), NEXMI NCSR/IPORT/OPORT0/1, EEPROM, CPUID, machine check frame and error registers (kept and returned, no cache model), PAMODE stored.
6. **32-bit physical addresses** (optional, E-3): a shared MMU change (PAWIDTH 32, 25-bit PFN when PAMODE<0> = 1) for these models only.

### 19.6 Phases (numbers continue section 7)
| Phase | Work | Test |
|---|---|---|
| 10 | Read completely: 650 HR ch. 4-7 bit pages (page images for values), 650 MG ch. on configuration/console/self-test, 660 TM ch. 2.6-2.10 and 3, 660 HR, platform guide ch. 2 and 3; SYSLOA1202/1302 facts (as for SYSLOA9CC/9RR): node discovery, cache and error setup, secondary start, EEPROM areas; design doc `docs/VAX6000_500_600_design.md` | - |
| 11 | XMI-2 node registers | phase 2/3 tests unchanged |
| 12 | MS65A | VMB memory sizing on a 6510; `nodes.ini`-like walk |
| 13 | DWMBB (compatibility mode, then PMRs) | phase 3/6 tests with a DWMBB; KDB50 boot through it |
| 14 | KA65A, MODEL=6510-6560, FV64A | VMS V5.5 from the KDB50 (SYSLOA1202): boot, SHUTDOWN, reboot; SMP 2-6 with STOP/START CPU; vector tests of `tests/vax6000_vector`; 6200-6400 regressions |
| 15 | KA66A, MODEL=6610-6660 | VMS V5.5 (SYSLOA1302): boot, SHUTDOWN, SMP; regressions |
| 16 | Optional 32-bit mode (E-3) | software that sets PAMODE |

Every phase as before: known issues, HELP, commit/push checks, patches, plan, `integration` moved up after the tests.

### 19.7 Risks
- No technical user's guide for the KA65A: the mini-reference gives the registers, SYSLOA1202 has to give the behaviour (as SYSLOA9RR did for the KA64A).
- The NVAX error and cache registers are many; SYSLOA1302's start-up may expect specific values from them (cache enable sequences, "EEPROM restart history").
- KA66A console hardware differs from the SSC (UART, watch chip, interval timer in the chip with NICR/ICR).
- DWMBB page map translation, if VMS enables it.
- Test software: only VMS V5.5 (D-8); no diagnostics for the 500/600.

### 19.8 Decisions for Ulli
- **E-1 Order:** the 500 first (closest to the 6400), then the 600. Proposal: yes.
- **E-2 Simulator:** both in `vax6000` (MODEL=65n0 and 66n0) or a separate simulator for the NVAX 600. Proposal: one simulator, the KA66A in its own file.
- **E-3 32-bit physical mode:** VMS V5.5 does not seem to use it, so 30-bit mode first and 32-bit mode later (phase 16) only if Ulli has software that uses it. Proposal: yes.
- **E-4 DWMBB:** compatibility mode first, page map translation when VMS uses it. Proposal: yes.
- **E-5 FV64A on the 500:** SET CPU VECTOR as on the 6400 (configuration rules from the 500 manuals). Proposal: yes.
- **E-6 XMI I/O options** (KDM70, DEMNA, both named by SYSLOA1202/1302): not in this plan. Proposal: later, separately.
- **E-7 Patches:** shared changes stay in patch 42 (ssc-shared), the vax6000 parts in patch 43; or new numbers for the 500/600. Proposal: continue 42/43.
- **E-8 Test material:** besides VMS V5.5, does Ulli have VMS V5.5-2 or later, ULTRIX, or diagnostics for the 500/600?
- **E-9 CPUs:** up to six on both (both service manuals). Proposal: yes.

**Ulli's answers (2026-12-22):** yes to E-1..E-7 and E-9; E-8: Ulli takes care of further software, probably ULTRIX later. As before, Claude decides what is not obvious and goes on without stopping.

## 20. Phases 10-15 results (2026-12-22)

Branches: `ssc-shared` cd59076 (shared: register array fixes of known issue 228 in `vax_vector.c` and `vax8800_nbi.c`, DWMBB/B type 210F in `vax_bi.c`, the watch chip battery-backed on the VAX 6000 in `vax_watch.c`), merged into `vax6000` (fc8e113), then the VAX 6000 part on `vax6000` 810670e; `integration` = 810670e; patches 42 v6 (10 commits) and 43 v8 (12 commits), checked with `git am --keep-cr` on 2b16653 (identical tree). Details, facts and decisions: `docs/VAX6000_500_600_design.md`; tests: `tests/vax6000_500_600`; known issues 228-230, 225 extended.

- **VAX 6510-6560 (KA65A):** the KA64A model with SID 1200 0003, XDEV 0006 8080, the XMI-2 node registers (NSCSR0, XCR0, XFAER0, XBEER0, WFADR0/1), the KA65A's ROM and EEPROM addresses, DCSR/FDAL0-3 and the MAXMI RAM; a failed read leaves the command in XFAER0 and the E-space address in PCERR, as SYSLOA1202's probe analysis expects. FV64As as on the 6400 (SET CPU VECTOR).
- **VAX 6610-6660 (KA66A, NVAX):** new file `VAX/vax6000_ka66.c`: SID 1300 0006, CPUID, the NVAX IPRs (00-FF and the cache tag groups up to 01FF FFFF), the IPR space at E100 0000, NCSR, the NEXMI and stack RAM, IPORT/OPORTs, the watch chip (`vax_watch.c`, device WTC), the NVAX machine check frame (code 06) with CEFSTS/CEFADR for SYSLOA1302's probe analysis; no SSC.
- **MS65A:** 64 MB modules (a last 32 MB one), up to 512 MB, XDEV 0084 4001, the MS65A register set, slots 9..1, A, B, C.
- **DWMBB:** DWMBB/A 0001 2002, DWMBB/B 210F, the DWMBB/A registers and page map RAM, compatibility mode.
- **BOOT:** VMS's VMB.EXE on both; the built-in VMB on the 6500 (it is shown a KA64A SID at its SID read); the 6600 needs VMS's VMB.EXE.
- **Results:** VMS V5.5 boots, runs and shuts down on 6510 (64 MB and 512 MB), 6610 (64 MB and 512 MB), SMP with all CPUs on 6560 and 6660 (restarted CPUs join late, known issue 225); vector tests and UETVECTOR on a 6520 with two FV64As; SAVE/RESTORE; regressions on the 6200 and 6400 (VMS boots, phase 2/3 tests, EHKAA), MicroVAX 3900 and VAX 8200 diagnostics.
- **Found on the way:** known issue 228 (SAVE crashed since the FV64A commit; NEXREQ/NREQ past their arrays, also on the vax8800), 229 (RESTORE kept the old layout), both fixed.
- **Not done:** phase 16 (32-bit mode, later if software needs it), XMI I/O options (E-6), DWMBB translation.

## 21. XMI I/O options: the KDM70 (2026-12-22)

Ulli: "Please continue with XMI I/O options such as the KDM70 and DEMNA"
and "Start with the KDM70 - again I trust your decisions when I'm absent.
Disassemble whatever you find useful and feel free to use any internet
resources."

- **Manuals:** EK-KDM70-UG-003 (Ulli; installation and acceptance only),
  EK-DEMNA-IN-001 and EK-DEMNA-UG-001 (Ulli; installation, console; the
  register summary of XDEV, XBER, XFADR, XFAER, XPUD and XCOMM), EK-DEMNA-
  TM-001 (Ulli, 338 scanned pages, OCRed in the workspace for the DEMNA
  work).  No register-level KDM70 manual found on the web (bitsavers'
  XMI folder has KDA70 prototype schematics only).
- **KDM70 done:** see docs/VAX6000_KDM70_design.md.  The register
  interface comes from VMS V5.5: PUDRIVER (IP +40, SA +44, interrupt
  destination +48, reset with IP = 1 and NHALT or NRST, step 1 without
  <15>, purge/poll test), SYSLOA1202 (ADP type 1D, SCB vectors 100 + 4n),
  VMB.EXE (boot device 43, node from R1<7:4>), STARLET (MSCP model 27).
  Up to four KDM70s (KDM, KDMB, KDMC, KDMD), disabled by default, default
  nodes B, 3, 5, 7; disks only (known issue 232); BOOT KDMn with VMS's
  VMB.EXE.
- **Results:** VMS V5.5 boots from a KDM70 on 6210, 6510 and 6610; full
  startup on a 6220 SMP with two KDM70s and disk work (INITIALIZE, COPY,
  DIFFERENCES, ANALYZE/DISK, BACKUP/VERIFY); SAVE/RESTORE while running;
  regressions on the vax6000, vax8200 and vax8800 pass.
- **Commits:** `vax6000` 05ced64 (`PDP11/pdp11_rq.c` and the vax6000
  files), `integration` = 05ced64; patch 43 v9 (13 commits; patch 42 v6
  unchanged), checked with `git am --keep-cr` on 2b16653 (identical tree);
  tests: `tests/vax6000_kdm70`; known issues 231, 232.
- **Decisions for review:** docs/VAX6000_KDM70_design.md section 4
  (IDEST levels, IP write initializes, step 1 <15>, TMSCP without units,
  XDEV 1E11, default nodes, IDEST cleared at reset).
- **Next:** the DEMNA (DEC LANcontroller 400, XMI Ethernet, EXDRIVER in
  VMS V5.5) from EK-DEMNA-TM-001; then CIXCD and KFMSA if wanted.

## 22. KDM70 tapes, SHOW and HELP fixes (2026-12-23)

- **Plain SHOW XMI, SHOW XBI, SHOW KA** showed nothing (Ulli): now the
  node list, the adapters, the model and SSC timers; known issue 233;
  `ssc-shared` eb2b6ee, `vax6000` 27d383e; patches 42 v7, 43 v10.
- **KDM70 tape side** (Ulli: "Please add the tape side to the KDM70
  next"): devices KDMT, KDMBT, KDMCT, KDMDT, TA81 or TA90, VMS MUAn;
  docs/VAX6000_KDM70_design.md section 7; known issue 232 FIXED.
- **HELP KDM / HELP KDB** listed RQ's controller types (Ulli): own SET
  lists and HELP text; known issue 234.
- **Commits:** `vax6000` c78e93f, `integration` ace05e5 (README v22);
  patch 43 v11 (15 commits), checked with `git am --keep-cr` of 42 v7
  and 43 v11 on 2b16653 (identical tree); tests tape.ini, tape90.ini,
  tqtb.ini in `tests/vax6000_kdm70`.
- **Next:** the DEMNA (Ulli: "and then start the DMNA!").

## 23. The DEMNA (2026-12-23)

Ulli: "and then start the DMNA!", then "please continue!".  Details:
docs/VAX6000_DEMNA_design.md v1; tests: `tests/vax6000_demna`; known
issue 235.

- **Sources:** EK-DEMNA-TM-001 (registers, port states, rings in outline,
  command list; the Programmer's Guide it refers to is not available) and
  VMS V5.5's EXDRIVER (disassembled in the workspace) for the PDB, ring
  entries, command codes and buffers and the start-up sequence.
- **Done:** device EX (`VAX/vax_demna.c`), XMI node E by default; port
  initialization, command ring (SYSID, PARAM, RCCNTR, USTART, UCHANGE,
  USTOP, transmit), receive ring with per-user filters, interrupts.
- **Results:** VMS V5.5 configures EXA0 and runs LAT over it; a MicroVAX
  3900 on a UDP link sees the 6000's LAT service and logs in on it with
  SET HOST/LAT (DIRECTORY output over the DEMNA).
- **Commits:** `vax6000` ce61faf, `integration` 85db387 (README v23); patch
  43 v12 (16 commits), checked with `git am --keep-cr` of 42 v7 and 43 v12
  on 2b16653 (identical tree).
- **Not done:** maintenance commands, MOP/loopback answered by the port,
  error interrupts, BOOT; DECnet not tried (no DECnet license on the
  V5.5 disk).
- **Several DEMNAs (Ulli: "Add all allowed DEMNAs, please!"):** up to six
  (EK-600EB-IN-002 table 3-3), devices EX, EXB-EXF, XMI slots 1-4 and B-E
  (EK-DEMNA-IN-001); VMS names them by XMI node order.  Six configured
  and two used at once under VMS V5.5 (design doc section 7,
  tests/vax6000_demna six.ini, two.ini).  vax6000 01fe0d2, integration
  2b28fdc (README v24).

## 24. No DWMBA without VAXBI devices; SET XBI DISABLED (2026-12-23)

Ulli: "How to disable the DWMBB in SIMH?", then "Please add the two "no
DWMBB" fixes".  Known issue 236.

- **(1) automatic:** a VAXBI and its DWMBA (DWMBB on the 6500/6600) are
  there only while a VAXBI device (KDB, UBA, DMB, ET, TB) is enabled on
  it; this now holds for VAXBI 0 (XMI node D) too, which phase 3 had made
  always present.
- **(2) SET XBI DISABLED:** removes all adapters; refused while VAXBI
  devices are enabled, naming them; a VAXBI device enabled afterwards is
  refused at RESET and BOOT.
- **Shared code:** optional `bi_host.bi_there` hook in `vax_bi.c`/`vax_bi.h`
  (ssc-shared a8fc10e); the VAX 8200 and 8800 leave it out and are
  unchanged.
- **Results:** VMS V5.5 boots from the KDM70 on an XMI-only 6210
  (tests/vax6000_kdm70/noxbi.ini); phase 2, 3 and 6 tests pass.
- **Commits:** ssc-shared a8fc10e, vax6000 907a847, integration 5f42878
  (README v25); patches 42 v8 (12 commits) and 43 v13 (18 commits),
  checked with `git am --keep-cr` on 2b16653 (identical trees).
